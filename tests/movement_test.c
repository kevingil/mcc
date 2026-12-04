#include "physics.h"

#include <math.h>
#include <stdio.h>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static int SolidFlat(int x, int y, int z, void *user)
{
    (void)x;
    (void)z;
    (void)user;
    return y == 0;
}

// Floor everywhere, plus a one-block wall starting at block x = 6.
static int SolidWall(int x, int y, int z, void *user)
{
    (void)z;
    (void)user;
    if (y == 0) return 1;
    if ((y == 1) && (x >= 6)) return 1;
    return 0;
}

// Floor only for blocks with x <= 3, so sneaking can reach a ledge.
static int SolidLedge(int x, int y, int z, void *user)
{
    (void)z;
    (void)user;
    return (y == 0) && (x <= 3);
}

static void Reset(PhysicsBody *body, float x, float z)
{
    body->x = x;
    body->y = 1.0f;
    body->z = z;
    body->vx = 0.0f;
    body->vy = 0.0f;
    body->vz = 0.0f;
    body->onGround = 1;
}

static int NearRel(float value, float target, float rel)
{
    return fabsf(value - target) <= fabsf(target)*rel;
}

// Same recurrence as the step: add acceleration, move, then ground friction.
// Used to lock the from-rest distance to the formula rather than to a guess.
static float PredictedDistance(float accel, int ticks)
{
    float velocity = 0.0f;
    float distance = 0.0f;
    int i = 0;

    for (i = 0; i < ticks; i++)
    {
        velocity += accel;
        distance += velocity;
        velocity *= PHYSICS_GROUND_FRICTION;
        if (fabsf(velocity) < PHYSICS_MIN_VELOCITY) velocity = 0.0f;
    }
    return distance;
}

// Six seconds of forward input from rest. The first second is the run-up
// (the steady rate is short of 4.317*5 by about 1.2% over the first 100
// ticks). The next five seconds are the measured distance.
static void RunFlat(int sprint, int sneak, float *fromRest, float *cruising, float *fifthSpeed)
{
    PhysicsBody body;
    float atStart = 0.0f;
    float atOne = 0.0f;
    float atFour = 0.0f;
    float atFive = 0.0f;
    int i = 0;

    Reset(&body, 0.5f, 0.5f);
    atStart = body.x;
    for (i = 0; i < 120; i++)
    {
        if (i == 20) atOne = body.x;
        if (i == 80) atFour = body.x;
        if (i == 100) atFive = body.x;
        PhysicsStep(&body, 1.0f, 0.0f, sprint, sneak, 0, SolidFlat, NULL);
    }
    *fromRest = atFive - atStart;
    *cruising = body.x - atOne;
    *fifthSpeed = (atFive - atFour)/1.0f;
}

static void TestWalk(void)
{
    float fromRest = 0.0f;
    float cruising = 0.0f;
    float fifth = 0.0f;
    float target = 4.317f*5.0f;
    float predicted = PredictedDistance(PHYSICS_WALK_ACCEL, 100);

    RunFlat(0, 0, &fromRest, &cruising, &fifth);
    printf("walk 5s distance %.4f blocks (target %.4f, error %.2f%%)\n",
        (double)cruising, (double)target, (double)(fabsf(cruising - target)/target*100.0f));
    printf("walk from rest %.4f blocks over the first 5s (formula %.4f)\n",
        (double)fromRest, (double)predicted);
    printf("walk fifth-second speed %.4f blocks/s (target 4.317)\n", (double)fifth);
    CHECK(NearRel(cruising, target, 0.01f));
    CHECK(NearRel(fifth, 4.317f, 0.01f));
    CHECK(fabsf(fromRest - predicted) <= 0.02f);
}

static void TestSprint(void)
{
    float fromRest = 0.0f;
    float cruising = 0.0f;
    float fifth = 0.0f;
    float speed = 0.0f;
    float predicted = PredictedDistance(PHYSICS_WALK_ACCEL*PHYSICS_SPRINT_SCALE, 100);

    RunFlat(1, 0, &fromRest, &cruising, &fifth);
    speed = cruising/5.0f;
    printf("sprint 5s distance %.4f blocks, speed %.4f blocks/s (target 5.612, error %.2f%%)\n",
        (double)cruising, (double)speed, (double)(fabsf(speed - 5.612f)/5.612f*100.0f));
    printf("sprint from rest %.4f blocks over the first 5s (formula %.4f)\n",
        (double)fromRest, (double)predicted);
    printf("sprint fifth-second speed %.4f blocks/s (target 5.612)\n", (double)fifth);
    CHECK(NearRel(speed, 5.612f, 0.01f));
    CHECK(NearRel(fifth, 5.612f, 0.01f));
    CHECK(fabsf(fromRest - predicted) <= 0.02f);
}

