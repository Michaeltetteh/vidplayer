#include "video_player.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>


static double pts_to_sec(int64_t pts, AVRational tb)
{
    if (pts == AV_NOPTS_VALUE) return 0.0;
    return av_q2d(tb) * static_cast<double>(pts);
}


VideoPlayer::VideoPlayer()
    : m_audio(std::make_unique<AudioPlayer>()) {}

VideoPlayer::~VideoPlayer()
{
    free_resources();
}


bool VideoPlayer::open(const std::string& filename)
{
    close();

    int ret;

    if ((ret = avformat_open_input(&m_fmt_ctx, filename.c_str(), nullptr, nullptr)) < 0)
    {
        av_log(nullptr, AV_LOG_ERROR, "VideoPlayer: cannot open: %s\n", av_err2str(ret));
        return false;
    }

    if ((ret = avformat_find_stream_info(m_fmt_ctx, nullptr)) < 0)
    {
        av_log(nullptr, AV_LOG_ERROR, "VideoPlayer: find stream info: %s\n", av_err2str(ret));
        avformat_close_input(&m_fmt_ctx);
        return false;
    }

    m_video_stream_idx = av_find_best_stream(m_fmt_ctx, AVMEDIA_TYPE_VIDEO,
                                              -1, -1, nullptr, 0);
    if (m_video_stream_idx < 0)
    {
        av_log(nullptr, AV_LOG_ERROR, "VideoPlayer: no video stream.\n");
        avformat_close_input(&m_fmt_ctx);
        return false;
    }
    m_audio_stream_idx = av_find_best_stream(m_fmt_ctx, AVMEDIA_TYPE_AUDIO,
                                              -1, m_video_stream_idx, nullptr, 0);

    if (m_fmt_ctx->duration != AV_NOPTS_VALUE)
        m_duration = static_cast<double>(m_fmt_ctx->duration) / AV_TIME_BASE;

    // Source FPS from stream metadata
    AVStream* vst = m_fmt_ctx->streams[m_video_stream_idx];
    if (vst->avg_frame_rate.num > 0 && vst->avg_frame_rate.den > 0)
        m_stream_fps = av_q2d(vst->avg_frame_rate);
    else if (vst->r_frame_rate.num > 0 && vst->r_frame_rate.den > 0)
        m_stream_fps = av_q2d(vst->r_frame_rate);

    if (!init_video_codec()) { avformat_close_input(&m_fmt_ctx); return false; }

    m_width  = m_vid_codec_ctx->width;
    m_height = m_vid_codec_ctx->height;

    // Video conversion frames
    m_vid_frame     = av_frame_alloc();
    m_vid_frame_rgb = av_frame_alloc();
    m_vid_frame_rgb->format = AV_PIX_FMT_RGB24;
    m_vid_frame_rgb->width  = m_width;
    m_vid_frame_rgb->height = m_height;
    av_frame_get_buffer(m_vid_frame_rgb, 32);

    // SWS: FAST_BILINEAR for better decode throughput
    m_sws_ctx = sws_getContext(
        m_width, m_height, m_vid_codec_ctx->pix_fmt,
        m_width, m_height, AV_PIX_FMT_RGB24,
        SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);

    if (!m_sws_ctx)
    {
        av_log(nullptr, AV_LOG_ERROR, "VideoPlayer: sws_getContext failed.\n");
        free_resources();
        return false;
    }

    m_display_pixels.resize(static_cast<size_t>(m_width) * m_height * 3, 0);

    // Audio init
    if (m_audio_stream_idx >= 0)
    {
        AVStream* ast = m_fmt_ctx->streams[m_audio_stream_idx];
        const AVCodec* acodec = avcodec_find_decoder(ast->codecpar->codec_id);
        if (!acodec)
        {
            m_audio_stream_idx = -1;
        }
        else
        {
            m_aud_codec_ctx = avcodec_alloc_context3(acodec);
            avcodec_parameters_to_context(m_aud_codec_ctx, ast->codecpar);
            if (avcodec_open2(m_aud_codec_ctx, acodec, nullptr) < 0)
            {
                avcodec_free_context(&m_aud_codec_ctx);
                m_audio_stream_idx = -1;
            }
            else
            {
                m_aud_frame = av_frame_alloc();
                if (!m_audio->open(ast->codecpar))
                    m_audio_stream_idx = -1;  // Non-fatal: continue without audio
            }
        }
    }

    m_packet     = av_packet_alloc();
    m_eof.store(false);
    m_is_playing = false;
    m_is_open    = true;

    // Init FPS measurement
    m_fps_frame_count = 0;
    m_decoded_fps     = 0.0;
    m_fps_last_time   = Clock::now();

    // Start decode thread
    start_decode_thread();

    // Wait for at least one video frame to prime the display
    {
        std::unique_lock<std::mutex> lk(m_video_q_mtx);
        m_video_q_cv.wait_for(lk, std::chrono::milliseconds(2000),
                              [this]{ return !m_video_q.empty() || m_eof.load(); });
        if (!m_video_q.empty())
        {
            m_display_pixels = std::move(m_video_q.front().pixels);
            m_video_clock    = m_video_q.front().pts;
            m_video_q.pop();
        }
    }
    m_video_q_cv.notify_one();

    return true;
}


