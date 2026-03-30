#pragma once

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libavutil/avutil.h>
#include <libavutil/rational.h>
#include <libswscale/swscale.h>
}

// MSVC does not support C99 compound literals used in av_err2str macro
#ifdef _MSC_VER
#undef av_err2str
namespace { char _av_err_buf[AV_ERROR_MAX_STRING_SIZE]; }
#define av_err2str(errnum) av_make_error_string(_av_err_buf, AV_ERROR_MAX_STRING_SIZE, errnum)
#endif

#include "audio.hpp"

#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <memory>

class VideoPlayer
{
public:
    VideoPlayer();
    ~VideoPlayer();

    bool  open(const std::string& filename);
    void  close();
    bool  is_open()    const { return m_is_open; }

    void  play();
    void  pause();
    bool  is_playing() const { return m_is_playing; }
    bool  is_eof()     const { return m_eof.load(); }
    void  seek(double seconds);

    // Returns true when a new video frame is ready (frame_data() updated).
    // Called once per render-loop tick from the main thread.
    bool  update();

    const uint8_t* frame_data()   const { return m_display_pixels.data(); }
    int            frame_width()  const { return m_width; }
    int            frame_height() const { return m_height; }

    double duration()     const { return m_duration; }
    double current_time() const { return m_video_clock; }

    // FPS info
    double stream_fps()   const { return m_stream_fps; }   // from file metadata
    double decoded_fps()  const { return m_decoded_fps; }  // measured at runtime

    // Audio
    void   set_volume(float v)  { if (m_audio) m_audio->set_volume(v); }
    float  volume()       const { return m_audio ? m_audio->volume() : 1.0f; }
    bool   has_audio()    const { return m_audio && m_audio->is_open(); }

private:
    //Codec / resource helpers
    bool  init_video_codec();
    void  free_resources();

    // Decode thread
    void  start_decode_thread();
    void  stop_decode_thread();
    void  decode_thread_func();

    // Wall-clock master (main-thread only)
    using Clock = std::chrono::steady_clock;

    // Returns media time in seconds matching the current wall clock position.
    double master_clock() const;

    Clock::time_point  m_clock_wall_start;   // wall time at last play() / seek()
    double             m_clock_base  = 0.0;  // media PTS at last play() / seek()
    bool               m_clock_running = false;

    // FFmpeg objects
    AVFormatContext*  m_fmt_ctx       = nullptr;
    AVCodecContext*   m_vid_codec_ctx = nullptr;
    AVCodecContext*   m_aud_codec_ctx = nullptr;
    AVFrame*          m_vid_frame     = nullptr;
    AVFrame*          m_vid_frame_rgb = nullptr;
    AVFrame*          m_aud_frame     = nullptr;  // used by decode thread
    AVPacket*         m_packet        = nullptr;
    SwsContext*       m_sws_ctx       = nullptr;

    int    m_video_stream_idx = -1;
    int    m_audio_stream_idx = -1;
    int    m_width   = 0;
    int    m_height  = 0;
    double m_duration = 0.0;
    double m_stream_fps = 0.0;

    //Video frame queue (RGB24)
    struct VFrame {
        std::vector<uint8_t> pixels;
        double               pts = 0.0;
    };
    static constexpr int    MAX_VQ = 16;
    std::queue<VFrame>      m_video_q;
    std::mutex              m_video_q_mtx;
    std::condition_variable m_video_q_cv;
    std::vector<uint8_t>    m_display_pixels;
    double                  m_video_clock = 0.0;

    // FPS measurement (main thread)
    double            m_decoded_fps    = 0.0;
    int               m_fps_frame_count = 0;
    Clock::time_point m_fps_last_time;

    //Audio
    std::unique_ptr<AudioPlayer> m_audio;

    //Decode thread
    std::thread        m_decode_thread;
    std::atomic<bool>  m_decode_running{false};

    // Seek request (main thread → decode thread)
    std::mutex              m_seek_mtx;
    std::condition_variable m_seek_cv;
    std::atomic<bool>       m_seek_pending{false};
    double                  m_seek_target = 0.0;

    //State 
    bool              m_is_playing = false;
    bool              m_is_open    = false;
    std::atomic<bool> m_eof{false};
};

