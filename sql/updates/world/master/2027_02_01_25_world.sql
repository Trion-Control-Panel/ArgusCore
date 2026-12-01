-- gameobject: the doors of Warsong Gulch on its 7.3.5 map (489).
--
-- 2027_01_30_01 left them out because the battleground script then only knew the door entries of the 8.1.5 remake. The script
-- now opens the 7.3.5 doors: 179918 - 179921 (Alliance base), 179916 / 179917 (Horde base) and four Ghost Gates 180322 (the
-- collision behind a door: two per base). All seven templates are in this database from 7.x sniffs (VerifiedBuild 16992 / 22522).
-- Entries, positions and rotations are those of BattlegroundWS::SetupBattleground (BG_WS_OBJECT_DOOR_A_1 .. H_4), identical in
-- AshamaneCore and DestinyCore; the same lines are in TrinityCore-Cata and SkyFire 5.4.8. Facings are brought into 0..2pi and
-- the two quaternions with a negative w are written with the opposite sign (same rotation).
-- The doors belong to the two flag rooms: 19 - 57 yards from the Alliance start 769 (1523.81 1481.76 352.01) and the Horde
-- start 770 (933.33 1433.72 345.54) of WorldSafeLocs.db2 26972.
-- The flags are not database spawns: a flag stand deletes itself when it is taken, the script creates them (see the .cpp).
-- Guids 44000030 - 44000039 were free. Rows: 10 gameobject. Validated with a rolled back dry run on the test database.

DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 44000030 AND 44000039;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 44000030 AND 44000039;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(44000030, 179918, 489, 3277, 3277, '0', 0, 0, 0, -1, 1503.335, 1493.466, 352.1888, 3.115414, 0, 0, 0.9999143, 0.01308903, 7200, 255, 1, '', NULL, 0), -- Alliance door 1
(44000031, 179919, 489, 3277, 3277, '0', 0, 0, 0, -1, 1492.478, 1457.912, 342.9689, 3.115414, 0, 0, 0.9999143, 0.01308903, 7200, 255, 1, '', NULL, 0), -- Alliance door 2
(44000032, 179920, 489, 3277, 3277, '0', 0, 0, 0, -1, 1468.503, 1494.357, 351.8618, 3.115414, 0, 0, 0.9999143, 0.01308903, 7200, 255, 1, '', NULL, 0), -- Alliance door 3
(44000033, 179921, 489, 3277, 3277, '0', 0, 0, 0, -1, 1471.555, 1458.778, 362.6332, 3.115414, 0, 0, 0.9999143, 0.01308903, 7200, 255, 1, '', NULL, 0), -- Alliance door 4
(44000034, 180322, 489, 3277, 3277, '0', 0, 0, 0, -1, 1492.347, 1458.34, 342.3712, 6.248279, 0, 0, -0.01745246, 0.9998477, 7200, 255, 1, '', NULL, 0), -- Ghost Gate - Alliance door 2
(44000035, 180322, 489, 3277, 3277, '0', 0, 0, 0, -1, 1503.466, 1493.367, 351.7352, 6.248279, 0, 0, -0.01745246, 0.9998477, 7200, 255, 1, '', NULL, 0), -- Ghost Gate - Alliance door 1
(44000036, 179916, 489, 3277, 3277, '0', 0, 0, 0, -1, 949.1663, 1423.772, 345.6241, 5.707505, -0.01673368, -0.004956111, -0.2839723, 0.9586737, 7200, 255, 1, '', NULL, 0), -- Horde door 1
(44000037, 179917, 489, 3277, 3277, '0', 0, 0, 0, -1, 953.0507, 1459.842, 340.6526, 4.286565, -0.1971825, 0.1575096, -0.8239487, 0.5073641, 7200, 255, 1, '', NULL, 0), -- Horde door 2
(44000038, 180322, 489, 3277, 3277, '0', 0, 0, 0, -1, 949.9523, 1422.751, 344.9273, 0, 0, 0, 0, 1, 7200, 255, 1, '', NULL, 0), -- Ghost Gate - Horde door 1
(44000039, 180322, 489, 3277, 3277, '0', 0, 0, 0, -1, 950.7952, 1459.583, 342.1523, 0.05235988, 0, 0, 0.02617695, 0.9996573, 7200, 255, 1, '', NULL, 0); -- Ghost Gate - Horde door 2
