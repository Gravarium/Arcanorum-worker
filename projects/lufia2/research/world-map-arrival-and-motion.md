# World-map motion arrival checks

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, primarily `world/world_motion_services.c` and the `$86:98DB` caller in `world/world_map_player.c`.

## Stopped arrival path

`Lufia2WorldMapCheckStoppedArrival` models the `$86:9AB8` entry. With M=8, the routine reads motion mode `$7E:09E0`; a nonzero value exits through the no-arrival path with carry clear. If mode is zero, it requires motion state `$7E:09E1` to be zero, target X `$00:0058` to equal `$7E:09E3`, and target Y `$00:005A` to equal `$7E:09E4`. Any failed condition returns at `$86:9ADA` with carry clear and leaves the arrival flag and DP byte 0 unchanged. When all conditions match, it stores `$FF` at `$7E:123F`, clears DP byte 0, sets carry, and returns at `$86:9AD8`.

The paired `$86:9AB1` moving-arrival entry shares the comparison body but subtracts 2 from the mode byte before checking zero, so mode `$02` is the tested synthetic value that reaches the coordinate/state checks. Because the accumulator is eight-bit, mode `$01` wraps through `$00` to `$FF` and remains on the no-arrival path; mode `$03` decrements to `$01` and also remains active. Authored mode values and caller timing are not established. `$7E:09E0/$09E1` are also used under world-scene and vehicle aliases; their meaning remains phase-dependent.

## Synthetic source-execution check

`tools/world_map_arrival_test.c` calls the actual stopped-arrival implementation for seven cases: full match, nonzero mode, active motion state, X mismatch, Y mismatch, stop at entry, and stop before the state check. It also calls the moving-arrival implementation for representative mode `$02`, `$03`, `$01`, and active-state cases, then exhausts all 256 mode bytes with matching coordinates/state. Exactly mode `$02` reaches success across the complete byte domain. The 267 grouped checks cover carry, return/boundary PC, flag mutation, DP byte clearing, and stack preservation. The coordinate/mode/flag values are synthetic and do not establish retail values or call timing.

## Evidence limits

The branch order, byte comparisons, success writes, and carry results above are pinned-source facts. No original ROM values, player-visible arrival cadence, movement-animation path, or map-specific arrival was exercised. The source-test boundary callback is a test seam, not an original game feature.
