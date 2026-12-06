// Test fixture only. Never linked into the delivered PersonCut.bundle.
#include "../src/Segmentation.h"
Segmentation::Segmentation(){}
Segmentation::~Segmentation(){}
bool Segmentation::submit(std::vector<unsigned char>&&,int,int,int,uint64_t gen){
 result={};result.width=result.height=512;result.generation=gen;result.pixels.resize(512*512);
 for(int y=0;y<512;++y)for(int x=0;x<512;++x)result.pixels[y*512+x]=(x<256&&y<256)?255:0;
 hasResult=true;return true;
}
bool Segmentation::take(MaskResult& out){if(!hasResult)return false;out=std::move(result);hasResult=false;return true;}
void Segmentation::run(){}
