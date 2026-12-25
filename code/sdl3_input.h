#if !defined(SDL3_INPUT_H)
#define SDL3_INPUT_H

#include "game_platform.h"

static void BeginFrameInput(game_input *FrameInput) {
    for (int c = 0; c < ArrayCount(FrameInput->Controllers); ++c) {
        for (int b = 0; b < ArrayCount(FrameInput->Controllers[c].Buttons); ++b) {
            FrameInput->Controllers[c].Buttons[b].HalfTransitionCount = 0;
        }
    }
    for (int m = 0; m < ArrayCount(FrameInput->MouseButtons); ++m) {
        FrameInput->MouseButtons[m].HalfTransitionCount = 0;
    }
	
	FrameInput->MouseWheel = 0.0f;
}

static void AccumulateSimInput(game_input *SimInput, const game_input *FrameInput) {
    SimInput->Mouse.x = FrameInput->Mouse.x;
    SimInput->Mouse.y = FrameInput->Mouse.y;
	SimInput->MouseWheel = FrameInput->MouseWheel;

    for (int m = 0; m < ArrayCount(SimInput->MouseButtons); ++m) {
        SimInput->MouseButtons[m].EndedDown = FrameInput->MouseButtons[m].EndedDown;
        SimInput->MouseButtons[m].HalfTransitionCount += FrameInput->MouseButtons[m].HalfTransitionCount;
    }

    for (int c = 0; c < ArrayCount(SimInput->Controllers); ++c) {
        SimInput->Controllers[c].IsConnected = FrameInput->Controllers[c].IsConnected;
        SimInput->Controllers[c].StickAverageX = FrameInput->Controllers[c].StickAverageX;
        SimInput->Controllers[c].StickAverageY = FrameInput->Controllers[c].StickAverageY;

        for (int b = 0; b < ArrayCount(SimInput->Controllers[c].Buttons); ++b) {
            SimInput->Controllers[c].Buttons[b].EndedDown = FrameInput->Controllers[c].Buttons[b].EndedDown;
            SimInput->Controllers[c].Buttons[b].HalfTransitionCount += FrameInput->Controllers[c].Buttons[b].HalfTransitionCount;
        }
    }
}

static void ConsumeSimTransitions(game_input *SimInput) {
    for (int m = 0; m < ArrayCount(SimInput->MouseButtons); ++m) {
        SimInput->MouseButtons[m].HalfTransitionCount = 0;
    }
    for (int c = 0; c < ArrayCount(SimInput->Controllers); ++c) {
        for (int b = 0; b < ArrayCount(SimInput->Controllers[c].Buttons); ++b) {
            SimInput->Controllers[c].Buttons[b].HalfTransitionCount = 0;
        }
    }
	
	SimInput->MouseWheel = 0.0f;
}

static void ProcessButtonEvent(game_button_state *NewState, bool IsDown) {
    if (NewState->EndedDown != IsDown) {
        NewState->EndedDown = IsDown;
        ++NewState->HalfTransitionCount;
    }
}

inline void GetFramebufferDimensions(SDL_Window* Window, frame_buffer_dimensions* fb_dimensions)
{
	// Logical client area size (matches mouse coordinates)
	SDL_GetWindowSize(Window, &fb_dimensions->window_width, &fb_dimensions->window_height);

	// Physical drawable size in pixels (use for glViewport & glScissor)
	SDL_GetWindowSizeInPixels(Window, &fb_dimensions->frame_buffer_width, &fb_dimensions->frame_buffer_height);

	// Pick the scale factor that matches your UI's coordinate space:
	float pixel_density = SDL_GetWindowPixelDensity(Window); // Window points -> Framebuffer pixels
	float display_scale = SDL_GetWindowDisplayScale(Window); // DPI-independent UI units -> Framebuffer pixels

	fb_dimensions->dpi_scale = display_scale;
}

