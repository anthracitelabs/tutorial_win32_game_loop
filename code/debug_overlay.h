// debug_overlay.h
#ifndef DEBUG_OVERLAY_H
#define DEBUG_OVERLAY_H

#include <stdbool.h>
#include <stdint.h>

#if ENABLE_DEBUG_OVERLAY

#include "game.h"

ImTextureID TilesetTextureID;
int atlas_width;
int atlas_height;

void DebugOverlay_Init(SDL_Window *window, SDL_GLContext gl_context);
void DebugOverlay_Shutdown(void);
void DebugOverlay_Toggle(void);
void DebugOverlay_BeginFrame(float window_w, float window_h, float fb_scale_x, float fb_scale_y, float dt);
void DebugOverlay_Render(void);

void DebugOverlay_SetCamera(const float view_proj[16], float screen_w, float screen_h);
void DebugOverlay_DrawRect_Internal(float x, float y, float w, float h, uint32_t color);
void DebugOverlay_Text_Internal(float x, float y, const char *fmt, ...);

void DebugOverlay_DrawParameterTweaker(hero_entity* Hero);

void DebugOverlay_InitializeTileset(unsigned char* ImageData, int width, int height);
bool DebugOverlay_DrawTilePicker(ImTextureID atlas_tex_id, int atlas_width, int atlas_height, int tile_width, int tile_height, float display_scale, int* selected_tile_index);

#define DEBUG_OVERLAY_INIT(win, ctx) do { DebugOverlay_Init((win), (ctx)); } while (0)
#define DEBUG_OVERLAY_SHUTDOWN()     do { DebugOverlay_Shutdown(); } while (0)
#define DEBUG_OVERLAY_TOGGLE()      do { DebugOverlay_Toggle(); } while (0)
#define DEBUG_OVERLAY_BEGIN_FRAME(window_w, window_h, fb_scale_x, fb_scale_y, dt) do { DebugOverlay_BeginFrame(window_w, window_h, fb_scale_x, fb_scale_y, dt); } while (0)
#define DEBUG_OVERLAY_RENDER()      do { DebugOverlay_Render(); } while (0)

#define DEBUG_OVERLAY_SET_CAMERA(view_proj, screen_w, screen_h) \
    do { DebugOverlay_SetCamera((view_proj), (screen_w), (screen_h)); } while (0)
		
#define DEBUG_DRAW_RECT(x, y, w, h, color) \
    do { DebugOverlay_DrawRect_Internal((x), (y), (w), (h), (color)); } while (0)

#define DEBUG_TEXT(x, y, ...) \
    do { DebugOverlay_Text_Internal((x), (y), __VA_ARGS__); } while (0)

#define DEBUG_PARAMETER_TWEAKER(Hero) \
    do { DebugOverlay_DrawParameterTweaker(Hero); } while (0)
		
#define DEBUG_INITIALIZE_TILESET(ImageData, width, height) \
    do { DebugOverlay_InitializeTileset((ImageData), (width), (height)); } while (0)

#define DEBUG_DRAW_TILE_PICKER(tile_width, tile_height, display_scale, selected_index) \
    do { DebugOverlay_DrawTilePicker((tile_width), (tile_height), (display_scale), (selected_index)); } while (0)

#else

#define DEBUG_OVERLAY_INIT(win, ctx) do { } while (0)
#define DEBUG_OVERLAY_SHUTDOWN()     do { } while (0)
#define DEBUG_OVERLAY_TOGGLE()             do { } while (0)
#define DEBUG_OVERLAY_BEGIN_FRAME(window_w, window_h, fb_scale_x, fb_scale_y, dt) do { } while (0)
#define DEBUG_OVERLAY_RENDER()             do { } while (0)
#define DEBUG_OVERLAY_SET_CAMERA(view_proj, screen_w, screen_h) do { } while (0)
#define DEBUG_DRAW_RECT(x, y, w, h, color) do { } while (0)
#define DEBUG_TEXT(x, y, ...)              do { } while (0)
#define DEBUG_PARAMETER_TWEAKER(Hero) do { } while (0)
#define DEBUG_INITIALIZE_TILESET(ImageData, width, height) do { } while (0)
#define DEBUG_DRAW_TILE_PICKER(tile_width, tile_height, display_scale, selected_index) do { } while (0)
	
#endif // ENABLE_DEBUG_OVERLAY
#endif // DEBUG_OVERLAY_H
