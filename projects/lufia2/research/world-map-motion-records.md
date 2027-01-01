# World-map motion record loader

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, mainly `world/world_motion_services.c` and its actor-scene caller `world/world_scene_resources.c`.

## `$86:9470` input and loop

The loader requires M=8/X=16, then temporarily sets M=16. With input X as a bank-$86 table base, it performs five iterations. Each reads a 16-bit pointer from `$86:(X)`, reads a 16-bit value at `$86:(Y=pointer)`, stores that value to `$86:121A + record_offset`, and stores the pointer to `$86:1206 + record_offset`. The record offset begins at DP `$02`, advances by two, and the count at DP `$04` begins at five and decrements to zero. At loop end the table X has advanced by ten bytes.

The function pushes the input Y before the loop. Each iteration saves/restores X around the output writes. After the fifth item, however, it uses `PLX`, not `PLY`: X becomes the original input Y; Y remains the fifth loaded pointer. If the restored X is nonzero, the code copies seven 16-bit values from `$86:(X + 0,2,...,12)` to destinations `$86:11E8/$11EA/$1210/$1212/$1214/$1216/$1218`. The last five fields also mirror to `$86:1247/$1249/$11FC/$11FE/$1200`. Thus input Y acts as a zero/nonzero optional source address/index, not merely a boolean; the exact authored payload and semantic field names remain open.

`PrepareActorScene` sets X to a track table and Y to a second record/source value before calling this loader. Its checked source call sites pass track bases `$DF1D/$DF4F/$DF71/$DFDF` and second values `$DF0F/$DF41/$DF63/$DFD1`; this report does not assign semantic names to these entries or claim their retail table contents.

## Synthetic source-execution check

`tools/world_map_motion_records_test.c` calls the actual loader with synthetic bank-$86 tables. Two active-path cases verify all five pointer/value loads, pointer/value destination words, offset/count endpoints, register results, and DBR/width restoration. One supplies Y=0 and confirms the seven destination/mirror fields stay untouched; the other supplies Y=`$4000`, checks X receives that value after `PLX`, Y remains the fifth motion pointer, and verifies all seven optional copies and mirrors from `$86:4000..$86:400C`. Three additional cases cover every rejected M/X-width combination (`M=16/X=16`, `M=8/X=8`, and `M=16/X=8`): each returns the `$86:9470` boundary before modifying table, DP, destination, register, or stack state. All payload bytes are synthetic, not extracted retail motion records.

## Evidence limits

The source establishes the loop bounds, register transfer, addresses, and optional-copy path. It does not identify the five authored motion records, the seven copied field meanings, valid source values, movement cadence, or original-ROM correspondence. The caller entries above are static source references, not verified runtime traces.
