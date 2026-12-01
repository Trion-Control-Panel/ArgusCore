-- gameobject / pool_template / pool_members: the objects of Arathi Basin on its 7.3.5 map (529), which had no spawn at all.
--
-- Positions are the constants of BattlegroundAB.h / BattlegroundAB.cpp, identical in AshamaneCore and DestinyCore (both 7.3.5 cores
-- spawn the battleground from C++ and have no rows on map 529); the same numbers are in TrinityCore-Cata and SkyFire 5.4.8.
-- 1. Five capture points (227420 Stables, 227522 Blacksmith, 227536 Farm, 227538 Gold Mine, 227544 Lumber Mill; templates in
--    2027_02_01_20) at BG_AB_NodePositions, rotation = sin / cos of half the facing as the reference code computes it.
--    The 7.3.5 client puts the map icon of each node 20 - 55 yards from these points (AreaPOI.db2 26972, ids 1612, 1618, 1623,
--    1628, 1632): the icon marks the building, the banner stands in front of it.
-- 2. The two start doors, 180255 ALLIANCE DOOR and 180256 HORDE DOOR (templates sniffed on 16992), at BG_AB_DoorPositions with
--    the reference rotations. battleground_arathi_basin.cpp opens and removes them when the battle starts.
-- 3. One buff spot per node at BG_AB_BuffPositions: speed 179871, regeneration 179904 and berserking 179905 (7.3.5 templates
--    with the StringId "bg_buff_object") in a pool of one, the way the buff spots of Eye of the Storm and Battle for Gilneas
--    are set up here (pools 800005 - 800011). The references pick one of the three at random as well. The client buff triggers
--    3866 - 3870 of map 529 (AreaTrigger.db2 26972, radius 4 - 5) are already bound to at_battleground_buffs (2027_01_30_02);
--    four reference positions are 0.4 - 1.3 yards from their trigger. The Lumber Mill one is 4.2 yards from trigger 3868, at the
--    edge of its radius, so that buff is placed on the client trigger itself (809.0077 1185.277 11.92161) with the reference
--    facing. Respawn time 90 seconds like every other battleground buff row of this database.
-- zoneId / areaId 3358 is AreaTable.db2 "Arathi Basin" (ContinentID 529). Guids 44000000 - 44000021 and pools 44000000 - 44000004
-- were free. Rows: 22 gameobject, 5 pool_template, 15 pool_members. Validated with a rolled back dry run on the test database.