void VideoPlayer::close() { free_resources(); }

void VideoPlayer::free_resources()
{
    stop_decode_thread();

    m_audio->close();

    if (m_sws_ctx)       { sws_freeContext(m_sws_ctx);           m_sws_ctx       = nullptr; }
    if (m_vid_frame)     { av_frame_free(&m_vid_frame);                                       }
    if (m_vid_frame_rgb) { av_frame_free(&m_vid_frame_rgb);                                   }
    if (m_aud_frame)     { av_frame_free(&m_aud_frame);                                       }
    if (m_packet)        { av_packet_free(&m_packet);                                         }
    if (m_vid_codec_ctx) { avcodec_free_context(&m_vid_codec_ctx);                            }
    if (m_aud_codec_ctx) { avcodec_free_context(&m_aud_codec_ctx);                            }
    if (m_fmt_ctx)       { avformat_close_input(&m_fmt_ctx);                                  }

    {
        std::lock_guard<std::mutex> lk(m_video_q_mtx);
        while (!m_video_q.empty()) m_video_q.pop();
    }

    m_width  = 0;
    m_height = 0;
    m_duration         = 0.0;
    m_stream_fps       = 0.0;
    m_video_clock      = 0.0;
    m_video_stream_idx = -1;
    m_audio_stream_idx = -1;
    m_is_open          = false;
    m_is_playing       = false;
    m_clock_running    = false;
    m_clock_base       = 0.0;
    m_eof.store(false);
    m_display_pixels.clear();
}

bool VideoPlayer::init_video_codec()
{
    AVStream* st = m_fmt_ctx->streams[m_video_stream_idx];
    const AVCodec* codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec) return false;
    m_vid_codec_ctx = avcodec_alloc_context3(codec);
    if (!m_vid_codec_ctx) return false;
    m_vid_codec_ctx->thread_count = 0; // auto (all cores)
    m_vid_codec_ctx->thread_type  = FF_THREAD_FRAME | FF_THREAD_SLICE;
    if (avcodec_parameters_to_context(m_vid_codec_ctx, st->codecpar) < 0) return false;
    if (avcodec_open2(m_vid_codec_ctx, codec, nullptr) < 0) return false;
    return true;
}

// Wall-clock master
double VideoPlayer::master_clock() const
{
    if (!m_clock_running)
        return m_clock_base;
    double elapsed = std::chrono::duration<double>(
        Clock::now() - m_clock_wall_start).count();
    return m_clock_base + elapsed;
}

