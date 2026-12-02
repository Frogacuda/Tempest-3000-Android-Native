#pragma once
#include <SDL3/SDL.h>
#include "../../third_party/openminotaur_widgets/widget_runtime.h"
namespace tempest_native::mobile {
// SDL GPU presentation for the vector-only mobile interface. The WidgetML
// runtime, layout and font paths remain shared with OpenMinotaur.
void draw_widgets(SDL_Renderer*,const neon::widgets::Frame&);
}
