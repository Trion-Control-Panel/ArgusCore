-- world_state: 2338 / 2339 (flag carried indicators) also belong to Twin Peaks (map 726).
--
-- Both rows were registered for map 489 only. WorldStateMgr::SetValue ignores a world state on a map that is not in its MapIDs,
-- so on Twin Peaks the score frame never showed that a flag was taken. WorldStateUI.db2 26972 uses the two world states for both
-- maps: rows 2 / 3 (MapID 489, StateVariable 2339 / 2338) and rows 289 / 292 (MapID 726, StateVariable 2339 / 2338, "Horde flag
-- has been picked up" / "Alliance flag has been picked up"). The other Warsong Gulch world states (1545, 1546, 1581, 1582, 1601,
-- 4247, 4248) already list both maps.
-- Rows: 2 updated. Validated with a rolled back dry run on the test database.

UPDATE `world_state` SET `MapIDs` = '489,726', `Comment` = 'Warsong Gulch/Twin Peaks - Horde flag control state' WHERE `ID` = 2338 AND `MapIDs` = '489';
UPDATE `world_state` SET `MapIDs` = '489,726', `Comment` = 'Warsong Gulch/Twin Peaks - Alliance flag control state' WHERE `ID` = 2339 AND `MapIDs` = '489';
