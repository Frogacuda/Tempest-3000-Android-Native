#pragma once
#include <SDL3/SDL.h>
namespace tempest_native::mobile {
inline SDL_Window* create_window(const char* title,int width,int height,SDL_WindowFlags flags){
    auto props=SDL_CreateProperties();SDL_SetStringProperty(props,SDL_PROP_WINDOW_CREATE_TITLE_STRING,title);
    SDL_SetNumberProperty(props,SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER,width);SDL_SetNumberProperty(props,SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,height);
    SDL_SetNumberProperty(props,SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER,Sint64(flags|SDL_WINDOW_VULKAN));
    // SDL GPU owns Vulkan, so Android's window lifecycle must not run the
    // unrelated EGL/OpenGL context backup/restore path for this window.
    SDL_SetBooleanProperty(props,SDL_PROP_WINDOW_CREATE_EXTERNAL_GRAPHICS_CONTEXT_BOOLEAN,true);
    auto* window=SDL_CreateWindowWithProperties(props);SDL_DestroyProperties(props);return window;
}
inline void prepare_screen(SDL_Renderer* renderer){
    SDL_SetRenderTarget(renderer,nullptr);
    SDL_SetGPURenderState(renderer,nullptr);
    SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_SetRenderScale(renderer,1,1);SDL_SetRenderViewport(renderer,nullptr);SDL_SetRenderClipRect(renderer,nullptr);
}
// Android can replace ANativeWindow while the SDL window/device remain alive.
// Recreate only its swapchain/surface. Offscreen game textures and shaders keep
// their owning device, so pausing never requires a gameplay restart or snapshot.
class DisplayRecovery {
public:
    void background(){foreground_=focused_=false;pending_=true;}
    void foreground(bool focused){foreground_=true;focused_=focused;pending_=true;}
    void focus(bool value){focused_=value;if(!value)pending_=true;}
    bool visible()const{return foreground_&&focused_;}
    bool pending()const{return pending_;}
    bool ready(SDL_Renderer* renderer,SDL_Window* window){
        if(!visible())return false;
#ifdef SDL_PLATFORM_ANDROID
        auto* surface=SDL_GetPointerProperty(SDL_GetWindowProperties(window),SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER,nullptr);
        if(!surface){pending_=true;return false;}
        if(surface_&&surface_!=surface)pending_=true;surface_=surface;
#endif
        int width=0,height=0;SDL_GetWindowSizeInPixels(window,&width,&height);if(width<=0||height<=0)return false;
        if(!pending_)return true;
        auto* device=SDL_GetGPURendererDevice(renderer);if(!device)return false;
        if(claimed_){
            if(!SDL_FlushRenderer(renderer)||!SDL_WaitForGPUIdle(device))return false;
            SDL_ReleaseWindowFromGPUDevice(device,window);claimed_=false;
        }
        if(!SDL_ClaimWindowForGPUDevice(device,window)){
            if(!logged_){SDL_LogError(SDL_LOG_CATEGORY_RENDER,"Display recovery: %s",SDL_GetError());logged_=true;}return false;
        }claimed_=true;
        // Reclaim defaults to VSYNC; restore the renderer's existing policy.
        int vsync=1;SDL_GetRenderVSync(renderer,&vsync);auto mode=SDL_GPU_PRESENTMODE_VSYNC;
        if(!vsync){mode=SDL_GPU_PRESENTMODE_MAILBOX;
            if(!SDL_WindowSupportsGPUPresentMode(device,window,mode))mode=SDL_GPU_PRESENTMODE_IMMEDIATE;
            if(!SDL_WindowSupportsGPUPresentMode(device,window,mode))mode=SDL_GPU_PRESENTMODE_VSYNC;}
        if(!SDL_SetGPUSwapchainParameters(device,window,SDL_GPU_SWAPCHAINCOMPOSITION_SDR,mode))return false;
        prepare_screen(renderer);pending_=false;logged_=false;return true;
    }
private:
    bool foreground_=true,focused_=true,pending_=false,claimed_=true,logged_=false;
    void* surface_=nullptr;
};
}