DELETE FROM `pool_members` WHERE `type` = 1 AND `spawnId` BETWEEN 44000000 AND 44000021;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 44000000 AND 44000021;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 44000000 AND 44000021;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(44000000, 227420, 529, 3358, 3358, '0', 0, 0, 0, -1, 1166.785, 1200.132, -56.70859, 0.9075713, 0, 0, 0.4383712, 0.898794, 7200, 255, 1, '', NULL, 0), -- Capture Point - Stables
(44000001, 227522, 529, 3358, 3358, '0', 0, 0, 0, -1, 977.0156, 1046.616, -44.80923, 3.682644, 0, 0, 0.9636305, -0.2672382, 7200, 255, 1, '', NULL, 0), -- Capture Point - Blacksmith
(44000002, 227536, 529, 3358, 3358, '0', 0, 0, 0, -1, 806.1821, 874.2723, -55.99371, 3.97935, 0, 0, 0.9135455, -0.4067365, 7200, 255, 1, '', NULL, 0), -- Capture Point - Farm
(44000003, 227538, 529, 3358, 3358, '0', 0, 0, 0, -1, 1146.923, 848.1782, -110.917, 5.550147, 0, 0, 0.3583679, -0.9335804, 7200, 255, 1, '', NULL, 0), -- Capture Point - Gold Mine
(44000004, 227544, 529, 3358, 3358, '0', 0, 0, 0, -1, 856.1419, 1148.902, 11.18469, 3.97935, 0, 0, 0.9135455, -0.4067365, 7200, 255, 1, '', NULL, 0), -- Capture Point - Lumber Mill
(44000005, 180255, 529, 3358, 3358, '0', 0, 0, 0, -1, 1284.597, 1281.167, -15.97792, 0.7068594, 0.012957, -0.060288, 0.344959, 0.93659, 7200, 255, 1, '', NULL, 0), -- ALLIANCE DOOR
(44000006, 180256, 529, 3358, 3358, '0', 0, 0, 0, -1, 708.0903, 708.4479, -17.8342, 3.892086, 0.050291, 0.015127, 0.929217, -0.365784, 7200, 255, 1, '', NULL, 0), -- HORDE DOOR
(44000007, 179871, 529, 3358, 3358, '0', 0, 0, 0, -1, 1185.71, 1185.24, -56.36, 2.56, 0, 0, 0.9580159, 0.2867152, 90, 255, 1, '', NULL, 0), -- Speed Buff - Stables
(44000008, 179904, 529, 3358, 3358, '0', 0, 0, 0, -1, 1185.71, 1185.24, -56.36, 2.56, 0, 0, 0.9580159, 0.2867152, 90, 255, 1, '', NULL, 0), -- Food Buff - Stables
(44000009, 179905, 529, 3358, 3358, '0', 0, 0, 0, -1, 1185.71, 1185.24, -56.36, 2.56, 0, 0, 0.9580159, 0.2867152, 90, 255, 1, '', NULL, 0), -- Berserk Buff - Stables
(44000010, 179871, 529, 3358, 3358, '0', 0, 0, 0, -1, 990.75, 1008.18, -42.6, 2.43, 0, 0, 0.9373694, 0.3483369, 90, 255, 1, '', NULL, 0), -- Speed Buff - Blacksmith
(44000011, 179904, 529, 3358, 3358, '0', 0, 0, 0, -1, 990.75, 1008.18, -42.6, 2.43, 0, 0, 0.9373694, 0.3483369, 90, 255, 1, '', NULL, 0), -- Food Buff - Blacksmith
(44000012, 179905, 529, 3358, 3358, '0', 0, 0, 0, -1, 990.75, 1008.18, -42.6, 2.43, 0, 0, 0.9373694, 0.3483369, 90, 255, 1, '', NULL, 0), -- Berserk Buff - Blacksmith
(44000013, 179871, 529, 3358, 3358, '0', 0, 0, 0, -1, 817.66, 843.34, -56.54, 3.01, 0, 0, 0.9978362, 0.06574886, 90, 255, 1, '', NULL, 0), -- Speed Buff - Farm
(44000014, 179904, 529, 3358, 3358, '0', 0, 0, 0, -1, 817.66, 843.34, -56.54, 3.01, 0, 0, 0.9978362, 0.06574886, 90, 255, 1, '', NULL, 0), -- Food Buff - Farm
(44000015, 179905, 529, 3358, 3358, '0', 0, 0, 0, -1, 817.66, 843.34, -56.54, 3.01, 0, 0, 0.9978362, 0.06574886, 90, 255, 1, '', NULL, 0), -- Berserk Buff - Farm
(44000016, 179871, 529, 3358, 3358, '0', 0, 0, 0, -1, 1146.62, 816.94, -98.49, 6.14, 0, 0, 0.07153151, -0.9974383, 90, 255, 1, '', NULL, 0), -- Speed Buff - Gold Mine
(44000017, 179904, 529, 3358, 3358, '0', 0, 0, 0, -1, 1146.62, 816.94, -98.49, 6.14, 0, 0, 0.07153151, -0.9974383, 90, 255, 1, '', NULL, 0), -- Food Buff - Gold Mine
(44000018, 179905, 529, 3358, 3358, '0', 0, 0, 0, -1, 1146.62, 816.94, -98.49, 6.14, 0, 0, 0.07153151, -0.9974383, 90, 255, 1, '', NULL, 0), -- Berserk Buff - Gold Mine
(44000019, 179871, 529, 3358, 3358, '0', 0, 0, 0, -1, 809.0077, 1185.277, 11.92161, 5.44, 0, 0, 0.4092142, -0.9124384, 90, 255, 1, '', NULL, 0), -- Speed Buff - Lumber Mill
(44000020, 179904, 529, 3358, 3358, '0', 0, 0, 0, -1, 809.0077, 1185.277, 11.92161, 5.44, 0, 0, 0.4092142, -0.9124384, 90, 255, 1, '', NULL, 0), -- Food Buff - Lumber Mill
(44000021, 179905, 529, 3358, 3358, '0', 0, 0, 0, -1, 809.0077, 1185.277, 11.92161, 5.44, 0, 0, 0.4092142, -0.9124384, 90, 255, 1, '', NULL, 0); -- Berserk Buff - Lumber Mill

DELETE FROM `pool_template` WHERE `entry` BETWEEN 44000000 AND 44000004;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(44000000, 1, 'Arathi Basin - Buffs - Stables'),
(44000001, 1, 'Arathi Basin - Buffs - Blacksmith'),
(44000002, 1, 'Arathi Basin - Buffs - Farm'),
(44000003, 1, 'Arathi Basin - Buffs - Gold Mine'),
(44000004, 1, 'Arathi Basin - Buffs - Lumber Mill');

INSERT INTO `pool_members` (`type`, `spawnId`, `poolSpawnId`, `chance`, `description`) VALUES
(1, 44000007, 44000000, 0, 'Arathi Basin - Speed Buff - Stables'),
(1, 44000008, 44000000, 0, 'Arathi Basin - Food Buff - Stables'),
(1, 44000009, 44000000, 0, 'Arathi Basin - Berserk Buff - Stables'),
(1, 44000010, 44000001, 0, 'Arathi Basin - Speed Buff - Blacksmith'),
(1, 44000011, 44000001, 0, 'Arathi Basin - Food Buff - Blacksmith'),
(1, 44000012, 44000001, 0, 'Arathi Basin - Berserk Buff - Blacksmith'),
(1, 44000013, 44000002, 0, 'Arathi Basin - Speed Buff - Farm'),
(1, 44000014, 44000002, 0, 'Arathi Basin - Food Buff - Farm'),
(1, 44000015, 44000002, 0, 'Arathi Basin - Berserk Buff - Farm'),
(1, 44000016, 44000003, 0, 'Arathi Basin - Speed Buff - Gold Mine'),
(1, 44000017, 44000003, 0, 'Arathi Basin - Food Buff - Gold Mine'),
(1, 44000018, 44000003, 0, 'Arathi Basin - Berserk Buff - Gold Mine'),
(1, 44000019, 44000004, 0, 'Arathi Basin - Speed Buff - Lumber Mill'),
(1, 44000020, 44000004, 0, 'Arathi Basin - Food Buff - Lumber Mill'),
(1, 44000021, 44000004, 0, 'Arathi Basin - Berserk Buff - Lumber Mill');
