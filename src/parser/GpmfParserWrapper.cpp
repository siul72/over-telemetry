#include "GpmfParserWrapper.h"
#include <cstring>
#include <fstream>
#include <utility>
#include "enterprise/TagFactory.h"
#include <QDateTime>

GpmfParserWrapper::GpmfParserWrapper(std::string  inputFile) : gpmdStreamIndex(0), inputFile(std::move(inputFile)),
                                                               gps9Tag_("GPS9", /*timebase*/ 0.0, /*samplerate*/ 10){
    GPMF_stream gs;
    if (GPMF_Init(&gs, nullptr, 0) == GPMF_OK)
    {
        // iterate samples, write CSV
        GPMF_ResetState(&gs);
    }

    // Store pointer to the persistent gps9Tag_ in the tag list
    tagList_.push_back(&gps9Tag_);
}

template <typename T> bool GpmfParserWrapper::writeTagToCsv(const Tag<T>* tag, const std::string& outputDir) {
    std::string filename = outputDir + "/" + tag->name() + ".csv";
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cerr << "Failed to open " << filename << " for writing\n";
        return false;
    }

    // Header row: timestamp + one column per field
    out << "timestamp";
    if (!tag->values().empty()) {
        const auto& units = tag->values().front().units();
        for (size_t i = 0; i < units.size(); ++i) {
            out << ",field" << i << "(" << units[i] << ")";
        }
    }
    out << "\n";

    // Write each sample
    for (const auto& val : tag->values()) {
        out << val.timestamp();
        const auto& vals = val.values();   // always vector<double>
        for (size_t i = 0; i < vals.size(); ++i) {
            out << "," << vals[i];
        }
        out << "\n";
    }

    return true;
}


bool GpmfParserWrapper::extractToCsv(const std::string& outputDir) {
    // Get all telemetry tags
    this->extractTags();

    // For each tag, create a CSV file in outputDir
    for (const auto& tagVariant : tagList_) {

            std::visit([&](const auto& tag) {
                writeTagToCsv(tag, outputDir);
            },  tagVariant);
    }
    return true;
}

template <typename T> bool GpmfParserWrapper::writeTagToGpfx(const Tag<T>* tag, std::ofstream& out)
{

    return true;
}

template <> bool GpmfParserWrapper::writeTagToGpfx<GPS9Sample>(const Tag<GPS9Sample>* tag, std::ofstream& out)
{
    for (const auto& s : tag->values()) {

        const GPS9Sample& gps = s.value();
        QString latStr = QString::number(gps.lat, 'f', 7);   // fixed, 7 decimals
        QString lonStr = QString::number(gps.lon, 'f', 7);   // fixed, 7 decimals
        QString eleStr = QString::number(gps.alt, 'f', 3);
        QString speedStr = QString::number(gps.speed3D, 'f', 3); // fixed, 3 decimals
        // Convert to QDateTime in UTC
        QDateTime dt = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(s.unix_timestamp()), Qt::UTC);
        // Format as ISO8601 with milliseconds and 'Z' suffix
        QString iso = dt.toString(Qt::ISODateWithMs);  // e.g. "2025-10-04T13:06:18.200Z"

        // Write to stream
        out << "  <trkpt lat=\"" <<  latStr.toStdString() <<"\" lon=\"" << lonStr.toStdString() << "\">\n";
        out << "   <fourcc_type>GPS9</fourcc_type>\n";
        out << "   <ele>" << eleStr.toStdString()  << "</ele>\n";
        out << "   <time>" << iso.toStdString() << "</time>\n";
        out << "   <extensions>\n";
        out << "    <gpxtpx:TrackPointExtension>\n";
        out << "     <gpxtpx:hr>" << "0" << "</gpxtpx:hr>\n";
        out << "     <gpxtpx:cad>" << "0" << "</gpxtpx:cad>\n";
        out << "     <gpxtpx:speed>" << speedStr.toStdString() << "</gpxtpx:speed>\n";
        out << "     <gpxtpx:distance>" << "0"  << "</gpxtpx:distance>\n";
        out << "    </gpxtpx:TrackPointExtension>\n";
        out << "    <gpxx:TrackPointExtension/>\n";
        out << "   </extensions>\n";
        out << "  </trkpt>\n";
    }
    return true;
}



