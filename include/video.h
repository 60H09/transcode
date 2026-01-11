#pragma once
#include <string>

struct VideoMeta {
    std::string title;
    std::string playlist;
};

struct VideoJob {
    int id;
    std::string title;
    std::string original_path;
    std::string output_dir;
};

bool process_video(const std::string& original_path, const std::string& outDir);
