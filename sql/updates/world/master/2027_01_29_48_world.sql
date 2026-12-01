-- creature: spawn columns the loader has to correct at every start, and eleven spawns on maps that are not in 7.3.5.
--
-- Startup errors removed (75 lines):
--   "Table `creature` have creature (GUID: N Entry: N) with `phaseid` 16013 does not exist, set to 0" (31 of 32)
--   "Table `creature` has creature (GUID: N Entry: N) with invalid `curHealthPct` 623, set to 100." (31)
--   "Table `creature` has creature (GUID: N) that spawned at nonexistent map (Id: N), skipped." (11)
--   "... `MovementType`=1 (random movement) but with `wander_distance`=0 ..." (1) and
--   "... `MovementType`=0 (idle) have `wander_distance`<>0, set to 0." (1)
--
-- 1. Phase 16013 ("Stormwind Keep - See Guards and Nobles inside the Keep") is not in Phase.db2 7.3.5.26972 (highest
--    id 10454); a later expansion moved the keep's guards and nobles into it. The 31 spawns are the only spawns of
--    these NPCs at their positions (no unphased twin within 3 yards), and the references have the keep's guards
--    unphased, so the spawns are kept and the phase is cleared - what the loader does today.
--    Not changed: spawn 650075 (phase 21673 on map 1860), whose 7.3.5 phase is unknown (1 line stays).
-- 2. 31 Training Targets (53714 / 57873) have curHealthPct 623, a leftover absolute health value; 100 is what the
--    loader uses.
-- 3. Maps 2106 (the later Warsong Gulch), 1642 and 1643 are not in Map.db2 7.3.5.26972. The loader skips the eleven
--    spawns; they are removed together with their two creature_addon and two game_event_creature rows. The creature
--    templates (61750, 13116, 13117, 40435) are 7.3.5 templates and stay.
-- 4. Movement columns set to what the loader already uses.
--
-- Rows: 31 + 31 + 2 updated, 11 + 2 + 2 deleted. Validated with a rolled back dry run on the test database.

UPDATE `creature` SET `PhaseId`=0 WHERE `PhaseId`=16013 AND `guid` IN (
    314265, 314266, 314267, 314268, 314269, 314271, 314272, 314273, 314275, 314276, 314278, 314281, 314283, 314284, 314285, 314286, 314287, 314288,
    314289, 314290, 314291, 314295, 314296, 314297, 314298, 314299, 314302, 314303, 314304, 314305, 452571
);

UPDATE `creature` SET `curHealthPct`=100 WHERE `curHealthPct`=623 AND `id` IN (53714, 57873) AND `guid` IN (
    450070, 450188, 450190, 450193, 450194, 450198, 450199, 450200, 450201, 450202, 450203, 450204, 450205, 450206, 450208, 450209, 450210, 450211,
    450212, 450216, 450217, 450218, 450219, 450222, 450223, 450224, 450225, 450226, 450227, 450264, 450265
);

DELETE FROM `creature_addon` WHERE `guid` IN (7000026, 7000027)
    AND `guid` IN (SELECT `guid` FROM `creature` WHERE `map`=2106);
DELETE FROM `game_event_creature` WHERE `guid` IN (7800000, 7800001)
    AND `guid` IN (SELECT `guid` FROM `creature` WHERE `map` IN (1642, 1643));
DELETE FROM `creature` WHERE `map` IN (2106, 1642, 1643)
    AND `guid` IN (7000000, 7000002, 7000008, 7000009, 7000014, 7000017, 7000021, 7000026, 7000027, 7800000, 7800001);

UPDATE `creature` SET `MovementType`=0 WHERE `guid`=6003382 AND `id`=125505 AND `MovementType`=1 AND `wander_distance`=0;
UPDATE `creature` SET `wander_distance`=0 WHERE `guid`=7001449 AND `id`=125253 AND `MovementType`=0 AND `wander_distance`<>0;
