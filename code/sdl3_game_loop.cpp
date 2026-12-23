#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <chrono>
#include <stdlib.h>



#ifndef ENABLE_DEBUG_OVERLAY
    #define ENABLE_DEBUG_OVERLAY 0
#endif

#if ENABLE_DEBUG_OVERLAY
	#define IMGUI_DEFINE_MATH_OPERATORS 
	
    #include "../vendor/imgui/imgui.h"
    #include "../vendor/imgui/imgui_impl_sdl3.h"     // Or your platform backend
    //#include "../vendor/imgui/imgui_impl_opengl3.h"  // Or your graphics backend
#endif




#include "opengl_loader.h"

#include "debug_overlay.h"
#include "debug_overlay.cpp"

#include "game.cpp"
#include "sdl3_input.h"


#include "opengl_test.cpp"

#if ENABLE_DEBUG_OVERLAY
    // Compile ImGui itself directly inside your unity build!
    #include "../vendor/imgui/imgui.cpp"
    #include "../vendor/imgui/imgui_draw.cpp"
    #include "../vendor/imgui/imgui_tables.cpp"
    #include "../vendor/imgui/imgui_widgets.cpp"
    #include "../vendor/imgui/imgui_impl_sdl3.cpp"
    //#include "../vendor/imgui/imgui_impl_opengl3.cpp"
#endif




#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"



static bool GlobalRunning;


PLATFORM_READ_PNG(stbReadPNGFile)
{
	png_contents Result = {};
    
	// OpenGL's texture origin (0,0) is bottom-left, whereas images are stored top-left.
    // Set to true if your UV math expects bottom-left origin; false for top-left pixel UVs.
    stbi_set_flip_vertically_on_load(false);

    int width, height, channels_in_file;
	int desired_channels = 4; // Force RGBA (4 bytes per pixel)
    Result.Contents = stbi_load(FileName, &width, &height, &channels_in_file, desired_channels);
    if (!Result.Contents) {
        // Handle error (e.g., check stbi_failure_reason())
		SDL_Log("Loading texture png failed!");
        return {0, NULL};
    }
    
	Result.ContentsSize = (size_t)width * height * desired_channels;
	Result.width = width;
	Result.height = height;
	
	SDL_Log("Loaded PNG file with size %d\n", Result.ContentsSize);
	
    return Result;
}

PLATFORM_FREE_PNG(stbFreePNGMemory)
{
	SDL_Log("Free stb memory reserved for PNG..");
	stbi_image_free(Data);
}

