#include "tick.h"

#include <stddef.h>

void TickClockInit(TickClock *clock)
{
    if (clock == NULL) return;
    clock->accumulated = 0.0f;
    clock->ticks = 0;
}

int TickClockAdvance(TickClock *clock, float frameSeconds, const TickInput *input)
{
    int whole = 0;
    float cap = 0.0f;

    // The stored subtick is not a simulation input.
    (void)input;
    if (clock == NULL) return 0;
    if (!(frameSeconds > 0.0f)) return 0;

    clock->accumulated += frameSeconds;
    cap = TICK_SECONDS*(float)TICK_CATCHUP_MAX;
    if (clock->accumulated > cap) clock->accumulated = cap;

    whole = (int)((clock->accumulated + 0.0000001f)/TICK_SECONDS);
    if (whole > TICK_CATCHUP_MAX) whole = TICK_CATCHUP_MAX;
    if (whole < 0) whole = 0;

    clock->accumulated -= TICK_SECONDS*(float)whole;
    if (clock->accumulated < 0.00001f) clock->accumulated = 0.0f;
    if (clock->accumulated >= TICK_SECONDS) clock->accumulated = 0.0f;

    clock->ticks += whole;
    return whole;
}

float TickClockPartial(const TickClock *clock)
{
    if ((clock == NULL) || !(TICK_SECONDS > 0.0f)) return 0.0f;
    return clock->accumulated/TICK_SECONDS;
}

float TickClockSeconds(const TickClock *clock)
{
    if (clock == NULL) return 0.0f;
    return (float)clock->ticks/(float)TICK_HZ;
}

int TickClockCount(const TickClock *clock)
{
    if (clock == NULL) return 0;
    return clock->ticks;
}

void TickBodyGravity(TickBody *body, float gravity, float terminal)
{
    if (body == NULL) return;
    body->vy -= gravity*TICK_SECONDS;
    if (body->vy < -terminal) body->vy = -terminal;
}

void TickBodyMove(TickBody *body)
{
    if (body == NULL) return;
    body->x += body->vx*TICK_SECONDS;
    body->y += body->vy*TICK_SECONDS;
    body->z += body->vz*TICK_SECONDS;
}

void TickBodyDamp(TickBody *body, float damping)
{
    float keep = 1.0f - damping;

    if (body == NULL) return;
    body->vx *= keep;
    body->vz *= keep;
}

void TickInputStore(TickInput *input, float subtick)
{
    if (input == NULL) return;
    if (!(subtick >= 0.0f)) subtick = 0.0f;
    if (subtick >= 1.0f) subtick = 0.0f;
    input->subtick = subtick;
}

float TickInputSubtick(const TickInput *input)
{
    if (input == NULL) return 0.0f;
    return input->subtick;
}
