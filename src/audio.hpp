#pragma once

extern "C" {
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
}

// miniaudio header — implementation is compiled once in audio_impl.cpp
#include "miniaudio/miniaudio.h"

#include <vector>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <cstring>


// Thread-safe ring buffer (float32 interleaved stereo samples)
class AudioRingBuffer
{
public:
    explicit AudioRingBuffer(size_t capacity);

    // Returns number of samples actually written (may be less than n if full)
    size_t write(const float* src, size_t n);

    // Returns number of samples actually read (may be less than n if empty)
    size_t read(float* dst, size_t n);

    size_t size()     const;
    size_t capacity() const { return m_cap; }
    void   clear();

private:
    mutable std::mutex  m_mtx;
    std::vector<float>  m_buf;
    size_t              m_cap;
    size_t              m_write = 0;
    size_t              m_read  = 0;
    size_t              m_size  = 0;
};

// AudioPlayer
// Owns the miniaudio output device, the SWR resampler, and the ring buffer.
// Called from the VideoPlayer decode thread (push_frame) and the main thread
// (play, pause, seek_reset, set_volume).
class AudioPlayer
{
public:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int CHANNELS    = 2;
    // 4-second ring buffer (interleaved stereo float32 samples)
    static constexpr size_t RING_SAMPLES =
        static_cast<size_t>(SAMPLE_RATE) * CHANNELS * 4;

    AudioPlayer();
    ~AudioPlayer();

    // Initialise SWR + miniaudio device from codec parameters.
    // Returns false on failure (player remains silent / usable with no audio).
    bool open(const AVCodecParameters* par);
    void close();
    bool is_open()    const { return m_inited; }

    // Decode thread: resample one AVFrame and push PCM into the ring buffer.
    void push_frame(AVFrame* frame);

    // Decode thread: drain/discard any samples buffered inside the SWR
    // resampler (call after a seek before pushing new frames).
    void flush_resampler();

    // Main thread playback control
    void  play()     { m_playing.store(true);  if (m_inited) ma_device_start(&m_device); }
    void  pause()    { m_playing.store(false); if (m_inited) ma_device_stop(&m_device);  }
    void  clear_ring() { m_ring.clear(); }  // call on seek to discard stale audio

    void   set_volume(float v);
    float  volume()  const { return m_volume.load(); }

private:
    static void ma_data_callback(ma_device*, void* out, const void*, ma_uint32 frames);

    SwrContext*       m_swr    = nullptr;
    AudioRingBuffer   m_ring;
    ma_device         m_device;
    bool              m_inited = false;

    std::atomic<bool>  m_playing{false};
    std::atomic<float> m_volume{1.0f};
};