int main(int argc, char* argv[]) 
{
	// 1. Initialize SDL3
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		printf("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	// 2. Configure OpenGL 3.3 Core Profile BEFORE creating the window
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	// 3. Create window with SDL_WINDOW_OPENGL
	SDL_Window* Window = SDL_CreateWindow(
			"SDL3 + OpenGL",
			640, 480,
			SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
			);

	if (!Window) {
		printf("Window creation failed: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	
	//SDL_SetWindowFullscreen(Window, true);
	
	// 4. Create and activate the OpenGL context
	SDL_GLContext gl_context = SDL_GL_CreateContext(Window);
	SDL_Log("%p", (void*)&gl_context);
	if (!gl_context) {
		printf("Context creation failed: %s\n", SDL_GetError());
		SDL_DestroyWindow(Window);
		SDL_Quit();
		return 1;
	}
	SDL_GL_MakeCurrent(Window, gl_context);

	load_gl_functions();

	// Enable VSync (optional)
	SDL_GL_SetSwapInterval(1);

	// Metrics tracking
	int fpsCounter = 0;         // Resets every second
	int tpsCounter = 0;         // Resets every second (Ticks Per Second)

	GlobalRunning = true;

	float t = 0.0;
	float dt = 0.033;

	std::chrono::steady_clock::time_point currentTime = std::chrono::steady_clock::now();
	float accumulator = 0.0;

	// ------------------------------------
	// GAME MEMORY ALLOCATION SECTION
	// ------------------------------------
	game_memory GameMemory = {};
	GameMemory.PermanentStorageSize = WORLD_ARENA_SIZE + sizeof(game_state);
	GameMemory.TransientStorageSize = COMMAND_BUFFER_ARENA_SIZE + WORLD_GRAPHICS_MEMORY_ARENA_SIZE + UI_GRAPHICS_MEMORY_ARENA_SIZE;

	// Calculate total size needed
	uint64 TotalSize = GameMemory.PermanentStorageSize + GameMemory.TransientStorageSize;

	// Request a specific base address in Debug mode for consistent pointer layouts
	//void *BaseAddress = 0;

	// Allocate the absolute giant contiguous block of memory
	void *EntireStorageBlock = malloc(TotalSize);

	if(EntireStorageBlock)
	{
		// Sub-divide the single giant block into our memory struct pointers
		GameMemory.PermanentStorage = EntireStorageBlock;
		GameMemory.TransientStorage = ((uint8_t *)GameMemory.PermanentStorage + 
				GameMemory.PermanentStorageSize);
	}
	else
	{
		// Handle memory allocation failure
	}
	
	GameMemory.ReadPNG = stbReadPNGFile;
	GameMemory.FreePNG = stbFreePNGMemory;
	
	GameMemory.IsInitialized = true;
		
	InitGame(&GameMemory, dt);
	// ------------------------------------
	// GAME MEMORY ALLOCATION SECTION
	// ------------------------------------
	
	gl_renderer_init(&GameMemory);

	// initialize Gamepad 

	frame_buffer_dimensions fb_dimensions = {};
	
	GetFramebufferDimensions(Window, &fb_dimensions);

	DEBUG_OVERLAY_INIT(Window, gl_context); // Calls ImGui::CreateContext() & backend init
	DEBUG_OVERLAY_SET_CAMERA(ortho, fb_dimensions.frame_buffer_width, fb_dimensions.frame_buffer_height);
	
	UIScrollView ScrollView = {0};
	ScrollView.view_rect.x = 0.0f;
	ScrollView.view_rect.y = 0.0f;
	ScrollView.view_rect.w = 500.0f;
	ScrollView.view_rect.h = 500.0f;
	ScrollView.content_h = 1000.0f;         // Total height of scrollable items
    ScrollView.scroll_y = 0.0f;          	// Current rendered scroll offset
    ScrollView.target_scroll_y = 0.0f;   	// Target offset for smooth wheel scrolling
	
	// Persistent across render frames
	game_input FrameInput = {};
	game_input SimInput = {};
	FrameInput.Controllers[0].IsConnected = true; // Keyboard always connected

	std::chrono::steady_clock::time_point lastFpsUpdateTime = std::chrono::steady_clock::now();  // Last time metrics were displayed

	int one_second_fps = 0;
	int one_second_tps = 0;
	
	while (GlobalRunning) 
	{
		std::chrono::steady_clock::time_point newTime = std::chrono::steady_clock::now();
		
		// 1. Reset transition counters while preserving EndedDown
        BeginFrameInput(&FrameInput);

		//input(OldInput, NewInput, Window, GlobalRunning);
		SDLProcessPendingMessages(&FrameInput, Window, GlobalRunning, &fb_dimensions);
		
		// TODO: get input for debug toggle
		//if (input.toggle_debug_pressed) {
            DEBUG_OVERLAY_TOGGLE();
        //}

		std::chrono::duration<float> frameTime = newTime - currentTime;

		float elapsedTime = frameTime.count();

		if(elapsedTime > 0.25f)
			elapsedTime = 0.25f;

		currentTime = newTime;

		// 4. Transfer FrameInput -> SimInput
		AccumulateSimInput(&SimInput, &FrameInput);

		accumulator += elapsedTime;

		// 2. Start ImGui frame (NewFrame() for backends + ImGui::NewFrame())
        DEBUG_OVERLAY_BEGIN_FRAME(fb_dimensions.frame_buffer_width, fb_dimensions.frame_buffer_height, 1.0f, 1.0f, accumulator);
		
		#if ENABLE_DEBUG_OVERLAY
		TweakParameters();
		ShowTilePicker();
		#endif
		
		while(accumulator >= dt)
		{
			GameFrame(&GameMemory, &SimInput, &ScrollView);
			ConsumeSimTransitions(&SimInput);

			t += dt;
			accumulator -= dt;

			tpsCounter++;
		}

		const float alpha = accumulator / dt;

		build_render_frame(&GameMemory, alpha, elapsedTime);

		//printf("\racc = %.2f vel = %.2f x = %.2f y = %.2f", state.a, state.v, state.x, state.y);
		
		gl_renderer_execute(&GameMemory, &fb_dimensions, &ScrollView);
		
		DEBUG_TEXT(3.0f, 200.0f, "FPS : %d | TPS : %d\r", one_second_fps, one_second_tps);

		DEBUG_OVERLAY_RENDER(); // Calls ImGui::Render() & ImGui_ImplOpenGL3_RenderDrawData()
		
		// Swap front and back buffers
		SDL_GL_SwapWindow(Window);

		fpsCounter++;

		// Assign Old Input to New
		//game_input *Temp = NewInput;
		//NewInput = OldInput;
		//OldInput = Temp;

		// 4. PERFORMANCE RUNTIME TRACKING
		// Output metrics every 1 second
		std::chrono::steady_clock::time_point frameEndTime = std::chrono::steady_clock::now();
		std::chrono::duration<float> outputTime = frameEndTime - lastFpsUpdateTime;
		if (outputTime.count() >= 1.0f) {
			//printf(" -> FPS (Render Rate): %d | TPS (Simulation Rate): %d\r", fpsCounter, tpsCounter);
			
			one_second_fps = fpsCounter;
			one_second_tps = tpsCounter;
			
			// Reset per-second counters
			fpsCounter = 0;
			tpsCounter = 0;
			lastFpsUpdateTime = frameEndTime;
		}
	}
	
	DEBUG_OVERLAY_SHUTDOWN();
	
	// 7. Cleanup
	SDL_GL_DestroyContext(gl_context);
	SDL_DestroyWindow(Window);
	SDL_Quit();
	return 0;
}
