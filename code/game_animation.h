#if !defined(GAME_ANIMATION_H)
#define GAME_ANIMATION_H

typedef enum {
	ANIM_IDLE = 0,
	ANIM_RUN = 1,
	ANIM_JUMP_RISE = 2,
	ANIM_JUMP_FALL = 3,
	ANIM_SQUISH = 4,
	ANIM_HURT = 5,
	ANIM_ATTACK = 6
} Animation;
 
// Static asset data (stored once in your asset arena)
struct AnimationClip {
    int startFrame;      // Index into your sprite sheet UV array
    int frameCount;      // Number of frames in this clip
    float frameDuration; // Seconds per frame (e.g., 1.0f / 12.0f for 12 FPS)
    bool loop;           // True for Walk/Idle, false for Jump/Attack
};

AnimationClip clips[7] = {
		{276, 3, 0.1, true}, // IDLE
		{285, 7, 0.1, true}, // RUN
		{285, 1, 0.1, false}, // JUMP RISE
		{287, 1, 0.1, false}, // JUMP FALL 
		{279, 2, 0.1, false}, // SQUISH
		{276, 2, 0.1, false}, // HURT
		{293, 7, 0.1, false}, // ATTACK
	};

// Dynamic state (stored per entity)
struct Animator {
    int currentClipID;   // Enum or index (e.g., ANIM_IDLE, ANIM_RUN)
    int currentFrame;    // Offset from startFrame (0 to frameCount - 1)
    float timer;         // Accumulated time on the current frame
    bool finished;       // True if non-looping clip reached the end
};

void PlayAnimation(Animator* anim, int newClipID, bool forceRestart = false) {
    if (anim->currentClipID == newClipID && !forceRestart) {
        return;
    }

    anim->currentClipID = newClipID;
    anim->currentFrame = 0;
    anim->timer = 0.0f;
    anim->finished = false;
}


/*
 * Advance Frame Timer (UpdateAnimator) (increment timer by dt and step currentFrame)
 */
void UpdateAnimator(Animator* anim, const AnimationClip* clips, float dt) {
    const AnimationClip& clip = clips[anim->currentClipID];

    if (anim->finished || clip.frameCount <= 1) {
        return;
    }

    anim->timer += dt;

    while (anim->timer >= clip.frameDuration) {
        anim->timer -= clip.frameDuration;
        anim->currentFrame++;

        if (anim->currentFrame >= clip.frameCount) {
            if (clip.loop) {
                anim->currentFrame = 0;
            } else {
                anim->currentFrame = clip.frameCount - 1;
                anim->finished = true;
                anim->timer = 0.0f;
                break;
            }
        }
    }
}

/*void FixedUpdate(GameState* state, float dt) {
    ProcessPlayerInput(&state->player);
    MoveAndCollidePlayer(&state->player, &state->tilemap, dt);

    UpdatePlayerAnimation(&state->player); // Select Animation (read final entity flags and velocities to pick the clip)
    UpdateAnimator(&state->player.anim, state->clips, dt); // Advance Frame Timer (increment timer by dt and step currentFrame)
}*/

#endif
