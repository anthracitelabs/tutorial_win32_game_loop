## Numerical Integration

### Explicit Euler

The system gains energy at each iteration in this method. So it is not stable.

x<sub>n+1</sub> = x<sub>n</sub> + V<sub>n</sub> $\Delta t$

V<sub>n+1</sub> = V<sub>n</sub> + a $\Delta t$

~~~~ C
v2 pos, vel, acc;
float sum_forces = 10.0f;
float mass = 2.0f;

void update(float dt)
{
  float acc = sum_forces / mass;
  pos += vel dt;
  vel += acc dt;
}
~~~~

### Semi-Implicit Euler

To increase the accuracy and make the system stable 

V<sub>n+1</sub> = V<sub>n</sub> + a $\Delta t$

x<sub>n+1</sub> = x<sub>n</sub> + V<sub>n+1</sub> $\Delta t$

~~~~ C
v2 pos, vel, acc;
float sum_forces = 10.0f;
float mass = 2.0f;

void update(float dt)
{
  float acc = sum_forces / mass;
  vel += acc * dt;
  pos += vel * dt;
}
~~~~

Basic test in live javascript environment [Live Editor](https://editor.p5js.org)

~~~~ js
const SCREEN_WIDTH = window.innerWidth;
const SCREEN_HEIGHT = window.innerHeight;

let Force_x = 100.0;
let Force_y = 300.0;

class Point {
  constructor(x, y, vel_x, vel_y, mass) {
    this.x = x;
    this.y = y;
    this.vel_x = vel_x;
    this.vel_y = vel_y;
    this.mass = mass;
  }
  
  update(dt) {
    let acc_x = Force_x / this.mass;
    let acc_y = Force_y / this.mass;

    // Semi-Implicit Euler update velocity first, then position
    this.vel_x += acc_x * dt;
    this.vel_y += acc_y * dt;
    
    this.x += this.vel_x * dt;
    this.y += this.vel_y * dt;
  }
  constrain()
  {
    // Bounce off the walls by flipping velocity
    if(this.x < 0) {
      this.x = 0;
      this.vel_x *= -1;
    } else if(this.x > SCREEN_WIDTH) {
        this.x = SCREEN_WIDTH;
        this.vel_x *= -1;
    } else if(this.y < 0) {
      this.y = 0;
      this.vel_y *= -1;
    } else if(this.y > SCREEN_HEIGHT) {
        this.y = SCREEN_HEIGHT;
        this.vel_y *= -1;
    }
  }
  
  render() {
    noStroke();
    fill("white");
    circle(this.x, this.y, 20);
  }
}

let points = [
  new Point(350, 300, 0, 50, 1.0),
  new Point(450, 300, 0, 50, 1.0)
];

function setup() {
  canvas = createCanvas(SCREEN_WIDTH, SCREEN_HEIGHT);
}

function draw() {  
  let dt = deltaTime / 1000;
  for (let point of points) {
    point.update(dt);
  }

  for (let point of points) {
    point.constrain();
  }
  
  // Render all points and sticks
  background('black');
   for (let point of points) {
    point.render();
  }
}
~~~~


### Position Verlet 

<b>Choose Position Verlet when solving many distance constraints iteratively (like chains or cloth), where nudging positions directly keeps constraints simple and stable.</b>

Instead of storing position and velocity, Verlet integration stores current position and old position.

Verlet integration excels when there are several points connected and constrained to each other (movement of one particle depends on the movement of the other).

It provides numerical stability and time reversibility.

x<sub>n+1</sub> = x<sub>n</sub> + (x<sub>n</sub> - x<sub>n-1</sub>) + a $\Delta t$<sup>2</sup>

Basic test in live javascript environment [Live Editor](https://editor.p5js.org)

~~~~ js
const SCREEN_WIDTH = window.innerWidth;
const SCREEN_HEIGHT = window.innerHeight;

let Force_x = 100.0;
let Force_y = 300.0;

class Point {
  constructor(x, y, mass) {
    this.x = x;
    this.y = y;
    this.old_x = x;
    this.old_y = y;
    this.mass = mass;
  }
  
  update(dt) {
    // Verlet integration
    let vel_x = (this.x - this.old_x);
    let vel_y = (this.y - this.old_y);

    this.old_x = this.x;
    this.old_y = this.y;

    let acc_x = Force_x / this.mass;
    let acc_y = Force_y / this.mass;

    this.x += vel_x + acc_x * dt * dt;
    this.y += vel_y + acc_y * dt * dt;
  }
  constrain()
  {
    // Bounce off the walls 
    let vel_x = this.x - this.old_x;
    let vel_y = this.y - this.old_y;
    
    if(this.x < 0) {
      this.x = 0;
      this.old_x = this.x + vel_x;  // HACK to keep old position logic rolling
    } else if(this.x > SCREEN_WIDTH) {
        this.x = SCREEN_WIDTH;
        this.old_x = this.x + vel_x;
    } else if(this.y < 0) {
      this.y = 0;
      this.old_y = this.y + vel_y;
    } else if(this.y > SCREEN_HEIGHT) {
        this.y = SCREEN_HEIGHT;
        this.old_y = this.y + vel_y;
    }
  }
  
  render() {
    noStroke();
    fill("white");
    circle(this.x, this.y, 20);
  }
}

let points = [
  new Point(350, 300, 1.0),
  new Point(450, 300, 1.0)
];

function setup() {
  canvas = createCanvas(SCREEN_WIDTH, SCREEN_HEIGHT);
}

function draw() {  
  let dt = deltaTime / 1000;
  for (let point of points) {
    point.update(dt);
  }

  for (let point of points) {
    point.constrain();
  }
  
  // Render all points and sticks
  background('black');
   for (let point of points) {
    point.render();
  }
}
~~~~

### Simplified Velocity Verlet

Simplified Velocity Verlet updates position and velocity in a symmetric kick–drift–kick cycle, giving second-order accuracy and better energy stability than basic Euler integration.

<b>Choose Velocity Verlet when gameplay logic reads or modifies velocity directly—such as variable jump cutoffs, dash impulses, air drag, or sliding collision responses.</b>
  
For a fixed time step dt:

1. Half-step velocity (kick):
>    V<sub>half</sub> = V + 1/2 a dt
2. Update position (drift):
>    x<sub>new</sub> = x + V<sub>half</sub> dt
3. Update acceleration: compute a<sub>new</sub> from current forces/state (if force is constant over the step, a<sub>new</sub> = a).
4. Finish velocity (kick):
>    V<sub>new</sub> = V<sub>half</sub> + 1/2 a<sub>new</sub> dt

<i>(Note: When acceleration is constant over dt, this reduces to the two equations below)</i>

>      x<sub>new</sub> = x + V dt + 1/2 a dt<sup>2</sup>

>      V<sub>new</sub> = V + a dt


~~~~ C
struct Body {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float ax = 0.0f;
    float ay = 0.0f;
};

void compute_acceleration(Body& b) {
    // Example: constant gravity downward (-Y or +Y depending on coordinate system)
    b.ax = 0.0f;
    b.ay = -980.0f;
}

void step_velocity_verlet(Body& b, float dt) {
    // 1. Half-kick
    float vx_half = b.vx + 0.5f * b.ax * dt;
    float vy_half = b.vy + 0.5f * b.ay * dt;

    // 2. Drift
    b.x += vx_half * dt;
    b.y += vy_half * dt;

    // 3. Recompute acceleration at new state
    compute_acceleration(b);

    // 4. Second half-kick
    b.vx = vx_half + 0.5f * b.ax * dt;
    b.vy = vy_half + 0.5f * b.ay * dt;
}
~~~~

