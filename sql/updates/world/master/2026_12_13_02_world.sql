-- Terrace of Endless Spring (map 996): instance, boss and trash scripts (src/server/scripts/Pandaria/TerraceOfEndlessSpring)
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES (996, 870, 'instance_terrace_of_endless_spring') ON DUPLICATE KEY UPDATE `script`=VALUES(`script`);

-- ---- spawns ----
-- Spawns: neither 7.3.5 base dump spawns the Terrace; these are the reference core's 7.3.5 spawns (one duplicated
-- Reflection of Lei Shi dropped, difficulties limited to the map's 3-7). They are only added when the map has no other
-- spawns, so a world DB that already spawns the Terrace is left alone.
SET @TOES_CGUID := 26132000;
SET @TOES_OGUID := 26132000;
SET @TOES_HAS_CREATURES := (SELECT COUNT(*) FROM `creature` WHERE `map`=996 AND `guid` NOT BETWEEN @TOES_CGUID AND @TOES_CGUID+64);
SET @TOES_HAS_GAMEOBJECTS := (SELECT COUNT(*) FROM `gameobject` WHERE `map`=996 AND `guid` NOT BETWEEN @TOES_OGUID AND @TOES_OGUID+8);

DELETE FROM `creature` WHERE `guid` BETWEEN @TOES_CGUID AND @TOES_CGUID+64;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@TOES_CGUID+0, 71095, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.91, -2771.98, 38.6544, 4.70927, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+1, 60788, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.84, -2771.98, 38.6544, 1.57828, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+2, 65736, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -832.076, -2745.4, 31.6775, 0.153694, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+3, 65736, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1214.8, -2824.82, 41.243, 3.50734, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+4, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1035.01, -2910.32, 19.7061, 3.57302, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+5, 62983, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.93, -2911.3, 19.9015, 4.70965, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+6, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1008.4, -2900.63, 19.7061, 4.64341, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+7, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -989.363, -2902.62, 19.1783, 0.642311, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+8, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1042.06, -2888.43, 19.1783, 1.97428, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+9, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1012.43, -2941.38, 19.4397, 3.00527, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+10, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -998.684, -2934.78, 19.1783, 5.88203, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+11, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1045.23, -2925.26, 19.1783, 1.96081, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+12, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1034.58, -2932.84, 19.1783, 4.60711, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+13, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1013.61, -2925.48, 19.7061, 1.11224, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+14, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1038.61, -2916.74, 19.7061, 4.69412, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+15, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.52, -2923.79, 19.7061, 4.61708, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+16, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -994.75, -2925.18, 19.1783, 4.80107, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+17, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1023.39, -2888.51, 19.7061, 0.862035, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+18, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1018.22, -2935.31, 19.4397, 4.70664, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+19, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1027.07, -2899.24, 19.7061, 1.26187, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+20, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -992.594, -2895.52, 19.1783, 4.68538, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+21, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1011.26, -2888.35, 19.7061, 4.3029, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+22, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1028.25, -2923.66, 19.7061, 0, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+23, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1008.39, -2901.33, 19.7061, 4.67959, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+24, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1002.27, -2932.6, 19.1783, 4.75939, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+25, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1002.59, -2913.23, 19.7061, 4.01461, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+26, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -998.486, -2914.14, 19.7061, 4.71225, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+27, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -992.842, -2888.92, 19.1783, 2.48994, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+28, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1042.7, -2895.1, 19.1783, 4.68451, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+29, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1044.99, -2901.2, 19.1783, 3.01376, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+30, 63275, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1025.07, -2898.18, 19.7061, 4.67586, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+31, 62995, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1038.37, -2934.91, 19.1783, 2.3128, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+32, 64443, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -963.267, -3072.51, 12.2095, 0, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+33, 62442, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.99, -3049.62, 12.9069, 4.5815, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+34, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -963.307, -3059.72, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+35, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -961.795, -3041.03, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+36, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1018.58, -2992.52, 12.3928, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+37, 62848, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.79, -3048.64, 12.9069, 4.67533, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+38, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1001.01, -3098.93, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+39, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -979.097, -3006.9, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+40, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1047.98, -3096.87, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+41, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1047.64, -2999.57, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+42, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1064.38, -3077.08, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+43, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1060.61, -3012.75, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+44, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -969.516, -3075.16, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+45, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -993.757, -2999.41, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+46, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1070.94, -3030.72, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+47, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -967.108, -3021.3, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+48, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1024.49, -3101.46, 12.2165, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+49, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -980.799, -3090, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+50, 62962, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1074.8, -3053.67, 12.2095, 4.65514, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+51, 60957, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.97, -2938.68, 19.4397, 4.69066, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+52, 63420, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.8, -3049.11, 12.9069, 4.69506, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+53, 66100, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1053.42, -3031.82, 12.6524, 5.8744, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+54, 64368, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1052.7, -3068.12, 12.6525, 0.577366, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+55, 64846, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1036.11, -3136.93, 27.3358, 5.41548, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+56, 60586, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1025.78, -3044.84, 12.9069, 5.6988, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+57, 66100, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -982.42, -3066.15, 12.6525, 2.69789, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+58, 63025, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1018.43, -2784.43, 49.4293, 1.54984, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+59, 60585, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1009.94, -3045.02, 12.9069, 3.82705, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+60, 60999, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.89, -2758.34, 38.6544, 4.71308, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+61, 64368, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -982.193, -3032.26, 12.6524, 3.54567, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+62, 60583, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1017.87, -3058.73, 12.9069, 1.50103, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(@TOES_CGUID+63, 36737, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1012.14, -3137.47, 27.1847, 4.66795, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
-- Return to the Terrace on Cheng Kang's platform: missing from the reference core, taken from the SkyFire 5.4.8 spawn
(@TOES_CGUID+64, 65736, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, 0, 0, -1075.2, -2577.82, 15.8518, 1.6765, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0);
-- Keep them only on a world DB that has no other spawns on the map
DELETE FROM `creature` WHERE `guid` BETWEEN @TOES_CGUID AND @TOES_CGUID+64 AND @TOES_HAS_CREATURES > 0;

DELETE FROM `gameobject` WHERE `guid` BETWEEN @TOES_OGUID AND @TOES_OGUID+8;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@TOES_OGUID+0, 214849, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.88, -2771.91, 39.1506, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+1, 214850, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.93, -2772, 23.1714, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+2, 213074, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.86, -2911.34, 19.8182, 4.70886, 0, 0, -0.708352, 0.705859, -604800, 255, 0, '', NULL, 0),
(@TOES_OGUID+3, 214851, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.84, -2911.58, 20.3569, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+4, 214852, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.93, -2911.35, -0.457318, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+5, 212922, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1018.15, -2986.26, 12.3096, 4.75136, 0, 0, -0.693194, 0.720751, -604800, 255, 0, '', NULL, 0),
(@TOES_OGUID+6, 214854, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.84, -3049.01, 13.8251, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+7, 214853, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1017.93, -3049.1, -6.98916, 4.71239, 0, 0, -0.707107, 0.707107, 7200, 255, 0, '', NULL, 0),
(@TOES_OGUID+8, 214525, 996, 6067, 6515, '3,4,5,6,7', 0, 0, 0, -1, -1021.25, -3157.25, 30.7474, 1.5719, 0, 0, 0.707498, 0.706716, 7200, 255, 1, '', NULL, 0);
-- Keep them only on a world DB that has no other spawns on the map
DELETE FROM `gameobject` WHERE `guid` BETWEEN @TOES_OGUID AND @TOES_OGUID+8 AND @TOES_HAS_GAMEOBJECTS > 0;

