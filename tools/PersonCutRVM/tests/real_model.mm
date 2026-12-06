// Exercises the shipped worker and recurrent model on a supplied image (not a quality benchmark).
#include "../src/Segmentation.h"
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include <chrono>
#include <thread>
#include <cstdio>
int main(int argc,char**argv){@autoreleasepool{
 if(argc!=3)return 2;
 auto source=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[2]]],nullptr);if(!source)return 2;
 auto image=CGImageSourceCreateImageAtIndex(source,0,nullptr);auto crop=CGImageCreateWithImageInRect(image,CGRectMake(2,12,463,256));
 std::vector<unsigned char> original(1280*720*4);auto space=CGColorSpaceCreateDeviceRGB();auto ctx=CGBitmapContextCreate(original.data(),1280,720,8,1280*4,space,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGContextDrawImage(ctx,CGRectMake(0,0,1280,720),crop);CGContextRelease(ctx);CGColorSpaceRelease(space);
 Segmentation worker(argv[1]);double total=0;
 for(int n=0;n<8;++n){
  auto bytes=original;
  // Simulated exposure changes, not real show footage. Keep recurrent state.
  float exposure=n==3?.5f:n==4?1.4f:1.f;
  for(size_t i=0;i<bytes.size();i+=4)for(int c=0;c<3;++c)bytes[i+c]=std::min(255,int(bytes[i+c]*exposure));
  if(!worker.submit(std::move(bytes),1280,720,0,1))return 3;
  MaskResult result;auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
  while(!worker.take(result)){if(std::chrono::steady_clock::now()>deadline)return 4;std::this_thread::sleep_for(std::chrono::milliseconds(2));}
  if(!result.error.empty()){std::fprintf(stderr,"%s\n",result.error.c_str());return 5;}
  if(result.width!=1280||result.height!=720||result.generation!=1)return 6;
  double mean=0;for(auto p:result.pixels)mean+=p;mean/=result.pixels.size()*255.;
  if(mean<.03||mean>.85)return 7;
  std::printf("Frame %d exposure %.1f: inference %.2f ms; mean alpha %.3f\n",n,exposure,result.ms,mean);total+=result.ms;
 }
 std::printf("PASS: 8 real RVM frames with recurrent memory; mean worker time %.2f ms. Static user screenshot plus simulated exposures; no live-show accuracy claim.\n",total/8);
 CGImageRelease(crop);CGImageRelease(image);CFRelease(source);
}}
