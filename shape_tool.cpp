#include <lunasvg.h>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

// Package antialiased SVG renders as multi-resolution Windows ICO/CUR resources.
static void append(std::vector<uint8_t>& buf,unsigned value,int bytes) {
    for (int i=0;i<bytes;++i) buf.push_back(uint8_t(value>>(i*8)));
}
static void collect(void* ctx,void* data,int length) {
    auto& bytes=*static_cast<std::vector<uint8_t>*>(ctx);
    auto p=static_cast<uint8_t*>(data);
    bytes.insert(bytes.end(),p,p+length);
}
int main(int argc,char** argv) {
    if (argc!=4 && argc!=6) return 1;
    bool cursor=std::string(argv[1])=="cur";
    if (cursor && argc!=6) return 1;
    auto doc=lunasvg::Document::loadFromFile(argv[2]);
    if (!doc || doc->width()<=0 || doc->height()<=0) return 2;
    std::vector<int> sizes=cursor ? std::vector<int>{24,32,48,64,96,128,256} :
                                   std::vector<int>{16,20,24,32,40,48,64,128,256};
    std::vector<uint8_t> directory, data;
    append(directory,0,2); append(directory,cursor?2:1,2); append(directory,sizes.size(),2);
    for (int n:sizes) {
        auto image=doc->renderToBitmap(n,n);
        std::vector<uint8_t> png;
        if (!image.writeToPng(collect,&png)) return 3;
        append(directory,n,1); append(directory,n,1); append(directory,0,2);
        append(directory,cursor?unsigned(std::lround(std::stod(argv[4])*n/doc->width())):1,2);
        append(directory,cursor?unsigned(std::lround(std::stod(argv[5])*n/doc->height())):32,2);
        append(directory,png.size(),4); append(directory,6+16*sizes.size()+data.size(),4);
        data.insert(data.end(),png.begin(),png.end());
    }
    std::ofstream out(argv[3],std::ios::binary);
    out.write((char*)directory.data(),directory.size());
    out.write((char*)data.data(),data.size());
    return out ? 0 : 4;
}
