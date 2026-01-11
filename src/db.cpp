#include "db.h"
#include "config.h"
#include "hash.h"
#include <sqlite3.h>
#include <iostream>
#include "video.h"
#include <iostream>

using namespace std;

Database::Database(const string& db_path) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        cerr << "Cannot open DB: " << sqlite3_errmsg(db_) << "\n";
        db_ = nullptr;
    } else {
        cout << "[DB] DB opened successfully\n";
    }
}

Database::~Database() {
    if (db_) {
        sqlite3_close(db_);
    }
    db_ = nullptr;
}

int Database::create_db() {
    cout << "[DB] DB opened successfully\n";
    const char* create_sql =
        "CREATE TABLE IF NOT EXISTS videos ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT,"
        "content_hash TEXT UNIQUE,"
        "original_path TEXT,"
        "status TEXT,"
        "playlist_path TEXT,"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ");";
    if (!db_) return -1;    
    int rc = sqlite3_exec(db_, create_sql, nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) {
        cerr << "[DB] Failed to create table\n";
        return -1;
    }
    return 0;
}

bool Database::file_exists_by_hash(const string& hash) {
    const char* sql = "SELECT COUNT(*) FROM videos WHERE content_hash = ?;";
    sqlite3_stmt* stmt;
    if (!db_) return false;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "[DB] Failed to prepare statement\n";
        return false;
    }
    sqlite3_bind_text(stmt, 1, hash.c_str(), -1, SQLITE_TRANSIENT);
    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return count > 0;
}

bool Database::update_video_status(const string& original_path, const string& new_status) {
    const char* update_sql = "UPDATE videos SET status = ? WHERE original_path = ? AND status = 'PROCESSING';";
    sqlite3_stmt* stmt;
    if (!db_) return false;
    if (sqlite3_prepare_v2(db_, update_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Prepare failed: " << sqlite3_errmsg(db_) << "\n";
        return false;
    }
    sqlite3_bind_text(stmt, 1, new_status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, original_path.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        cerr << "Update failed: " << sqlite3_errmsg(db_) << "\n";
        sqlite3_finalize(stmt);
        return false;
    }

    sqlite3_finalize(stmt);
    return true;
}

bool Database::insert_file(const string& title , const string& hash, const string& original_path , const string& outDir){
    const char* insert_sql = "INSERT INTO videos (title, content_hash, original_path, playlist_path, status) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    if (!db_) return false;
    if (sqlite3_prepare_v2(db_, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Prepare failed: "<< sqlite3_errmsg(db_) << "\n";
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, original_path.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, outDir.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, "UPLOADED", -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        std::cerr << "Insert failed: "<< sqlite3_errmsg(db_) << "\n";
        sqlite3_finalize(stmt);
        return false;
    }
    sqlite3_finalize(stmt);
    return true;
}

vector<VideoMeta> Database::get_processed_videos(){
    vector<VideoMeta> videos;
    const char* sql = "SELECT title, playlist_path FROM videos WHERE status = 'PROCESSED';";
    sqlite3_stmt* stmt;
    if (!db_) return videos;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "[DB] Failed to prepare statement\n";
        return videos;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* title_text = sqlite3_column_text(stmt, 0);
        const unsigned char* playlist_text = sqlite3_column_text(stmt, 1);
        //convert to sqlite to string
        VideoMeta meta;
        meta.title = title_text? reinterpret_cast<const char*>(title_text): "";
        meta.playlist = playlist_text? reinterpret_cast<const char*>(playlist_text): "";
        videos.push_back(meta);
    }

    sqlite3_finalize(stmt);
    return videos;
}

std::optional<VideoJob> Database::get_one_uploaded_video() {
    if (!db_) return std::nullopt;

    char* err = nullptr;

    // 1️⃣ Begin transaction
    if (sqlite3_exec(db_, "BEGIN IMMEDIATE;", nullptr, nullptr, &err) != SQLITE_OK) {
        sqlite3_free(err);
        return std::nullopt;
    }

    // 2️⃣ Prepare UPDATE ... RETURNING
    const char* sql =
        "UPDATE videos "
        "SET status = 'PROCESSING' "
        "WHERE id = ("
        "  SELECT id FROM videos "
        "  WHERE status = 'UPLOADED' "
        "  LIMIT 1"
        ") "
        "RETURNING id, title, original_path, playlist_path;";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_exec(db_, "ROLLBACK;", nullptr, nullptr, nullptr);
        return std::nullopt;
    }

    VideoJob job;

    if (sqlite3_step(stmt) != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, nullptr);
        return std::nullopt;
    }

    // 3️⃣ Extract row
    job.id = sqlite3_column_int(stmt, 0);
    job.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    job.original_path = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    job.output_dir = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

    sqlite3_finalize(stmt);

    // 4️⃣ Commit
    sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, nullptr);

    return job;
}
