#ifndef PHYSICS_H
#define PHYSICS_H

// One 20 Hz step of body motion. Position is the center of the feet.
// Velocity is blocks per tick, and it is the distance moved that tick.
// wishX and wishZ are a horizontal input whose length is at most 1.
// The numbers are the Java Edition parity values in docs/parity/PHYSICS.md.

#define PHYSICS_WIDTH 0.6f
#define PHYSICS_HEIGHT 1.8f
#define PHYSICS_EYE 1.62f
#define PHYSICS_WALK_ACCEL 0.098f
#define PHYSICS_SPRINT_SCALE 1.3f
#define PHYSICS_SNEAK_SCALE 0.3f
#define PHYSICS_GROUND_FRICTION 0.546f
#define PHYSICS_AIR_FRICTION 0.91f
#define PHYSICS_GRAVITY 0.08f
#define PHYSICS_VERTICAL_DRAG 0.98f
#define PHYSICS_JUMP 0.42f
#define PHYSICS_STEP_HEIGHT 0.6f
#define PHYSICS_MIN_VELOCITY 0.003f

typedef struct PhysicsBody
{
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    int onGround;
} PhysicsBody;

// Returns 1 when the block at these coordinates is solid.
typedef int (*PhysicsSolidFn)(int blockX, int blockY, int blockZ, void *user);

int PhysicsOverlaps(float x, float y, float z, PhysicsSolidFn solid, void *user);
void PhysicsMove(PhysicsBody *body, int sneak, PhysicsSolidFn solid, void *user);
void PhysicsStep(PhysicsBody *body, float wishX, float wishZ, int sprint, int sneak, int jump,
    PhysicsSolidFn solid, void *user);

#endif
