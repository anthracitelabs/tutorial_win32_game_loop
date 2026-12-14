## Handling Animation

Run your entity update in this exact sequence:
1. Read Input (capture jump, attack, horizontal movement)
2. Integrate Physics & Move (apply gravity, velocity, coyote time, jump buffer)
3. Resolve Collisions (tilemap AABBs, moving platforms — sets final isGrounded and clamped vel)
4. Select Animation (PlayAnimation) (read final entity flags and velocities to pick the clip)
5. Advance Frame Timer (UpdateAnimator) (increment timer by dt and step currentFrame)
6. Render (draw quad using clip.startFrame + anim.currentFrame

Keep gameplay code focused on setting state flags (isAttacking, isHurt, vel, isGrounded), and let one function decide which animation plays:

<b>Evaluating States (Priority Order)</b>

Evaluate animation states at the end of your physics/movement update using a strict priority hierarchy so states don't fight each other:
1. Action / Locked States (Highest priority — e.g., Hurt, Attack, Dash)
	> Stay in this state until anim->finished == true.
2. Airborne States (e.g., Rising vs. Falling)
	> Checked via !entity->isGrounded and vertical velocity vel.y.
3. Grounded Locomotion (Lowest priority — e.g., Run vs. Idle)
	> Checked via horizontal speed fabsf(vel.x) > threshold

### Handling Edge-Case Restarts (forceRestart = true)

Most transitions rely on PlayAnimation(&player->anim, clipID) with forceRestart = false so the clip isn't reset every tick. Only pass forceRestart = true on instantaneous triggers when you want an active clip to restart from frame 0:

* Double-jumping while already in ANIM_JUMP_RISE.
* Taking damage again while already playing ANIM_HURT.
* Combo attacks that re-trigger the same slash animation.

> Tip: Store frameDuration per individual frame instead of per clip if you need variable timing (e.g., holding an attack anticipation frame longer).

~~~~ C
// Static asset data (stored once in your asset arena)
struct AnimationClip {
    int startFrame;      // Index into your sprite sheet UV array
    int frameCount;      // Number of frames in this clip
    float frameDuration; // Seconds per frame (e.g., 1.0f / 12.0f for 12 FPS)
    bool loop;           // True for Walk/Idle, false for Jump/Attack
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
* Select Animation (PlayAnimation) (read final entity flags and velocities to pick the clip)
*/
void UpdatePlayerAnimation(Player* player) {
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
    if (!player->isGrounded) {
        if (player->vel.y > 0.0f) {
            PlayAnimation(&player->anim, ANIM_JUMP_RISE);
        } else {
            PlayAnimation(&player->anim, ANIM_JUMP_FALL);
        }
        return;
    }

    // 3. Grounded locomotion
    if (fabsf(player->vel.x) > 10.0f) {
        PlayAnimation(&player->anim, ANIM_RUN);
    } else {
        PlayAnimation(&player->anim, ANIM_IDLE);
    }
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

void FixedUpdate(GameState* state, float dt) {
    ProcessPlayerInput(&state->player);
    MoveAndCollidePlayer(&state->player, &state->tilemap, dt);

    UpdatePlayerAnimation(&state->player); // Select Animation (read final entity flags and velocities to pick the clip)
    UpdateAnimator(&state->player.anim, state->clips, dt); // Advance Frame Timer (increment timer by dt and step currentFrame)
}
~~~~


