#include "worker.h"
#include "video.h"
#include <thread>
#include <chrono>
#include <iostream>

void encoder_worker(Database& db) {
    std::cout<<"worker started\n";
    while (true) {
        auto job = db.get_one_uploaded_video();

        if (!job) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        std::cout<<"playlist path "<<job->output_dir;
        std::cout<<"original path "<<job->original_path;
        bool ok = process_video(job->original_path, job->output_dir);

        if (ok){
            db.update_video_status(job->original_path, "PROCESSED");
            std::cout<<"processing complete "<<job->title<<"\n";
        }
        else{
            db.update_video_status(job->original_path, "FAILED");
            std::cout<<"processing failed "<<job->title<<"\n";
        }
    }

}
