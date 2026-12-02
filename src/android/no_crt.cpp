// Android deliberately omits CRT processing and its shaders/resources.
#include "../crt.h"
#include "../t3k_native.h"
namespace crt {
SDL_Renderer* CreateRenderer(SDL_Window* window){return t3knative::CreateRenderer(window);}
bool Init(SDL_Renderer*){return false;}
void Shutdown(){}
void SetModeDefault(int,int){}
bool Available(){return false;}
int Mode(){return 0;}
void LoadSettings(){}
SDL_GPURenderState* M7State(){return nullptr;}
void DrawScar(SDL_Renderer* renderer,SDL_Texture* src,const float corners[4][2],int,int,float dim,const Melt*){
    SDL_Vertex vertices[4];
    for(int i=0;i<4;++i)vertices[i]={{corners[i][0],corners[i][1]},{dim,dim,dim,1},{float(i==1||i==2),float(i>=2)}};
    constexpr int indices[]{0,1,2,0,2,3};SDL_RenderGeometry(renderer,src,vertices,4,indices,6);
}
void DrawPicture(SDL_Renderer* renderer,SDL_Texture* texture,const SDL_FRect& view,float,float){SDL_RenderTexture(renderer,texture,nullptr,&view);}
}