bool GpmfParserWrapper::extractToGpfx(const std::string& outputFile) {
    // Get all telemetry tags

    this->extractTags();

    std::ofstream out(outputFile);
    if (!out.is_open()) {
        std::cerr << "Failed to open " << outputFile << " for writing\n";
        return false;
    }

        // GPX header + namespaces exactly as in your sample
    out << R"(<?xml version="1.0" encoding="UTF-8"?>)"
        << "\n";
    out << R"(<gpx xmlns="http://www.topografix.com/GPX/1/1" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:wptx1="http://www.garmin.com/xmlschemas/WaypointExtension/v1" xmlns:gpxtrx="http://www.garmin.com/xmlschemas/GpxExtensions/v3" xmlns:gpxtpx="http://www.garmin.com/xmlschemas/TrackPointExtension/v2" xmlns:gpxx="http://www.garmin.com/xmlschemas/GpxExtensions/v3" xmlns:trp="http://www.garmin.com/xmlschemas/TripExtensions/v1" xmlns:adv="http://www.garmin.com/xmlschemas/AdventuresExtensions/v1" xmlns:prs="http://www.garmin.com/xmlschemas/PressureExtension/v1" xmlns:tmd="http://www.garmin.com/xmlschemas/TripMetaDataExtensions/v1" xmlns:vptm="http://www.garmin.com/xmlschemas/ViaPointTransportationModeExtensions/v1" xmlns:ctx="http://www.garmin.com/xmlschemas/CreationTimeExtension/v1" xmlns:gpxacc="http://www.garmin.com/xmlschemas/AccelerationExtension/v1" xmlns:gpxpx="http://www.garmin.com/xmlschemas/PowerExtension/v1" xmlns:vidx1="http://www.garmin.com/xmlschemas/VideoExtension/v1" creator="Garmin Desktop App" version="1.1" xsi:schemaLocation="http://www.topografix.com/GPX/1/1 http://www.topografix.com/GPX/1/1/gpx.xsd http://www.garmin.com/xmlschemas/WaypointExtension/v1 http://www8.garmin.com/xmlschemas/WaypointExtensionv1.xsd http://www.garmin.com/xmlschemas/TrackPointExtension/v2 http://www.garmin.com/xmlschemas/TrackPointExtensionv2.xsd http://www.garmin.com/xmlschemas/GpxExtensions/v3 http://www8.garmin.com/xmlschemas/GpxExtensionsv3.xsd http://www.garmin.com/xmlschemas/ActivityExtension/v1 http://www8.garmin.com/xmlschemas/ActivityExtensionv1.xsd http://www.garmin.com/xmlschemas/AdventuresExtensions/v1 http://www8.garmin.com/xmlschemas/AdventuresExtensionv1.xsd http://www.garmin.com/xmlschemas/PressureExtension/v1 http://www8.garmin.com/xmlschemas/PressureExtensionv1.xsd http://www.garmin.com/xmlschemas/TripExtensions/v1 http://www8.garmin.com/xmlschemas/TripExtensionsv1.xsd http://www.garmin.com/xmlschemas/TripMetaDataExtensions/v1 http://www8.garmin.com/xmlschemas/TripMetaDataExtensionsv1.xsd http://www.garmin.com/xmlschemas/ViaPointTransportationModeExtensions/v1 http://www8.garmin.com/xmlschemas/ViaPointTransportationModeExtensionsv1.xsd http://www.garmin.com/xmlschemas/CreationTimeExtension/v1 http://www8.garmin.com/xmlschemas/CreationTimeExtensionsv1.xsd http://www.garmin.com/xmlschemas/AccelerationExtension/v1 http://www8.garmin.com/xmlschemas/AccelerationExtensionv1.xsd http://www.garmin.com/xmlschemas/PowerExtension/v1 http://www8.garmin.com/xmlschemas/PowerExtensionv1.xsd http://www.garmin.com/xmlschemas/VideoExtension/v1 http://www8.garmin.com/xmlschemas/VideoExtensionv1.xsd">)"
        << "\n";

    const auto& first = gps9Tag_.values().front();

    // Convert to QDateTime in UTC
    const QDateTime dt = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(first.unix_timestamp()), Qt::UTC);

    // Format as ISO8601 with 'Z' suffix
    QString iso = dt.toString(Qt::ISODateWithMs);  // e.g. "2025-10-04T13:06:18.200Z"
    out << "  <metadata>\n";
    out << "    <time>" << iso.toStdString() << "</time>\n";
    out << "  </metadata>\n";


    out << "<trk>\n";
    out << "  <name>" << "HERO13 Black" << "</name>\n";
    out << "  <trkseg>\n";

    for (const auto& tagVariant : tagList_) {
        std::visit([&](auto* tag) {
            writeTagToGpfx(tag, out);  // tag is Tag<T>*
        }, tagVariant);
    }

    out << "  </trkseg>\n";
    out << " </trk>\n";
    out << "</gpfx>\n";

    return true;
}

