#include "physics.h"

#include <math.h>
#include <stddef.h>

static const float physicsEps = 0.0001f;
static const float physicsProbe = 0.05f;
static const float physicsPiece = 0.5f;
static const int physicsSweepSteps = 16;

static int ClearAt(float x, float y, float z, PhysicsSolidFn solid, void *user)
{
    return !PhysicsOverlaps(x, y, z, solid, user);
}

static int Supported(float x, float y, float z, PhysicsSolidFn solid, void *user)
{
    return PhysicsOverlaps(x, y - physicsProbe, z, solid, user);
}

int PhysicsOverlaps(float x, float y, float z, PhysicsSolidFn solid, void *user)
{
    float half = PHYSICS_WIDTH*0.5f;
    float minX = x - half;
    float maxX = x + half;
    float minY = y;
    float maxY = y + PHYSICS_HEIGHT;
    float minZ = z - half;
    float maxZ = z + half;
    int x0 = (int)floorf(minX + physicsEps);
    int x1 = (int)floorf(maxX - physicsEps);
    int y0 = (int)floorf(minY + physicsEps);
    int y1 = (int)floorf(maxY - physicsEps);
    int z0 = (int)floorf(minZ + physicsEps);
    int z1 = (int)floorf(maxZ - physicsEps);
    int bx = 0;
    int by = 0;
    int bz = 0;

    if (solid == NULL) return 0;
    for (bx = x0; bx <= x1; bx++)
    {
        for (by = y0; by <= y1; by++)
        {
            for (bz = z0; bz <= z1; bz++)
            {
                if (solid(bx, by, bz, user)) return 1;
            }
        }
    }
    return 0;
}

// Fraction of delta that stays out of solid blocks. Steps are shorter than
// a full cube so a fast fall cannot skip a one-block floor.
static float SweepAxis(float x, float y, float z, int axis, float delta, PhysicsSolidFn solid, void *user)
{
    float sign = 1.0f;
    float remain = 0.0f;
    float traveled = 0.0f;
    float cx = x;
    float cy = y;
    float cz = z;

    if (delta == 0.0f) return 0.0f;
    if (delta < 0.0f) sign = -1.0f;
    remain = fabsf(delta);

    while (remain > physicsEps)
    {
        float piece = remain;
        float nx = cx;
        float ny = cy;
        float nz = cz;
        int i = 0;
        float lo = 0.0f;
        float hi = 1.0f;

        if (piece > physicsPiece) piece = physicsPiece;
        if (axis == 0) nx = cx + sign*piece;
        else if (axis == 1) ny = cy + sign*piece;
        else nz = cz + sign*piece;

        if (ClearAt(nx, ny, nz, solid, user))
        {
            cx = nx;
            cy = ny;
            cz = nz;
            traveled += piece;
            remain -= piece;
            continue;
        }

        for (i = 0; i < physicsSweepSteps; i++)
        {
            float mid = (lo + hi)*0.5f;

            nx = cx;
            ny = cy;
            nz = cz;
            if (axis == 0) nx = cx + sign*piece*mid;
            else if (axis == 1) ny = cy + sign*piece*mid;
            else nz = cz + sign*piece*mid;
            if (ClearAt(nx, ny, nz, solid, user)) lo = mid;
            else hi = mid;
        }

        traveled += piece*lo;
        remain = 0.0f;
    }

    return traveled/fabsf(delta);
}

static void PlaceAxis(PhysicsBody *body, int axis, float delta, float scale)
{
    if (axis == 0) body->x += delta*scale;
    else if (axis == 1) body->y += delta*scale;
    else body->z += delta*scale;
}

static int TryStep(PhysicsBody *body, int axis, float delta, float blocked, PhysicsSolidFn solid, void *user)
{
    float baseY = body->y;
    float startX = body->x;
    float startZ = body->z;
    float up = 0.0f;
    float raised = 0.0f;
    float retry = 0.0f;
    float nx = startX;
    float nz = startZ;
    float drop = 0.0f;
    float down = 0.0f;
    float landed = 0.0f;

    up = SweepAxis(startX, baseY, startZ, 1, PHYSICS_STEP_HEIGHT, solid, user);
    if (up <= 0.0f) return 0;
    raised = baseY + PHYSICS_STEP_HEIGHT*up;
    if (axis == 0) retry = SweepAxis(startX, raised, startZ, 0, delta, solid, user);
    else retry = SweepAxis(startX, raised, startZ, 2, delta, solid, user);
    if (retry <= blocked + 0.001f) return 0;

    if (axis == 0) nx = startX + delta*retry;
    else nz = startZ + delta*retry;

    drop = raised - baseY;
    down = SweepAxis(nx, raised, nz, 1, -drop, solid, user);
    landed = raised - drop*down;
    if (landed <= baseY + physicsEps) return 0;
    if ((landed - baseY) > (PHYSICS_STEP_HEIGHT + physicsEps)) return 0;
    if (!ClearAt(nx, landed, nz, solid, user)) return 0;

    body->x = nx;
    body->y = landed;
    body->z = nz;
    body->onGround = 1;
    return 1;
}