static void TestSneak(void)
{
    float fromRest = 0.0f;
    float cruising = 0.0f;
    float fifth = 0.0f;
    float speed = 0.0f;
    float predicted = PredictedDistance(PHYSICS_WALK_ACCEL*PHYSICS_SNEAK_SCALE, 100);

    RunFlat(0, 1, &fromRest, &cruising, &fifth);
    speed = cruising/5.0f;
    printf("sneak 5s distance %.4f blocks, speed %.4f blocks/s (target 1.295, error %.2f%%)\n",
        (double)cruising, (double)speed, (double)(fabsf(speed - 1.295f)/1.295f*100.0f));
    printf("sneak from rest %.4f blocks over the first 5s (formula %.4f)\n",
        (double)fromRest, (double)predicted);
    printf("sneak fifth-second speed %.4f blocks/s (target 1.295)\n", (double)fifth);
    CHECK(NearRel(speed, 1.295f, 0.01f));
    CHECK(NearRel(fifth, 1.295f, 0.01f));
    CHECK(fabsf(fromRest - predicted) <= 0.02f);
}

static void TestJump(void)
{
    PhysicsBody body;
    float start = 0.0f;
    float apex = 0.0f;
    int i = 0;

    Reset(&body, 0.5f, 0.5f);
    start = body.y;
    apex = start;
    for (i = 0; i < 40; i++)
    {
        PhysicsStep(&body, 0.0f, 0.0f, 0, 0, (i == 0) ? 1 : 0, SolidFlat, NULL);
        if (body.y > apex) apex = body.y;
    }

    printf("jump apex %.4f blocks (target 1.2522)\n", (double)(apex - start));
    CHECK(fabsf((apex - start) - 1.2522f) <= 0.01f);
}

static void TestWall(void)
{
    PhysicsBody body;
    int i = 0;

    Reset(&body, 2.0f, 0.5f);
    for (i = 0; i < 100; i++)
    {
        PhysicsStep(&body, 1.0f, 0.0f, 0, 0, 0, SolidWall, NULL);
    }

    printf("wall feet y %.4f x %.4f (wall block x >= 6, no step-up)\n",
        (double)body.y, (double)body.x);
    CHECK(body.y < 1.25f);
    CHECK((body.x + PHYSICS_WIDTH*0.5f) < 6.05f);
    CHECK(body.x > 5.0f);
}

static void TestAirFriction(void)
{
    PhysicsBody body;

    Reset(&body, 0.5f, 0.5f);
    body.y = 6.0f;
    body.onGround = 0;
    body.vx = 1.0f;
    PhysicsStep(&body, 0.0f, 0.0f, 0, 0, 0, SolidFlat, NULL);
    printf("air friction vx %.4f (target 0.9100)\n", (double)body.vx);
    CHECK(fabsf(body.vx - PHYSICS_AIR_FRICTION) <= 0.0001f);
}

static void TestSneakLedge(void)
{
    PhysicsBody body;
    int i = 0;

    Reset(&body, 3.2f, 0.5f);
    for (i = 0; i < 100; i++)
    {
        PhysicsStep(&body, 1.0f, 0.0f, 0, 1, 0, SolidLedge, NULL);
    }

    printf("sneak ledge feet y %.4f x %.4f\n", (double)body.y, (double)body.x);
    CHECK(body.x > 3.4f);
    CHECK(body.y > 0.9f);
    CHECK(body.y < 1.25f);
}

int main(void)
{
    TestWalk();
    TestSprint();
    TestSneak();
    TestJump();
    TestWall();
    TestAirFriction();
    TestSneakLedge();

    if (failures == 0)
    {
        printf("movement tests passed\n");
        return 0;
    }

    printf("%d movement checks failed\n", failures);
    return 1;
}
