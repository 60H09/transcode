#include "video.h"
#include "fs.h"
#include <string>
#include <iostream>
#include <fstream>
using namespace std;

bool process_video(const std::string &original_path, const std::string &outDir)
{
    // processing file
    // ffmpeg -i input.mp4 -vf scale=-2:720 -c:v libx264 -preset slow -crf 22 output_720.mp4
    // ffmpeg -i input.mp4 -vf scale=-2:1080 -c:v libx264 -preset slow -crf 22 output_1080.mp4
    /*ffmpeg - i input.mp4 - filter_complex "
        [0:v] split = 2 [v1080][v720];
    [v1080] scale = 1920 : 1080 [v1080out];
    [v720] scale = 1280 : 720 [v720out] " \
  \
  -map [v1080out] -map 0:a \
    -c:v:0 libx264 -profile:v:0 main -level:v:0 4.2 \
    -b:v:0 5000k -maxrate:v:0 5350k -bufsize:v:0 7500k \
    -g 100 -keyint_min 100 -sc_threshold 0 \
    -c:a:0 aac -b:a:0 128k \
  \
  -map [v720out] -map 0:a \
    -c:v:1 libx264 -profile:v:1 main -level:v:1 4.0 \
    -b:v:1 3000k -maxrate:v:1 3210k -bufsize:v:1 4200k \
    -g 100 -keyint_min 100 -sc_threshold 0 \
    -c:a:1 aac -b:a:1 128k \
  \
  -f hls \
  -hls_time 4 \
  -hls_playlist_type vod \
  -hls_flags independent_segments \
  -hls_segment_filename " %
                   v / segment_ % 03d.ts " \
  -master_pl_name master.m3u8 \
  -var_stream_map " v : 0,
           a : 0 v : 1, a : 1 " \
  %v/stream.m3u8*/

        createDirectory(outDir.c_str());
        createDirectory((outDir + "/1080p").c_str());
        createDirectory((outDir + "/720p").c_str());
        std::string cmd_720 =
        "ffmpeg -y -i \"" + original_path +
        "\" -vf scale=-2:720 -c:v libx264 -c:a aac "
        "-preset slow -crf 22 \"" +
        outDir + "/output_720.mp4\"";

    std::string cmd_1080 =
        "ffmpeg -y -i \"" + original_path +
        "\" -vf scale=-2:1080 -c:v libx264 -c:a aac "
        "-preset slow -crf 22 \"" +
        outDir + "/output_1080.mp4\"";

      std::string cmd_hls_1080 = "ffmpeg -i \"" + original_path + "\" \
-vf scale=1920:1080 \
-c:v libx264 -b:v 5000k \
-g 100 -keyint_min 100 -sc_threshold 0 \
-c:a aac -b:a 128k \
-f hls \
-hls_time 4 \
-hls_playlist_type vod \
-hls_flags independent_segments \
-hls_segment_filename \"" + outDir + "/1080p/segment_%03d.ts\" \
" + outDir + "/1080p/stream.m3u8";



      std::string cmd_hls_720 = "ffmpeg -i \"" + original_path + "\" \
-vf scale=1280:720 \
-c:v libx264 -b:v 3000k \
-g 100 -keyint_min 100 -sc_threshold 0 \
-c:a aac -b:a 128k \
-f hls \
-hls_time 4 \
-hls_playlist_type vod \
-hls_flags independent_segments \
-hls_segment_filename \"" + outDir + "/720p/segment_%03d.ts\" \
" + outDir + "/720p/stream.m3u8";

    if (system(cmd_hls_1080.c_str()) != 0) {
    std::cerr << "1080p encode failed\n";
    return false;
}

if (system(cmd_hls_720.c_str()) != 0) {
    std::cerr << "720p encode failed\n";
    return false;
}
    const std::string filename = outDir + "/master.m3u8";
    const std::string content = "#EXTM3U \n\n#EXT-X-STREAM-INF:BANDWIDTH=5000000,RESOLUTION=1920x1080\n1080p/stream.m3u8\n\n#EXT-X-STREAM-INF:BANDWIDTH=3000000,RESOLUTION=1280x720\n720p/stream.m3u8\n";
    std::ofstream outputFile(filename);
    if (outputFile.is_open()) {
        outputFile << content;
        outputFile.close();
        std::cout << "Successfully wrote to " << filename << std::endl;
    } else {
        std::cerr << "Error: Unable to open file " << filename << std::endl;
        return 1;
    }
    return true;
}