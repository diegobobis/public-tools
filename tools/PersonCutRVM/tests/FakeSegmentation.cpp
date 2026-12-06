// Test fixture only. Never linked into the delivered PersonCut.bundle.
#include "../src/Segmentation.h"
Segmentation::Segmentation(std::string){}
Segmentation::~Segmentation(){}
bool Segmentation::submit(std::vector<unsigned char>&&,int,int,int,uint64_t gen){
 result={};result.width=1280;result.height=720;result.generation=gen;result.pixels.resize(1280*720);
 for(int y=0;y<720;++y)for(int x=0;x<1280;++x)result.pixels[y*1280+x]=y<360?(x<640?255:128):0;
 hasResult=true;busy=true;return true;
}
bool Segmentation::take(MaskResult& out){if(!hasResult)return false;out=std::move(result);hasResult=false;busy=false;return true;}
void Segmentation::run(){}
