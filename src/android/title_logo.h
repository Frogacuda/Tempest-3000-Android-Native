#pragma once
#include <span>
#include <vector>
#include <array>
#include <cstdint>
#include <algorithm>
namespace tempest_native::mobile {
struct GameTitleLogo {
    using Point=std::array<double,2>;
    std::vector<std::vector<Point>> paths;
    double left=0,top=0,right=0,bottom=0;
    std::vector<std::vector<Point>> numberPaths;
    double numberLeft=0,numberTop=0,numberRight=0,numberBottom=0;
};
// The large title numerals use the numeric atlas, not the menu's vector font.
// Recover its straight stroke centres, including the slashed zeros, from the
// original 16x16 coverage masks. Keep the renderer's 13-texel digit advance.
template<class Read> inline bool decode_title_number(Read word,GameTitleLogo& logo){
    uint32_t source,atlas;
    if(!word(0x800B30E0+23*4,source)||!word(source+0xE0,atlas))return false;
    unsigned alpha[2][16][16]{};
    for(unsigned n=0;n<2;++n)for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){
        uint32_t pixel;if(!word(atlas+(n?0:3)*1024+(y*16+x)*4,pixel))return false;
        alpha[n][y][x]=pixel&255;
    }
    struct Bar{double left,right,y;};std::vector<Bar> bars;
    for(unsigned y=0;y<16;){
        if(alpha[0][y][8]<72){++y;continue;}
        unsigned first=y,last=y;while(last+1<16&&alpha[0][last+1][8]>=72)++last;
        unsigned left=16,right=0;
        for(unsigned x=0;x<16;++x)if(alpha[0][first][x]>=72){left=std::min(left,x);right=std::max(right,x);}
        if(right<=left+1)return false;
        bars.push_back({left+.5,right-.5,(first+last)*.5});y=last+1;
    }
    if(bars.size()!=3)return false;
    double left=bars[0].left,right=bars[0].right,top=bars[0].y,bottom=bars[2].y;
    if(right<=left||bottom<=top||bars[2].left!=left||bars[2].right!=right)return false;
    std::vector<double> diagonal;
    for(unsigned y=unsigned(top)+3;y<unsigned(bottom)-1;++y){
        unsigned peak=0,at=0;
        for(unsigned x=unsigned(left)+2;x<unsigned(right);++x)if(alpha[1][y][x]>peak){peak=alpha[1][y][x];at=x;}
        if(peak<96)return false;diagonal.push_back(double(at+y));
    }
    if(diagonal.empty())return false;
    std::sort(diagonal.begin(),diagonal.end());double intercept=diagonal[diagonal.size()/2];
    if(intercept-left<top||intercept-left>bottom||intercept-right<top||intercept-right>bottom)return false;
    logo.numberPaths={{{left,top},{right,top},{right,bottom},{left,bottom}},{{bars[1].left,bars[1].y},{bars[1].right,bars[1].y}}};
    for(unsigned digit=1;digit<4;++digit){
        double x=digit*13.;
        logo.numberPaths.push_back({{x+left,top},{x+right,top},{x+right,bottom},{x+left,bottom},{x+left,top}});
        logo.numberPaths.push_back({{x+left,intercept-left},{x+right,intercept-right}});
    }
    logo.numberLeft=left;logo.numberRight=right+39;logo.numberTop=top;logo.numberBottom=bottom;
    return true;
}
// Read the same template/draw-source chain used by opening scene 0. Artwork
// remains in the user's NUON.RUN; no title vertices are embedded in the app.
inline bool decode_game_title(std::span<const uint8_t> system,GameTitleLogo& out){
    auto word=[&](uint32_t address,uint32_t& value){
        if(address<0x80000000||address>0x807FFFFC||(address&3))return false;
        size_t at=address-0x80000000;if(at+4>system.size())return false;
        value=uint32_t(system[at])<<24|uint32_t(system[at+1])<<16|uint32_t(system[at+2])<<8|system[at+3];return true;
    };
    uint32_t source,draw,stream,type;
    if(!word(0x800B30E0+31*4,source)||!word(source+24,draw)||!word(draw+60,type)||type!=0x00710001||!word(draw+28,stream))return false;
    GameTitleLogo logo;std::vector<GameTitleLogo::Point> path;bool bounded=false;
    auto flush=[&](){if(path.size()>1)logo.paths.push_back(std::move(path));path.clear();};
    auto signed16=[](uint32_t value){value&=65535;return value&32768?int(value)-65536:int(value);};
    for(unsigned i=0;i<512;++i){
        uint32_t w;if(!word(stream,w)||stream>0x807FFFF8)return false;stream+=4;
        if(w>>16==0x8000){
            if(w!=0x80000001&&w!=0x80000002)return false;
            flush();if(logo.paths.size()>64)return false;
            if(w==0x80000001){if(!bounded||logo.paths.empty()||logo.right<=logo.left||logo.bottom<=logo.top||!decode_title_number(word,logo))return false;out=std::move(logo);return true;}
        }else{
            double x=signed16(w),y=signed16(w>>16);path.push_back({x,y});
            if(!bounded){logo.left=logo.right=x;logo.top=logo.bottom=y;bounded=true;}
            else{logo.left=std::min(logo.left,x);logo.right=std::max(logo.right,x);logo.top=std::min(logo.top,y);logo.bottom=std::max(logo.bottom,y);}
        }
    }
    return false;
}
}
