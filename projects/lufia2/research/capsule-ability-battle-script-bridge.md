# Capsule ability flags and battle-script bridge

## Scope and evidence

This report connects the battle-script Capsule ability opcodes `$3F/$40` to the party/menu ability-learning code. Evidence is the pinned `battle/battle_script.c`, `party/capsule.c`, `party/capsule_abilities.c`, `menu/menu_capsule_selection.c`, `menu/menu_inventory_capsule_callers.c`, and `system/wram.h`, identified in [SOURCE_BASIS.md](../SOURCE_BASIS.md). It does not use original table bytes or a ROM runtime.

## Shared selected-ID/form state

- `WRAM_CAPSULE_SELECTED_ID` is `$7E:11A3`; `WRAM_CAPSULE_SELECTED_FORM` is `$7E:11A4`.
- The capsule menu selection path writes the selected ID from the menu selection value and writes or refreshes the selected form. The inventory caller initializes a newly opened Capsule to form `1` and assigns its selected ID.
- Source search finds the battle-script ability helper reading both fields, while battle setup/action code does not directly write them in the searched source paths. This establishes shared storage, but not that the menu-selected Capsule always equals the Capsule pointer currently installed for battle.

## Learned flags and form grouping

The saved learned-skill word per Capsule is at `$7E:11CA + 2*selectedID`. `party/capsule.c` names this base `SKILL_FLAGS`; the battle VM reads the same address through `WRAM_CAPSULE_FLAG_BYTES + 8 + 2*selectedID`.

`BattleScriptCapsuleAbilities` loads the selected-ID word, reads the selected form byte, and shifts the learned word right by three bits for each form step beyond form `1`; it then masks with `$0007`. Therefore the source representation exposes a three-bit learned-ability group for the selected form:

- form `1`: learned word bits 0–2;
- form `2`: bits 3–5 shifted down to 0–2;
- each further positive form advances another three-bit group.

The helper does not read the ROM availability mask or the ability-name record. It returns saved learned bits. Separately, `CapsuleSkillMask` and `Lufia2CapsuleBuildAbilityMask` select a form-dependent availability mask from `$8E:D8C3`; `Lufia2CapsuleReadAbilityByte` combines that mask with the Capsule record's skill slots, and `Lufia2CapsuleUnlockAbility` adds a bit to the same learned-flags word. Availability, learned state, and ability-record text are separate stages.

Synthetic actual-VM fixtures exhaust each of the 16 source-word one-hot bits across forms 1–6. The extracted result matches `(word >> (3 * (form - 1))) & 7` for those cases. With word `$FFFF`, form 6 returns `$01`, while forms 7 and 255 return zero after the 16-bit shifts. This validates the recovered slice arithmetic for the tested width/form space, not the retail learned word or whether forms 7/255 are reachable. The existing form-zero fixture returns zero from `$FFFF` after the source's 16-bit decrement loop. `tools/capsule_unlock_battle_vm_integration_test.c` now composes actual `Lufia2CapsuleUnlockAbility` and its mask/flag/record children with the actual battle VM `$3F` learned-ability branch over the same WRAM bus. A present synthetic ability record sets learned word `$0008` for Capsule ID 2/form 2/ability 3, which the battle VM sees as form-group bit 0 and branches on; an absent record leaves flags zero and falls through. Both cases preserve the cross-bank WRAM alias and check stack/DBR/width state. This confirms the source-level shared flag contract only, not authored table entries or which Capsule is active in real battle.

## Battle opcode behavior

- `$40 CAPSULE_ABILITIES` computes the three learned bits for the selected ID/form and writes the result through its one-byte battle-script variable selector.
- That selector uses the shared variable writer: bit 7 clear selects global word variables, while bit 7 set selects one of two local bases at DP `$BE/$C1` according to `$0A52`. The bases are built from script context `$0A13` and the selected actor table. Synthetic VM fixtures exhaust selector bytes 0–255, including global `$7F→$7F:F50C`, local `$80→$7E:0115`, and local `$FF→$7E:0313`; local context/base choice is varied and its `$0A80/$0A64` table row is seeded. The actual retail actor pointers, context, and authored selectors remain unverified.
- `$3F JUMP_IF_CAPSULE_ABILITY` reads one immediate selector byte, builds an 8-bit one-hot mask by starting at `$01` and shifting as its decrement loop runs, then tests that mask against the same three-bit learned result. The two-byte branch-or-skip word is consumed on either outcome.
- Since the result is masked to three bits, only one-hot positions 0–2 can match a learned bit. The source does not validate the immediate selector before constructing the one-hot value.

## Bounds and open questions

- Both the battle helper and party skill-mask routine reduce selected form by one and shift in a decrement loop; neither path locally clamps the form first. For form zero, 16-bit decrement wraps to `$FFFF` and the loop can run 65,536 iterations before reaching zero. Valid menu paths initialize/refresh forms, but no table/runtime evidence here establishes every battle entry state.
- The table at `$8E:D8C3`, per-form ability records, and original learned-bit values remain unavailable for this check.
- The direct relation between `$7E:11A3/$11A4` and the active battle Capsule record pointer `$0A6C` is unresolved. Do not infer the active Capsule's species/form from the shared selected fields alone.
- No authored battle script sample establishes which `$3F/$40` selectors occur or whether form-zero behavior is reachable.
