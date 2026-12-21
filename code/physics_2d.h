#if !defined(PHYSICS_2D_H)
#define PHYSICS_2D_H


// Small epsilon keeps the AABB from falsely overlapping adjacent rows/columns
#define EPS 0.001f

/*
Resolving Collisions in a strict 4 phase dependency order, 
per fixed timestep delta time, 
moving from unyielding world geometry down to reactive dynamics

## The 4-Phase Tick Pipeline

1. Kinesthetics & Platforms : Moving platforms, crushers, doors -> Compute delta = next_pos - pos. Before moving, carry any dynamic entity standing on top (or clinging to a side) by delta, resolving carried entities against static world geometry so they don't get dragged through walls. Move platform, then push any entity it now overlaps; if a pushed entity hits static geometry and cannot move further, flag a crush event.

2. Dynamic Integration & World : Player, enemies, pushable crates -> Apply gravity and input forces to velocity. Move and resolve X against static world/tilemap, then move and resolve Y against static world/tilemap (and one-way platforms). Run a 1-pixel downward CheckGrounded probe after Y resolution so on_ground stays stable when vy == 0.

3. Dynamic vs. Dynamic : Crates, actors, pushables -> Resolve overlaps using inverse mass weights (inv_mass_a / (inv_mass_a + inv_mass_b)). Run 2 to 4 solver iterations so stacked crates or pushed blocks propagate forces cleanly, clamping every iteration against static geometry so entities never shove each other out of bounds.

4. Triggers & Sensors : Projectiles, pickups, hitboxes -> Query final positions for overlaps. Fire damage, pickup, or stomp callbacks without altering positions.

• Classify by inverse mass (inv_mass):
	• inv_mass == 0.0f + zero velocity = Static (tilemap, walls).
	• inv_mass == 0.0f + scripted velocity = Kinematic (moving platforms, crushers).
	• inv_mass > 0.0f = Dynamic (player, enemies, crates).
• Axis-separate carrying and pushing: In Phase 1, move platforms along X, carry/push riders along X, and clamp riders against static X; then repeat for Y. This prevents diagonal platform motion from snagging riders on floor seams.
• Keep ResolveWorld idempotent: Make your static world resolver a pure helper function (resolve_static_x(&ent, world) / resolve_static_y(&ent, world)) so Phase 1 (platform carry/push), Phase 2 (free movement), and Phase 3 (dynamic depenetration) can all call it safely. (Idempotent means an operation produces the exact same result whether you run it once or multiple times in a row on the same input. In math/programming terms: f(f(x)) = f(x).)

*/

#endif
