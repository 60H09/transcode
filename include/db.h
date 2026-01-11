#pragma once
#include <sqlite3.h>
#include <string>
#include <vector>
#include "video.h"
#include <optional>

using namespace std;
class Database {
public: 
    explicit Database(const string& db_path);
    int create_db();
    bool file_exists_by_hash(const string& filepath);
    bool update_video_status(const string& original_path, const string& new_status);
    bool insert_file(const string& title , const string& hash, const string& original_path , const string& outDir);
    optional<VideoJob> get_one_uploaded_video();
    vector<VideoMeta> get_processed_videos();
    ~Database(); 

private:
    sqlite3* db_ = nullptr;
};