void SDLProcessPendingMessages(game_input *FrameInput, SDL_Window* Window, bool& GlobalRunning, frame_buffer_dimensions* fb_dimensions)
{
	SDL_Event Event;
	while (SDL_PollEvent(&Event)) 
	{
		#if ENABLE_DEBUG_OVERLAY
		ImGui_ImplSDL3_ProcessEvent(&Event);
		#endif
		
		switch(Event.type)
		{
			case SDL_EVENT_WINDOW_FOCUS_LOST: {
								  // Clear held states on Alt-Tab so inputs don't stick
								  *FrameInput = {};
								  FrameInput->Controllers[0].IsConnected = true;
								  //FrameInput>Controllers[1].IsConnected = (ActiveGamepad != nullptr);
							  } break;

			case SDL_EVENT_GAMEPAD_ADDED: {
							      /*if (!ActiveGamepad) {
								ActiveGamepad = SDL_OpenGamepad(Event.gdevice.which);
								FrameInput.Controllers[1].IsConnected = (ActiveGamepad != nullptr);
								}*/
						      } break;

			case SDL_EVENT_GAMEPAD_REMOVED: {
								/*if (ActiveGamepad && Event.gdevice.which == SDL_GetGamepadID(ActiveGamepad)) {
								  SDL_CloseGamepad(ActiveGamepad);
								  ActiveGamepad = nullptr;
								  FrameInput.Controllers[1] = {};
								  }*/
							} break;
			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP:
							{
								if(!Event.key.repeat)
								{
									bool IsDown = (Event.type == SDL_EVENT_KEY_DOWN);
									game_controller_input *KeyboardController = &FrameInput->Controllers[0];

									SDL_Scancode KeyCode = Event.key.scancode;

									if(KeyCode == SDL_SCANCODE_W)
									{
										ProcessButtonEvent(&KeyboardController->MoveUp, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_A)
									{
										ProcessButtonEvent(&KeyboardController->MoveLeft, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_S)
									{
										ProcessButtonEvent(&KeyboardController->MoveDown, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_D)
									{
										ProcessButtonEvent(&KeyboardController->MoveRight, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_Q)
									{
										ProcessButtonEvent(&KeyboardController->LeftShoulder, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_E)
									{
										ProcessButtonEvent(&KeyboardController->RightShoulder, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_UP)
									{
										ProcessButtonEvent(&KeyboardController->Button_A, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_DOWN)
									{
										ProcessButtonEvent(&KeyboardController->Button_B, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_LEFT)
									{
										ProcessButtonEvent(&KeyboardController->Button_X, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_RIGHT)
									{
										ProcessButtonEvent(&KeyboardController->Button_Y, IsDown);
									}
									if(KeyCode == SDL_SCANCODE_ESCAPE)
									{
										GlobalRunning = false;
									}
								}
							} break;
			
			case SDL_EVENT_MOUSE_MOTION:
							{
								/*
								You only need to listen to SDL_EVENT_MOUSE_MOTION in two specific cases:
								1. Relative mouse mode (FPS camera look): When the cursor is locked/hidden via SDL_SetWindowRelativeMouseMode, screen coordinates stop changing, so you accumulate Event.motion.xrel and Event.motion.yrel across all motion events in that frame.
								2. Sub-frame pointer trails / drawing: When building a painting app or gesture recognizer where every intermediate coordinate between frames matters.
								*/
								// event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel
								/*int winW, winH, pixW, pixH;
								SDL_GetWindowSize(Window, &winW, &winH);
								SDL_GetWindowSizeInPixels(Window, &pixW, &pixH);

								FrameInput->Mouse.x = (Event.motion.x * ((float)pixW / (float)winW)) / (float)pixW;
								FrameInput->Mouse.y = (Event.motion.y * ((float)pixH / (float)winH)) / (float)pixH;*/

								//SDL_Log("Motion: x=%.1f y=%.1f dx=%.1f dy=%.1f pixW=%.1f pixHy=%.1f winW=%.1f winH=%.1f", Event.motion.x, Event.motion.y, Event.motion.xrel, Event.motion.yrel, (float)pixW, (float)pixH, (float)winW, (float)winH);

							} break;

			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP: {
				
				bool IsDown = (Event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
				
				switch (Event.button.button) {
					case SDL_BUTTON_LEFT:
					{
						ProcessButtonEvent(&FrameInput->MouseButtons[0], IsDown); 
					}
					break;
					case SDL_BUTTON_MIDDLE: 
						ProcessButtonEvent(&FrameInput->MouseButtons[1], IsDown); 
					break;
					case SDL_BUTTON_RIGHT:  
						ProcessButtonEvent(&FrameInput->MouseButtons[2], IsDown); 
					break;
					
				} 
			}
			
			break;

			case SDL_EVENT_MOUSE_WHEEL:
							{
								FrameInput->MouseWheel = Event.wheel.y;
							} break;

			case SDL_EVENT_WINDOW_RESIZED:
							{
								//glViewport(0, 0, fb_dimensions->frame_buffer_width, fb_dimensions->frame_buffer_height);
								GetFramebufferDimensions(Window, fb_dimensions);
							} break;
							
			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
							{
								//glViewport(0, 0, fb_dimensions->frame_buffer_width, fb_dimensions->frame_buffer_height);
								GetFramebufferDimensions(Window, fb_dimensions);
							} break;
							
			case SDL_EVENT_QUIT:
							{
								GlobalRunning = false;
							} break;
		}
	}
	
	float WindowMouseX = 0.0f;
	float WindowMouseY = 0.0f;
	SDL_GetMouseState(&WindowMouseX, &WindowMouseY);

	// Exact physical pixel coordinates (Top-Left origin, Y-Down)
	int winW = fb_dimensions->window_width;
	int winH = fb_dimensions->window_height;
	int pixW = fb_dimensions->frame_buffer_width;
	int pixH = fb_dimensions->frame_buffer_height;

	FrameInput->Mouse.x = (WindowMouseX * ((float)pixW / (float)winW)) / (float)pixW;
	FrameInput->Mouse.y = (WindowMouseY * ((float)pixH / (float)winH)) / (float)pixH;
	
	//SDL_Log("%.1f %.1f", WindowMouseX, WindowMouseY);
}


void input(game_input* OldInput, game_input* NewInput, SDL_Window* Window, bool& GlobalRunning)
{
	// ------------------------------------
	// KEYBOARD & MOUSE INPUT PROCESSING SECTION
	// ------------------------------------
/*	game_controller_input *OldKeyboardController = &OldInput->Controllers[0];
	game_controller_input *NewKeyboardController = &NewInput->Controllers[0];
	game_controller_input ZeroController = {};
	*NewKeyboardController = ZeroController;
	NewKeyboardController->IsConnected = true;

	// carry only EndedDown from OldKeyboardController, reset rest
	for(int ButtonIndex = 0; ButtonIndex < ArrayCount(NewKeyboardController->Buttons); ++ButtonIndex)
	{
		NewKeyboardController->Buttons[ButtonIndex].EndedDown = OldKeyboardController->Buttons[ButtonIndex].EndedDown;
	}
	SDLProcessPendingMessages(NewKeyboardController, &NewInput->Mouse, Window, GlobalRunning);
*/
	// ------------------------------------
	// KEYBOARD & MOUSE INPUT PROCESSING SECTION
	// ------------------------------------
}

#endif
