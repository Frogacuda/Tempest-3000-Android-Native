#include "widget_sdl.h"
#include "../../third_party/openminotaur_widgets/vector/vector_font.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
namespace tempest_native::mobile {
namespace {
using neon::widgets::Draw;
SDL_FPoint point(const Draw& d,double x,double y){auto p=d.transform.point(x,y);return {float(p[0]),float(p[1])};}
SDL_FColor color(const Draw& d,float alpha=1){return {float(d.color[0]),float(d.color[1]),float(d.color[2]),float(d.color[3])*alpha};}
void stroke(SDL_Renderer* renderer,const Draw& d,double x0,double y0,double x1,double y1){
    auto a=point(d,x0,y0),b=point(d,x1,y1);float angle=std::atan2(b.y-a.y,b.x-a.x);
    float scale=float(std::hypot(d.transform.a,d.transform.b));
    float radius=std::max(.65f,float(d.lineWidth)*.70f*scale*.5f),halo=radius+std::max(1.f,scale*1.5f);
    constexpr int count=18;SDL_Vertex v[count*2];int indices[count*6];
    for(int n=0;n<count;++n){bool end=n<count/2;float t=angle+(end?-1.f:1.f)*3.14159265358979323846f*.5f+float(n%(count/2))*3.14159265358979323846f/(count/2-1);auto c=end?b:a;
        v[n]={{c.x+std::cos(t)*radius,c.y+std::sin(t)*radius},color(d,.55f),{}};
        v[n+count]={{c.x+std::cos(t)*halo,c.y+std::sin(t)*halo},color(d,0),{}};
        int m=(n+1)%count;int* i=indices+n*6;i[0]=n;i[1]=m;i[2]=n+count;i[3]=m;i[4]=m+count;i[5]=n+count;
    }
    SDL_RenderGeometry(renderer,nullptr,v,count*2,indices,count*6);
    int fill[(count-2)*3];for(int n=1;n<count-1;++n){fill[(n-1)*3]=0;fill[(n-1)*3+1]=n;fill[(n-1)*3+2]=n+1;}
    SDL_RenderGeometry(renderer,nullptr,v,count,fill,(count-2)*3);
}
}
void draw_widgets(SDL_Renderer* renderer,const neon::widgets::Frame& frame){
    SDL_Rect oldClip;bool clipped=SDL_RenderClipEnabled(renderer);SDL_GetRenderClipRect(renderer,&oldClip);
    SDL_BlendMode oldBlend;SDL_GetRenderDrawBlendMode(renderer,&oldBlend);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetGPURenderState(renderer,nullptr);
    for(const auto& d:frame.draws){
        SDL_Rect clip{int(std::floor(d.clip.x)),int(std::floor(d.clip.y)),int(std::ceil(d.clip.width)),int(std::ceil(d.clip.height))};
        SDL_SetRenderClipRect(renderer,&clip);
        if(d.kind=="rect"){
            SDL_Vertex v[4];constexpr int indices[]{0,1,2,0,2,3};
            auto rect=d.bounds;if(d.fillDirection=="left"){rect.x+=rect.width*(1-d.fill);rect.width*=d.fill;}
            else if(d.fillDirection=="up"){rect.y+=rect.height*(1-d.fill);rect.height*=d.fill;}
            else if(d.fillDirection=="down")rect.height*=d.fill;else rect.width*=d.fill;
            for(int i=0;i<4;++i)v[i]={point(d,rect.x+(i==1||i==2?rect.width:0),rect.y+(i>=2?rect.height:0)),color(d),{}};
            SDL_RenderGeometry(renderer,nullptr,v,4,indices,6);
        }else if(d.kind=="text"){
            neon::vectors::TextStyle style;style.font=d.font;style.height=float(d.fontSize);
            style.align=d.align=="center"?neon::vectors::TextAlign::Center:d.align=="right"?neon::vectors::TextAlign::Right:neon::vectors::TextAlign::Left;
            auto layout=neon::vectors::layoutText(neon::vectors::defaultFonts(),d.text,style,4096);
            double x=d.align=="center"?d.bounds.width*.5:d.align=="right"?d.bounds.width:0;
            for(const auto& s:layout.strokes)stroke(renderer,d,s.a.x+x,s.a.y,s.b.x+x,s.b.y);
        }else if(d.kind=="vector"&&d.asset.empty()){
            const auto& points=d.points.array();for(size_t n=1;n<points.size()+(d.closed&&!points.empty()?1:0);++n){auto& a=points[(n-1)%points.size()];auto& b=points[n%points.size()];stroke(renderer,d,a.at(0).number(),a.at(1).number(),b.at(0).number(),b.at(1).number());}
        }else throw std::runtime_error("Mobile widget presenter requires vector paths, vector text or rectangles");
    }
    SDL_SetRenderClipRect(renderer,clipped?&oldClip:nullptr);SDL_SetRenderDrawBlendMode(renderer,oldBlend);
}
}
