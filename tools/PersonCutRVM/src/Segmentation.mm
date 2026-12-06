#include "Segmentation.h"
#import <Foundation/Foundation.h>
#import <CoreML/CoreML.h>
#import <CoreVideo/CoreVideo.h>
#include <chrono>
#include <cstring>
#include <dlfcn.h>
static void moduleAnchor(){}
Segmentation::Segmentation(std::string directory):resources(std::move(directory)),worker(&Segmentation::run,this){}
Segmentation::~Segmentation(){{std::lock_guard<std::mutex> l(mutex);stop=true;}wake.notify_one();worker.join();}
bool Segmentation::submit(std::vector<unsigned char>&& bytes,int w,int h,int q,uint64_t gen){
 std::lock_guard<std::mutex> l(mutex);if(busy.load()||hasResult||stop)return false;
 input=std::move(bytes);width=w;height=h;quality=q;generation=gen;pending=true;busy=true;wake.notify_one();return true;
}
bool Segmentation::take(MaskResult& out){std::lock_guard<std::mutex>l(mutex);if(!hasResult)return false;out=std::move(result);hasResult=false;busy=false;return true;}
void Segmentation::run(){@autoreleasepool{
 NSString* directory;
 if(!resources.empty())directory=[NSString stringWithUTF8String:resources.c_str()];
 else{Dl_info info{};dladdr((void*)&moduleAnchor,&info);NSString* binary=info.dli_fname?[NSString stringWithUTF8String:info.dli_fname]:@"";directory=[[[binary stringByDeletingLastPathComponent] stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"Resources"];}
 NSURL* compiled=[NSURL fileURLWithPath:[directory stringByAppendingPathComponent:@"RVM.mlmodelc"]];
 MLModel* model=nil;NSMutableDictionary* recurrent=[NSMutableDictionary dictionary];int oldQuality=-1;uint64_t oldGeneration=~uint64_t(0);
 for(;;){
  std::vector<unsigned char> bytes;int w,h,q;uint64_t gen;
  {std::unique_lock<std::mutex>l(mutex);wake.wait(l,[&]{return stop||pending;});if(stop)return;bytes=std::move(input);w=width;h=height;q=quality;gen=generation;pending=false;}
  @autoreleasepool{
   MaskResult output;output.generation=gen;auto start=std::chrono::steady_clock::now();
   @try{
    NSError* error=nil;
    if(q!=oldQuality){model=nil;oldQuality=q;[recurrent removeAllObjects];}
    if(!model){
     auto config=[MLModelConfiguration new];config.computeUnits=q==1?MLComputeUnitsCPUOnly:MLComputeUnitsAll;
     model=[MLModel modelWithContentsOfURL:compiled configuration:config error:&error];
     if(!model){ // Recompile the portable model on older macOS if necessary.
      compiled=[MLModel compileModelAtURL:[NSURL fileURLWithPath:[directory stringByAppendingPathComponent:@"RVM.mlmodel"]] error:&error];
      if(compiled)model=[MLModel modelWithContentsOfURL:compiled configuration:config error:&error];
     }
    }
    if(gen!=oldGeneration){[recurrent removeAllObjects];oldGeneration=gen;}
    CVPixelBufferRef buffer=nullptr;
    if(!model)output.error=error?error.description.UTF8String:"Unable to load RVM model";
    else if(w!=1280||h!=720||bytes.size()!=size_t(w)*h*4)output.error="RVM requires a 1280x720 BGRA input";
    else if(CVPixelBufferCreate(kCFAllocatorDefault,w,h,kCVPixelFormatType_32BGRA,nullptr,&buffer)!=kCVReturnSuccess)output.error="Unable to allocate RVM input";
    else{
     CVPixelBufferLockBaseAddress(buffer,0);auto base=(unsigned char*)CVPixelBufferGetBaseAddress(buffer);auto stride=CVPixelBufferGetBytesPerRow(buffer);
     for(int y=0;y<h;++y)std::memcpy(base+y*stride,bytes.data()+size_t(y)*w*4,w*4);CVPixelBufferUnlockBaseAddress(buffer,0);
     NSMutableDictionary* features=[recurrent mutableCopy];features[@"src"]=[MLFeatureValue featureValueWithPixelBuffer:buffer];
     auto provider=[[MLDictionaryFeatureProvider alloc] initWithDictionary:features error:&error];
     id<MLFeatureProvider> prediction=provider?[model predictionFromFeatures:provider error:&error]:nil;
     if(!prediction){output.error=error?error.description.UTF8String:"RVM prediction failed";[recurrent removeAllObjects];}
     else{
      for(int i=1;i<=4;++i){auto value=[prediction featureValueForName:[NSString stringWithFormat:@"r%do",i]];if(value)recurrent[[NSString stringWithFormat:@"r%di",i]]=value;}
      auto mask=[prediction featureValueForName:@"pha"].imageBufferValue;
      if(!mask||CVPixelBufferGetPixelFormatType(mask)!=kCVPixelFormatType_OneComponent8)output.error="RVM returned an unsupported alpha format";
      else{
       CVPixelBufferLockBaseAddress(mask,kCVPixelBufferLock_ReadOnly);output.width=int(CVPixelBufferGetWidth(mask));output.height=int(CVPixelBufferGetHeight(mask));auto row=CVPixelBufferGetBytesPerRow(mask);auto data=(const unsigned char*)CVPixelBufferGetBaseAddress(mask);
       if(data&&output.width==1280&&output.height==720){output.pixels.resize(size_t(output.width)*output.height);for(int y=0;y<output.height;++y)std::memcpy(output.pixels.data()+size_t(y)*output.width,data+y*row,output.width);}
       else output.error="RVM returned an invalid alpha image";
       CVPixelBufferUnlockBaseAddress(mask,kCVPixelBufferLock_ReadOnly);
      }
     }
     CVPixelBufferRelease(buffer);
    }
   }@catch(NSException* e){output.error=e.reason?e.reason.UTF8String:"CoreML exception";[recurrent removeAllObjects];}
   output.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   {std::lock_guard<std::mutex>l(mutex);result=std::move(output);hasResult=true;} // busy stays true until the renderer consumes this result
  }
 }
}}
