# Slices

Work top to bottom. Status is `TODO`, `DOING`, `BLOCKED`, or `DONE`. An agent session takes the first `TODO` whose blockers are `DONE`, and no other slice. The rules are in `AGENT.md`.

Contracts: `PHYSICS.md`, `WORLD.md`, `SERVER.md`, `SHADERS.md`.

## Queue

| Id | Slice | Status | Blocked by |
| --- | --- | --- | --- |
| S32 | Texture colors | DONE | |
| S01 | Fixed tick | DONE | |
| S02 | Player movement | DONE | S01 |
| S03 | Block properties | TODO | S02 |
| S04 | Item stacks | TODO | S03 |
| S05 | Breaking dirt, stone, and oak logs | TODO | S02, S04 |
| S06 | Survival inventory | TODO | S04 |
| S07 | Light | TODO | S03 |
| S08 | World height | TODO | S03 |
| S09 | Stairs and door state | TODO | S08 |
| S33 | Redstone signal | TODO | S03, S09 |
| S34 | Redstone torch | TODO | S33 |
| S35 | Repeater | TODO | S34 |
| S36 | Memory and clock | TODO | S34, S35 |
| S37 | Redstone computer | TODO | S36 |
| S39 | Piston and sticky piston | TODO | S34 |
| S40 | Observer | TODO | S39 |
| S10 | Lava | TODO | S01, S09 |
| S11 | Daylight | TODO | S07 |
| S12 | Headless server | TODO | S02, S04 |
| S13 | Protocol v1 | TODO | S08, S12 |
| S14 | Direct connect | TODO | S13 |
| S15 | Server list | TODO | S14 |
| S16 | Authoritative edits | TODO | S05, S14 |
| S17 | Second player | TODO | S16 |
| S18 | Crafting | TODO | S06, S17 |
| S19 | Pickaxe | TODO | S05, S17 |
| S20 | Hunger | TODO | S06, S17 |
| S21 | Furnace | TODO | S18 |
| S22 | Chest | TODO | S06, S17 |
| S38 | Comparator | TODO | S22, S34 |
| S23 | Pig | TODO | S17 |
| S24 | Zombie | TODO | S07, S19, S23 |
| S25 | Four biomes | TODO | S08, S17 |
| S26 | Nether | TODO | S10, S25 |
| S27 | End | TODO | S26 |
| S28 | Chunk shader | TODO | S07, S11 |
| S29 | Water shader | TODO | S10, S28 |
| S30 | Ray tracing | BLOCKED | S17, S28, S29 |
| S31 | Central database and HTTP | TODO | S17 |

Take the earliest slice in that table whose status is `TODO` and whose blockers are all `DONE`. One session does not take a second slice. S12 is the wide header split. It stays one session and one PR.

## Session slice (ahead of the queue)

A playable multiplayer path landed in one pass, before S01–S17. Those rows stay `TODO`. This is not parity for protocol sections, movement, or a second player body.

What works:

- The client creates an account (username, password, optional email) and logs in. There is no signup site.
- `opencraft-server` listens on `0.0.0.0:25570`, ticks a 20 Hz loop, and is authoritative for block edits and for each account's hotbar.
- Accounts, password hashes, the hotbar, the selected slot, the world seed, and block edits are in `opencraft.db` (WAL). sqlite-vec loads only when the extension is installed.
- Two clients generate the same terrain from that seed and apply the same edits. Leaving and joining again restores the map, the hotbar, and the held slot.
- SQLite runs on the server thread. S31 still owns the completion API and the Kore health route.

Checked by `session_test` (register, reject, two clients, edit, disconnect, rejoin).

## S32: Texture colors

Status: DONE
Blocked by: none
Owns: `client/voxel_renderer.c`, `client/voxel_types.h`, `client/player.c`

The block textures are already loaded. The colors on screen do not match them. A loaded texture is drawn with a white tint. `GetBlockColor` is not multiplied on top of it, and it is not used in place of a texture that loaded. The world face, the hotbar slot, and the inventory slot for one block show the same texels.

Grass top, grass side overlay, and leaves are the exception when the file is a grayscale template. Those get one biome tint, taken from the texture's own colormap, applied once. A texture that is already colored, including Good Vibes art that ships with the color baked in, stays untinted.

