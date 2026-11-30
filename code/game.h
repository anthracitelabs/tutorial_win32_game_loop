#if !defined(GAME_H)
#define GAME_H

#include "game_platform.h"
#include "game_math.h"

struct game_button_state	// CONTROLLER BUTTON STATES
{
	int32 HalfTransitionCount;
	bool EndedDown;
};

struct game_controller_input	// SINGLE GAME CONTROLLER
{
	bool IsAnalog = false; 
	bool IsConnected = false;

	// Analog Part
	float StickAverageX;
	float StickAverageY;
    
	union
	{
		game_button_state Buttons[10];
		struct	
		{
			// Digital Part
			game_button_state MoveUp;
			game_button_state MoveDown;
			game_button_state MoveLeft;
			game_button_state MoveRight;
			game_button_state Button_A;
			game_button_state Button_B;
			game_button_state Button_X;
			game_button_state Button_Y;
			game_button_state LeftShoulder;
			game_button_state RightShoulder;
		};
	};
};

struct game_input	// ALL CONTROLLERS STORED IN A STRUCT
{
	game_controller_input Controllers[2]; // 4 game controllers and a keyboard
	
	v2 Mouse;
	game_button_state MouseButtons[3];
};

/*
 * (Rising Edge + Sub-Frame Taps): Returns true if the button was pressed at least once during the frame, even if the player released it before the frame ended.
 * HalfTransitionCount > 1: Guarantees at least one full press occurred during the frame, even if the button ended up (EndedDown == false).
 * HalfTransitionCount == 1 && State.EndedDown: Catches a standard press where the button started up and ended down.
 */
inline bool WasPressed(game_button_state State) {
    bool Result = ((State.HalfTransitionCount > 1) ||
                     ((State.HalfTransitionCount == 1) && (State.EndedDown)));
    return Result;
}

inline void ResetButton(game_button_state* State)
{
	State->HalfTransitionCount = 0;
	State->EndedDown = false;
}

/*
 * (Falling Edge + Sub-Frame Releases): Returns true if the button was released at least once during the frame, even if it was pressed and released within that same frame.
 */
inline bool WasReleased(game_button_state State) {
    bool Result = ((State.HalfTransitionCount > 1) ||
                     ((State.HalfTransitionCount == 1) && (!State.EndedDown)));
    return Result;
}

/*
 * (Currently Held): Returns true if the button is physically held down at the end of the frame. Use this for continuous actions like movement, holding up a shield, or firing an automatic weapon.
 */
inline bool IsDown(game_button_state State) {
    return State.EndedDown;
}

/*
 * (Held Without Transition): Returns true if the button is down and did not change state this frame (i.e., it was already down from the previous frame). 
 * Useful if you need to separate the initial press frame from sustained holding.
 */
inline bool IsHeld(game_button_state State) {
    return (State.EndedDown && (State.HalfTransitionCount == 0));
}

struct game_state
{
    // Memory sub-management
    memory_arena WorldArena;
	memory_arena CommandBufferArena;
	
    float dt;

    // Camera and spatial tracking
    //world_position CameraP;

    // Entity management
    uint32 EntityCount;
    //sim_entity Entities[256]; // Array of active entities (Player, Enemies, Projectiles)

    // Specific entity indices for quick access
    uint32 CameraFollowingEntityIndex;

    // Asset management pointers
    //loaded_bitmap Background;
    //loaded_bitmap HeroBitmap[4]; // For directional animations
    
    // Any other global game settings or flags
    float TimeSinceStart;
};

struct AABB {
	float x, y;	// Center position (world units)
	float halfW, halfH;	//Half extent
};

struct hero_entity
{
	AABB box;
	v2 pos;
	v2 pre_pos;

	int Health;
	float r, g, b;

    v2 dP;              // Velocity
    bool onGround;  // Set by your tilemap/collision solver
    float JumpBufferTimer;
    float CoyoteTimer;
};

struct enemy_entity
{
	v2 pos;
	v2 velocity;
	v2 acceleration;
	int Health;
};

struct camera
{
	v3 pre_pos;
	v3 pos;
};

hero_entity *Hero;
camera *Camera;
v2 mouse_pos;
v2 mouse_pre_pos;

float ui_r, ui_g, ui_b;

uint32_t MaxEnemies = 256;
enemy_entity *Enemies;

struct JumpConfig {
    float maxJumpHeight = 6.0f;       // Desired apex height in tiles/units
    float timeToApex    = 0.32f;      // Shorter = snappier rise
    float fallMultiplier = 5.2f;      // Higher = faster, heavier drop
    float jumpCutMultiplier = 0.4f;   // Scales upward velocity on early release
    float maxFallSpeed  = 25.0f;      // Terminal velocity cap
    float coyoteTime    = 0.10f;      // Grace period after leaving a ledge (sec)
    float jumpBufferTime = 0.10f;     // Grace period before hitting ground (sec)
};

struct PlayerPhysics {
    float vy = 0.0f;
    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    bool isJumping = false;
};

PlayerPhysics p;
JumpConfig cfg;

#endif
