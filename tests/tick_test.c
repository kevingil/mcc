#include "tick.h"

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

int main(void)
{
    TestTwentyTicks();
    TestCatchUpCap();
    TestInputSubtick();

    if (failures == 0)
    {
        printf("tick tests passed\n");
        return 0;
    }

    printf("%d tick checks failed\n", failures);
    return 1;
}