Colors currently match through a load-time correction in `client/voxel_renderer.c` (landed in PRs #6 and #7). Baking the corrected colors into the texture PNGs and removing the runtime correction is a later follow-up.

Done when:

- [x] Grass, dirt, stone, oak log, and water show the same color in the world and in the hotbar. That color is the load-time correction, not the unchanged PNG bytes.
- [x] A block whose texture failed to load may use `GetBlockColor`. A block whose texture loaded may not.
- [x] `bash .agents/test.sh` still reaches the title screen.

Out of scope: the chunk shader (S28), animated water (S29), and recoloring blocks that have no texture file.

## S01: Fixed tick

Status: DONE
Blocked by: none
Owns: `client/screen_gameplay.c`, `common/tick.c`, `common/tick.h`, `tests/tick_test.c`, `CMakeLists.txt`

The gameplay screen accumulates `GetFrameTime()` and calls the simulation at 20 Hz. Rendering still happens once per frame and may interpolate with the leftover partial tick. A stall runs at most five catch-up ticks, then drops the rest. Each input stores a subtick fraction. Movement does not read it. Body motion, water spread, air, and the attack cooldown advance on that tick. Look, clicks, and overlay fades stay on the frame.

Done when:

- [x] `tests/tick_test` steps 20 ticks and reports one second of simulation time.
- [x] An input keeps the subtick it was given. The tick still applies gameplay at the tick boundary.
- [x] The gameplay screen uses that stepper. `UpdatePlayer` is not on a raw frame delta for movement after S02, so this slice only has to introduce the clock and call the existing update from it.
- [x] `bash .agents/build.sh` succeeds.
- [x] No simulation code reads frame time or wall time; the frame-rate independence test passes.

Out of scope: changing walk speed, fluids, or the mesh.

## S02: Player movement

Status: DONE
Blocked by: S01
Owns: `common/physics.c`, `common/physics.h`, `client/player.c`, `tests/movement_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

Replace the movement constants in `client/player.c` with the constants in `PHYSICS.md`. The step is already one tick. Standing hitbox stays 0.6 by 1.8. Eye stays 1.62. The stored subtick is not read.

Done when `tests/movement_test` passes all of these on flat stone, with no window:

- [x] After a one-second run-up, five seconds of forward input covers 4.317*5 blocks, within 1%. From rest the first five seconds cover about 1.2% less, as acceleration predicts.
- [x] Sprint covers 5.612 blocks/s, within 1%.
- [x] Sneak covers 1.295 blocks/s, within 1%.
- [x] A jump reaches 1.2522 blocks, within 0.01.
- [x] The player does not step up a one-block wall.
- [x] `bash .agents/test.sh` still shows a world. Movement in that world uses the tick.

Out of scope: hunger, sprint cancel, water current, sneaking the hitbox down to 1.5. Those have later owners. Air friction 0.91 is in scope. Ice friction is not.

## S03: Block properties

Status: TODO
Blocked by: S02
Owns: `common/block_props.c`, `common/block_props.h`, `tests/block_props_test.c`, `CMakeLists.txt`

A table keyed by the string ids we already implement, plus air. Each row has solid, transparent, collision (full cube or none), hardness, blast resistance, light emission, friction, and drop id. `IsBlockSolid` and `IsBlockTransparent` read the table. Unknown ids are air.

Done when:

- [ ] `tests/block_props_test` checks stone, dirt, oak log, glass, water, and air against the table.
- [ ] Water is not solid and not a light source. Glowstone emits 15. Glass is not opaque.
- [ ] The 143 cube ids still place.

Out of scope: mining time (S05), stairs (S09), generating ores.

## S04: Item stacks

Status: TODO
Blocked by: S03
Owns: `common/item.c`, `common/item.h`, `client/player.c`, `tests/item_test.c`, `CMakeLists.txt`

An item stack is a string id, a count, and a max count. Most ids stack to 64. `bucket` and `water_bucket` stack to 1 and are no longer `BlockType` values. The hotbar stores stacks. Place and pick-up use the stack. The creative grid may still list the cube blocks until S06.

Done when:

- [ ] `tests/item_test` fills a stack, rejects a 65th dirt, and swaps a bucket for a water bucket when a source is picked up.
- [ ] The hotbar bucket still picks up and places a source in game.

Out of scope: the survival layout, tools, food.

## S05: Breaking dirt, stone, and oak logs

Status: TODO
Blocked by: S02, S04
Owns: `common/break.c`, `common/break.h`, `client/player.c`, `tests/break_test.c`, `CMakeLists.txt`

Hold to break. Time comes from hardness in the S03 table and an empty hand. Dirt, stone, and oak log drop their item into the player inventory. Other cubes keep today's instant break until a later tool slice says otherwise. Reach is 4.5.

Done when:

- [ ] `tests/break_test` shows stone taking longer than dirt, and an oak log dropping `oak_log`.
- [ ] In game, a broken stone cube is in the inventory and the world cell is air.

Out of scope: pickaxes (S19), animation, particles.

## S06: Survival inventory

Status: TODO
Blocked by: S04
Owns: `client/player.c`, `client/screen_gameplay.c`

Replace the creative fill with 36 storage slots plus the 9 hotbar slots. New worlds start empty except a water bucket in the hotbar, so the current water test still has a bucket. E still opens the screen. The mouse still moves stacks.

Done when:

- [ ] A new world does not contain a stack of every cube.
- [ ] Shift-click moves a stack between the hotbar and the storage rows.
- [ ] `bash .agents/test.sh` passes.

Out of scope: crafting grid (S18), armor slots.

## S07: Light

Status: TODO
Blocked by: S03
Owns: `common/light.c`, `common/light.h`, `client/voxel_renderer.c`, `tests/light_test.c`, `CMakeLists.txt`
Contract: `WORLD.md`

Sky light and block light, 0 through 15, stored per section cell once sections exist. Until S08, store them on the current 128-high chunk and rebuild in S08. Bake the max of the two channels into the mesh. Sunlight at noon on an open face is 15. Glowstone is 15. A solid cube blocks sky light.

Done when:

- [ ] `tests/light_test` covers a skylit column, a covered column, and a glowstone in a sealed room.
- [ ] A sealed room without glowstone renders darker than the surface.

Out of scope: the chunk shader (S28), mob spawning.

## S08: World height

Status: TODO
Blocked by: S03
Owns: `client/voxel_types.h`, `client/voxel_world.c`, `client/world_generation.c`, `client/world_save.c`, `client/chunk_codec.c`, `client/chunk_codec.h`, `tests/save_format_test.c`
Contract: `WORLD.md`

Store the overworld as 16-block sections from y=-64 through y=319. Old region files load into the y range they were saved with. New worlds generate a surface near the old water level, expressed in the new coordinates (sea level 63 in modern terms; keep the current shore behavior, shifted into the new space). `CHUNK_HEIGHT` either matches the stored height or goes away.

Done when:

- [ ] `tests/save_format_test` round-trips a section below y=0 and a section above y=127.
- [ ] An existing save from before this slice still loads the chunks it had edited.
- [ ] `bash .agents/test.sh` passes.

Out of scope: the Nether, biomes, a new terrain generator.

## S09: Stairs and door state

Status: TODO
Blocked by: S08
Owns: `common/block_state.c`, `common/block_state.h`, `client/voxel_renderer.c`, `client/player.c`, `tests/block_state_test.c`, `CMakeLists.txt`

`oak_stairs` and `oak_door` store facing and the door's open bit. Collision is not a full cube. The mesher draws those two ids from their state. Placement faces the player. Every later stair copies this, rather than a new mesher path.

Done when:

- [ ] `tests/block_state_test` places a stair and a door and reads the facing back.
- [ ] The player can walk up a stair and cannot walk through a closed door.
- [ ] `oak_stairs` and `oak_door` in `registry/blocks.md` are `partial`.

Out of scope: the other wood types, waterlogged state.

## S33: Redstone signal

Status: TODO
Blocked by: S03, S09
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `common/block_props.c`, `common/block_props.h`, `client/screen_gameplay.c`, `tests/redstone_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

`redstone_block` powers adjacent `redstone_wire` at strength 15. The wire carries that strength down to 0, one less per block. The wire does not invert. S34 adds `redstone_torch` on this same pass, and that torch is the NOT gate. A lever is a powered bit in the S09 state: on feeds 15 into wire beside it, off feeds 0. `redstone_lamp` beside one wire is on when that wire is 1 or more and off when it is 0. The wire is not solid, and its collision is not a full cube. Those two flags live in the S03 table. `PHYSICS.md` schedules redstone on the same 20 Hz tick as fluids. One pass per tick applies a straight line. The test steps that pass.

Done when:

- [ ] `tests/redstone_test` checks strength decay and on/off propagation with no window.
- [ ] Wire touching a redstone block reads 15. Each next cell reads one less. The cell fifteen steps further reads 0.
- [ ] A lamp on strength 1 or more is on after the tick. A lamp on strength 0 is off. Removing the block, or turning the lever off, and stepping the tick turns the lamp off.
- [ ] The gameplay screen runs that call from the 20 Hz tick. Frame time does not change the line.
- [ ] `redstone_block`, `redstone_wire`, `redstone_lamp`, and `lever` in `registry/blocks.md` are `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: `redstone_torch` (S34). The repeater (S35). The comparator (S38), the piston (S39), and the observer (S40). Quasi-connectivity stays a later slice. Buttons, until `PHYSICS.md` records a press length. Lamp light, which stays on the S07 table. A wire mesh and a new hardness. `redstone_ore` stays a cube.

## S34: Redstone torch

Status: TODO
Blocked by: S33
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `docs/parity/PHYSICS.md`, `tests/redstone_torch_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

`redstone_torch` is the NOT gate. Lit, it outputs 15. Unlit, it outputs 0. It reads the block it is attached to.

The S33 call is the only redstone pass in a tick. Torches read their inputs from the start of that tick, then write outputs. Repeaters (S35), comparators (S38), pistons (S39), and observers (S40) use that same read. Cells are visited in increasing y, then z, then x. Wires recompute after that write: a cell beside a source is 15, each step away is one less, and a merge keeps the higher strength. A straight line from S33 still finishes inside the pass. The same start state and the same inputs give the same result on every run.

Burnout is not in `PHYSICS.md`. This slice adds the Java Edition parity burnout counts there. The test uses those counts.

NOT is one torch, read after one tick. OR is two inputs merged on one wire, off only when both are off, read after one tick. AND is two torches, their outputs merged, and a third torch on that wire, read after two ticks.

Done when:

- [ ] `tests/redstone_torch_test` checks the NOT, OR, and AND truth tables with no window.
- [ ] NOT is off only when its input is on. OR is off only when both inputs are off. AND is on only when both inputs are on.
- [ ] `PHYSICS.md` records the burnout counts, and the test burns a torch out and back with those counts.
- [ ] Two runs from the same start state match after the same ticks.
- [ ] `redstone_torch` in `registry/blocks.md` is `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: `redstone_wall_torch`. The repeater (S35). The comparator (S38), the piston (S39), and the observer (S40). Quasi-connectivity stays a later slice. Block light from the torch, which stays on the S07 table. A torch mesh.

## S35: Repeater

Status: TODO
Blocked by: S34
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `docs/parity/PHYSICS.md`, `tests/repeater_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

The repeater is a diode on the S34 pass. Delay is 1, 2, 3, or 4 ticks, stored as block state. The output on tick t is the input from t minus that delay, refreshed: strength 1 or more becomes 15, and 0 stays 0. Signal enters the back and leaves the front. A signal into the front does not pass. A second repeater whose output points at the side locks the first. While that side output is on, the locked repeater keeps its output. This slice writes the delay, the refresh, the diode, and the lock into `PHYSICS.md`.

Done when:

- [ ] `tests/repeater_test` checks the delay and the refresh with no window.
- [ ] Delays 1, 2, 3, and 4 each change the output on that tick and not earlier.
- [ ] An input of 1 refreshes to 15. An input of 0 stays 0.
- [ ] A signal into the front leaves the output at 0.
- [ ] While locked, a changed input does not change the output. After the lock drops, the new input arrives at the end of the delay.
- [ ] `repeater` in `registry/blocks.md` is `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: the comparator (S38), the piston (S39), and the observer (S40). Quasi-connectivity stays a later slice. A repeater mesh.

## S36: Memory and clock

Status: TODO
Blocked by: S34, S35
Owns: `common/redstone.c`, `common/redstone.h`, `tests/redstone_memory_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

An RS latch is two torches, each reading the other. Set turns the output on. Reset turns it off. After set drops, the output stays on. The clock is one torch whose output feeds a repeater, and that repeater's output feeds the torch input. The repeater delay is D ticks, from 1 to 4. On the S34 pass, the torch output on tick t is the inverse of the repeater output on tick t-1, and the repeater output on tick t is the torch output from tick t-D. The output flips every D+1 ticks, so the period is `2*(D+1)` ticks.

Done when:

- [ ] `tests/redstone_memory_test` checks the latch and the clock with no window.
- [ ] The test holds set for two ticks. After set drops, the output stays on for eight further ticks. After reset, it stays off for eight further ticks.
- [ ] A clock at D=1 and at D=4 has period `2*(D+1)` ticks.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: the comparator (S38), the piston (S39), and the observer (S40). Quasi-connectivity stays a later slice. The saved computer is S37.

## S37: Redstone computer

Status: TODO
Blocked by: S36
Owns: `tests/redstone_computer_test.c`, `tests/fixtures/redstone_counter.txt`, `CMakeLists.txt`
Contract: `PHYSICS.md`

This slice is the proof that S34 through S36 can build a computer. The fixture is a 2-bit counter made from the S36 latch and clock. The test loads that file and checks the bits over N ticks. The counter starts at 0 and adds 1, mod 4, at each period boundary. The period is `2*(D+1)` from S36. D is the repeater setting in the fixture. N is four periods. The file is the test's own layout, not a world region.

Done when:

- [ ] `tests/redstone_computer_test` loads the fixture and checks the counter with no window.
- [ ] After each period the value matches the count. After four periods the value is 0 again.
- [ ] A second run of the same fixture matches the first on every tick.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: the comparator (S38) and the piston (S39). They are not required for this proof. The observer is S40. Quasi-connectivity stays a later slice.

## S39: Piston and sticky piston

Status: TODO
Blocked by: S34
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `common/block_props.c`, `common/block_props.h`, `docs/parity/PHYSICS.md`, `tests/piston_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

`piston` and `sticky_piston` store facing and an extended bit. `piston_head` is the head cell while the piston is extended. `moving_piston` is a cell a block is crossing. It stores the moving block id and the direction. When the move finishes, that cell becomes the arrived block, or air.

Pistons sample power at the start of the S34 pass, in that pass's visit order: increasing y, then z, then x. They do not move a block during that pass's wire recompute. A powered sample starts an extend. An unpowered sample starts a retract. `moving_piston` fills the crossed cells until the duration ends.

`PHYSICS.md` does not record the extend or retract durations. This slice adds the Java Edition parity tick counts there, and the test uses those counts. The head is absent before the extend count elapses and present once it has. Retract clears the head after the retract count. This slice also writes the push limit, the immovable ids, and the break rule into `PHYSICS.md`.

A push gathers the blocks in front, up to 12. One more block stops the push, and the piston stays retracted. `obsidian`, `bedrock`, an extended piston, and any block with the block-entity flag are immovable and stop the push. S22's chest and S21's furnace carry that flag. A block whose S03 collision is none is destroyed instead of moved.

On retract, `sticky_piston` pulls the one block directly in front when that block is not immovable. `piston` leaves that block where it is.

Done when:

- [ ] `tests/piston_test` checks extend, retract, the push limit, an immovable block, and the sticky pull, with no window.
- [ ] While the extend count is still running, the crossed cell is `moving_piston`. The head is present only after that count. Retract clears the head only after the retract count.
- [ ] Twelve stone blocks move. A thirteenth does not, and the piston stays retracted.
- [ ] `obsidian` in front stops the extend. A block marked as a block entity stays put.
- [ ] A no-collision block is destroyed. A stone cube is shifted.
- [ ] After retract, the sticky piston has pulled its block back. The normal piston has not.
- [ ] `piston`, `sticky_piston`, `piston_head`, and `moving_piston` in `registry/blocks.md` are `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: quasi-connectivity. Slime and honey sticking. A piston mesh. The observer pulse is S40.

## S40: Observer

Status: TODO
Blocked by: S39
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `tests/observer_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

`observer` watches the block in front and outputs 15 from its back for one tick when that block's state changes. It stores the front state from the previous tick. On the S34 pass it reads the front cell at the start, in the same visit order as the other components. A difference makes this tick's output 15 and updates the stored state. If the front state is unchanged on the next tick, the output is 0. An S39 piston extend is one such change: the pulse is the tick after `moving_piston` appears.

Done when:

- [ ] `tests/observer_test` checks the pulse with no window.
- [ ] A front state change outputs 15 for one tick and 0 on the tick after.
- [ ] An extending piston in front produces that same one-tick pulse.
- [ ] A second run matches the first on every tick.
- [ ] `observer` in `registry/blocks.md` is `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: a flying machine. Quasi-connectivity. An observer mesh.

## S10: Lava

Status: TODO
Blocked by: S01, S09
Owns: `client/water.c`, `client/water.h`, `common/fluid.c`, `tests/fluid_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`, `WORLD.md`

Move water onto the 5-tick schedule without changing the seven-step rule or the two-source rule. Add lava: 30 ticks in the overworld, 10 ticks in the nether flag, shorter reach than water. Lava burns a player who stands in it, once health exists. Until S20, contact sets a flag the later slice reads.

Done when:

- [ ] `tests/fluid_test` shows water advancing one block per 5 ticks and lava per 30.
- [ ] A lava source in game flows and is not swimmable.
- [ ] `registry/blocks.md` marks `lava` partial.

Out of scope: buckets of lava (follow-up after this slice if the bucket path is still water-only), Nether dimension (S26).

## S11: Daylight

Status: TODO
Blocked by: S07
Owns: `common/clock.c`, `client/voxel_renderer.c`, `client/screen_gameplay.c`, `tests/clock_test.c`, `CMakeLists.txt`
Contract: `WORLD.md`

The overworld clock advances with the tick. Sky and fog move between the overworld colors. Night reduces baked sky light. The Nether and End flags exist on the clock and do not advance.

Done when:

- [ ] `tests/clock_test` wraps at 24,000 ticks, which is 20 real minutes.
- [ ] Standing still for a few in-game hours changes the clear color. The smoke test still sees a lit frame at noon.

Out of scope: weather, a custom shader.

## S12: Headless server

Status: TODO
Blocked by: S02, S04
Owns: `client/voxel_types.h`, `client/voxel_world.c`, `client/water.c`, `client/world_generation.c`, `client/world_save.c`, `client/player.c`, `server/main.c`, `CMakeLists.txt`

`common/` already builds `libopencraft_common` and the server already links it without raylib. NBT, region files, the chunk codec, and `level.dat` stay there. This slice moves the world off `raylib.h` in `client/voxel_types.h`. The server then loads a world directory, runs 20 ticks, flushes, and exits. It still does not open a socket.

Done when:

- [ ] The server binary completes 20 ticks with no display.
- [ ] `bash .agents/test.sh` passes. Singleplayer still places and breaks a block.

Out of scope: packets, protocol, hosting files.

## S13: Protocol v1

Status: TODO
Blocked by: S08, S12
Owns: `net/protocol.c`, `net/protocol.h`, `server/main.c`, `tests/protocol_test.c`, `CMakeLists.txt`
Contract: `SERVER.md`

Implement the frame layout and packet ids from `SERVER.md`. The server accepts one client, sends Welcome and the chunks around the spawn, and applies Input to the player.

Done when:

- [ ] `tests/protocol_test` frames a Hello and a Chunk and rejects protocol 2.
- [ ] A tiny client in the test connects, sends Input, and reads a moved position back. No raylib.

Out of scope: the real client UI (S14), a second player, encryption.

## S14: Direct connect

Status: TODO
Blocked by: S13
Owns: `client/screen_multiplayer.c`, `client/screen_gameplay.c`, `net/client.c`, `net/client.h`

The direct-connect field takes host, port, and name. The gameplay screen sends Input and draws server chunks. Leave closes the socket. Singleplayer still loads local saves. Realms stays coming soon. Join Server stays disabled.

Done when:

- [ ] Two processes, server and client, on localhost: the client walks and the server log shows the tick.
- [ ] Cancel and a bad port return to the title without crashing.
- [ ] `bash .agents/test.sh` passes for singleplayer.

Out of scope: the server list, authoritative breaking (the client may still predict a block until S16; do not add a new local-only block type).

## S15: Server list

Status: TODO
Blocked by: S14
Owns: `client/screen_multiplayer.c`, `net/server_list.c`, `net/server_list.h`

Enable Add Server, Edit, and Join Server. The list is a local file of name, host, and port. Refresh opens a short Hello and shows a failure if the socket dies. Direct Connect stays.

Done when:

- [ ] A saved entry survives a restart of the client.
- [ ] Join uses the same path as direct connect.
- [ ] `bash .agents/test.sh` passes.

Out of scope: ping MOTD art, Realms.

## S16: Authoritative edits

Status: TODO
Blocked by: S05, S14
Owns: `server/main.c`, `net/protocol.c`, `client/screen_gameplay.c`, `tests/protocol_test.c`

Attack and use send buttons. The server runs the break timer and placement. The client applies Block packets and does not write the world itself while connected.

Done when:

- [ ] `tests/protocol_test` places a block and reads the Block packet.
- [ ] Two clients see the same new block. A client that ignores the packet and draws locally is a test failure, so the test disconnects the writer and checks the server world.

Out of scope: inventory sync beyond the hotbar stack the server already tracks. A full inventory sync belongs here only if placement needs it. Do not design a second inventory protocol.

## S17: Second player

Status: TODO
Blocked by: S16
Owns: `server/main.c`, `net/protocol.c`, `client/voxel_renderer.c`, `tests/protocol_test.c`

Each connection is an entity. Entity packets move the other player. Both clients see both names.

Done when:

- [ ] `tests/protocol_test` connects two Hells and sees two Entity moves.
- [ ] On localhost, walking on one client moves a body on the other.

Out of scope: skins, chat, collision between players. They may pass through each other in this slice.

## S18: Crafting

Status: TODO
Blocked by: S06, S17
Owns: `common/craft.c`, `common/craft.h`, `client/screen_gameplay.c`, `tests/craft_test.c`, `CMakeLists.txt`

2x2 in the inventory and 3x3 on `crafting_table`. Recipes: oak log to oak planks (4), planks to sticks (4), planks to a crafting table. The table UI opens when the player uses that block. Server and client share `craft.c`.

Done when:

- [ ] `tests/craft_test` covers those three recipes and rejects a shapeless guess.
- [ ] In singleplayer, a log becomes planks. On a server, the same recipe changes the server inventory.

Out of scope: the rest of the recipe book (2,055 recipe ids). Add recipes in later slices that need them.

## S19: Pickaxe

Status: TODO
Blocked by: S05, S17
Owns: `common/break.c`, `common/item.c`, `tests/break_test.c`, `common/craft.c`

Wooden pickaxe recipe from planks and sticks. Stone breaks faster with it than by hand and drops cobblestone. The empty hand no longer instant-breaks stone. Dirt still breaks by hand.

Done when:

- [ ] `tests/break_test` covers hand versus wooden pickaxe on stone.
- [ ] The crafted pickaxe shows up in the hotbar and survives a save.

Out of scope: the other tiers and the other tools.

## S20: Hunger

Status: TODO
Blocked by: S06, S17
Owns: `common/hunger.c`, `common/hunger.h`, `client/player.c`, `client/screen_gameplay.c`, `tests/hunger_test.c`, `CMakeLists.txt`

Food level starts at 20. Sprint is refused at 6 or below. Eating a cooked piece is out of scope until a food item exists. This slice adds `bread` as a craft from wheat only if wheat exists. If wheat does not exist, add a debug grant of one bread in the test and a single `bread` item that restores hunger. Do not add farming.

Done when:

- [ ] `tests/hunger_test` drains hunger while sprinting and stops the sprint at 6.
- [ ] The bar is visible in game.

Out of scope: starvation damage, saturation details beyond "eating bread moves the bar."

## S21: Furnace

Status: TODO
Blocked by: S18
Owns: `common/furnace.c`, `common/furnace.h`, `client/screen_gameplay.c`, `tests/furnace_test.c`, `CMakeLists.txt`

`furnace` opens a three-slot UI. One recipe: raw iron is not in the game yet, so smelt `sand` into nothing? No. Smelt `oak_log` into `charcoal` and consume a plank as fuel. Lock that in the test. The block entity is stored on the chunk.

Done when:

- [ ] `tests/furnace_test` finishes one charcoal given fuel and time.
- [ ] The result is in the output slot in game, and it reloads from the save.

Out of scope: the rest of the smelting list.

## S22: Chest

Status: TODO
Blocked by: S06, S17
Owns: `common/chest.c`, `common/chest.h`, `client/screen_gameplay.c`, `tests/chest_test.c`, `CMakeLists.txt`

`chest` opens 27 slots. Contents save with the chunk. Two players on a server see the same contents. A double chest is out of scope.

Done when:

- [ ] `tests/chest_test` writes a stack and reads it back from the chunk save.
- [ ] In game, the items are still there after leaving and rejoining.

Out of scope: trapped chests, hoppers.

## S38: Comparator

Status: TODO
Blocked by: S22, S34
Owns: `common/redstone.c`, `common/redstone.h`, `common/block_state.c`, `common/block_state.h`, `common/chest.c`, `common/chest.h`, `docs/parity/PHYSICS.md`, `tests/comparator_test.c`, `CMakeLists.txt`
Contract: `PHYSICS.md`

`comparator` stores facing and a mode bit. The back face is the rear input. The left and right faces are the side inputs. The front face is the output. On the S34 pass it reads those inputs from the start of the tick, then writes the output, in the same visit order as torches and repeaters. Wires recompute after that write. The output on tick t uses the inputs from tick t-1, so the delay is one tick.

Compare mode outputs the rear strength when the rear is greater than or equal to the strongest side, and 0 otherwise. Subtract mode outputs the rear minus the strongest side, and 0 when that difference is negative.

A chest from S22 directly behind the rear, or one solid block behind the rear with the chest on the far side, supplies the rear strength from how full that chest is. Two solid blocks do not. The chest has the 27 slots from S22. `PHYSICS.md` does not record the fill formula. This slice writes the Java Edition parity formula there, mapping those stacks to a strength from 0 to 15. The test uses that formula.

Done when:

- [ ] `tests/comparator_test` checks both modes, the delay, and a chest, with no window.
- [ ] Compare mode returns the rear when the rear is at least the strongest side, and 0 otherwise.
- [ ] Subtract mode returns the rear minus the strongest side, and 0 when the side is stronger.
- [ ] The output changes on the tick after the input changes, not on the same tick.
- [ ] An empty chest behind one solid block outputs 0. A partial chest and a full chest match the formula in `PHYSICS.md`.
- [ ] `comparator` in `registry/blocks.md` is `partial`.
- [ ] `bash .agents/build.sh` succeeds.

Out of scope: furnaces, hoppers, and other containers. Quasi-connectivity. A comparator mesh.

## S23: Pig

Status: TODO
Blocked by: S17
Owns: `common/entity.c`, `common/entity.h`, `common/pig.c`, `client/voxel_renderer.c`, `tests/pig_test.c`, `CMakeLists.txt`

One passive mob. It wanders, it has the pig hitbox from the Hitbox page (the test records the width and height it uses), and it replicates through the Entity packet with a kind field extended in this slice. Document the kind values in `SERVER.md` in this same PR. A player punch with an empty hand applies knockback. Drops wait for S24's damage helper if the pig dies. This slice can leave the pig unkilled.

Done when:

- [ ] `tests/pig_test` spawns a pig and sees it move over 100 ticks.
- [ ] A second client sees the pig move.
- [ ] `registry/entities.md` marks `pig` partial.

Out of scope: breeding, saddles, other mobs.

## S24: Zombie

Status: TODO
Blocked by: S07, S19, S23
Owns: `common/zombie.c`, `common/health.c`, `tests/zombie_test.c`, `CMakeLists.txt`

Zombies spawn on the surface when sky light is low, walk toward a player within follow range, and deal damage. The player has 20 health. Dying respawns at the spawn point and drops nothing in this slice.

Done when:

- [ ] `tests/zombie_test` does not spawn a zombie at sky light 15, does spawn one at sky light 0, and reduces health on contact.
- [ ] `zombie` is partial in the registry.

Out of scope: armor, baby zombies, reinforcements, other hostiles.

## S25: Four biomes

Status: PARTIAL
Blocked by: S08, S17
Owns: `client/world_generation.c`, `client/world_generation.h`, `tests/biome_test.c`, `CMakeLists.txt`

Columns pick a surface palette. Forest places oak trees. Desert places sand and cactus. Ocean is water to sea level. Plains are grass. `MCC_BIOME_TOUR` walks every registry id. The same seed is stable across a reload. Palettes are not climate, caves, or structures.

Done when:

- [ ] `tests/biome_test` forces each of the four and checks the surface block.
- [ ] Those four lines in `registry/biomes.md` are partial.

Out of scope: rivers, temperature, the other 64 biomes, structures.

## S26: Nether

Status: TODO
Blocked by: S10, S25
Owns: `common/dimension.c`, `client/world_generation.c`, `server/main.c`, `client/screen_gameplay.c`, `tests/nether_test.c`

A nether dimension with the height and flags in `WORLD.md`. A lit obsidian portal moves the player, dividing x and z by 8. Water placed there evaporates. Lava uses the fast period. Return travel multiplies by 8.

Done when:

- [ ] `tests/nether_test` converts coordinates and evaporates a water source.
- [ ] In game, a portal transfers the player and a second portal brings them back.

Out of scope: nether fortresses, mobs, the full biome set.

## S27: End

Status: TODO
Blocked by: S26
Owns: `common/dimension.c`, `client/world_generation.c`, `tests/end_test.c`

An end dimension with a stone island at the origin and the fixed clock from `WORLD.md`. No dragon, no end cities, no outer islands. The player gets there by a debug item or a test hook this slice documents in `SYSTEMS.md`. Do not pretend a complete end portal frame exists unless this slice actually builds one. Prefer the test hook and a single end-portal block that teleports, marked partial.

Done when:

- [ ] `tests/end_test` loads the dimension, finds end stone at the origin, and does not advance the clock.
- [ ] The player can return to the overworld spawn.

Out of scope: the dragon fight, shulkers, elytra.

## S28: Chunk shader

Status: TODO
Blocked by: S07, S11
Owns: `client/resources/shaders/chunk.vs`, `client/resources/shaders/chunk.fs`, `client/voxel_renderer.c`
Contract: `SHADERS.md`

GLSL 330. The shader samples the atlas and the baked light. Noon on the surface matches the overworld sky. A glowstone in a sealed room is brighter than the surrounding stone.

Done when:

- [ ] The shader loads, and a missing shader file falls back to the default material so the game still runs.
- [ ] `bash .agents/test.sh` passes.
- [ ] A sealed dark room and a lit surface are distinguishable. Record that in the PR with a screenshot.

Out of scope: ray tracing, shadows, post processing.

## S29: Water shader

Status: TODO
Blocked by: S10, S28
Owns: `client/resources/shaders/water.fs`, `client/voxel_renderer.c`

Flowing water uses the height the simulation already computed and a scrolling UV so the flow direction is visible.

Done when:

- [ ] A placed source still spreads, and the surface moves.
- [ ] `bash .agents/test.sh` passes.

Out of scope: reflections, caustics, lava shading beyond a tint.

## S30: Ray tracing

Status: BLOCKED
Blocked by: S17, S28, S29
Owns: `client/trace/trace.c`, `client/trace/trace.h`, `client/voxel_renderer.c`, `tests/trace_test.c`, `CMakeLists.txt`
Contract: `SHADERS.md`

Do not start this slice while its status is `BLOCKED`. A maintainer sets it to `TODO` only after S17, S28, and S29 are `DONE`.

Software DDA from the camera through section storage. Off by default. A debug key toggles it. The center ray matches the raster target block. Booting the game shows the raster world. No hardware ray-tracing extension.

Done when:

- [ ] `tests/trace_test` hits a known block along a known ray.
- [ ] The debug view toggles back to the raster mesh without reloading the world.
- [ ] `bash .agents/test.sh` passes with the tracer left off.

Out of scope: path tracing, reflections, replacing the raster renderer.

## S31: Central database and HTTP

Status: TODO
Blocked by: S17
Owns: `common/db.c`, `common/db.h`, `server/http.c`, `server/main.c`, `tests/db_test.c`, `CMakeLists.txt`
Contract: `SERVER.md`

`opencraft.db` opens through `common/db` and loads sqlite-vec. Callers pass a completion. The SQLite backend runs `sqlite3_step` on its writer thread and then runs the completion. Kore workers and `Tick` do not call `sqlite3_step`. Kore serves `GET /health` on 8080 and one JSON route that reads a row through that API. Outbound HTTP uses Kore's async libcurl hook. The `common/db` completion type is the seam a Postgres backend would implement later. This slice does not add that backend.

Done when:

- [ ] `tests/db_test` opens a temp `opencraft.db`, writes a row through the completion API, reads it back, and confirms sqlite-vec is loaded.
- [ ] The test thread is not inside `sqlite3_step` when the completion runs.
- [ ] `opencraft-server` answers `GET /health` on 8080 while the game port is open.
- [ ] A request that hits the database returns after the writer thread finishes, and a concurrent request is not stuck behind a sim tick.
- [ ] `ldd` on `opencraft-server` does not show a C++ standard library.

Out of scope: a Postgres backend, account screens, an admin site, vector indexes, and a separate database service.
