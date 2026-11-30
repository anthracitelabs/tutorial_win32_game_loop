#include "game_world.h"

	
void InitGame(game_memory* GameMemory, float dt)
{	
	game_state *GameState = (game_state *)GameMemory->PermanentStorage;
	
	GameState->dt = dt;
	
	// Initialize the arena using the rest of the permanent storage
	InitializeArena(&GameState->WorldArena, 
					GameMemory->PermanentStorageSize - sizeof(game_state),
					(uint8_t *)GameMemory->PermanentStorage + sizeof(game_state));
					
	// Initialize the arena using the rest of the temporary storage
	InitializeArena(&GameState->CommandBufferArena, 
					GameMemory->TransientStorageSize - (sizeof(game_state) + GameMemory->PermanentStorageSize),
					(uint8_t *)GameMemory->PermanentStorage + (sizeof(game_state) + GameMemory->PermanentStorageSize));

	// For a single object
	Hero = PushStruct(&GameState->WorldArena, hero_entity);
	Hero->Health = 100;
	Hero->pos.x = 3.0f;
	Hero->pos.y = 3.0f;
	Hero->box.x = Hero->pos.x;
	Hero->box.y = Hero->pos.y;
	Hero->box.halfW = 1.0;
	Hero->box.halfH = 1.0;
	Hero->pre_pos.x = Hero->pos.x;
	Hero->pre_pos.y = Hero->pos.y;
	Hero->onGround = false;
	
	Camera = PushStruct(&GameState->WorldArena, camera);
	Camera->pos.x = 3.0f;
	Camera->pos.y = 3.0f;
	Camera->pos.z = 30.0f;
	Camera->pre_pos.x = Camera->pos.x;
	Camera->pre_pos.y = Camera->pos.y;
	Camera->pre_pos.z = Camera->pos.z;
	
	// for multiple objects
	Enemies = PushArray(&GameState->WorldArena, MaxEnemies, enemy_entity);
	
	GameMemory->IsInitialized = true;

	ui_r = 0.3f;	
	ui_g = 0.3f;	
	ui_b = 0.3f;	
}



void UpdateJump(PlayerPhysics& p, const JumpConfig& cfg,
                  bool jumpPressed, bool jumpHeld, bool* isGrounded, float* dy, float dt) {
    // Derive base physics from height and time-to-apex:
    // h = 0.5 * g * t^2  =>  g = 2h / t^2
    // v0 = g * t         =>  v0 = 2h / t
    const float baseGravity = (2.0f * cfg.maxJumpHeight) / (cfg.timeToApex * cfg.timeToApex);
    const float jumpVelocity = (2.0f * cfg.maxJumpHeight) / cfg.timeToApex;

    // 1. Update Coyote & Buffer Timers
    if (*isGrounded) {
        p.coyoteTimer = cfg.coyoteTime;
        p.isJumping = false;
    } else {
        p.coyoteTimer -= dt;
    }

    if (jumpPressed) {
        p.jumpBufferTimer = cfg.jumpBufferTime;
    } else {
        p.jumpBufferTimer -= dt;
    }

    // 2. Execute Jump (if buffered press + valid ground/coyote state)
    if (p.jumpBufferTimer > 0.0f && p.coyoteTimer > 0.0f) {
        p.vy = jumpVelocity;
        *isGrounded = false;
        p.isJumping = true;
        p.coyoteTimer = 0.0f;
        p.jumpBufferTimer = 0.0f;
    }

    // 3. Variable Jump Height (Early Button Release)
    if (!jumpHeld && p.isJumping && p.vy > 0.0f) {
        p.vy *= cfg.jumpCutMultiplier;
        p.isJumping = false; // Prevent applying the cut multiple times
    }

    // 4. Asymmetric Gravity (Heavier Fall)
    float currentGravity = baseGravity;
    if (p.vy < 0.0f) {
        currentGravity *= cfg.fallMultiplier;
    }

    // 5. Semi-Implicit Euler Integration
    p.vy -= currentGravity * dt;
    if (p.vy < -cfg.maxFallSpeed) {
        p.vy = -cfg.maxFallSpeed;
    }

    *dy = -1.0f * p.vy * dt;
}


