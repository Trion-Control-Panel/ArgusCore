-- Retake Faronaar (36811): the bonus objective's bar had nothing to fill it but Imp Mother Fecunda. Faronaar has no
-- sniffed spawns, so its Legion force is hand-placed on the navmesh inside the quest's map area: the bar's own credit
-- entries (Burning Hellion, Mo'arg Crusher, Lord Perdition, Blerg) and the mobs whose KillCredit is Legion Skyterror or
-- Mo'arg Crusher, plus the Legion Portals and Libram of Fel Knowledge books it counts.
-- The templates whose faction is the placeholder 35 (friendly) take 1786, the faction of the sniffed Faronaar demons.
UPDATE `creature_template` SET `faction`=1786 WHERE `entry` IN (89731, 103180, 103231, 103363, 90663, 106629) AND `faction`=35;

-- portals and librams are used once per player, then hidden from that player until they respawn
UPDATE `gameobject_template` SET `Data5`=1 WHERE `entry` IN (239676, 240323);

DELETE FROM `creature` WHERE `guid` BETWEEN 12201200 AND 12201238;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(12201200, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -681.00, 7239.40, 26.17, 6.00, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201201, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -646.50, 7273.40, 25.73, 5.63, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201202, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -619.40, 7271.60, 27.55, 4.90, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201203, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -592.40, 7268.70, 27.70, 0.74, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201204, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -559.10, 7271.30, 25.71, 2.19, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201205, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -529.30, 7240.10, 19.18, 4.55, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201206, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -501.10, 7209.20, 18.02, 5.00, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201207, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -470.10, 7239.80, 18.32, 4.10, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201208, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -439.90, 7239.40, 22.13, 0.28, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201209, 90660, 1220, 7334, 0, '0', 0, 0, 0, 0, -409.70, 7239.60, 21.49, 1.42, 120, 6, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201210, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -647.50, 7302.70, 26.25, 2.63, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201211, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -590.50, 7302.90, 30.20, 0.44, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201212, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -560.40, 7303.00, 32.42, 0.93, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201213, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -530.00, 7300.00, 32.75, 5.94, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201214, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -503.00, 7298.60, 29.69, 2.71, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201215, 90661, 1220, 7334, 0, '0', 0, 0, 0, 0, -469.70, 7297.20, 26.06, 2.94, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201216, 89731, 1220, 7334, 0, '0', 0, 0, 0, 0, -712.60, 7267.40, 26.14, 2.33, 120, 5, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201217, 89731, 1220, 7334, 0, '0', 0, 0, 0, 0, -679.40, 7268.70, 27.26, 2.35, 120, 5, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201218, 89731, 1220, 7334, 0, '0', 0, 0, 0, 0, -590.00, 7240.00, 28.60, 2.32, 120, 5, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201219, 89731, 1220, 7334, 0, '0', 0, 0, 0, 0, -528.60, 7209.50, 18.54, 4.65, 120, 5, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201220, 89731, 1220, 7334, 0, '0', 0, 0, 0, 0, -471.80, 7215.10, 18.13, 0.68, 120, 5, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201221, 103180, 1220, 7334, 0, '0', 0, 0, 0, 0, -554.60, 7331.90, 36.30, 4.41, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201222, 103180, 1220, 7334, 0, '0', 0, 0, 0, 0, -498.00, 7325.90, 38.85, 1.23, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201223, 103180, 1220, 7334, 0, '0', 0, 0, 0, 0, -440.00, 7300.00, 32.92, 0.08, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201224, 103180, 1220, 7334, 0, '0', 0, 0, 0, 0, -406.30, 7299.90, 28.69, 5.45, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201225, 103180, 1220, 7334, 0, '0', 0, 0, 0, 0, -382.10, 7296.30, 30.71, 5.14, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201226, 103231, 1220, 7334, 0, '0', 0, 0, 0, 0, -524.80, 7328.60, 38.70, 5.04, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201227, 103231, 1220, 7334, 0, '0', 0, 0, 0, 0, -474.70, 7331.00, 41.47, 4.07, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201228, 103231, 1220, 7334, 0, '0', 0, 0, 0, 0, -436.00, 7333.00, 42.56, 0.91, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201229, 103231, 1220, 7334, 0, '0', 0, 0, 0, 0, -406.20, 7329.20, 35.01, 1.89, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201230, 103231, 1220, 7334, 0, '0', 0, 0, 0, 0, -381.30, 7330.10, 40.71, 3.41, 120, 3, 0, 1, NULL, NULL, NULL, NULL, 0),
(12201231, 103176, 1220, 7334, 0, '0', 0, 0, 0, 0, -530.30, 7359.40, 42.14, 4.89, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201232, 103176, 1220, 7334, 0, '0', 0, 0, 0, 0, -469.20, 7364.50, 47.99, 4.66, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201233, 103176, 1220, 7334, 0, '0', 0, 0, 0, 0, -409.90, 7363.90, 43.39, 5.98, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201234, 103176, 1220, 7334, 0, '0', 0, 0, 0, 0, -590.00, 7330.00, 34.32, 3.85, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201235, 103363, 1220, 7334, 0, '0', 0, 0, 0, 0, -323.40, 7363.90, 28.78, 3.65, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201236, 103363, 1220, 7334, 0, '0', 0, 0, 0, 0, -348.00, 7271.00, 21.11, 3.75, 180, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201237, 90663, 1220, 7334, 0, '0', 0, 0, 0, 0, -441.20, 7388.50, 50.44, 1.63, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0),
(12201238, 106629, 1220, 7334, 0, '0', 0, 0, 0, 0, -620.30, 7335.00, 48.66, 4.08, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 12201200 AND 12201213;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(12201200, 239676, 1220, 7334, 0, '0', 0, 0, -619.90, 7238.70, 40.20, 1.28, 0, 0, 0.597195, 0.802096, 120, 255, 1, 0),
(12201201, 239676, 1220, 7334, 0, '0', 0, 0, -558.40, 7240.10, 27.20, 5.99, 0, 0, 0.146068, -0.989275, 120, 255, 1, 0),
(12201202, 239676, 1220, 7334, 0, '0', 0, 0, -500.20, 7240.90, 17.91, 5.93, 0, 0, 0.175676, -0.984448, 120, 255, 1, 0),
(12201203, 239676, 1220, 7334, 0, '0', 0, 0, -440.00, 7270.00, 24.50, 1.20, 0, 0, 0.564642, 0.825336, 120, 255, 1, 0),
(12201204, 239676, 1220, 7334, 0, '0', 0, 0, -501.20, 7361.60, 44.08, 3.09, 0, 0, 0.999667, 0.025793, 120, 255, 1, 0),
(12201205, 239676, 1220, 7334, 0, '0', 0, 0, -378.20, 7243.90, 22.22, 1.34, 0, 0, 0.620986, 0.783822, 120, 255, 1, 0),
(12201206, 239676, 1220, 7334, 0, '0', 0, 0, -349.00, 7243.90, 26.15, 1.51, 0, 0, 0.685289, 0.728272, 120, 255, 1, 0),
(12201207, 239676, 1220, 7334, 0, '0', 0, 0, -651.30, 7240.20, 26.11, 3.32, 0, 0, 0.996024, -0.089085, 120, 255, 1, 0),
(12201209, 240323, 1220, 7334, 0, '0', 0, 0, -529.50, 7269.40, 22.50, 3.99, 0, 0, 0.911367, -0.411595, 120, 255, 1, 0),
(12201210, 240323, 1220, 7334, 0, '0', 0, 0, -413.10, 7274.50, 20.47, 1.73, 0, 0, 0.761095, 0.648640, 120, 255, 1, 0);

-- Two of the eight Legion Portals above are up at a time
DELETE FROM `pool_template` WHERE `entry`=12201200;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(12201200, 2, 'Retake Faronaar - Legion Portals');

DELETE FROM `pool_members` WHERE `type`=1 AND `spawnId` BETWEEN 12201200 AND 12201207;
INSERT INTO `pool_members` (`type`, `spawnId`, `poolSpawnId`, `chance`, `description`) VALUES
(1, 12201200, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201201, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201202, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201203, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201204, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201205, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201206, 12201200, 0, 'Retake Faronaar - Legion Portal'),
(1, 12201207, 12201200, 0, 'Retake Faronaar - Legion Portal');
