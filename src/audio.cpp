#include "audio.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>


AudioRingBuffer::AudioRingBuffer(size_t capacity)
    : m_buf(capacity, 0.0f), m_cap(capacity) {}

size_t AudioRingBuffer::write(const float* src, size_t n)
{
    std::lock_guard<std::mutex> lk(m_mtx);
    size_t space = m_cap - m_size;
    size_t count = std::min(n, space);
    for (size_t i = 0; i < count; ++i)
        m_buf[(m_write + i) % m_cap] = src[i];
    m_write = (m_write + count) % m_cap;
    m_size += count;
    return count;
}

size_t AudioRingBuffer::read(float* dst, size_t n)
{
    std::lock_guard<std::mutex> lk(m_mtx);
    size_t count = std::min(n, m_size);
    for (size_t i = 0; i < count; ++i)
        dst[i] = m_buf[(m_read + i) % m_cap];
    m_read  = (m_read + count) % m_cap;
    m_size -= count;
    return count;
}

size_t AudioRingBuffer::size() const
{
    std::lock_guard<std::mutex> lk(m_mtx);
    return m_size;
}

void AudioRingBuffer::clear()
{
    std::lock_guard<std::mutex> lk(m_mtx);
    m_size  = 0;
    m_read  = 0;
    m_write = 0;
}


AudioPlayer::AudioPlayer()
    : m_ring(RING_SAMPLES) {}

AudioPlayer::~AudioPlayer()
{
    close();
}

bool AudioPlayer::open(const AVCodecParameters* par)
{
    close();

    // ---- SWR: decode format → float32 stereo 44100 ----
    AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;

    int ret = swr_alloc_set_opts2(
        &m_swr,
        &stereo,                         AV_SAMPLE_FMT_FLT,  SAMPLE_RATE,
        &par->ch_layout,                 (AVSampleFormat)par->format,
        par->sample_rate,
        0, nullptr);
    if (ret < 0 || swr_init(m_swr) < 0)
    {
        if (m_swr) { swr_free(&m_swr); m_swr = nullptr; }
        av_log(nullptr, AV_LOG_ERROR, "AudioPlayer: swr_alloc/init failed.\n");
        return false;
    }

    // ---- miniaudio playback device ----
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format   = ma_format_f32;
    cfg.playback.channels = CHANNELS;
    cfg.sampleRate        = SAMPLE_RATE;
    cfg.dataCallback      = AudioPlayer::ma_data_callback;
    cfg.pUserData         = this;

    if (ma_device_init(nullptr, &cfg, &m_device) != MA_SUCCESS)
    {
        swr_free(&m_swr); m_swr = nullptr;
        av_log(nullptr, AV_LOG_WARNING, "AudioPlayer: miniaudio init failed.\n");
        return false;
    }

    m_inited = true;
    return true;
}

void AudioPlayer::close()
{
    if (m_inited)
    {
        ma_device_stop(&m_device);
        ma_device_uninit(&m_device);
        m_inited = false;
    }
    if (m_swr) { swr_free(&m_swr); m_swr = nullptr; }
    m_ring.clear();
    m_playing.store(false);
}

void AudioPlayer::push_frame(AVFrame* frame)
{
    if (!m_swr || !frame) return;

    // Max possible output samples after resampling
    int out_count = swr_get_out_samples(m_swr, frame->nb_samples);
    if (out_count <= 0) return;

    std::vector<float> pcm(static_cast<size_t>(out_count) * CHANNELS);
    uint8_t* out_ptr = reinterpret_cast<uint8_t*>(pcm.data());

    int converted = swr_convert(
        m_swr, &out_ptr, out_count,
        const_cast<const uint8_t**>(frame->data),
        frame->nb_samples);

    if (converted > 0)
        m_ring.write(pcm.data(), static_cast<size_t>(converted) * CHANNELS);
}

void AudioPlayer::flush_resampler()
{
    if (!m_swr) return;
    // Drain any samples held inside swr's internal delay buffer and discard them.
    // This must be called after a seek so they don't bleed into the new position.
    int pending = static_cast<int>(swr_get_delay(m_swr, SAMPLE_RATE)) + 64;
    if (pending <= 0) return;

    std::vector<float> tmp(static_cast<size_t>(pending) * CHANNELS);
    uint8_t* ptr = reinterpret_cast<uint8_t*>(tmp.data());
    swr_convert(m_swr, &ptr, pending, nullptr, 0);  // flush + discard
}

void AudioPlayer::set_volume(float v)
{
    v = std::max(0.0f, std::min(v, 1.0f));
    m_volume.store(v);
}

// ---- miniaudio callback (audio output thread) ----
void AudioPlayer::ma_data_callback(ma_device* device,
                                    void* output, const void*, ma_uint32 frames)
{
    auto* self    = static_cast<AudioPlayer*>(device->pUserData);
    auto* out     = static_cast<float*>(output);
    size_t samples = static_cast<size_t>(frames) * CHANNELS;

    if (!self->m_playing.load())
    {
        std::memset(out, 0, samples * sizeof(float));
        return;
    }

    size_t got = self->m_ring.read(out, samples);

    // Silence-pad any underrun (ring not yet filled / starvation)
    if (got < samples)
        std::memset(out + got, 0, (samples - got) * sizeof(float));

    // Apply volume scaling
    float vol = self->m_volume.load();
    if (vol != 1.0f)
        for (size_t i = 0; i < samples; ++i)
            out[i] *= vol;
}
