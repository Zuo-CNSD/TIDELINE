#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include <iostream>

// PNG-backed ICNS chunks. Keeps the build independent of a graphical session.
void u32(std::string& bytes,uint32_t value){
    for(int i=3;i>=0;--i)bytes+=char(value>>(8*i));
}
int main(){
    std::string data;
    const std::pair<const char*,int> icons[]={{"icp4",16},{"icp5",32},{"icp6",64},{"ic07",128},{"ic08",256},{"ic09",512},{"ic10",1024},{"ic11",32},{"ic12",64},{"ic13",256},{"ic14",512}};
    for(auto [tag,size]:icons){
        bool retina=(tag[2]=='1'||size==64);
        std::string n=std::to_string(size/(retina?2:1));
        std::string file="Build/Tideline.iconset/icon_"+n+"x"+n+(retina?"@2x":"")+".png";
        std::ifstream input(file,std::ios::binary);
        std::string picture((std::istreambuf_iterator<char>(input)),{});
        if(picture.size()<32||picture.substr(1,3)!="PNG"){std::cerr<<file<<" not found\n";return 1;}
        data+=tag;u32(data,8+uint32_t(picture.size()));data+=picture;
    }
    std::string head="icns";u32(head,8+uint32_t(data.size()));
    std::ofstream out("Build/Tideline.icns",std::ios::binary);out<<head<<data;out.close();
    return out?0:2;
}