void GameFrame(game_memory* Memory, game_input* Input)
{
	if(Memory->IsInitialized)
	{
		game_state *GameState = (game_state *)Memory->PermanentStorage;
		
		v2 move_dir = { 0.0f, 0.0f };
		v2 camera_move_dir = { 0.0f, 0.0f };		
	
		mouse_pre_pos.x = mouse_pos.x;
		mouse_pre_pos.y = mouse_pos.y;
		mouse_pos.x = Input->Mouse.x;
		mouse_pos.y = Input->Mouse.y;
		
		bool jumpPressed = false;
		bool jumpHeld = false;
		
		for(int ControllerIndex = 0; ControllerIndex < ArrayCount(Input->Controllers); ++ControllerIndex)
		{
			game_controller_input *Controller = &Input->Controllers[ControllerIndex];
			if(Controller->IsConnected)
			{
				if(Controller->IsAnalog)
				{
					// Analog movement tuning
					// GameState->BlueOffset += (int)(4.0f*Controller->StickAverageX)
					// GameState->ToneHz = 256 + (int)(128.0f*Controller->StickAverageY)
				}
				else
				{
					// Digital movement tuning
					if(IsDown(Controller->MoveLeft))
					{
						move_dir.x = -1.0f;
					}

					if(IsDown(Controller->MoveRight))
					{
						move_dir.x = 1.0f;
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
						camera_move_dir.y = 1.0f;
					}
					if(IsDown(Controller->Button_B))
					{
						camera_move_dir.y = -1.0f;
					}
					if(IsDown(Controller->Button_X))
					{
						camera_move_dir.x = -1.0f;
					}
					if(IsDown(Controller->Button_Y))
					{
						camera_move_dir.x = 1.0f;
					}
				}

				// In your player controller / action interpretation code
				if (WasPressed(Controller->MoveUp))
				{
					ui_r = 0.3f;	
					ui_g = 0.9f;	
					ui_b = 0.3f;	
					jumpPressed = true;
				}
				if (IsDown(Controller->MoveUp))
				{
					jumpHeld = true;
				}

				if (WasReleased(Controller->MoveUp))
				{
					ui_r = 0.3f;	
					ui_g = 0.3f;	
					ui_b = 0.3f;	
				}

				if(WasPressed(Controller->RightShoulder)) // fire
				{
					// GameState->GreenOffset += 1;
				}
			}
			
		}
		
//////////////////////////
// JUMP CODE
//////////////////////////		
/*
		// Apply gravity and integrate position (equations of motion)
		float ddP = Gravity;
		float dy = 0.5f * ddP * GameState->dt * GameState->dt + Hero->dP.y * GameState->dt;
		Hero->dP.y += ddP * GameState->dt;
	*/
	float dy = 0.0f;
	UpdateJump(p, cfg, jumpPressed, jumpHeld, &Hero->onGround, &dy, GameState->dt);	
//////////////////////////
// JUMP CODE
//////////////////////////	
		
		float length_sq = (move_dir.x * move_dir.x) + (move_dir.y * move_dir.y);
			if (length_sq > 1.0f) {
				float length = sqrtf(length_sq);
				move_dir.x /= length;
				move_dir.y /= length;
			}
			
		float camera_length_sq = (camera_move_dir.x * camera_move_dir.x) + (camera_move_dir.y * camera_move_dir.y);
			if (camera_length_sq > 1.0f) {
				float camera_length = sqrtf(camera_length_sq);
				camera_move_dir.x /= camera_length;
				camera_move_dir.y /= camera_length;
			}

		Hero->pre_pos = Hero->pos;
		
		Hero->dP.x = 10.0f; // TODO: will be calculated properly with acceleration induced integration
		float dx = (move_dir.x * Hero->dP.x * GameState->dt);
		//float dy = (move_dir.y * Hero->velocity.y * GameState->dt);
		
		if(dx > 0.0f || dy > 0.0f || dx < 0.0f || dy < 0.0f)
		{
			MoveEntity(Hero, dx, dy);
		}
		
		Hero->pos.x = Hero->box.x;
		Hero->pos.y = Hero->box.y;;
		
		Camera->pre_pos = Camera->pos;
		//Camera->pos.x += (camera_move_dir.x * Hero->velocity.x * GameState->dt);
		//Camera->pos.y += (camera_move_dir.y * Hero->velocity.y * GameState->dt);
		Camera->pos.x = Hero->pos.x;
		Camera->pos.y = ROW_TILE_COUNT * TILE_HEIGHT - Hero->pos.y;
 
		mouse_pos.x *= 800.0f;
		mouse_pos.y *= 600.0f;
		//SDL_Log("Mouse: x=%.1f y=%.1f", mouse_pos.x, mouse_pos.y);
		// write_sound_output_buffer();
		
		// write_render_buffer();
		//RenderGame(GameState);

		if(Hero->onGround) 
		{
			Hero->r = 1.0f;
			Hero->g = 0.0f;
			Hero->b = 0.0f;
		}
		else
		{
			Hero->r = 1.0f;
			Hero->g = 1.0f;
			Hero->b = 0.0f;
		}
	}
}

