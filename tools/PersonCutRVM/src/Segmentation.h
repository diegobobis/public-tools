#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include <string>
#include <cstdint>
struct MaskResult { int width=0,height=0; uint64_t generation=0; std::vector<unsigned char> pixels;std::string error; double ms=0; };
// Bounded queue: at most one frame in flight. Inference never runs on the GL thread.
class Segmentation {
public:
 explicit Segmentation(std::string resourceDirectory="");~Segmentation();
 bool ready()const{return !busy.load();}
 bool submit(std::vector<unsigned char>&& bgra,int w,int h,int quality,uint64_t generation);
 bool take(MaskResult& out);
private:
 std::string resources;void run();std::mutex mutex;std::condition_variable wake;
 bool stop=false,pending=false,hasResult=false;std::atomic<bool>busy{false};
 std::vector<unsigned char> input;int width=0,height=0,quality=1;uint64_t generation=0;MaskResult result;std::thread worker;
};
