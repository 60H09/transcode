#include <iostream>
#include <sqlite3.h>
#include <stdio.h>
#include <filesystem>
#include <string>
#include "config.h"
#include "db.h"
#include "hash.h"
#include "video.h"
#include "fs.h"
#include "httplib.h"

using namespace std;

bool insert_file_and_proccess(Database& db, const string& title , const string& hash, const string& original_path, const string& status){
    std::string outDir = std::string(PROCESSED_DIR) + "/" + title;
    db.insert_file(title, hash, original_path,outDir.c_str());
    bool processed_video_status = process_video(original_path, outDir);
    if(processed_video_status) {
        db.update_video_status(original_path, "PROCESSED");
    }
    else{
        db.update_video_status(original_path, "FAILED");
        return false;
    }
    return true;
}

string to_json(const std::vector<VideoMeta>& videos) {
    std::string json = "[";
    for (const auto& v : videos) {
        json += "{";
        json += "\"title\":\"" + v.title + "\",";
        json += "\"playlist\":\"" + v.playlist + "\"";
        json += "},";
    }
    if (json.back() == ',') json.pop_back();
    json += "]";
    return json;
}


int main() {
    //init 
    //create directories
    createDirectory(ORIGINALS_DIR);
    createDirectory(PROCESSED_DIR);
    createDirectory(DB_DIR);
    Database database(DB_PATH);
    

    //Open (or create) database file
    if (database.create_db() != 0) {
        cerr << "[INIT] DB initialization failed\n";
        return -1;
    }

    //process stuff in ORIGINALS_DIR
    for (auto& file : std::filesystem::directory_iterator(ORIGINALS_DIR)) {
        string filePath = file.path().string();
        //display only mp3 files
        if (file.path().extension() == ".mp4") {
            string hash = compute_sha256(filePath);
            if(!database.file_exists_by_hash(hash)) {
                bool insert_status = insert_file_and_proccess(database, file.path().filename().string(), hash, filePath, "UPLOADED");
                if(!insert_status) {
                    cerr << "[INIT] Failed to insert file into DB: " << filePath << endl;
                    continue;
                }
                else{
                    cout << "[INIT] Inserted file into DB: " << filePath << endl;
                }
            }
            else{
                cout << "[INIT] File already in DB, skipping: " << filePath << endl;
                continue;
            }
            cout << "[INIT] Found file: " << filePath << endl;
        }
    }
    //check if files are already in DB (by hash)
    //if not Add to DB first, then process
    //add ID,TITLe, HASH, PATH , STATUS , PLAYLIST_PATH, TIMESTAMP

    cout << "[INIT] Table ready\n";
    

    httplib::Server svr;

    svr.Get("/api/videos", [&](const httplib::Request&, httplib::Response& res) {
    auto videos = database.get_processed_videos();
    std::string json = to_json(videos);
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_content(json, "application/json");
    });
    svr.set_mount_point("/processed", "./processed");
    svr.listen("0.0.0.0", 8000);
    return 0;
}