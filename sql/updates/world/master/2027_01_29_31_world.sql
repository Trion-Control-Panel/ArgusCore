-- areatrigger_teleport: dungeon finder entrance positions for 9 instance maps that had none.
--
-- What was wrong: LFGMgr::LoadLFGDungeons takes the teleport-in position of a dungeon from `lfg_dungeon_template` or,
--   when there is none, from the first `areatrigger_teleport` row whose WorldSafeLocs target is on the dungeon map.
--   These maps had neither, so 42 LFGDungeons rows logged "Failed to load dungeon ... cant find areatrigger for map N"
--   and a queue pop would teleport to (0, 0, 0): Halls of Valor (1477: 1193, 1194), Vault of the Wardens (1493: 1043,
--   1044), Black Rook Hold (1501: 1204, 1205), Seat of the Triumvirate (1753: 1535), Antorus (1712: 1610-1613,
--   1640-1642), Skyreach (1209: 779, 780, 1010), Throne of Thunder (1098: 610-613, 633, 634, 835-838), Hellfire Citadel
--   (1448: 982-989, 1366-1370) and Ahn'Qiraj Terrace (734: 299, 310 Prince Sarsarun, the 4.0.3 Elemental Unrest event).
-- Negative ids are teleport-destination-only keys (no client AreaTrigger.db2 entry is looked up for them, see
--   ObjectMgr::LoadAreaTriggerTeleports / GetMapEntranceTrigger and 2026_08_01_04_world.sql, which added the first 25).
-- Source:
--   -5/-6, -15/-16, -25/-26, -46/-47 and 10157: identical rows in the AshamaneCore and DestinyCore world dumps
--     (same id, PortLocID and name in both). 10157 is a real client area trigger (AreaTrigger.db2 7.3.5.26972).
--   -101..-104: no reference row exists. PortLocID is the client's own entrance location for the map, picked by its
--     WorldSafeLocs.db2 name (7.3.5.26972): 6161 "7.3 Argus Raid - Entrance", 4485 "Thunder King Raid - Entrance
--     Target", 5022 "6.2 Hellfire Raid - Zone In Location", 4331 "Ahn'Qiraj Terrace - Sarsarun Event Entrance".
--     The ids -101.. are free keys chosen outside the range the reference cores use (-3..-47).
-- Rows: 13 (9 entrances, 4 exits). The exit rows only mirror the reference data; nothing reads them yet.
-- Validation: every PortLocID exists in WorldSafeLocs.db2 and lies on the expected map (entrances on 1501, 1477, 1493,
--   1753, 1209, 1712, 1098, 1448, 734; exits on 1220, 1220, 1220, 1669); none of the ids existed in the table; a
--   simulation of the loader over LFGDungeons.db2 + MapDifficulty.db2 + the live tables drops from 196 to 154 failing
--   rows, and all 154 are on scenario / pvp maps.

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (-5, -6, -15, -16, -25, -26, -46, -47, -101, -102, -103, -104, 10157);
INSERT INTO `areatrigger_teleport` (`ID`, `PortLocID`, `Name`) VALUES
(-5, 5352, 'Black Rook Hold Entrance'),
(-6, 5353, 'Black Rook Hold Exit'),
(-15, 5098, 'Halls of Valor Entrance'),
(-16, 5099, 'Halls of Valor Exit'),
(-25, 5105, 'Vault of the Wardens Entrance'),
(-26, 5104, 'Vault of the Wardens Exit'),
(-46, 6048, 'Seat of the Triumvirate Entrance'),
(-47, 6112, 'Seat of the Triumvirate Exit'),
(10157, 4698, 'Skyreach Entrance'),
(-101, 6161, 'Antorus, the Burning Throne Entrance'),
(-102, 4485, 'Throne of Thunder Entrance'),
(-103, 5022, 'Hellfire Citadel Entrance'),
(-104, 4331, 'Ahn''Qiraj Terrace - Prince Sarsarun Event Entrance');
