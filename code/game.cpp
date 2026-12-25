#include "game_world.h"
#include "industrial_tiles.h"
#include "game_input.h"


void InitGame(game_memory* GameMemory, float dt)
{	
	game_state *GameState = (game_state *)GameMemory->PermanentStorage;

	GameState->dt = dt;

	// Initialize the arena using the rest of the permanent storage
	InitializeArena(&GameState->WorldArena, 
			GameMemory->PermanentStorageSize - sizeof(game_state),
			(uint8_t *)GameMemory->PermanentStorage + sizeof(game_state));
	
	// Initialize the arena using the temporary storage
	InitializeArena(&GameState->CommandBufferArena, 
			COMMAND_BUFFER_ARENA_SIZE,
			(uint8_t *)GameMemory->PermanentStorage + GameMemory->PermanentStorageSize);

	// Initialize the arena using the rest of the temporary storage
	InitializeArena(&GameState->WorldGraphicsMemoryArena, 
			WORLD_GRAPHICS_MEMORY_ARENA_SIZE,
			(uint8_t *)GameMemory->PermanentStorage + GameMemory->PermanentStorageSize + COMMAND_BUFFER_ARENA_SIZE);

	InitializeArena(&GameState->UIGraphicsMemoryArena, 
			UI_GRAPHICS_MEMORY_ARENA_SIZE,
			(uint8_t *)GameMemory->PermanentStorage + GameMemory->PermanentStorageSize + COMMAND_BUFFER_ARENA_SIZE + WORLD_GRAPHICS_MEMORY_ARENA_SIZE);

	// For a single object
	Hero = PushStruct(&GameState->WorldArena, hero_entity);
	Hero->Health = 100;
	Hero->box.center.x = 32.0f;
	Hero->box.center.y = 37.0f;
	Hero->box.center.x = Hero->box.center.x;
	Hero->box.center.y = Hero->box.center.y;
	Hero->box.halfW = 1.0;
	Hero->box.halfH = 1.0;
	Hero->pre_pos.x = Hero->box.center.x;
	Hero->pre_pos.y = Hero->box.center.y;
	Hero->V.x = 0.0f;
	Hero->V.y = 0.0f;
	Hero->onGround = true;
	Hero->faceRight = true;

	Hero->jumpHeight = 7.0f;
	Hero->moveSpeed = 20.0f;           // v_x
	Hero->horizontalAcceleration = 100.0f;
	Hero->horizontalDeceleration = 500.0f;
	Hero->distanceToPeak = 10.0f;      // x_jump (horizontal distance of first half to the apex, where the jump occurs)
	Hero->distanceFromPeak = 10.0f;    // x_fall (horizontal distance of second half where falling happens)

	// BEWARE! This causes the max height to be passed as it messes with gravity around the peak section of jump curve 
	Hero->apexThreshold = 0.5f;
	Hero->apexGravityMultiplier = 0.1f;

	Hero->timeToPeak =  Hero->distanceToPeak / Hero->moveSpeed;
	Hero->timeToFall =  Hero->distanceFromPeak / Hero->moveSpeed;
	Hero->maxFallSpeed = 15.0f;     
	// Derived directly from time metrics (+Y is DOWN)
	Hero->initialJumpVelocity = (-2.0f * Hero->jumpHeight) / Hero->timeToPeak;
	Hero->ascentGravity       = ( 2.0f * Hero->jumpHeight) / (Hero->timeToPeak * Hero->timeToPeak);
	Hero->descentGravity      = ( 2.0f * Hero->jumpHeight) / (Hero->timeToFall * Hero->timeToFall);
	// Steeper positive gravity when button is released early
	Hero->earlyReleaseGravity = Hero->ascentGravity * 2.5f;

	Hero->coyoteTimer = 0.0f;
	Hero->coyoteTimerDuration = 0.9f;
	Hero->jumpBufferTimer = 0.0f;
	Hero->jumpBufferTimerDuration = 0.1f;
	
	Hero->anim.currentClipID = ANIM_IDLE;
	Hero->anim.currentFrame = 0;
	Hero->anim.timer = 0.0f;
	Hero->anim.finished = false;

	Hero->r = 1.0f;
	Hero->g = 1.0f;
	Hero->b = 1.0f;
			
	Camera = PushStruct(&GameState->WorldArena, camera);
	Camera->pos.x = 3.0f;
	Camera->pos.y = 3.0f;
	Camera->pos.z = 30.0f;
	Camera->pre_pos.x = Camera->pos.x;
	Camera->pre_pos.y = Camera->pos.y;
	Camera->pre_pos.z = Camera->pos.z;

	// for multiple objects
	Enemies = PushArray(&GameState->WorldArena, MaxEnemies, enemy_entity);

	SDL_Log("Hero struct is %d bytes\nCamera struct is %d bytes\nEnemies total pushed %d bytes\n", sizeof(hero_entity), sizeof(camera), MaxEnemies * sizeof(enemy_entity));

	GameMemory->IsInitialized = true;

	ui_r = 0.3f;	
	ui_g = 0.3f;	
	ui_b = 0.3f;	

	GameState->Image = PushStruct(&GameState->WorldArena, png_contents);
	png_contents temp = GameMemory->ReadPNG("assets/industrial.png");
	GameState->Image->Contents = temp.Contents;
	GameState->Image->ContentsSize = temp.ContentsSize;
	GameState->Image->width = temp.width;
	GameState->Image->height = temp.height;
	// TODO Contents should be copied to memory arena!!!!
			
	DEBUG_INITIALIZE_TILESET((unsigned char *)GameState->Image->Contents, GameState->Image->width, GameState->Image->height);
#if ENABLE_DEBUG_OVERLAY
	atlas_width = GameState->Image->width;
	atlas_height = GameState->Image->height;
#endif
	/*if(Image.Contents)
	  {
	  GameMemory->FreePNG((unsigned char*)temp.Contents);
	  }*/
}

