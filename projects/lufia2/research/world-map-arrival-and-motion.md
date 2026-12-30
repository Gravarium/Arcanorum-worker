# World-map motion arrival checks

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, primarily `world/world_motion_services.c` and the `$86:98DB` caller in `world/world_map_player.c`.

## Stopped arrival path

`Lufia2WorldMapCheckStoppedArrival` models the `$86:9AB8` entry. With M=8, the routine reads motion mode `$7E:09E0`; a nonzero value exits through the no-arrival path with carry clear. If mode is zero, it requires motion state `$7E:09E1` to be zero, target X `$00:0058` to equal `$7E:09E3`, and target Y `$00:005A` to equal `$7E:09E4`. Any failed condition returns at `$86:9ADA` with carry clear and leaves the arrival flag and DP byte 0 unchanged. When all conditions match, it stores `$FF` at `$7E:123F`, clears DP byte 0, sets carry, and returns at `$86:9AD8`.

The paired `$86:9AB1` moving-arrival entry shares the comparison body but subtracts 2 from the mode byte before checking zero. Its exact caller timing and authored mode values are not established in this report. `$7E:09E0/$09E1` are also used under world-scene and vehicle aliases; their meaning remains phase-dependent.

## Synthetic source-execution check

`tools/world_map_stopped_arrival_test.c` calls the actual boundary-capable stopped-arrival implementation for seven cases: full match, nonzero mode, active motion state, X mismatch, Y mismatch, stop at entry, and stop before the state check. It checks carry, return/boundary PC, flag mutation, and DP byte clearing. The coordinate/mode/flag values are synthetic. The test does not execute the moving-arrival entry or establish retail values and call timing.

## Evidence limits

The branch order, byte comparisons, success writes, and carry results above are pinned-source facts. No original ROM values, player-visible arrival cadence, movement-animation path, or map-specific arrival was exercised. The source-test boundary callback is a test seam, not an original game feature.
