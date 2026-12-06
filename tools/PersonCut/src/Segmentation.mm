#include "Segmentation.h"
#import <Foundation/Foundation.h>
#import <Vision/Vision.h>
#import <CoreVideo/CoreVideo.h>
#include <chrono>
#include <cstring>
Segmentation::Segmentation():worker(&Segmentation::run,this){}
Segmentation::~Segmentation(){{std::lock_guard<std::mutex> l(mutex);stop=true;}wake.notify_one();worker.join();}
bool Segmentation::submit(std::vector<unsigned char>&& bytes,int w,int h,int q,uint64_t gen){
 std::lock_guard<std::mutex> l(mutex);if(busy.load()||stop)return false;
 input=std::move(bytes);width=w;height=h;quality=q;generation=gen;pending=true;busy=true;wake.notify_one();return true;
}
bool Segmentation::take(MaskResult& out){std::lock_guard<std::mutex>l(mutex);if(!hasResult)return false;out=std::move(result);hasResult=false;return true;}
void Segmentation::run(){@autoreleasepool{
 VNGeneratePersonSegmentationRequest* request=nil;int oldQuality=-1;uint64_t oldGeneration=~uint64_t(0);
 for(;;){
  std::vector<unsigned char> bytes;int w,h,q;uint64_t gen;
  {std::unique_lock<std::mutex>l(mutex);wake.wait(l,[&]{return stop||pending;});if(stop)return;bytes=std::move(input);w=width;h=height;q=quality;gen=generation;pending=false;}
  @autoreleasepool{
   MaskResult output;output.generation=gen;auto start=std::chrono::steady_clock::now();
   @try{
    if(!request||q!=oldQuality||gen!=oldGeneration){request=[VNGeneratePersonSegmentationRequest new];request.qualityLevel=q==0?VNGeneratePersonSegmentationRequestQualityLevelFast:q==2?VNGeneratePersonSegmentationRequestQualityLevelAccurate:VNGeneratePersonSegmentationRequestQualityLevelBalanced;request.outputPixelFormat=kCVPixelFormatType_OneComponent8;oldQuality=q;oldGeneration=gen;}
    CVPixelBufferRef buffer=nullptr;
    CVReturn err=CVPixelBufferCreate(kCFAllocatorDefault,w,h,kCVPixelFormatType_32BGRA,(__bridge CFDictionaryRef)@{(id)kCVPixelBufferIOSurfacePropertiesKey:@{}},&buffer);
    if(err!=kCVReturnSuccess||!buffer)output.error="Unable to allocate input pixel buffer";
    else{
     CVPixelBufferLockBaseAddress(buffer,0);auto base=(unsigned char*)CVPixelBufferGetBaseAddress(buffer);auto stride=CVPixelBufferGetBytesPerRow(buffer);
     for(int y=0;y<h;++y)std::memcpy(base+y*stride,bytes.data()+size_t(y)*w*4,w*4);
     CVPixelBufferUnlockBaseAddress(buffer,0);
     auto handler=[[VNImageRequestHandler alloc] initWithCVPixelBuffer:buffer orientation:kCGImagePropertyOrientationUp options:@{}];NSError* error=nil;
     BOOL ok=[handler performRequests:@[request] error:&error];
     if(!ok||!request.results.count)output.error=error?error.description.UTF8String:"Vision returned no mask";
     else{
      auto mask=request.results.firstObject.pixelBuffer;CVPixelBufferLockBaseAddress(mask,kCVPixelBufferLock_ReadOnly);
      output.width=int(CVPixelBufferGetWidth(mask));output.height=int(CVPixelBufferGetHeight(mask));auto row=CVPixelBufferGetBytesPerRow(mask);auto data=(const unsigned char*)CVPixelBufferGetBaseAddress(mask);
      if(data&&output.width>0&&output.height>0){output.pixels.resize(size_t(output.width)*output.height);for(int y=0;y<output.height;++y)std::memcpy(output.pixels.data()+size_t(y)*output.width,data+y*row,output.width);}
      else output.error="Vision returned invalid mask dimensions";
      CVPixelBufferUnlockBaseAddress(mask,kCVPixelBufferLock_ReadOnly);
     }
     CVPixelBufferRelease(buffer);
    }
   }@catch(NSException* e){output.error=e.reason?e.reason.UTF8String:"Vision exception";}
   output.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   {std::lock_guard<std::mutex>l(mutex);result=std::move(output);hasResult=true;busy=false;}
  }
 }
}}