/* 	• Higher decel than accel: Makes stopping feel crisp while keeping startup smooth.
	• Equal accel and decel: Gives a more uniform, natural slide in and out of movement.
	• Air vs. ground: Swap in lower airAccel and airDecel values when airborne so mid-air control feels distinct from ground movement.
 */
 float move_toward(float current, float target, float max_delta) {
    if (current < target) {
        return (current + max_delta < target) ? current + max_delta : target;
    }
    if (current > target) {
        return (current - max_delta > target) ? current - max_delta : target;
    }
    return target;
}

void update_horizontal_velocity(hero_entity* Hero, float input_x, float dt) {
    const float max_speed = Hero->moveSpeed;
    const float accel = Hero->horizontalAcceleration;
    const float decel = Hero->horizontalDeceleration;

    float target_vx = input_x * max_speed;
    float rate = (input_x != 0.0f) ? accel : decel;
    Hero->V.x = move_toward(Hero->V.x, target_vx, rate * dt);
}

#if ENABLE_DEBUG_OVERLAY
void TweakParameters()
{
	DEBUG_PARAMETER_TWEAKER(Hero);
	
	// Recalculate dependent parameters
	Hero->timeToPeak =  Hero->distanceToPeak / Hero->moveSpeed;
	Hero->timeToFall =  Hero->distanceFromPeak / Hero->moveSpeed;  
	// Derived directly from time metrics (+Y is DOWN)
	Hero->initialJumpVelocity = (-2.0f * Hero->jumpHeight) / Hero->timeToPeak;
	Hero->ascentGravity       = ( 2.0f * Hero->jumpHeight) / (Hero->timeToPeak * Hero->timeToPeak);
	Hero->descentGravity      = ( 2.0f * Hero->jumpHeight) / (Hero->timeToFall * Hero->timeToFall);
	// Steeper positive gravity when button is released early
	Hero->earlyReleaseGravity = Hero->ascentGravity * 2.5f;
}

void ShowTilePicker()
{	
	int selected_index = -1;
	float display_scale = 2.0f;
	DEBUG_DRAW_TILE_PICKER(16, 16, display_scale, &selected_index);
}
#endif

