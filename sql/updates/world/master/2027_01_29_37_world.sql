-- Black Temple / Ulduar: remove references to the 10 / 25 player raid sizes that 7.3.5 no longer has.
--
-- In MapDifficulty.db2 7.3.5.26972 Black Temple (564) and Ulduar (603) only have difficulty 14 (Normal) and 33
-- (Timewalking). The old sizes survive in two tables:
--   * access_requirement (564, 4), (603, 3), (603, 4): "Map N referenced in `access_requirement` does not have
--     difficulty D, skipped" (3 lines). All three rows are empty requirements (no level, item, quest or achievement),
--     so nothing is lost. 3 rows deleted.
--   * instance_encounters 609 (Illidan Stormrage) and 1130 (Algalon the Observer) name LFGDungeons rows 196 and 243 as
--     the dungeon they are the last boss of. Those client rows are the removed 25 / 10 player versions (DifficultyID 4
--     / 3) and are never loaded, and the loader then drops the WHOLE encounter: "... marked as final for invalid dungeon
--     id N, skipped!" (2 lines) - so neither boss is registered as a dungeon encounter (no encounter credit, no
--     dungeon-boss flag). lastEncounterDungeon is set to 0, as on the other bosses of both raids, so the encounters
--     load. The only LFGDungeons rows these maps have in 7.3.5 are the Timewalking raids 1533 / 1677, whose final
--     boss comes from LFGDungeons.FinalEncounterID and needs no row here. 2 rows updated.
-- Source: client MapDifficulty.db2, LFGDungeons.db2, DungeonEncounter.db2 (logs/db2csv), build 7.3.5.26972.

DELETE FROM `access_requirement` WHERE (`mapId` = 564 AND `difficulty` = 4) OR (`mapId` = 603 AND `difficulty` IN (3, 4));

UPDATE `instance_encounters` SET `lastEncounterDungeon` = 0 WHERE `entry` = 609 AND `lastEncounterDungeon` = 196;
UPDATE `instance_encounters` SET `lastEncounterDungeon` = 0 WHERE `entry` = 1130 AND `lastEncounterDungeon` = 243;