AVFormatContext* GpmfParserWrapper::openMP4File(size_t* mp4size) {
    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, inputFile.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "Failed to open MP4 file: " << inputFile << "\n";
        return nullptr;
    }

    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        std::cerr << "Could not find stream info\n";
        avformat_close_input(&fmtCtx);
        return nullptr;
    }

    // File size in bytes
    *mp4size = fmtCtx->pb ? avio_size(fmtCtx->pb) : 0;
    return fmtCtx;
}

uint32_t GpmfParserWrapper::getNumberGPMFPayloads(AVFormatContext* fmtCtx)   {
    // Find gpmd track

    for (int i = 0; i < fmtCtx->nb_streams; i++) {
        AVStream* st = fmtCtx->streams[i];
        if (st->codecpar->codec_tag == MKTAG('g','p','m','d')) {
            gpmdStreamIndex = i;
            break;
        }
    }

    if (gpmdStreamIndex < 0) {
        std::cerr << "No gpmd track found\n";
        return 0;
    }

    // Number of packets in gpmd stream
    return fmtCtx->streams[gpmdStreamIndex]->nb_frames;
}

inline bool isLittleEndian() {
    uint16_t x = 1;
    return *reinterpret_cast<uint8_t*>(&x) == 1;
}

void GpmfParserWrapper::parseMRTS(GPMF_stream& gs, std::vector<int32_t>& mrt_offsets) {
    uint32_t samples = GPMF_Repeat(&gs);
    size_t size = GPMF_RawDataSize(&gs);
    size_t count = size / sizeof(uint32_t); // number of 32-bit elements

    if (size >= samples)
    {
        mrt_offsets.resize(count);
        memcpy(mrt_offsets.data(), GPMF_RawData(&gs), size);

        if (isLittleEndian()) {
            for (auto& v : mrt_offsets) {
                v = BYTESWAP32(v);
            }
        }


        qDebug() << "MRTS captured for frame:"
                 << samples
                 << "first=" << mrt_offsets.front()
                 << "last="  << mrt_offsets.back();
    }
    else
    {
        qDebug() << "MRTS size mismatch: raw=" << size
                 << "expected=" << samples * sizeof(uint32_t);
    }
}

void GpmfParserWrapper::parsePMTS(GPMF_stream& gs, std::vector<std::uint64_t>& pmts_values) {
    uint32_t samples = GPMF_Repeat(&gs);
    size_t size = GPMF_RawDataSize(&gs);
    auto type  = GPMF_Type(&gs);
    uint32_t buffer_bytes = samples * sizeof(uint64_t);

    if (size >= buffer_bytes && type == GPMF_TYPE_UNSIGNED_64BIT_INT)
    {
        pmts_values.resize(samples);


        if (GPMF_OK == GPMF_FormattedData(&gs,
                                          pmts_values.data(),
                                          buffer_bytes,
                                          0,
                                          samples)) {
            double time_base = 1; //av_q2d(av_stream->time_base);
            qDebug() << "PMTS captured:" << samples
                     << "first=" << static_cast<double>(pmts_values.front()) * time_base
                     << "last="  << static_cast<double>(pmts_values.back()) * time_base;
                                          } else {
                                              qDebug() << "Failed to capture PMTS data";
                                          }


    }
}

