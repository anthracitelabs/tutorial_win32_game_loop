#if !defined(GAME_H)
#define GAME_H

#include "game_platform.h"
#include "game_animation.h"


//#define WORLD_ARENA_SIZE	7320
//#define COMMAND_BUFFER_ARENA_SIZE	6996
#define WORLD_GRAPHICS_MEMORY_ARENA_SIZE	100000
#define UI_GRAPHICS_MEMORY_ARENA_SIZE	144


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
	
	size_t FRAME;
	float frameTimeTracker;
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

uint32_t MaxEnemies = 2;
enemy_entity *Enemies;

// TODO: not relieable due to alignment issue
size_t WorldArenaSize()
{
	return (sizeof(hero_entity) + MaxEnemies * sizeof(enemy_entity) + sizeof(camera) + sizeof(png_contents) + 8 * sizeof(frame));
}

size_t CommandBufferArenaSize()
{
	/*
	1 CmdDrawRectangle Hero
	136 CmdDrawRectangle Tiles
	1 CmdCamera
	1 CmdClear
	*/
	size_t CmdDrawRectangle_count = 1000;
	size_t CmdCamera_count = 1;
	size_t CmdClear_count = 1;
	
	return (
		(CmdDrawRectangle_count + CmdCamera_count + CmdClear_count) * sizeof(CmdHeader) + CmdDrawRectangle_count * 4 + // alignment!!!!
		(CmdDrawRectangle_count * sizeof(CmdDrawRectangle)) + 
		(CmdCamera_count * sizeof(CmdCamera)) + 
		(CmdClear_count * sizeof(CmdClear))
		);
}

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
	frame *Frames;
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