// Decode thread
void VideoPlayer::start_decode_thread()
{
    m_decode_running.store(true);
    m_decode_thread = std::thread(&VideoPlayer::decode_thread_func, this);
}

void VideoPlayer::stop_decode_thread()
{
    m_decode_running.store(false);
    m_video_q_cv.notify_all();
    m_seek_cv.notify_all();
    if (m_decode_thread.joinable())
        m_decode_thread.join();
}

void VideoPlayer::decode_thread_func()
{
    while (m_decode_running.load())
    {
        // Handle pending seek
        if (m_seek_pending.load())
        {
            double target;
            {
                std::lock_guard<std::mutex> lk(m_seek_mtx);
                target = m_seek_target;
                m_seek_pending.store(false);
            }

            int64_t ts = static_cast<int64_t>(target * AV_TIME_BASE);
            av_seek_frame(m_fmt_ctx, -1, ts, AVSEEK_FLAG_BACKWARD);

            avcodec_flush_buffers(m_vid_codec_ctx);
            if (m_aud_codec_ctx) avcodec_flush_buffers(m_aud_codec_ctx);

            {
                std::lock_guard<std::mutex> qlk(m_video_q_mtx);
                while (!m_video_q.empty()) m_video_q.pop();
            }
            m_video_q_cv.notify_all();

            m_audio->flush_resampler();
            m_audio->clear_ring();

            m_eof.store(false);
            m_seek_cv.notify_all();
            continue;
        }

        // Wait while video queue is full
        {
            std::unique_lock<std::mutex> lk(m_video_q_mtx);
            m_video_q_cv.wait(lk, [this] {
                return !m_decode_running.load()
                    || m_seek_pending.load()
                    || static_cast<int>(m_video_q.size()) < MAX_VQ;
            });
        }

        if (!m_decode_running.load()) break;
        if (m_seek_pending.load())    continue;

        // Lambda: convert one decoded video frame to RGB and enqueue
        auto enqueue_video_frame = [&](AVFrame* f) {
            sws_scale(m_sws_ctx,
                      f->data, f->linesize, 0, m_height,
                      m_vid_frame_rgb->data, m_vid_frame_rgb->linesize);

            VFrame vf;
            vf.pixels.resize(static_cast<size_t>(m_width) * m_height * 3);
            for (int row = 0; row < m_height; ++row)
                std::memcpy(vf.pixels.data() + row * m_width * 3,
                            m_vid_frame_rgb->data[0] + row * m_vid_frame_rgb->linesize[0],
                            static_cast<size_t>(m_width) * 3);

            int64_t best = (f->best_effort_timestamp != AV_NOPTS_VALUE)
                               ? f->best_effort_timestamp : f->pts;
            vf.pts = pts_to_sec(best, m_fmt_ctx->streams[m_video_stream_idx]->time_base);

            {
                std::lock_guard<std::mutex> lk(m_video_q_mtx);
                m_video_q.push(std::move(vf));
            }
            m_video_q_cv.notify_all();
            av_frame_unref(f);
        };

        // Read next packet
        int ret = av_read_frame(m_fmt_ctx, m_packet);

        if (ret == AVERROR_EOF)
        {
            // Flush video decoder
            avcodec_send_packet(m_vid_codec_ctx, nullptr);
            while (avcodec_receive_frame(m_vid_codec_ctx, m_vid_frame) == 0)
                enqueue_video_frame(m_vid_frame);

            // Flush audio decoder
            if (m_aud_codec_ctx && m_aud_frame)
            {
                avcodec_send_packet(m_aud_codec_ctx, nullptr);
                while (avcodec_receive_frame(m_aud_codec_ctx, m_aud_frame) == 0)
                {
                    m_audio->push_frame(m_aud_frame);
                    av_frame_unref(m_aud_frame);
                }
            }

            m_eof.store(true);
            break;
        }

        if (ret < 0) { av_packet_unref(m_packet); continue; }

        // Dispatch packet
        if (m_packet->stream_index == m_video_stream_idx)
        {
            avcodec_send_packet(m_vid_codec_ctx, m_packet);
            while (avcodec_receive_frame(m_vid_codec_ctx, m_vid_frame) == 0)
                enqueue_video_frame(m_vid_frame);
        }
        else if (m_audio_stream_idx >= 0
              && m_packet->stream_index == m_audio_stream_idx
              && m_aud_codec_ctx && m_aud_frame)
        {
            avcodec_send_packet(m_aud_codec_ctx, m_packet);
            while (avcodec_receive_frame(m_aud_codec_ctx, m_aud_frame) == 0)
            {
                m_audio->push_frame(m_aud_frame);
                av_frame_unref(m_aud_frame);
            }
        }

        av_packet_unref(m_packet);
    }
}

