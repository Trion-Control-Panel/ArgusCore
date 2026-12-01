-- areatrigger (server-side spawns): move the Warsong Gulch / Arathi Basin triggers to the 7.3.5 maps and drop a
-- difficulty the maps do not have.
--
-- 1) Maps 2106 / 2107 are the Battle for Azeroth remakes of Warsong Gulch / Arathi Basin and are not in Map.db2
--    7.3.5.26972 (the last map is 1903). The battleground scripts and `battleground_scripts` were already moved to the
--    Legion maps 489 / 529 (2026_07_31_31_world.sql), but six static area trigger spawns stayed behind:
--    "Table `areatrigger` has listed an invalid position: SpawnId: N, MapId 2106/2107" (6 lines).
--      35, 36 (map 2106): the Warsong Gulch flag capture points. battleground_warsong_gulch.cpp resolves its capture
--        points from exactly these static spawns (AT_CAPTURE_POINT_ALLIANCE = 30, AT_CAPTURE_POINT_HORDE = 31 in
--        OnAreaTriggerCreate), so without them a flag cannot be captured.
--      30-33 (map 2107): the four Arathi Basin buff triggers (areatrigger_battleground_buffs).
--    The remakes kept the coordinates of the original maps (the flag rooms at 1540.4 1481.2 / 917.3 1434.0 and the
--    Farm / Gold Mine / Lumber Mill / Blacksmith buff spots are the classic positions), so only MapId changes.
--    Maps 489 and 529 have a MapDifficulty row for difficulty 0, which is what the spawns use, like the Twin Peaks
--    (726) and Eye of the Storm (566) rows next to them.
-- 2) Eight dungeon exit triggers list difficulty 24 (Timewalking) for maps that have no MapDifficulty row for it in
--    7.3.5: "Table `areatrigger` has areatrigger (GUID: N) has unsupported difficulty 24 for map (Id: M)." (8 lines).
--    The loader already ignores the token and spawns the trigger in the remaining difficulties; the list is corrected.
-- Source: client Map.db2 / MapDifficulty.db2 7.3.5.26972; the battleground scripts in src/server/scripts/Battlegrounds.
-- Rows: 6 + 8 = 14 updated, each UPDATE keyed by SpawnId and the old value (idempotent).

UPDATE `areatrigger` SET `MapId` = 529 WHERE `SpawnId` IN (30, 31, 32, 33) AND `MapId` = 2107;
UPDATE `areatrigger` SET `MapId` = 489 WHERE `SpawnId` IN (35, 36) AND `MapId` = 2106;

UPDATE `areatrigger` SET `SpawnDifficulties` = '1,2,8,23' WHERE `SpawnId` IN (203, 217, 219, 221, 223, 225, 226) AND `SpawnDifficulties` = '1,2,8,23,24';
UPDATE `areatrigger` SET `SpawnDifficulties` = '8,23,2' WHERE `SpawnId` = 213 AND `SpawnDifficulties` = '8,23,2,24';
