#pragma once
#include <string>

struct VideoMeta {
    std::string title;
    std::string playlist;
};

bool process_video(const std::string& original_path, const std::string& outDir);