void GpmfParserWrapper::parseGPS5(GPMF_stream& gs, Tag<GPS5Sample>& tag) {
    uint32_t samples = GPMF_Repeat(&gs);

    // Derive sample rate from TSMP or MRTS
    double rate = 0.0;
    // Dummy scale factors (from SCAL tag)
    Scale scale_;
    scale_.fields = { 10000000.0, 10000000.0, 1000.0, 100.0, 100000.0 };
    /*if (!std::isnan(anchors_.tsmp_period_sec) && anchors_.tsmp_period_sec > 0) {
        rate = 1.0 / anchors_.tsmp_period_sec;
    } else if (anchors_.mrt_ms.size() > 1) {
        double delta_ms = anchors_.mrt_ms.back() - anchors_.mrt_ms.front();
        rate = (samples - 1) / (delta_ms / 1000.0);
    }*/
    //tag.setSampleRate(rate);

    // Extract values as before
    std::vector<int32_t> raw(samples * 5);
    uint32_t bytes = raw.size() * sizeof(int32_t);
    if (GPMF_OK == GPMF_FormattedData(&gs, raw.data(), bytes, 0, samples)) {
        double t_delta = 1.0 / rate; // spacing between samples
        for (uint32_t i = 0; i < samples; ++i) {
            double lat   = raw[i*5 + 0] / scale_.fields[0];
            double lon   = raw[i*5 + 1] / scale_.fields[1];
            double alt   = raw[i*5 + 2] / scale_.fields[2];
            double speed = raw[i*5 + 3] / scale_.fields[3];
            double course= raw[i*5 + 4] / scale_.fields[4];

            if (lat == 0 && lon == 0 && alt == 0) continue;

            //double ts = anchors_.gpsu_epoch_sec + i * t_delta;
            double ts = i * t_delta;
            GPS5Sample sample{lat, lon, alt, speed, course};
            tag.addValue(TagValue<GPS5Sample>(0, 0, ts, sample,
                {"deg","deg","m","m/s","deg"}));
        }
    }
}

void GpmfParserWrapper::parseGPS9(GPMF_stream& gs, uint32_t packet_index, uint32_t payload_index)
{
    uint32_t samples = GPMF_Repeat(&gs);
    uint32_t elems  = GPMF_ElementsInStruct(&gs);
    char type       = GPMF_Type(&gs);

    std::vector<GPS9Raw> raw(samples);
    uint32_t bytes = raw.size() * sizeof(GPS9Raw);
    const auto& [fields] = gps9Scale();

    if (GPMF_OK == GPMF_FormattedData(&gs, raw.data(), bytes, 0, samples))
    {
        //double t_delta = (rate > 0.0) ? 1.0 / rate : 0.0;

        for (uint32_t i = 0; i < samples; ++i)
        {
            const GPS9Raw& r = raw[i];

            double lat     = r.lat     / 1e7;   // degrees
            double lon     = r.lon     / 1e7;   // degrees
            double alt     = r.alt     / 1000.0; // meters
            double speed2D = r.speed2D / 1000.0;  // m/s
            double speed3D = r.speed3D / 100.0;  // m/s
            double days    = r.days;             // days since 2000
            double secs    = r.secs    / 1000.0; // seconds since midnight
            int16_t dop    = r.dop     / 100.0;  // dimensionless
            int16_t fix    = r.fix;              // fix status


            const double ts = i ; // or anchors_.gpsu_epoch_sec + i * t_delta
            const GPS9Sample sample{lat, lon, alt, speed2D, speed3D,
                              days, secs, dop, fix};
            auto tag_value = TagValue(packet_index, payload_index, ts, sample,
                {"deg","deg","m","m/s","m/s","days","s","-","-"});
            tag_value.gps9ToUnixTimestamp();

            gps9Tag_.addValue(tag_value);

        }
    }
}



