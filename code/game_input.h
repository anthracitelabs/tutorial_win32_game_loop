#if !defined(GAME_INPUT_H)
#define GAME_INPUT_H

#include "game.h"



void input_tick(game_input* Input, InputsForTick* Results)
{
	Results->move_dir = { 0.0f, 0.0f };
	Results->camera_move_dir = { 0.0f, 0.0f };		

	Results->mouse_pre_pos.x = Results->mouse_pos.x;
	Results->mouse_pre_pos.y = Results->mouse_pos.y;
	Results->mouse_pos.x = Input->Mouse.x;
	Results->mouse_pos.y = Input->Mouse.y;
	Results->mouse_wheel = Input->MouseWheel;
	
	Results->jumpPressed = false;
	Results->jumpHeld = false;
	
	Results->mouse_pressed = false;
	Results->mouse_held = false;
	Results->mouse_released = false;

	if (WasPressed(Input->MouseButtons[0]))
	{
		Results->mouse_pressed = true;
	}

	if (IsDown(Input->MouseButtons[0]))
	{
		Results->mouse_held = true;
	}

	if (WasReleased(Input->MouseButtons[0]))
	{
		Results->mouse_released = true;
	}
	
	for(int ControllerIndex = 0; ControllerIndex < ArrayCount(Input->Controllers); ++ControllerIndex)
		{
			game_controller_input *Controller = &Input->Controllers[ControllerIndex];
			if(Controller->IsConnected)
			{
				if(Controller->IsAnalog)
				{
					// Analog movement tuning
				}
				else
				{
					// Digital movement tuning
					if(IsDown(Controller->MoveLeft))
					{
						Results->move_dir.x = -1.0f;
					}

					if(IsDown(Controller->MoveRight))
					{
						Results->move_dir.x = 1.0f;
					}

					/*if(IsDown(Controller->MoveUp))
					  {
					  move_dir.y = -1.0f;
					  }

					  if(IsDown(Controller->MoveDown))
					  {
					  move_dir.y = +1.0f;
					  }*/

					if(IsDown(Controller->Button_A))
					{
						Results->camera_move_dir.y = 1.0f;
					}
					if(IsDown(Controller->Button_B))
					{
						Results->camera_move_dir.y = -1.0f;
					}
					if(IsDown(Controller->Button_X))
					{
						Results->camera_move_dir.x = -1.0f;
					}
					if(IsDown(Controller->Button_Y))
					{
						Results->camera_move_dir.x = 1.0f;
					}
				}

				// In your player controller / action interpretation code
				if (WasPressed(Controller->MoveUp))
				{
					Results->jumpPressed = true;
				}

				if (IsDown(Controller->MoveUp))
				{
					Results->jumpHeld = true;
				}

				if (WasReleased(Controller->MoveUp))
				{
				}

				if(WasPressed(Controller->RightShoulder)) // fire
				{
				}
			}

		}
}

#endif