-- ---- boss_protectors_of_the_endless ----
-- Protectors of the Endless: creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_ancient_regail' WHERE `entry`=60585;
UPDATE `creature_template` SET `ScriptName`='boss_ancient_asani' WHERE `entry`=60586;
UPDATE `creature_template` SET `ScriptName`='boss_protector_kaolan' WHERE `entry`=60583;
UPDATE `creature_template` SET `ScriptName`='npc_toes_defiled_ground' WHERE `entry`=60906;
UPDATE `creature_template` SET `ScriptName`='npc_toes_coalesced_corruption' WHERE `entry`=60886;
UPDATE `creature_template` SET `ScriptName`='npc_toes_cleansing_waters' WHERE `entry`=60646;
UPDATE `creature_template` SET `ScriptName`='npc_toes_corrupted_waters' WHERE `entry`=60621;
UPDATE `creature_template` SET `ScriptName`='npc_toes_minion_of_fear' WHERE `entry`=60885;
UPDATE `creature_template` SET `ScriptName`='npc_toes_minion_of_fear_controller' WHERE `entry`=60957;

-- Protectors of the Endless: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN (
(117988,'spell_toes_defiled_ground_damage'),
(117955,'spell_toes_expelled_corruption'),
(118077,'spell_toes_lightning_storm'),
(118064,'spell_toes_lightning_storm_ring'),
(118040,'spell_toes_lightning_storm_ring'),
(118053,'spell_toes_lightning_storm_ring'),
(118054,'spell_toes_lightning_storm_ring'),
(118055,'spell_toes_lightning_storm_ring'),
(118004,'spell_toes_lightning_storm_damage'),
(118005,'spell_toes_lightning_storm_damage'),
(118007,'spell_toes_lightning_storm_damage'),
(118008,'spell_toes_lightning_storm_damage'),
(111850,'spell_toes_lightning_prison'),
(118191,'spell_toes_corrupted_essence'),
(117905,'spell_toes_greater_corrupted_essence'),
(117283,'spell_toes_cleansing_waters_regen'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(117988,'spell_toes_defiled_ground_damage'),
(117955,'spell_toes_expelled_corruption'),
(118077,'spell_toes_lightning_storm'),
(118064,'spell_toes_lightning_storm_ring'),
(118040,'spell_toes_lightning_storm_ring'),
(118053,'spell_toes_lightning_storm_ring'),
(118054,'spell_toes_lightning_storm_ring'),
(118055,'spell_toes_lightning_storm_ring'),
(118004,'spell_toes_lightning_storm_damage'),
(118005,'spell_toes_lightning_storm_damage'),
(118007,'spell_toes_lightning_storm_damage'),
(118008,'spell_toes_lightning_storm_damage'),
(111850,'spell_toes_lightning_prison'),
(118191,'spell_toes_corrupted_essence'),
(117905,'spell_toes_greater_corrupted_essence'),
(117283,'spell_toes_cleansing_waters_regen');

-- Protectors of the Endless: implicit targets of the TARGET_UNIT_SRC_AREA_ENTRY effects (otherwise they hit every unit in range)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (117283,117230,117398);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 3, 117283, 0, 0, 31, 0, 3, 60586, 0, 0, 0, 0, '', 'Cleansing Waters - Target Ancient Asani'),
(13, 3, 117283, 0, 1, 31, 0, 3, 60585, 0, 0, 0, 0, '', 'Cleansing Waters - Target Ancient Regail'),
(13, 3, 117283, 0, 2, 31, 0, 3, 60583, 0, 0, 0, 0, '', 'Cleansing Waters - Target Protector Kaolan'),
(13, 1, 117230, 0, 0, 31, 0, 3, 60586, 0, 0, 0, 0, '', 'Empowered (Corrupted Waters) - Target Ancient Asani'),
(13, 1, 117230, 0, 1, 31, 0, 3, 60585, 0, 0, 0, 0, '', 'Empowered (Corrupted Waters) - Target Ancient Regail'),
(13, 1, 117230, 0, 2, 31, 0, 3, 60583, 0, 0, 0, 0, '', 'Empowered (Corrupted Waters) - Target Protector Kaolan'),
(13, 1, 117398, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Lightning Prison (damage) - Target players');

-- ---- boss_tsulong ----
-- Tsulong (boss_tsulong.cpp)

-- Script bindings
UPDATE `creature_template` SET `ScriptName`='boss_tsulong' WHERE `entry`=62442;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_sunbeam' WHERE `entry`=62849;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_embodied_terror' WHERE `entry`=62969;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_fright_spawn' WHERE `entry`=62977;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_unstable_sha' WHERE `entry`=62919;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_dark_of_night' WHERE `entry`=63346;
UPDATE `creature_template` SET `ScriptName`='npc_tsulong_light_of_day' WHERE `entry`=63337;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `spell_id` IN (125843, 122768, 122789, 122438, 122453, 122775, 122952, 123011, 123018, 122881) AND `ScriptName` IN
('spell_tsulong_dread_shadows_damage', 'spell_tsulong_dread_shadows', 'spell_tsulong_sunbeam', 'spell_tsulong_sha_regen', 'spell_tsulong_nightmares',
'spell_tsulong_summon_unstable_sha', 'spell_tsulong_terrorize', 'spell_tsulong_terrorize_damage', 'spell_tsulong_unstable_bolt');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(125843, 'spell_tsulong_dread_shadows_damage'),
(122768, 'spell_tsulong_dread_shadows'),
(122789, 'spell_tsulong_sunbeam'),
(122438, 'spell_tsulong_sha_regen'),
(122453, 'spell_tsulong_sha_regen'),
(122775, 'spell_tsulong_nightmares'),
(122952, 'spell_tsulong_summon_unstable_sha'),
(123011, 'spell_tsulong_terrorize'),
(123018, 'spell_tsulong_terrorize_damage'),
(122881, 'spell_tsulong_unstable_bolt');

-- Texts (BroadcastTextId and sound from the 7.3.5 broadcast_text)
DELETE FROM `creature_text` WHERE `CreatureID`=62442;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(62442, 0, 0, 'No... the waters... I must... resist... I shall not... fear...', 14, 0, 100, 0, 0, 29359, 63272, 0, 'Tsulong SAY_INTRO'),
(62442, 1, 0, 'You do not belong here! The waters must be protected... I will cast you out, or slay you!', 14, 0, 100, 0, 0, 29350, 63273, 0, 'Tsulong SAY_AGGRO'),
(62442, 2, 0, 'Overwhelming... fear!', 14, 0, 100, 0, 0, 29364, 63284, 0, 'Tsulong SAY_NIGHTMARES'),
(62442, 2, 1, 'Flee this place... or die!', 14, 0, 100, 0, 0, 29365, 63285, 0, 'Tsulong SAY_NIGHTMARES'),
(62442, 3, 0, 'Night... becomes day!', 14, 0, 100, 0, 0, 29356, 63291, 0, 'Tsulong SAY_NIGHT_TO_DAY'),
(62442, 3, 1, 'The sun... shines through...', 14, 0, 100, 0, 0, 29357, 63292, 0, 'Tsulong SAY_NIGHT_TO_DAY'),
(62442, 3, 2, 'Once more... the dawn...', 14, 0, 100, 0, 0, 29358, 63293, 0, 'Tsulong SAY_NIGHT_TO_DAY'),
(62442, 4, 0, 'Day falls to night...', 14, 0, 100, 0, 0, 29353, 63288, 0, 'Tsulong SAY_DAY_TO_NIGHT'),
(62442, 4, 1, 'Darkness grows...', 14, 0, 100, 0, 0, 29354, 63289, 0, 'Tsulong SAY_DAY_TO_NIGHT'),
(62442, 4, 2, 'Light fades...', 14, 0, 100, 0, 0, 29355, 63290, 0, 'Tsulong SAY_DAY_TO_NIGHT'),
(62442, 5, 0, 'No...!', 14, 0, 100, 0, 0, 29362, 63279, 0, 'Tsulong SAY_SLAY_DAY'),
(62442, 5, 1, 'Forgive me!', 14, 0, 100, 0, 0, 29363, 63280, 0, 'Tsulong SAY_SLAY_DAY'),
(62442, 6, 0, 'Die in darkness.', 14, 0, 100, 0, 0, 29360, 63276, 0, 'Tsulong SAY_SLAY_NIGHT'),
(62442, 6, 1, 'The night surrounds you...', 14, 0, 100, 0, 0, 29361, 63277, 0, 'Tsulong SAY_SLAY_NIGHT'),
(62442, 7, 0, 'I thank you, strangers. I have been freed.', 14, 0, 100, 0, 0, 29352, 63275, 0, 'Tsulong SAY_DEFEATED'),
(62442, 8, 0, 'Protect... the waters...', 14, 0, 100, 0, 0, 29351, 63274, 0, 'Tsulong SAY_WIPE'),
(62442, 9, 0, '|TInterface\\Icons\\spell_holy_surgeoflight.blp:20|t%s casts |cFFFF0000|Hspell:122789|h[Sunbeam]|h|r!', 41, 0, 100, 0, 0, 0, 62585, 0, 'Tsulong EMOTE_SUNBEAM'),
(62442, 10, 0, '%s summons an |cFFFFFFFFEmbodied Terror|r!', 41, 0, 100, 0, 0, 0, 62591, 0, 'Tsulong EMOTE_SUMMON_TERROR'),
(62442, 11, 0, '|TInterface\\Icons\\ability_warlock_everlastingaffliction.blp:20|t%s is affected by |cFFFF0000|Hspell:123011|h[Terrorize]|h|r! Dispel %s!', 41, 0, 100, 0, 0, 0, 63518, 0, 'Tsulong EMOTE_TERRORIZE');

-- Implicit targets of the entry-targeted spells (without conditions they hit every unit in range, players included)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (122952, 122855, 123012, 123697, 130078, 130008);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 122952, 0, 0, 31, 0, 3, 62962, 0, 0, 0, 0, '', 'Summon Unstable Sha - target Unstable Sha Target'),
(13, 3, 122855, 0, 0, 31, 0, 3, 62919, 0, 0, 0, 0, '', 'Sun Breath - target Unstable Sha'),
(13, 3, 122855, 0, 1, 31, 0, 3, 62969, 0, 0, 0, 0, '', 'Sun Breath - target Embodied Terror'),
(13, 3, 122855, 0, 2, 31, 0, 3, 62977, 0, 0, 0, 0, '', 'Sun Breath - target Fright Spawn'),
(13, 1, 123012, 0, 0, 31, 0, 3, 62442, 0, 0, 0, 0, '', 'Terrorize - target Tsulong'),
(13, 1, 123697, 0, 0, 31, 0, 3, 62442, 0, 0, 0, 0, '', 'Instability (damage) - target Tsulong'),
(13, 1, 130078, 0, 0, 31, 0, 3, 62442, 0, 0, 0, 0, '', 'Instability (heal) - target Tsulong'),
(13, 1, 130008, 0, 0, 31, 0, 3, 62442, 0, 1, 0, 0, '', 'Unleashed Sha Explosion - not Tsulong himself');

-- The Light of Day: clicking it gives the clicker the buff (the script then despawns the orb)
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=63337 AND `spell_id`=123716;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(63337, 123716, 3, 0);

-- ---- boss_lei_shi ----
-- Lei Shi: creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_lei_shi' WHERE `entry`=62983;
UPDATE `creature_template` SET `ScriptName`='npc_lei_shi_animated_protector' WHERE `entry`=62995;
UPDATE `creature_template` SET `ScriptName`='npc_lei_shi_hidden' WHERE `entry`=63099;
UPDATE `creature_template` SET `ScriptName`='npc_lei_shi_reflection' WHERE `entry`=71095;

-- Lei Shi: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
((123244,'spell_lei_shi_hide'),
(123233,'spell_lei_shi_hide_stacks'),
(123461,'spell_lei_shi_get_away'),
(123467,'spell_lei_shi_get_away_damage'),
(123705,'spell_lei_shi_scary_fog'),
(123712,'spell_lei_shi_scary_fog_stacks'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123244,'spell_lei_shi_hide'),
(123233,'spell_lei_shi_hide_stacks'),
(123461,'spell_lei_shi_get_away'),
(123467,'spell_lei_shi_get_away_damage'),
(123705,'spell_lei_shi_scary_fog'),
(123712,'spell_lei_shi_scary_fog_stacks');

-- Lei Shi and her Reflection: texts (broadcast ids and sounds from the 7.3.5 broadcast_text)
DELETE FROM `creature_text` WHERE `CreatureID` IN (62983, 71095);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(62983, 0, 0, 'Wh-what are you doing here?! G-go away!', 14, 0, 100, 0, 0, 29328, 63176, 0, 'Lei Shi - Aggro'),
(62983, 1, 0, 'I''m hiding until you leave!', 14, 0, 100, 0, 0, 29333, 63198, 0, 'Lei Shi - Hide'),
(62983, 2, 0, 'Get AWAY!', 14, 0, 100, 0, 0, 29331, 63196, 0, 'Lei Shi - Get Away'),
(62983, 2, 1, 'Stay away from me!', 14, 0, 100, 0, 0, 29332, 63197, 0, 'Lei Shi - Get Away'),
(62983, 3, 0, 'S-sorry!', 14, 0, 100, 0, 0, 29329, 63194, 0, 'Lei Shi - Slay'),
(62983, 3, 1, 'It''s your fault it happened!', 14, 0, 100, 0, 0, 29330, 63195, 0, 'Lei Shi - Slay'),
(62983, 4, 0, '%s appears!', 41, 0, 100, 0, 0, 0, 62715, 0, 'Lei Shi - Appears (intro)'),
(62983, 5, 0, 'I... ah... oh! Did I...? Was I...? It was... so... cloudy.', 14, 0, 100, 0, 0, 29325, 62834, 0, 'Lei Shi - Defeated'),
(62983, 6, 0, 'I have to make the water not cloudy anymore. Will... will you help?', 14, 0, 100, 0, 0, 29327, 62836, 0, 'Lei Shi - Outro 1'),
(62983, 7, 0, 'I have to go now.', 14, 0, 100, 0, 0, 29326, 62835, 0, 'Lei Shi - Outro 2'),
(71095, 0, 0, 'Lei Shi''s reflection ripples ominously.', 41, 0, 100, 0, 0, 0, 62713, 0, 'Reflection of Lei Shi - Intro ripple 1'),
(71095, 1, 0, 'Her reflection ripples a second time.', 41, 0, 100, 0, 0, 0, 62714, 0, 'Reflection of Lei Shi - Intro ripple 2');

-- ---- boss_sha_of_fear ----
-- Sha of Fear: creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_sha_of_fear' WHERE `entry`=60999;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_fear_pure_light' WHERE `entry`=60788;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_fear_terror_spawn' WHERE `entry`=61034;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_fear_bowman' WHERE `entry` IN (61038,61042,61046);
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_fear_sha_globe' WHERE `entry`=65691;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_fear_return_to_terrace' WHERE `entry`=65736;

-- Sha of Fear: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`=117866 AND `ScriptName`='spell_sha_of_fear_champion_of_the_light')
    OR (`spell_id`=119414 AND `ScriptName`='spell_sha_of_fear_breath_of_fear')
    OR (`spell_id`=125786 AND `ScriptName`='spell_sha_of_fear_breath_of_fear_fear')
    OR (`spell_id`=119108 AND `ScriptName`='spell_sha_of_fear_conjure_terror_spawns')
    OR (`spell_id`=129075 AND `ScriptName`='spell_sha_of_fear_penetrating_bolt')
    OR (`spell_id` IN (119593,119692,119693) AND `ScriptName`='spell_sha_of_fear_ominous_cackle')
    OR (`spell_id`=129147 AND `ScriptName`='spell_sha_of_fear_ominous_cackle_transform')
    OR (`spell_id`=120047 AND `ScriptName`='spell_sha_of_fear_dread_spray')
    OR (`spell_id`=119983 AND `ScriptName`='spell_sha_of_fear_dread_spray_damage')
    OR (`spell_id`=119887 AND `ScriptName`='spell_sha_of_fear_death_blossom')
    OR (`spell_id`=118977 AND `ScriptName`='spell_sha_of_fear_fearless');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(117866,'spell_sha_of_fear_champion_of_the_light'),
(119414,'spell_sha_of_fear_breath_of_fear'),
(125786,'spell_sha_of_fear_breath_of_fear_fear'),
(119108,'spell_sha_of_fear_conjure_terror_spawns'),
(129075,'spell_sha_of_fear_penetrating_bolt'),
(119593,'spell_sha_of_fear_ominous_cackle'),
(119692,'spell_sha_of_fear_ominous_cackle'),
(119693,'spell_sha_of_fear_ominous_cackle'),
(129147,'spell_sha_of_fear_ominous_cackle_transform'),
(120047,'spell_sha_of_fear_dread_spray'),
(119983,'spell_sha_of_fear_dread_spray_damage'),
(119887,'spell_sha_of_fear_death_blossom'),
(118977,'spell_sha_of_fear_fearless');

-- ---- terrace_of_endless_spring ----
-- Terrace of Endless Spring trash (terrace_of_endless_spring.cpp): Apparitions of Fear / Terror and Night Terrors
UPDATE `creature_template` SET `ScriptName`='npc_toes_apparition_of_fear' WHERE `entry`=64368;
UPDATE `creature_template` SET `ScriptName`='npc_toes_apparition_of_terror' WHERE `entry`=66100;
UPDATE `creature_template` SET `ScriptName`='npc_toes_night_terrors' WHERE `entry`=64390;
UPDATE `creature_template` SET `ScriptName`='npc_toes_night_terror' WHERE `entry`=64393;

-- Night Terrors: missile summons the void, the void's periodic aura summons Night Terror adds (triggered spells missing in 7.3.5)
DELETE FROM `spell_script_names` WHERE `spell_id`=125736 AND `ScriptName`='spell_toes_night_terrors_missile';
DELETE FROM `spell_script_names` WHERE `spell_id`=125745 AND `ScriptName`='spell_toes_night_terrors_periodic';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(125736, 'spell_toes_night_terrors_missile'),
(125745, 'spell_toes_night_terrors_periodic');

-- Corruption Channel (125706) and its bolt (125713): TARGET_UNIT_NEARBY_ENTRY, the Protectors of the Endless
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (125706, 125713);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 125706, 0, 0, 31, 0, 3, 60586, 0, 0, 0, 0, '', 'Corruption Channel - target Elder Asani'),
(13, 1, 125706, 0, 1, 31, 0, 3, 60585, 0, 0, 0, 0, '', 'Corruption Channel - target Elder Regail'),
(13, 1, 125706, 0, 2, 31, 0, 3, 60583, 0, 0, 0, 0, '', 'Corruption Channel - target Protector Kaolan'),
(13, 1, 125713, 0, 0, 31, 0, 3, 60586, 0, 0, 0, 0, '', 'Corruption Channel bolt - target Elder Asani'),
(13, 1, 125713, 0, 1, 31, 0, 3, 60585, 0, 0, 0, 0, '', 'Corruption Channel bolt - target Elder Regail'),
(13, 1, 125713, 0, 2, 31, 0, 3, 60583, 0, 0, 0, 0, '', 'Corruption Channel bolt - target Protector Kaolan');