void GpmfParserWrapper::parseTag(std::vector<AnyTag> tags_, GPMF_stream& gs, AVStream* av_stream , const std::string& fourcc, std::vector<int32_t>& mrt_offsets, std::vector<std::uint64_t>& pmts_values) {
    if (fourcc == "GPS5") {
        Tag<GPS5Sample> gps5Tag("GPS5", 63, 18.0);
        parseGPS5(gs, gps5Tag);
        tags_.emplace_back(std::move(gps5Tag));
    }
    else if (fourcc == "GPS9") {
        Tag<GPS9Sample> gps9Tag("GPS9", 63, 1.0); // sample rate depends on metadata
        //parseGPS9(gs, gps9Tag);
        tags_.push_back(std::move(gps9Tag));
    }
    else if (fourcc == "GYRO") {
        Tag<Vec3> gyroTag("GYRO", 63, 200.0);
        //parseGYRO(gs, gyroTag);
        tags_.push_back(std::move(gyroTag));
    }
    else if (fourcc == "ACCL") {
        Tag<Vec3> accelTag("ACCL", 63, 200.0);
        //parseACCL(gs, accelTag);
        tags_.push_back(std::move(accelTag));
    }
    else if (fourcc == "ALTI") {
        Tag<double> altTag("ALTI", 63, 1.0);
        //parseAltitude(gs, altTag);
        tags_.push_back(std::move(altTag));
    }
    else if (fourcc == "PMTS") {
        parsePMTS(gs, pmts_values); // anchors only, not stored in Tag<T>
    }
    else if (fourcc == "MRTS") {
        parseMRTS(gs, mrt_offsets); // anchors only
    }
    else if (fourcc == "SCAL") {
        //parseSCAL(gs); // scaling factors
    }
    else if (fourcc == "GPSU") {
        //parseGPSU(gs); // absolute time anchor
    }
    else if (fourcc == "TSMP") {
        //parseTSMP(gs); // sample period
    }
    else if (fourcc == "GPSP") {
        //parseGPSP(gs); // DOP/precision
    }
    else if (fourcc == "SYST") {
        //parseSYST(gs); // system time
    }
}


void GpmfParserWrapper::extractTags() {

    size_t mp4size = 0;
    AVFormatContext* format_context = openMP4File(&mp4size);
    if (format_context == nullptr) {
        return;
    }
    getNumberGPMFPayloads(format_context);
    extractTelemetry(format_context);
}

std::vector<uint32_t> GpmfParserWrapper::getNextPayload(
    AVFormatContext* format_context,
    size_t& payload_size,
    double& in_time,
    double& out_time) const
{
    std::vector<uint32_t> buffer;
    payload_size = 0;
    in_time = 0.0;
    out_time = 0.0;

    AVPacket* av_packet = av_packet_alloc();
    if (!av_packet) return buffer;

    // Read the next packet in sequence
    while (av_read_frame(format_context, av_packet) >= 0)
    {
        if (av_packet->stream_index != gpmdStreamIndex)
        {
            continue;
        }

        payload_size = static_cast<size_t>(av_packet->size);
        if (payload_size % 4 == 0) // must be word-aligned
        {
            AVStream* av_stream = format_context->streams[gpmdStreamIndex];

            if (av_packet->pts != AV_NOPTS_VALUE)
                in_time = av_q2d(av_stream->time_base) * static_cast<double>(av_packet->pts);

            out_time = static_cast<double>(av_packet->pts + av_packet->duration) *
                       av_q2d(av_stream->time_base);

            size_t words = payload_size / 4;
            buffer.clear();
            buffer.resize(words);
            std::memcpy(buffer.data(), av_packet->data, words * 4);
            qDebug() << "next payload:" << av_packet->data << " size:" << av_packet->size;

            break;

        }
    }

    av_packet_unref(av_packet);
    av_packet_free(&av_packet);
    return buffer; // empty if EOF or not gpmd
}


