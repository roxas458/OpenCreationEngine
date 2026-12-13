# 0.8.0 — Unified Quest, Dialogue & Scripting Systems

The in-process interactive path now requests the existing sandboxed Papyrus/Luau plugin. Converted scripts must be present, and the original four-script allowlist and VM budgets remain in force. If host initialization fails, the upstream plugin warns and leaves scripting off. No arbitrary Papyrus compatibility claim. Benchmark capture remains unchanged.

New gameplay modules read canonical rkyv records from the existing schema-9 SQLite pack. They do not parse a second ESM format or duplicate quest state. QUST INDX, DIAL QNAM, INFO TPIC/ANAM and CTDA presence, NPC_ PKID and PACK PKDT are exposed through developer commands. Localized text, dialogue branch selection, INFO fragment execution, conditions, schedules and original AI package execution are not implemented. Existing F7 terrain patrol remains experimental and separate from authored packages.

Quest start and stage commands share the exact Papyrus WorldState. Start attaches only allowlisted quest scripts; stages must exist in the original QUST. Manual transitions do not execute stage fragments or conditions. Script-driven native stages remain the upstream implementation. No automatic startup quests or story manager yet.

Inventory uses the same WorldState.items as Papyrus. Explicit one-time seeding from direct CNTO entries resolves placed references to NPC_/CONT bases, rejects template inventory, non-item forms and leveled lists, and refuses premodified inventories. AddItem rejects nonpositive and overflowing counts. No automatic full inventory population, equipment, pickup, trading or save persistence yet.

The bounded gameplay bus processes existing E activation and experimental proximity trigger enter/leave events in the Papyrus update chain before script time and effect application. Maximum 128 pending, 32 dispatched per frame, 128 audit lines. Trigger spheres are explicit diagnostic registrations, not original XPRM trigger volumes. Only a resident enabled ScriptedReference can emit; no leave event is invented on unload; reloading resets occupancy. No trigger dispatch during paused time, safe spawn or door crossing. The original host still applies enable/disable and logs unsupported lock/animation/map effects.

## Commands
Open the existing developer console. IDs are hexadecimal pack-local FormIDs; stage and radius are decimal.

    OceRecords QUST
    OceRecords INFO AFTER_HEX
    OceRecord FORM_HEX
    OceQuestStart QUST_HEX
    OceQuestStage QUST_HEX STAGE
    OceQuestState QUST_HEX
    OceSeedInventory REF_HEX
    OceInventory REF_HEX
    OceTrigger REF_HEX RADIUS
    OceEvents

Commands are registered when the Papyrus host initializes. No complete gameplay UI yet. All new state is session-local. The modules live in gameplay/ with hooks in the imported runtime. Original notices and source snapshots are retained.

Manual validation: rebuild host and Rust library as in 0.7.0; build oce_renderer_tests for the new record, queue and upstream activation tests. Verify real converted records, script attachment, activation and disable effects, trigger edges, inventory counts and quest state. No compilation or retail test was run for 0.8.0.