static void MoveVertical(PhysicsBody *body, PhysicsSolidFn solid, void *user)
{
    float scale = 0.0f;

    if (body->vy == 0.0f)
    {
        body->onGround = Supported(body->x, body->y, body->z, solid, user);
        return;
    }

    scale = SweepAxis(body->x, body->y, body->z, 1, body->vy, solid, user);
    PlaceAxis(body, 1, body->vy, scale);
    if (scale < 1.0f)
    {
        if (body->vy < 0.0f) body->onGround = 1;
        else body->onGround = 0;
        body->vy = 0.0f;
        return;
    }

    body->onGround = 0;
}

static void MoveHorizontal(PhysicsBody *body, int axis, int sneak, PhysicsSolidFn solid, void *user)
{
    float delta = (axis == 0) ? body->vx : body->vz;
    float destX = body->x;
    float destZ = body->z;
    float scale = 0.0f;

    if (delta == 0.0f) return;
    if (axis == 0) destX = body->x + delta;
    else destZ = body->z + delta;

    // Sneaking stops at the last ground instead of walking off a ledge.
    if (sneak && body->onGround && ClearAt(destX, body->y, destZ, solid, user) &&
        !Supported(destX, body->y, destZ, solid, user))
    {
        if (axis == 0) body->vx = 0.0f;
        else body->vz = 0.0f;
        return;
    }

    scale = SweepAxis(body->x, body->y, body->z, axis, delta, solid, user);
    if (scale >= 1.0f)
    {
        PlaceAxis(body, axis, delta, 1.0f);
        return;
    }

    if (body->onGround && !sneak && TryStep(body, axis, delta, scale, solid, user)) return;

    PlaceAxis(body, axis, delta, scale);
    if (axis == 0) body->vx = 0.0f;
    else body->vz = 0.0f;
}

void PhysicsMove(PhysicsBody *body, int sneak, PhysicsSolidFn solid, void *user)
{
    if (body == NULL) return;
    MoveVertical(body, solid, user);
    MoveHorizontal(body, 0, sneak, solid, user);
    MoveHorizontal(body, 1, sneak, solid, user);
    body->onGround = Supported(body->x, body->y, body->z, solid, user);
}

static void ZeroSmall(float *value)
{
    if (value == NULL) return;
    if (fabsf(*value) < PHYSICS_MIN_VELOCITY) *value = 0.0f;
}

void PhysicsStep(PhysicsBody *body, float wishX, float wishZ, int sprint, int sneak, int jump,
    PhysicsSolidFn solid, void *user)
{
    int grounded = 0;
    float accel = 0.0f;
    float friction = 0.0f;

    if (body == NULL) return;
    grounded = body->onGround;
    if (sneak) sprint = 0;

    if (grounded)
    {
        accel = PHYSICS_WALK_ACCEL;
        if (sprint) accel *= PHYSICS_SPRINT_SCALE;
        if (sneak) accel *= PHYSICS_SNEAK_SCALE;
        body->vx += wishX*accel;
        body->vz += wishZ*accel;
    }

    if (jump && grounded)
    {
        body->vy = PHYSICS_JUMP;
        body->onGround = 0;
    }

    PhysicsMove(body, sneak, solid, user);

    friction = body->onGround ? PHYSICS_GROUND_FRICTION : PHYSICS_AIR_FRICTION;
    body->vx *= friction;
    body->vz *= friction;
    body->vy = PHYSICS_VERTICAL_DRAG*(body->vy - PHYSICS_GRAVITY);
    ZeroSmall(&body->vx);
    ZeroSmall(&body->vy);
    ZeroSmall(&body->vz);
}