void build_render_frame(game_memory* Memory, float alpha) 
{
	if(Memory->IsInitialized)
	{	
		game_state *GameState = (game_state *)Memory->PermanentStorage;
		
		cmd_buffer_reset(&GameState->CommandBufferArena);

		CmdClear* clear = CMD_PUSH(&GameState->CommandBufferArena, CMD_CLEAR, CmdClear);
		*clear = { 0.1f, 0.1f, 0.15f, 1.0f };
		
		////////////////////////////////////////
		// SETUP CAMERA FIRST!!
		////////////////////////////////////////
		// interpolate Camera position
		float camera_x = Camera->pos.x * alpha + Camera->pre_pos.x * (1.0f - alpha);
		float camera_y = Camera->pos.y * alpha + Camera->pre_pos.y * (1.0f - alpha);
		//send camera command
		CmdCamera* cameraCmd = CMD_PUSH(&GameState->CommandBufferArena, CMD_CAMERA, CmdCamera);
		*cameraCmd = {camera_x, camera_y, 30.0f};
		
		////////////////////////////////////////
		// TILE MAP AND ENTITIES NEXT
		////////////////////////////////////////
		for(int i = 0; i < ROW_TILE_COUNT; i++)
		{
			for(int j = 0; j < COLUMN_TILE_COUNT; j++)
			{
				uint8 Tile = GetTile(i, j);
				if(Tile == 1)
				{	
					CmdDrawRectangle* rect = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_RECTANGLE, CmdDrawRectangle);
					*rect = { j * TILE_WIDTH, ((ROW_TILE_COUNT - 1) - i) * TILE_HEIGHT, TILE_WIDTH, TILE_HEIGHT, 0.1f, 0.2f, 0.1f, 1.0f };
				}
			}
		}
					
		// interpolate Hero position
		float x = Hero->pos.x * alpha + Hero->pre_pos.x * (1.0f - alpha);
		float y = Hero->pos.y * alpha + Hero->pre_pos.y * (1.0f - alpha);
		//int roundedX = RoundReal32ToInt32(x);
		//int roundedY = RoundReal32ToInt32(y);
		//SDL_Log("Hero: x=%.1f y=%.1f", x, y);
		CmdDrawRectangle* rect1 = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_RECTANGLE, CmdDrawRectangle);
		*rect1 = { x - Hero->box.halfW, (ROW_TILE_COUNT * TILE_WIDTH) - (y + Hero->box.halfH), Hero->box.halfW * 2.0f, Hero->box.halfH * 2.0f, Hero->r, Hero->g, Hero->b, 1.0f };
		
		////////////////////////////////////////
		// FINALLY UI ELEMENTS
		////////////////////////////////////////
		// draw mouse
		//float mouse_x = mouse_pos.x * alpha + mouse_pre_pos.x * (1.0f - alpha);
		//float mouse_y = mouse_pos.y * alpha + mouse_pre_pos.y * (1.0f - alpha);
		CmdDrawMouse* mouse_rect = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_MOUSE, CmdDrawMouse);
		*mouse_rect = { mouse_pos.x, mouse_pos.y, 25.0f, 25.0f, 0.7f, 0.6f, 0.2f, 1.0f };
		
		CmdDrawMouse* ui_rect1 = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_MOUSE, CmdDrawMouse);
		*ui_rect1 = { 25.0f, 100.0f, 40.0f, 40.0f, ui_r, ui_g, ui_b, 1.0f };
	}
}

// Calculates forces/accelerations acting on the state
// For example: gravity, wind resistance, player input, or springs
/*float calculate_acceleration(const State& state, float t) {
    const float gravity = -9.81f;
    const float drag_coefficient = 0.1f;
    
    // Total acceleration = gravity minus air resistance proportional to velocity
    return gravity - (drag_coefficient * state.v);
}

void integrate(State& state, float t, float dt)
{
	// 1. Calculate acceleration for the current state
    float acceleration = calculate_acceleration(state, t);
    
	state.a = acceleration;
	
    // 2. Update velocity first (Semi-Implicit step)
    state.v += acceleration * dt;
    
    // 3. Update position using the *new* velocity
	state.y += state.v * dt;
}*/
