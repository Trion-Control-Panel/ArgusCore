-- Remove a graveyard pair and a teleport location that point at later-expansion client data.
--
--   * graveyard_zone 7052 / 7053 (ghost zone 10218, "Warsong Gulch - Alliance / Horde Graveyard") and their two
--     conditions (SourceType 27, SourceGroup 10218): the graveyards of the Battle for Azeroth Warsong Gulch remake.
--     WorldSafeLocs.db2 7.3.5.26972 ends at id 6453 and AreaTable.db2 has no area 10218:
--     "Table `graveyard_zone` has a record for non-existing graveyard (WorldSafeLocsID: N), skipped." (2 lines) and
--     "[Condition SourceType: 27 (Graveyard), SourceGroup: 10218, SourceEntry: N] ... does not exist in
--     `graveyard_zone`, ignoring." (2 lines). The 7.3.5 Warsong Gulch (zone 3277) keeps its own six rows (769-772,
--     809, 810), which are not touched. 2 + 2 rows deleted.
--   * game_tele 2166 "EmeraldDreamLegion" on map 2209: "Wrong position for id 2166 ... in `game_tele` table,
--     ignoring." (1 line). Map 2209 is not in Map.db2 7.3.5.26972 (the last map is 1903). 1 row deleted.
-- Source: client WorldSafeLocs.db2, AreaTable.db2, Map.db2 (logs/db2csv, triage.c_Map, triage.c_AreaTable).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 27 AND `SourceGroup` = 10218 AND `SourceEntry` IN (7052, 7053);
DELETE FROM `graveyard_zone` WHERE `ID` IN (7052, 7053) AND `GhostZone` = 10218;

DELETE FROM `game_tele` WHERE `id` = 2166 AND `map` = 2209;