std::vector<uint32_t> GpmfParserWrapper::getPayload(AVFormatContext* format_context, size_t& payload_size, double& in_time, double& out_time) const {
    std::vector<uint32_t> buffer;
    payload_size = 0;
    in_time = 0.0;
    out_time = 0.0;

    AVPacket* av_packet = av_packet_alloc();
    if (!av_packet) return buffer;

    while (av_read_frame(format_context, av_packet) >= 0) {
        if (av_packet->stream_index == gpmdStreamIndex) {
            payload_size = static_cast<size_t>(av_packet->size);

            if (payload_size % 4 != 0) {
                // Skip this packet, it's not properly word-aligned
                av_packet_unref(av_packet);
                continue;
            }
            AVStream* av_stream = format_context->streams[gpmdStreamIndex];
            if (av_packet->pts != AV_NOPTS_VALUE) {
                in_time = av_q2d(av_stream->time_base) * static_cast<double>(av_packet->pts);
            }
            out_time = static_cast<double>(av_packet->pts + av_packet->duration) * av_q2d(av_stream->time_base);
            // Align to 32-bit words
            size_t words = payload_size / 4;
            buffer.resize(words);
            std::memcpy(buffer.data(), av_packet->data, words * 4);
            av_packet_unref(av_packet);
            break;
        }
        av_packet_unref(av_packet);
    }
    av_packet_free(&av_packet);
    return buffer;
}

void GpmfParserWrapper::extractTelemetry(AVFormatContext* format_context)
{

    AVPacket* pkt = av_packet_alloc();

    uint32_t packet_index = 0;
    uint32_t payload_index = 0;
    while (av_read_frame(format_context, pkt) >= 0)
    {
        if (pkt->stream_index == gpmdStreamIndex)
        {

            size_t payload_size = pkt->size;
            if (payload_size % 4 == 0)
            {
                GPMF_stream gs;
                if (GPMF_OK == GPMF_Init(&gs, reinterpret_cast<uint32_t*>(pkt->data), static_cast<uint32_t>(payload_size)))
                {
                    GPMF_ResetState(&gs);
                    if (GPMF_OK == GPMF_Validate(&gs, GPMF_RECURSE_LEVELS))
                    {
                        auto ret = GPMF_FindNext(&gs, GPMF_KEY_STREAM, static_cast<GPMF_LEVELS>(GPMF_RECURSE_LEVELS | GPMF_TOLERANT));
                        while (ret == GPMF_OK)
                        {

                            if (GPMF_OK == GPMF_SeekToSamples(&gs))
                            {
                                auto key   = GPMF_Key(&gs);
                                auto key_string   = keyToString(key);
                                GPMF_SampleType t = GPMF_Type(&gs);
                                uint32_t elems    = GPMF_ElementsInStruct(&gs);
                                uint32_t samples  = GPMF_PayloadSampleCount(&gs);

                                if (samples > 0)
                                {

                                    // If complex type, look backwards for TYPE tag
                                    if (t == GPMF_TYPE_COMPLEX)
                                    {
                                        GPMF_stream find_stream;
                                        GPMF_CopyState(&gs, &find_stream);

                                        if (GPMF_OK == GPMF_FindPrev(&find_stream, GPMF_KEY_TYPE,
                                                                     static_cast<GPMF_LEVELS>(GPMF_CURRENT_LEVEL | GPMF_TOLERANT)))
                                        {
                                            char tmp[64];
                                            auto data = static_cast<char*>(GPMF_RawData(&find_stream));
                                            uint32_t size = GPMF_RawDataSize(&find_stream);

                                            if (size < sizeof(tmp))
                                            {
                                                memcpy(tmp, data, size);
                                                tmp[size] = 0;
                                                //qDebug() << "types: " << tmp ;
                                            }
                                        }
                                    }

                                    if (key == GpmfKeys::OT_GPMF_KEY_GPS9){
                                        parseGPS9(gs, packet_index, payload_index);
                                    }
                                }
                            }
                            payload_index++;
                            ret = GPMF_FindNext(&gs, GPMF_KEY_STREAM, static_cast<GPMF_LEVELS>(GPMF_RECURSE_LEVELS | GPMF_TOLERANT));
                        }
                    }
                }
            } else
            {
                qDebug() << "tag disaligned";
            }
        }
        av_packet_unref(pkt);
        packet_index++;
    }
    av_packet_free(&pkt);
    avformat_close_input(&format_context);
}



