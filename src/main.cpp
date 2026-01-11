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
#include "worker.h"

using namespace std;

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

    //add stuff to DB
    for (auto& file : std::filesystem::directory_iterator(ORIGINALS_DIR)) {
        string filePath = file.path().string();
        //display only mp3 files
        if (file.path().extension() == ".mp4") {
            string hash = compute_sha256(filePath);
            if(!database.file_exists_by_hash(hash)) {
                std::string outDir = std::string(PROCESSED_DIR) + "/" + file.path().filename().string();
                bool insert_status = database.insert_file(file.path().filename().string(), hash, filePath ,outDir);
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
    thread server_thread([&]() {
        cout << "[SERVER] Listening on port 8000\n";
        svr.listen("0.0.0.0", 8000);
    });

    const int WORKER_COUNT = 2;   // tune later
    vector<thread> workers;

    for (int i = 0; i < WORKER_COUNT; ++i) {
        workers.emplace_back([]() {
            Database worker_db(DB_PATH);   
            encoder_worker(worker_db);
        });
    }
    server_thread.join();
    for (auto& w : workers)
        w.join();

    return 0;
}