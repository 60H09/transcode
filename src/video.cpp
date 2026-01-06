#include "video.h"
#include "fs.h"
#include <string>
#include <iostream>

using namespace std;

bool process_video(const std::string& original_path, const std::string& outDir) {
    //processing file
    //ffmpeg -i input.mp4 -vf scale=-2:720 -c:v libx264 -preset slow -crf 22 output_720.mp4
    //ffmpeg -i input.mp4 -vf scale=-2:1080 -c:v libx264 -preset slow -crf 22 output_1080.mp4
    
    createDirectory(outDir.c_str());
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
    if (system(cmd_720.c_str()) != 0 || system(cmd_1080.c_str()) != 0) {
        std::cerr << "FFmpeg processing failed\n";
        return false;
    }
    return true;
}