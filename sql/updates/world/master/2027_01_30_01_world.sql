-- Warsong Gulch (map 489): the 7.3.5 buff objects, their triggers and the two spirit guides.
--
-- Map 489 is the Warsong Gulch of 7.3.5.26972 and had no spawn at all: the base data carried the battleground on map
-- 2106 (the 8.1.5 remake, not in Map.db2 7.3.5), whose rows were removed by 2027_01_29_48 (creatures) and
-- 2027_01_30_00 (gameobjects) because the remake's positions do not fit the 7.3.5 terrain.
-- AshamaneCore and DestinyCore have no rows on map 489 either: both spawn the battleground from C++
-- (src/server/game/Battlegrounds/Zones/BattlegroundWS.cpp, identical in the two cores). That code is the source here.
--
-- 1. gameobject: 6 buff objects - entries, positions and rotations of BattlegroundWS::SetupBattleground (speed 179871,
--    regeneration 179904, berserking 179905, one of each per side). All three templates are in 7.3.5 and carry the
--    StringId "bg_buff_object" this core's buff handler looks for. Each position was checked against the 7.3.5 client
--    trigger of the same spot (AreaTrigger.db2 26972, radius 4): 0.2 - 0.7 yards away, 3.4 yards for the Horde side
--    regeneration buff / trigger 3708. Orientation is the reference angle brought into 0..2pi. Respawn time is the 90
--    seconds every other battleground buff row of this database uses (the reference constant is 180).
-- 2. areatrigger_scripts: the six client triggers of map 489 (3686, 3687 speed; 3706, 3708 regeneration; 3707, 3709
--    berserking) are bound to at_battleground_buffs, the script the buff triggers of Eye of the Storm, Twin Peaks,
--    Battle for Gilneas, Strand of the Ancients, Silvershard Mines and Temple of Kotmogu already use. Without the
--    binding a buff object cannot be picked up.
-- 3. creature: Alliance Spirit Guide 13116 and Horde Spirit Guide 13117 at the two graveyards of the map:
--    WorldSafeLocs.db2 26972 id 771 "Warsong Gulch - Alliance Rez Loc" and 772 "Warsong Gulch - Horde Rez Loc"
--    (positions read from the client file), with the facing BattlegroundWS.cpp gives them (3.124139 / 3.193953).
--    Their auras come from creature_template_addon, so no creature_addon row is needed.
-- zoneId / areaId 3277 is AreaTable.db2 "Warsong Gulch" (ContinentID 489). Difficulty 0 is the MapDifficulty row of
-- map 489. The guids are the ones the map 2106 rows used (free since the two deletes named above).
--
-- NOT added, because no 7.3.5 source fits this core's battleground script (see the report): the flags (the script
-- wants entries 227740 / 227741, which have no gameobject_template here or in either reference) and the doors (the
-- script only opens entries 309704, 309705, 309883, 352709, 352710, 242273; the 7.3.5 doors are 179916 - 179921 and
-- 180322 and would stay shut).
-- Rows: 6 gameobject, 6 areatrigger_scripts, 2 creature. Validated with a rolled back dry run on the test database.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 7000000 AND 7000005;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(7000000, 179871, 489, 3277, 3277, '0', 0, 0, 0, -1, 1449.93, 1470.71, 342.6346, 4.642575, 0, 0, -0.7313537, 0.6819983, 90, 255, 1, '', NULL, 0), -- Speed A
(7000001, 179871, 489, 3277, 3277, '0', 0, 0, 0, -1, 1005.171, 1447.946, 335.9032, 1.64061, 0, 0, 0.7313537, 0.6819984, 90, 255, 1, '', NULL, 0), -- Speed H
(7000002, 179904, 489, 3277, 3277, '0', 0, 0, 0, -1, 1317.506, 1550.851, 313.2344, 6.021386, 0, 0, -0.1305263, 0.9914448, 90, 255, 1, '', NULL, 0), -- Food A
(7000003, 179904, 489, 3277, 3277, '0', 0, 0, 0, -1, 1110.451, 1353.656, 316.5181, 5.602507, 0, 0, -0.333807, 0.9426414, 90, 255, 1, '', NULL, 0), -- Food H
(7000004, 179905, 489, 3277, 3277, '0', 0, 0, 0, -1, 1320.09, 1378.79, 314.7532, 1.186824, 0, 0, 0.5591929, 0.8290376, 90, 255, 1, '', NULL, 0), -- Berserk A
(7000005, 179905, 489, 3277, 3277, '0', 0, 0, 0, -1, 1139.688, 1560.288, 306.8432, 3.839724, 0, 0, -0.9396926, 0.3420201, 90, 255, 1, '', NULL, 0); -- Berserk H

DELETE FROM `areatrigger_scripts` WHERE `entry` IN (3686, 3687, 3706, 3707, 3708, 3709);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(3686, 'at_battleground_buffs'),
(3687, 'at_battleground_buffs'),
(3706, 'at_battleground_buffs'),
(3707, 'at_battleground_buffs'),
(3708, 'at_battleground_buffs'),
(3709, 'at_battleground_buffs');

DELETE FROM `creature_addon` WHERE `guid` IN (7000026, 7000027);
DELETE FROM `creature` WHERE `guid` IN (7000026, 7000027);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
    `currentwaypoint`, `curHealthPct`, `MovementType`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(7000026, 13116, 489, 3277, 3277, '0', 0, 0, 0, -1, 0, 1, 1406.653, 1564.74, 328.3257, 3.124139, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide
(7000027, 13117, 489, 3277, 3277, '0', 0, 0, 0, -1, 0, 1, 1061.6, 1377.09, 328.558, 3.193953, 7200, 0, 0, 100, 0, '', NULL, 0); -- Horde Spirit Guide