void GameFrame(game_memory* Memory, game_input* Input, UIScrollView* ScrollView)
{
	if(Memory->IsInitialized)
	{
		game_state *GameState = (game_state *)Memory->PermanentStorage;

		// process platform inputs into InputsForTick struct
		input_tick(Input, &InputResults);
		
		if(InputResults.move_dir.x == -1.0f)
			Hero->faceRight = false;
		else
			Hero->faceRight = true;

		float camera_length_sq = (InputResults.camera_move_dir.x * InputResults.camera_move_dir.x) + (InputResults.camera_move_dir.y * InputResults.camera_move_dir.y);
		if (camera_length_sq > 1.0f) {
			float camera_length = sqrtf(camera_length_sq);
			InputResults.camera_move_dir.x /= camera_length;
			InputResults.camera_move_dir.y /= camera_length;
		}

		Hero->pre_pos = Hero->box.center;

		// 1. Update Coyote Time and Jump Buffer timers
		if (Hero->onGround) {
			Hero->coyoteTimer = Hero->coyoteTimerDuration;
		} else {
			Hero->coyoteTimer = max_float(0.0f, Hero->coyoteTimer - GameState->dt);
		}

		if (InputResults.jumpPressed) {
			Hero->jumpBufferTimer = Hero->jumpBufferTimerDuration;
		} else {
			Hero->jumpBufferTimer = max_float(0.0f, Hero->jumpBufferTimer - GameState->dt);
		}

		// 2. Check if a buffered jump can fire (either grounded or within coyote time)
		if (Hero->jumpBufferTimer > 0.0f && Hero->coyoteTimer > 0.0f) {
			Hero->V.y = Hero->initialJumpVelocity; // Negative value moves player up
			Hero->onGround = false;

			// Consume both timers so the jump cannot re-trigger on subsequent frames
			Hero->jumpBufferTimer = 0.0f;
			Hero->coyoteTimer = 0.0f;
		}

		// 1. Determine active gravity for this tick
		float gravity = Hero->ascentGravity;

		bool isEarlyRelease = (Hero->V.y < 0.0f && !InputResults.jumpHeld);

		if (Hero->V.y > 0.0f) {
			// Falling past the apex
			gravity = Hero->descentGravity;
		} else if (isEarlyRelease) {
			// Rising, but jump button was released early
			gravity = Hero->earlyReleaseGravity;
		}

		// 2. Apply Apex Hang Time modifier when airborne near vy ≈ 0
		// Skip if cutting the jump short so low hops stay snappy
		if (!Hero->onGround && !isEarlyRelease && std::abs(Hero->V.y) < Hero->apexThreshold) {
			gravity *= Hero->apexGravityMultiplier;
		}

		// 2. Simplified Velocity Verlet Integration
		//x += Hero->V.x * GameState->dt;
		float dy = Hero->V.y * GameState->dt + 0.5f * gravity * GameState->dt * GameState->dt;
		Hero->V.y += gravity * GameState->dt;

		update_horizontal_velocity(Hero, InputResults.move_dir.x, GameState->dt);
		float dx = Hero->V.x * GameState->dt;

		// Clamp downward velocity to terminal velocity
		if (Hero->V.y > Hero->maxFallSpeed) {
			Hero->V.y = Hero->maxFallSpeed;
		}

		if(dx > 0.0f || dy > 0.0f || dx < 0.0f || dy < 0.0f)
		{
			MoveEntity(Hero, dx, dy);
		}

		//SDL_Log("x=%.1f y=%.1f vx=%.1f vy=%.1f g=%.1f", Hero->pos.x, Hero->pos.y, Hero->V.x, Hero->V.y, gravity);

		Camera->pre_pos = Camera->pos;
		//Camera->pos.x += (camera_move_dir.x * 50.0f * GameState->dt);
		//Camera->pos.y += (camera_move_dir.y * 50.0f * GameState->dt);
		Camera->pos.x = Hero->box.center.x;
		Camera->pos.y = ROW_TILE_COUNT * TILE_HEIGHT - Hero->box.center.y;

		//InputResults.mouse_pos.x *= 800.0f;
		//InputResults.mouse_pos.y *= 600.0f;
		//SDL_Log("Mouse: x=%.1f y=%.1f", mouse_pos.x, mouse_pos.y);
		// write_sound_output_buffer();

		// write_render_buffer();
		//RenderGame(GameState);

    	UpdatePlayerAnimation(Hero); // Select Animation (read final entity flags and velocities to pick the clip)
    	UpdateAnimator(&Hero->anim, clips, GameState->dt); // Advance Frame Timer (increment timer by dt and step currentFrame)

		if(InputResults.mouse_pressed)
		{
			ScrollView->mouse_pressed_pos.x = InputResults.mouse_pos.x;
			ScrollView->mouse_pressed_pos.y = InputResults.mouse_pos.y;
			//SDL_Log("Mouse pressed at: %.1f %.1f", InputResults.mouse_pos.x, InputResults.mouse_pos.y);
		}
		if(InputResults.mouse_held)
		{
			//SDL_Log("Mouse held at: %.1f %.1f", InputResults.mouse_pos.x, InputResults.mouse_pos.y);
		}
		if(InputResults.mouse_released)
		{
			//SDL_Log("Mouse released at: %.1f %.1f", InputResults.mouse_pos.x, InputResults.mouse_pos.y);
		}
		ui_scroll_update(ScrollView, InputResults.mouse_pos, InputResults.mouse_wheel, InputResults.mouse_held, InputResults.mouse_pressed, GameState->dt);
		
		/*if(InputResults.mouse_wheel != 0.0f)
		{
			SDL_Log("Mouse wheel: %.1f pos: %.1f %.1f", InputResults.mouse_wheel, InputResults.mouse_pos.x, InputResults.mouse_pos.y);
		}*/
					
		// Draw player hitbox and velocity vector (compiles to nothing in release)
		//DEBUG_DRAW_RECT(100.0f, 100.0f, 100.0f, 100.0f, 0x00FF00FF);
		//DEBUG_TEXT(3.0f, 10.0f, "Hero: (%.1f, %.1f)", Hero->V.x, Hero->V.y);
	}
}

