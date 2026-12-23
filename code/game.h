#if !defined(GAME_H)
#define GAME_H

#include "game_platform.h"
#include "game_animation.h"

#define WORLD_ARENA_SIZE	1000000
#define COMMAND_BUFFER_ARENA_SIZE	1000000
#define WORLD_GRAPHICS_MEMORY_ARENA_SIZE	1000000
#define UI_GRAPHICS_MEMORY_ARENA_SIZE	1000000


struct AABB {
	v2 center;	// Center position (world units)
	float halfW, halfH;	//Half extent
};

struct hero_entity
{
	AABB box;
	v2 pre_pos;
	
	bool faceRight;
	
	int Health;
	float r, g, b;

	v2 V;              // Velocity
	bool onGround;  // Set by your tilemap/collision solver

	Animator anim;
	bool isHurt;
	bool isAttacking;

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

struct InputsForTick
{
	v2 move_dir;
	v2 camera_move_dir;
	v2 mouse_pos;
	v2 mouse_pre_pos;
	bool jumpPressed;
	bool jumpHeld;
	float mouse_wheel;
	v2 click_coord;
	bool mouse_down;	// TODO: not implemented yet!
	bool mouse_pressed; // TODO: not implemented yet!
};

InputsForTick InputResults;

float ui_r, ui_g, ui_b;

uint32_t MaxEnemies = 2;
enemy_entity *Enemies;

struct game_state
{
	// Memory sub-management
	memory_arena WorldArena;
	memory_arena CommandBufferArena;
	memory_arena WorldGraphicsMemoryArena;
	memory_arena UIGraphicsMemoryArena;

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

	png_contents *Image;
};

/*
* Select Animation (PlayAnimation) (read final entity flags and velocities to pick the clip)
*/
void UpdatePlayerAnimation(hero_entity* player) {
    // 1. Highest priority: locked action states
    if (player->isHurt) {
        PlayAnimation(&player->anim, ANIM_HURT);
        if (player->anim.finished) {
            player->isHurt = false;
        }
        return;
    }

    if (player->isAttacking) {
        PlayAnimation(&player->anim, ANIM_ATTACK);
        if (player->anim.finished) {
            player->isAttacking = false;
        }
        return;
    }

    // 2. Airborne states (using post-collision velocity & grounded flag)
    if (!player->onGround) {
        if (player->V.y > 0.0f) {
            PlayAnimation(&player->anim, ANIM_JUMP_RISE);
        } else {
            PlayAnimation(&player->anim, ANIM_JUMP_FALL);
        }
        return;
    }

    // 3. Grounded locomotion
    if (fabsf(player->V.x) > 10.0f) {
        PlayAnimation(&player->anim, ANIM_RUN);
    } else {
        PlayAnimation(&player->anim, ANIM_IDLE);
    }
}

#endif
