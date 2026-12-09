#if !defined(GAME_H)
#define GAME_H

#include "game_platform.h"



struct AABB {
	v2 center;	// Center position (world units)
	float halfW, halfH;	//Half extent
};

struct hero_entity
{
	AABB box;
	v2 pre_pos;

	int Health;
	float r, g, b;

    v2 V;              // Velocity
    bool onGround;  // Set by your tilemap/collision solver
    
	float jumpHeight;          // h (positive magnitude, e.g., 112.0f pixels)
	float distanceToPeak;      // x_h (e.g., 4.0 tiles)
    float distanceFromPeak;    // x_fall (e.g., 2.5 tiles - shorter = faster fall)
    float moveSpeed;           // v_x
    float timeToPeak;          // t_h (e.g., 0.35f seconds)
    float timeToFall;          // t_fall (e.g., 0.22f seconds - shorter = snappier fall)
    float maxFallSpeed;        // Terminal velocity cap (e.g., 900.0f px/s)
	float apexThreshold;
    float apexGravityMultiplier;
	
	float coyoteTimer;
	float coyoteTimerDuration;
	float jumpBufferTimer;
	float jumpBufferTimerDuration;
	
	float horizontalAcceleration;
    float horizontalDeceleration; 
	
	float initialJumpVelocity;
    float ascentGravity;
    float descentGravity;
    float earlyReleaseGravity;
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

struct game_state
{
    // Memory sub-management
    memory_arena WorldArena;
	memory_arena CommandBufferArena;
	memory_arena GraphicsMemoryArena;
	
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

#endif
