
#include "VideoInfo.h"

#include <qlogging.h>


VideoInfo::VideoInfo() : frameRate(0), width(0), height(0), duration(0), unix_start_time(0), frame_size(0)
{
}

void VideoInfo::init(AVFormatContext* av_format_context)
{
    if (av_format_context->start_time != AV_NOPTS_VALUE) {
        unix_start_time = av_format_context->start_time / static_cast<double>(AV_TIME_BASE);
    }

    // Find the first video stream
    int video_stream_index = -1;
    for (unsigned int i = 0; i < av_format_context->nb_streams; i++) {
        if (av_format_context->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            video_stream_index = i;
            break;
        }
    }

    if (video_stream_index == -1) {
        qWarning("No video stream found");
        avformat_close_input(&av_format_context);
        return;
    }

    const AVStream* videoStream = av_format_context->streams[video_stream_index];

    // Frame rate
    const AVRational fr = videoStream->avg_frame_rate;
    if (fr.num != 0 && fr.den != 0) {frameRate = av_q2d(fr);
    } else {
        frameRate = 0.0;
    }

    // Resolution
    width  = videoStream->codecpar->width;
    height = videoStream->codecpar->height;

    // Duration (seconds)
    if (av_format_context->duration != AV_NOPTS_VALUE) {
        duration = av_format_context->duration / static_cast<double>(AV_TIME_BASE);
    } else {
        duration = 0.0;
    }

    if (videoStream->nb_frames > 0) {
        frame_size = videoStream->nb_frames;
    } else
    {
        const double duration_sec = (av_format_context->duration != AV_NOPTS_VALUE)
                                ? av_format_context->duration / static_cast<double>(AV_TIME_BASE)
                                : videoStream->duration * av_q2d(videoStream->time_base);

        const double fps = av_q2d(videoStream->avg_frame_rate);
        frame_size = duration_sec * fps;
    }

}


