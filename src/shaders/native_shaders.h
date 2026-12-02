#pragma once
#include <SDL3/SDL.h>
namespace t3knative::shaders {
struct Binary {
    const unsigned char* dxil; size_t dxilSize;
    const unsigned char* spirv; size_t spirvSize;
    bool bind(SDL_GPUDevice* device, SDL_GPUShaderCreateInfo& info) const {
        auto formats=SDL_GetGPUShaderFormats(device);
        if(formats & SDL_GPU_SHADERFORMAT_DXIL){info.code=dxil;info.code_size=dxilSize;info.format=SDL_GPU_SHADERFORMAT_DXIL;}
        else if(formats & SDL_GPU_SHADERFORMAT_SPIRV){info.code=spirv;info.code_size=spirvSize;info.format=SDL_GPU_SHADERFORMAT_SPIRV;}
        else return SDL_SetError("Native T3K requires DXIL or SPIR-V shader support");
        info.entrypoint="main";info.stage=SDL_GPU_SHADERSTAGE_FRAGMENT;return true;
    }
};
#include "ycc_disc.dxil.h"
#include "ycc_disc.spirv.h"
inline constexpr Binary ycc_disc{k_ycc_disc_dxil,sizeof(k_ycc_disc_dxil),k_ycc_disc_spirv,sizeof(k_ycc_disc_spirv)};
#include "ycc_fade.dxil.h"
#include "ycc_fade.spirv.h"
inline constexpr Binary ycc_fade{k_ycc_fade_dxil,sizeof(k_ycc_fade_dxil),k_ycc_fade_spirv,sizeof(k_ycc_fade_spirv)};
#include "ycc_in.dxil.h"
#include "ycc_in.spirv.h"
inline constexpr Binary ycc_in{k_ycc_in_dxil,sizeof(k_ycc_in_dxil),k_ycc_in_spirv,sizeof(k_ycc_in_spirv)};
#include "ycc_number.dxil.h"
#include "ycc_number.spirv.h"
inline constexpr Binary ycc_number{k_ycc_number_dxil,sizeof(k_ycc_number_dxil),k_ycc_number_spirv,sizeof(k_ycc_number_spirv)};
#include "ycc_out.dxil.h"
#include "ycc_out.spirv.h"
inline constexpr Binary ycc_out{k_ycc_out_dxil,sizeof(k_ycc_out_dxil),k_ycc_out_spirv,sizeof(k_ycc_out_spirv)};
#include "ycc_plane_z.dxil.h"
#include "ycc_plane_z.spirv.h"
inline constexpr Binary ycc_plane_z{k_ycc_plane_z_dxil,sizeof(k_ycc_plane_z_dxil),k_ycc_plane_z_spirv,sizeof(k_ycc_plane_z_spirv)};
#include "ycc_ring.dxil.h"
#include "ycc_ring.spirv.h"
inline constexpr Binary ycc_ring{k_ycc_ring_dxil,sizeof(k_ycc_ring_dxil),k_ycc_ring_spirv,sizeof(k_ycc_ring_spirv)};
#include "ycc_ripple.dxil.h"
#include "ycc_ripple.spirv.h"
inline constexpr Binary ycc_ripple{k_ycc_ripple_dxil,sizeof(k_ycc_ripple_dxil),k_ycc_ripple_spirv,sizeof(k_ycc_ripple_spirv)};
#include "ycc_temporal.dxil.h"
#include "ycc_temporal.spirv.h"
inline constexpr Binary ycc_temporal{k_ycc_temporal_dxil,sizeof(k_ycc_temporal_dxil),k_ycc_temporal_spirv,sizeof(k_ycc_temporal_spirv)};
#include "ycc_vector.dxil.h"
#include "ycc_vector.spirv.h"
inline constexpr Binary ycc_vector{k_ycc_vector_dxil,sizeof(k_ycc_vector_dxil),k_ycc_vector_spirv,sizeof(k_ycc_vector_spirv)};
#include "ycc_web.dxil.h"
#include "ycc_web.spirv.h"
inline constexpr Binary ycc_web{k_ycc_web_dxil,sizeof(k_ycc_web_dxil),k_ycc_web_spirv,sizeof(k_ycc_web_spirv)};
} // namespace t3knative::shaders
