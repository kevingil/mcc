#include "tick.h"

#include <math.h>
#include <stdio.h>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static void TestTwentyTicks(void)
{
    TickClock clock;
    int i = 0;
    int steps = 0;

    TickClockInit(&clock);
    for (i = 0; i < 20; i++)
    {
        int n = TickClockAdvance(&clock, TICK_SECONDS, NULL);

        CHECK(n == 1);
        steps += n;
    }

    CHECK(steps == 20);
    CHECK(TickClockCount(&clock) == 20);
    CHECK(TickClockSeconds(&clock) == 1.0f);
    printf("simulation time %.3f s after %d ticks\n",
        (double)TickClockSeconds(&clock), TickClockCount(&clock));
}

static void TestCatchUpCap(void)
{
    TickClock clock;
    int steps = 0;

    TickClockInit(&clock);
    steps = TickClockAdvance(&clock, 1.0f, NULL);
    CHECK(steps == TICK_CATCHUP_MAX);
    CHECK(TickClockCount(&clock) == TICK_CATCHUP_MAX);
    CHECK(TickClockPartial(&clock) == 0.0f);
    CHECK(TickClockSeconds(&clock) == (float)TICK_CATCHUP_MAX/(float)TICK_HZ);

    steps = TickClockAdvance(&clock, TICK_SECONDS*0.5f, NULL);
    CHECK(steps == 0);
    CHECK(TickClockCount(&clock) == TICK_CATCHUP_MAX);
    CHECK(TickClockPartial(&clock) > 0.4f);
    CHECK(TickClockPartial(&clock) < 0.6f);
}

static void TestInputSubtick(void)
{
    TickClock clock;
    TickInput input;
    int steps = 0;
    int before = 0;
    float frame = 0.0f;

    TickClockInit(&clock);
    TickInputStore(&input, 0.25f);
    frame = TICK_SECONDS*2.0f + TICK_SECONDS*0.25f;
    before = TickClockCount(&clock);
    steps = TickClockAdvance(&clock, frame, &input);

    CHECK(steps == 2);
    CHECK(TickClockCount(&clock) == before + steps);
    CHECK(TickInputSubtick(&input) == 0.25f);
    CHECK(TickClockPartial(&clock) > 0.2f);
    CHECK(TickClockPartial(&clock) < 0.3f);

    steps = TickClockAdvance(&clock, TICK_SECONDS*0.1f, &input);
    CHECK(steps == 0);
    CHECK(TickClockCount(&clock) == before + 2);
    CHECK(TickInputSubtick(&input) == 0.25f);
}

static int Near(float a, float b)
{
    return fabsf(a - b) < 0.0001f;
}

// Same script at every rate: walk at 5 on x, jump once from the ground
// (speed 8), then the shared gravity, move, and damping. Numbers match
// the current player step. No window and no world.
static void StepScript(TickBody *body, int *onGround)
{
    body->vx = 5.0f;
    body->vz = 0.0f;
    if (*onGround)
    {
        body->vy = 8.0f;
        *onGround = 0;
    }
    TickBodyGravity(body, 20.0f, 50.0f);
    TickBodyMove(body);
    TickBodyDamp(body, 0.1f);
}

static void RunRate(float fps, int frames, int *ticks, TickBody *body)
{
    TickClock clock;
    TickInput input;
    int frame = 0;
    int onGround = 1;

    TickClockInit(&clock);
    TickInputStore(&input, 0.0f);
    body->x = 0.0f;
    body->y = 2.0f;
    body->z = 0.0f;
    body->vx = 0.0f;
    body->vy = 0.0f;
    body->vz = 0.0f;
    *ticks = 0;

    for (frame = 0; frame < frames; frame++)
    {
        int steps = TickClockAdvance(&clock, 1.0f/fps, &input);
        int step = 0;

        for (step = 0; step < steps; step++) StepScript(body, &onGround);
        *ticks += steps;
    }
}

static void TestFrameRates(void)
{
    TickBody at30;
    TickBody at60;
    TickBody at144;
    int ticks30 = 0;
    int ticks60 = 0;
    int ticks144 = 0;

    RunRate(30.0f, 30, &ticks30, &at30);
    RunRate(60.0f, 60, &ticks60, &at60);
    RunRate(144.0f, 144, &ticks144, &at144);

    CHECK(ticks30 == ticks60);
    CHECK(ticks60 == ticks144);
    CHECK(ticks30 == 20);
    CHECK(Near(at30.x, at60.x) && Near(at60.x, at144.x));
    CHECK(Near(at30.y, at60.y) && Near(at60.y, at144.y));
    CHECK(Near(at30.z, at60.z) && Near(at60.z, at144.z));
    CHECK(Near(at30.vx, at60.vx) && Near(at60.vx, at144.vx));
    CHECK(Near(at30.vy, at60.vy) && Near(at60.vy, at144.vy));
    CHECK(Near(at30.vz, at60.vz) && Near(at60.vz, at144.vz));
    printf("frame rates 30/60/144: %d ticks, position %.4f %.4f %.4f, velocity %.4f %.4f %.4f\n",
        ticks60, (double)at60.x, (double)at60.y, (double)at60.z,
        (double)at60.vx, (double)at60.vy, (double)at60.vz);
}

int main(void)
{
    TestTwentyTicks();
    TestCatchUpCap();
    TestInputSubtick();
    TestFrameRates();

    if (failures == 0)
    {
        printf("tick tests passed\n");
        return 0;
    }

    printf("%d tick checks failed\n", failures);
    return 1;
}
