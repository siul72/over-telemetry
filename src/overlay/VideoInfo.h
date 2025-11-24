#ifndef OVERTELEMETRY_VIDEOINFO_H
#define OVERTELEMETRY_VIDEOINFO_H

extern "C" {
#include <libavformat/avformat.h>

}



class VideoInfo
{
public:
        double frameRate;
        int width;
        int height;
        double duration;
        double unix_start_time;
        double frame_size;
        explicit VideoInfo();
        void init(AVFormatContext* av_format_context);


};


#endif //OVERTELEMETRY_VIDEOINFO_H