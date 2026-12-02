#ifndef TICK_H
#define TICK_H

// Fixed simulation clock. One tick is 1/20 second. The caller adds frame
// time, runs the returned whole ticks, then draws once. At most five ticks
// run after a stall; time past that is dropped. The leftover fraction is the
// partial tick a later draw may use to interpolate.
//
// TickInput.subtick is the fraction stored with an input. The step does not
// read it. Gameplay runs on the whole-tick boundary.

#define TICK_HZ 20
#define TICK_SECONDS (1.0f/20.0f)
#define TICK_CATCHUP_MAX 5

typedef struct TickClock
{
    float accumulated;
    int ticks;
} TickClock;

typedef struct TickInput
{
    float subtick;
} TickInput;

void TickClockInit(TickClock *clock);
int TickClockAdvance(TickClock *clock, float frameSeconds, const TickInput *input);
float TickClockPartial(const TickClock *clock);
float TickClockSeconds(const TickClock *clock);
int TickClockCount(const TickClock *clock);

void TickInputStore(TickInput *input, float subtick);
float TickInputSubtick(const TickInput *input);

// One body step. Gravity and the move use TICK_SECONDS. The caller samples
// input into vx/vz (and a jump into vy) before this, then resolves collision
// between the move and the damping.
typedef struct TickBody
{
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
} TickBody;

void TickBodyGravity(TickBody *body, float gravity, float terminal);
void TickBodyMove(TickBody *body);
void TickBodyDamp(TickBody *body, float damping);

#endif