// Playback control
void VideoPlayer::play()
{
    if (!m_is_open || m_is_playing) return;
    m_eof.store(false);
    m_is_playing       = true;
    m_clock_base       = m_video_clock;
    m_clock_wall_start = Clock::now();
    m_clock_running    = true;
    m_audio->play();
}

void VideoPlayer::pause()
{
    if (!m_is_playing) return;
    m_clock_base    = master_clock();
    m_clock_running = false;
    m_is_playing    = false;
    m_audio->pause();
}

void VideoPlayer::seek(double seconds)
{
    if (!m_is_open) return;
    seconds = std::max(0.0, std::min(seconds, m_duration));

    bool was_playing = m_is_playing;
    if (was_playing) pause();

    {
        std::lock_guard<std::mutex> lk(m_seek_mtx);
        m_seek_target  = seconds;
        m_seek_pending.store(true);
    }
    m_video_q_cv.notify_all();

    {
        std::unique_lock<std::mutex> lk(m_seek_mtx);
        m_seek_cv.wait_for(lk, std::chrono::milliseconds(500),
                           [this]{ return !m_seek_pending.load(); });
    }

    m_clock_base    = seconds;
    m_clock_running = false;

    // Grab first post-seek frame for immediate display
    {
        std::unique_lock<std::mutex> lk(m_video_q_mtx);
        m_video_q_cv.wait_for(lk, std::chrono::milliseconds(500),
                               [this]{ return !m_video_q.empty() || m_eof.load(); });
        if (!m_video_q.empty())
        {
            m_display_pixels = m_video_q.front().pixels;
            m_video_clock    = m_video_q.front().pts;
            m_video_q.pop();
        }
    }
    m_video_q_cv.notify_one();

    if (was_playing) play();
}

// update() - called from render loop (main thread)
bool VideoPlayer::update()
{
    if (!m_is_open || !m_is_playing) return false;

    std::unique_lock<std::mutex> lk(m_video_q_mtx);
    if (m_video_q.empty()) return false;

    double next_pts = m_video_q.front().pts;
    double clock    = master_clock();

    // Frame in the future - hold back
    if (next_pts > clock + 0.010) return false;

    // Frame is stale - drop to catch up
    if (next_pts < clock - 0.200)
    {
        m_video_q.pop();
        lk.unlock();
        m_video_q_cv.notify_one();
        return false;
    }

    // Present frame
    m_display_pixels = std::move(m_video_q.front().pixels);
    m_video_clock    = m_video_q.front().pts;
    m_video_q.pop();
    lk.unlock();
    m_video_q_cv.notify_one();

    // FPS measurement
    ++m_fps_frame_count;
    double elapsed_fps = std::chrono::duration<double>(
        Clock::now() - m_fps_last_time).count();
    if (elapsed_fps >= 1.0)
    {
        m_decoded_fps     = m_fps_frame_count / elapsed_fps;
        m_fps_frame_count = 0;
        m_fps_last_time   = Clock::now();
    }

    if (m_eof.load() && m_video_q.empty())
    {
        m_is_playing    = false;
        m_clock_running = false;
        m_audio->pause();
    }

    return true;
}
