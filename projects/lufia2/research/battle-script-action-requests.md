# Battle script action requests

## Scope and evidence

This report maps selected action-request writes in `lib/lufia2-decomp/src/battle/battle_script.c`. The interpreter entry, full opcode catalogue, and all script callers are not covered here. The exact source snapshot is pinned in [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM or battle runtime was used in this pass.

## Request record boundary

The script interpreter names two fields at $7F:F454 and $7F:F456 as `BATTLE_ACTION_CODE` and `BATTLE_ACTION_ARGUMENT`. The corresponding routines write action type/argument pairs that are later consumed by battle action selection and dispatch. These writes are distinct from the per-target action work area at $7F:F452 described in the [target-action report](battle-target-action-hp-mp-and-status.md); the selected action handlers and subsequent target-preparation path bridge the two layers.

## Confirmed examples

- Script opcode $28 writes action code 1 and a zero argument, then initializes related message/wait state.
- The script action-3 opcode writes code 3 and a 16-bit argument read from the script stream.
- Several action opcodes write code 4, 6, 13, or 12. The shown helper writes the code byte; its callers may separately prepare arguments.
- The action-11 opcode writes code 11 and reads a byte into the action argument.
- The spell action opcode reads a spell ID, checks whether the actor can use it, and writes code 18 plus the spell ID when usable. When not usable, it writes code 2 and sets the condition field to 2; the usable path stores the actor-derived condition value.
- The summon-enemy opcode checks graphics capacity. On the available path it writes action code 7 and the requested enemy byte as the argument. On the unavailable path it leaves both action-request fields unchanged and writes condition value 2. This was confirmed by source inspection and the synthetic VM harness; do not describe the condition write as an action-code write.
- A queue-action helper writes its requested action number and a byte argument, then publishes the resulting condition.

The examples above were an initial selection; the direct action-code/action-argument writers in this interpreter are now exhaustively listed below. This inventory does not include unrelated battle work fields.

## Direct action-request writer census

A source-wide search of `battle/battle_script.c` for writes to `$7F:F454` (`BATTLE_ACTION_CODE`) and `$7F:F456` (`BATTLE_ACTION_ARGUMENT`), joined to the opcode-handler table in the [opcode-table report](battle-opcode-table-listing-and-handler-join.md), gives the following direct writer set. “Unchanged” means this handler has no write to that field in the traced branch; it may retain an earlier request value.

| Script opcode | Action code written | Argument effect | Branch/width detail |
| --- | --- | --- | --- |
| `$21` | `5` | no direct write | Movement setup also writes `$F45A/$F45C/$F462/$F464` and reads a value plus byte from the script stream. |
| `$22` | `10` | no direct write | Movement-by-stats setup writes motion fields and uses script/stat values. |
| `$28` | `1` | writes zero | Both fields are written as 16-bit words. |
| `$29` | `4` | no direct write | One-byte action-code write. |
| `$2A` | `6` | no direct write | One-byte action-code write. |
| `$2B` | `3` | writes a 16-bit script word | Code is written as a byte; the argument as a word. |
| `$2C` | `18` if usable, otherwise `2` | writes the spell ID in either branch | Code and argument are written as words; usability also changes the condition field. |
| `$2D` | `7` if enemy capacity is available; unchanged if unavailable | available branch writes the requested enemy byte as a word; unavailable branch leaves the argument untouched | The capacity child sets the branch; condition is set to `2` on unavailable and to the direct-page value on available. |
| `$2E` | `13` | no direct write | One-byte action-code write. |
| `$37` | `1` | writes the current direct-page A value as a word | The opcode then runs its jump-back/movement logic; the argument is not fetched here as a script operand. |
| `$3E` | `11` | writes one script byte | Both writes are byte-width. |
| `$41` | `12` | no direct write | One-byte action-code write. |
| `$53` | `9` | writes one script byte as a word | Shared queue-action handler. |
| `$54` | `25` | writes one script byte as a word | Shared queue-action handler. |

This closes the direct VM-writer census for the two named fields in this source file: 14 opcodes write the action code; the listed subset writes an argument as shown. It does not prove which opcodes occur in authored enemy, Capsule, or item scripts, whether indirect code writes exist outside this interpreter, or how every action handler constructs its downstream 136-byte target record. No ROM bytes or runtime were used.

For CapsuleAction dispatch specifically, opcode `$3E` is the identified direct writer of type `$0B` and supplies its parameter as one script byte. The census contains no direct writer for type `$1B`; this remains possible through the generic action-record copy or another producer outside this VM's direct writer set. The copied record's authored type and parameter values are unavailable here.

## Request consumer and handoff

The interpreter's `$01` handler at `$85:B53D` (`BattleOpDispatchAction`) saves script context, calls `$81:A832`, and after return clears the action-work span through `$85:CCCE`. The action-code field is therefore consumed before that cleanup.

At `$81:A832`, `Lufia2BattleDispatchAction` first calls `$85:CD8C`, which copies the 136-byte action-work record `$7F:F44E..$7F:F4D5` to the saved span beginning `$7F:F4D6`. It then reads the 16-bit target mask at `$7F:F450` into `$0A5D`, invokes target resolution `$81:B228`, and stores the resulting byte back at `$F450`. Next it reads the action-type byte at `$F454`, masks with `$1F`, doubles the index, and reads a 16-bit handler address from `$81:A867`. The 32 table entries are present as `db` bytes in the checked-in USA listing and are extracted in the [action-type table report](battle-action-type-dispatch-table.md). All 32 IDs join to 18 unique named handlers. This is listing/source evidence; the retail ROM bytes and authored type occurrence are not independently validated.

`$F456` is the action parameter at work offset +8. Downstream handler modules alias this same field as `HANDLER_PARAMETER`, `SPECIAL_PARAMETER`, or other local names, and read it at byte or word width depending on the action path. For example, the attack handler reads a word there for its item/record ID, spell handling reads a byte for a spell ID, and special-action paths include 16-bit reads. This confirms the field survives into handler execution, but its meaning and read width are selected by the dispatched path; the request writer's own width does not guarantee the consumer width. See the [battle dispatcher source](../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_action_dispatch.c) and [handler source](../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_action_handlers.c).

### Synthetic request-to-dispatch check

`tools/battle_action_dispatch_request_test.c` executes the actual `Lufia2BattleDispatchAction` with synthetic child services for all 256 action-type bytes. Its synthetic pointer table maps every row to `$81:A8A7` except type `$05`, which uses the checked-in USA listing's `$81:AB07` entry for `Lufia2BattleContinueAction`. Controlled children stage actor `$20` and a per-case target mask; type `$05` reaches the actual Continue handler and its `$81:B057` RunAction child. The dispatcher masks type to five bits, forwards the target mask to `$7E:0A5D`, and returns with stack and CPU context restored. A second case stages a non-`$20` actor, returns battler index zero from `$81:B2B5`, and sets status bit `$20`; the actual dispatcher takes its no-turn branch to `$81:A8A7` after three child calls. These cases verify selector arithmetic, one listing-backed handler join, and the dispatch-time no-turn guard from prepared synthetic records. They do not validate retail pointer-table bytes, real RunAction effects, authored status records, or a full script-VM-to-action-handler runtime route.

## Party action record producer cross-check

The non-script producer uses a different staging record whose field offsets align with the dispatcher's work-record fields. `WRAM_BATTLE_STAGED_ACTION` is `$1B7F`; its source fields are actor `+$00`, target mask `+$02`, type `+$04`, parameter `+$06`, and priority `+$08`. `Lufia2BattlePublishPartyAction` selects a record with `$85:CDFA`, then copies only staged words at offsets `0,2,6,8` to `$7F:0000+X` at destination offsets `0,2,6,8`. In the dispatcher work layout based at `$7F:F44E`, type and parameter occupy `$F454` and `$F456`, matching those selected-record destination offsets. The priority word is not part of this four-word copy; queue insertion handles it separately. The exact long-pointer initialization that connects the selected record to the dispatcher's work base remains unverified, as documented in the [target-action report](battle-target-action-hp-mp-and-status.md).

The source constants and party-command writes provide these concrete party-side type producers: Attack=`1`, Spell=`2`, Item=`3`, Defend=`4`, and IP=`8`. The selected-turn builder writes type `$0F`; `NONE=0` is written when command selection is initialized. The internal party command-input values (Spell `0`, Attack `3`, IP `6`, Item `9`, Defend `12`) are a separate enumeration and must not be confused with the dispatched action type. Attack stages the first equipment word from the selected party record at `+$66` as its parameter; Spell maps the picked submenu row through a data pointer and stores a byte with a zero high byte; Item stores the selected item's 9-bit ID ORed with `$0200`; IP stores the picked submenu's word parameter. Defend writes no new parameter in the shown branch. The listing table confirms the party-producer join: type `1` → Attack, `2` → BeginSpell, `3` → BeginItem, `4` → Defend, and `8` → IP. These type IDs are distinct from the separate internal command-input values. Non-party producers and parameter meanings outside the traced paths remain open.

One later route reinforces that distinction. In `Lufia2BattlePrepareAction` at `$81:A79A`, if the actor record's `BATTLE_STATUS_TURN_SELECTED` bit `$10` is set, the routine writes `$0F` to `$F454` and sets its local `route=false`, skipping the normal `ActionRoute` call to `$85:CDD0`. The branch has already cleared target-request gate `$0A5B`, so it proceeds to `$81:A832`; `$0F` reaches the same masked dispatch lookup. The listing table maps `$0F` to `Lufia2BattleFollowupAction`. The complete semantics of the selected-turn route and the authored contexts that reach it remain open.

`Lufia2BattleFollowupAction` (`$81:AF37`) then branches on actor marker `$10`: the Capsule marker bypasses the party-weapon parameter read and transfers register D to `$F456` with `TDC`; its entry/child context checks keep D at zero, so this branch writes parameter `$0000`. It then writes action type `1` (`BATTLE_ACTION_ATTACK`) and re-enters dispatch at `$81:A832`. This is a Capsule-actor branch for a follow-up Attack; it does not select action type `$0B/$1B`, the two action-table entries for `Lufia2BattleCapsuleAction`. Authored reachability remains unknown. See the [Capsule battle report](capsule-monster-battle-link-and-turn.md).

`tools/battle_capsule_followup_parameter_test.c` exercises both the Capsule-marker zero-parameter branch and a party-marker weapon parameter branch against the actual handler with synthetic children. It does not populate any retail action record or establish that a Capsule follows this route in authored battle data.

## Confirmed flow boundary

The request record is read by battle action preparation/dispatch routines. The dispatcher masks action type to five bits and selects a handler from its pointer table. For a selected action, the target-preparation path then copies and updates per-target action work before calling the target-application routine. The available source establishes this chain, but does not show that the script request record itself directly contains HP change, hit chance, variance, or status chances.

## Synthetic VM-to-request trace

Added `tools/battle_script_vm_action_request_test.c`, which calls the actual `$85:B452` interpreter on nineteen short synthetic streams. The fixture seeds the VM's direct-page cursor at `$00:8000` / bank `$96`, sets the script jump origin, and installs only the required synthetic handler-table rows. Opcode `$28` writes 16-bit code `1` and argument `0`; `$2B` reads a 16-bit operand `$1234`, writes code byte `3`, and leaves the fixture code high byte in place; `$3E` reads byte `$7A`, writes code byte `11` and argument byte `$7A`, preserving the fixture high bytes; `$53/$54` read byte operands `$4C/$A2` and write 16-bit code/argument pairs `9/$004C` and `25/$00A2`. The no-operand `$29/$2A/$2E/$41` cases write code bytes `4/6/13/12` and preserve both the initialized argument word and code high byte. For `$21`, the fixture supplies distance `$0102`, movement value `$0033`, and byte `$07`; the VM writes action code `5`, preserves the argument, consumes all operands, and writes the expected movement record fields. For `$22`, synthetic statistic-offset rows select fixture values `7` and `11`; combined with movement value `3`, the source adds to `21` and stores its 16-bit negation `$FFEB` in `$F462`, while requesting code `10`. The nonzero `$F462` `$37` branch writes code `1`, the current direct-page value `0` as argument, and `$F464=$0040`; the zero branch uses synthetic stat values `5` and `9` plus `$F4CA=2`, then stores `$FFF0`. For `$2D`, the capacity callback returns each state: available writes code `7` and enemy byte `$2C`; unavailable preserves action code `$A5A5` and argument `$BBBB` while setting condition `$0002`. For `$2C`, spell ID `$2A` resolves through synthetic pointer/record data to cost `4`. Actor MP `3` writes code `2`, argument `$2A`, and condition `2`; MP `5` with the synthetic blocking-status bit clear writes code `18`, preserves the actor-derived condition, loads the spell record/name path, and sets the wait counter to `120`. Added boundary fixtures show that MP exactly equal to cost (`4`) is usable, while the same MP sufficiency with the blocking-status bit set writes code `2` and condition `2`; failed casts leave the battle wait counter at zero. These four usability combinations use synthetic data and do not establish authored spell-table or actor values. Each stream ends with `$00`, returns at `$85:B482`, and restores the tested stack, DBR, and width state. All nineteen cases pass.

This verifies fourteen distinct source-defined VM opcodes (seventeen cases) through to visible action requests using synthetic code bytes, stat-offset rows, spell-record data, capacity results, and dispatch entries. The dedicated `$81:A79A` integration follows a synthetic enemy turn through actual action preparation, `$81:B1C9`, `$81:FAC9`, `$85:B452` opcode `$21`, `$81:A832`, and `Lufia2BattleContinueAction` (`$81:AB07`) to its controlled `$81:B057` RunAction child. It checks the `$96` script cursor, bank-$97 battler record lookup, action type `$05`, unchanged parameter, resolved target request, and restored CPU state. A second case sets record status `$20` and confirms `$81:A79A` returns at `$81:A7E2` before enemy script loading or dispatch. Turn-executor compositions enter actual `$81:890A` with a `$FF` tombstone, two synthetic live enemy entries, and a zero terminator. With follow-up carry clear, the executor processes both enemy records, advances to the terminator, and runs post-queue children; with carry set, it stops after the first enemy before cursor advance and does not load the second. Both paths finish common cleanup at `$81:895D`. Queue/script/record/table bytes and child services are synthetic; these cases validate source route composition but do not establish authored `$21` occurrence or retail data/effects. `$2C` uses only synthetic spell/stat data. The VM also has an entry precondition: `$85:B452` consumes the cursor already supplied in direct-page `$BB..$BD`; its loop refreshes battler variable bases but does not initialize that cursor from the `$0A48` caller-save fields. Those fields are read by the separate script-return handler `$85:BDB2`.

## Open points

- Authored type occurrence, script-bank origins, and complete direct-caller order.
- Full meaning of the condition and argument fields for each action type.
- Which action handlers construct each per-target field and which instead use a script or table.
- Original ROM values and runtime outcomes are not independently validated here.