void build_render_frame(game_memory* Memory, float alpha, float elapsedTime) 
{
	if(Memory->IsInitialized)
	{	
		game_state *GameState = (game_state *)Memory->PermanentStorage;
		
		DEBUG_TEXT(3.0f, 10.0f, "World Arena          %d bytes of %d bytes used", GameState->WorldArena.Offset, GameState->WorldArena.Capacity);
		DEBUG_TEXT(3.0f, 30.0f, "Command Buffer Arena %d bytes of %d bytes used", GameState->CommandBufferArena.Offset, GameState->CommandBufferArena.Capacity);
		DEBUG_TEXT(3.0f, 50.0f, "World Graphics Arena %d bytes of %d bytes used", GameState->WorldGraphicsMemoryArena.Offset, GameState->WorldGraphicsMemoryArena.Capacity);
		DEBUG_TEXT(3.0f, 70.0f, "UI Graphics Arena    %d bytes of %d bytes used", GameState->UIGraphicsMemoryArena.Offset, GameState->UIGraphicsMemoryArena.Capacity);
		
		ResetArena(&GameState->CommandBufferArena);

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
				if(Tile > 0)
				{	
					CmdDrawRectangle* rect = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_RECTANGLE, CmdDrawRectangle);
					*rect = { j * TILE_WIDTH, ((ROW_TILE_COUNT - 1) - i) * TILE_HEIGHT, TILE_WIDTH, TILE_HEIGHT, IndustrialTileset[Tile], true, 1.0f, 1.0f, 1.0f, 1.0f };
				}
			}
		}
			
		// interpolate Hero position
		float x = Hero->box.center.x * alpha + Hero->pre_pos.x * (1.0f - alpha);
		float y = Hero->box.center.y * alpha + Hero->pre_pos.y * (1.0f - alpha);
		
		CmdDrawRectangle* rect1 = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_RECTANGLE, CmdDrawRectangle);
		*rect1 = { x - Hero->box.halfW, (ROW_TILE_COUNT * TILE_WIDTH) - (y + Hero->box.halfH), 	// TODO: fix the upside down Tile coordinates! (this is all because of Tileset array layout)
					Hero->box.halfW * 2.0f, Hero->box.halfH * 2.0f, 
					IndustrialTileset[clips[Hero->anim.currentClipID].startFrame + Hero->anim.currentFrame], 
					Hero->faceRight,
					Hero->r, Hero->g, Hero->b, 1.0f };
					
		
		////////////////////////////////////////
		// FINALLY UI ELEMENTS
		////////////////////////////////////////
		// draw tileset
		float tile_x = 0.0f;
		float tile_y = 0.0f;
		float max_height = 0.0f;
		for(size_t i = 0; i < 359; i++)
		{
			CmdDrawUI* tile_rect = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_UI, CmdDrawUI);
			*tile_rect = { tile_x, tile_y, (float)IndustrialTileset[i].w, (float)IndustrialTileset[i].h, IndustrialTileset[360], 0.62f, 0.125f, 0.94f, 1.0f };
			
			CmdDrawUI* tile_frame = CMD_PUSH(&GameState->CommandBufferArena, CMD_DRAW_UI, CmdDrawUI);
			*tile_frame = { tile_x, tile_y, (float)IndustrialTileset[i].w, (float)IndustrialTileset[i].h, IndustrialTileset[i], 1.0f, 1.0f, 1.0f, 1.0f };

			tile_x += IndustrialTileset[i].w;
			if(IndustrialTileset[i].h > max_height)
			{
				max_height = IndustrialTileset[i].h;
			}
			if(i % 10 == 0 && i > 9)
			{
				tile_y += max_height;
				tile_x = 0.0f;
				max_height = 0.0f;
			}
		}
		
		if(InputResults.mouse_pressed)
		{ 
			InputResults.mouse_pressed = false; // TODO : this is a hack!!
			
			CmdMouseClick* mouse_click = CMD_PUSH(&GameState->CommandBufferArena, CMD_MOUSE_CLICK, CmdMouseClick);
			*mouse_click = { InputResults.mouse_pos.x, InputResults.mouse_pos.y, camera_x, camera_y, 30.0f };
		}
		
		//SDL_Log("Command Buffer Arena pushed to offset %d\n", GameState->CommandBufferArena.Offset);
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
