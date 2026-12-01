-- Hand-placed gameobject spawns of the imported content (guid blocks 10000000..16300007) moved onto the sniffed spawn points.
--
-- What was wrong: these rows (VerifiedBuild 0) were placed by hand or from map pins, a few yards off the real spawn.
--
-- Source and Legion evidence: for each row a spawn of the same entry on the same map within 5 yards exists in the
-- AshamaneCore 7.3.5 world dump (the DestinyCore dump has the same rows) with a sniffed Legion VerifiedBuild
-- (22423: 50, 22624: 3, 22810: 14; Legion builds 7.0.3 to 7.3.5, none later than 26972). Each sniffed point is used once, and only
-- where no other spawn of ours already stands on it. Position, orientation and rotation are taken from the sniff; guid, phase,
-- difficulty, scripts and everything else stay ours. The comment on each line is: entry name, distance moved in yards,
-- guid of the sniffed row.
-- Rows per map: 1468: 48, 1220: 15, 1481: 2, 1519: 1, 1512: 1. Total 67.
-- Left alone although a sniff is near: none.
-- Rolled-back dry run on the test database; not tested in game (worth a look: Vault of the Wardens 1468 and Mardum 1481
-- intro scenes, where most of the moved rows are).


UPDATE `gameobject` SET `position_x` = -844.597, `position_y` = 4467.76, `position_z` = 736.042, `orientation` = 4.02299,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.904454, `rotation3` = -0.426572, `VerifiedBuild` = 22624
    WHERE `guid` = 12200002 AND `id` = 244534; -- Teleport Pad, 0.2 yd, 20365614
UPDATE `gameobject` SET `position_x` = -844.597, `position_y` = 4467.76, `position_z` = 735.385, `orientation` = 4.02299,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.904454, `rotation3` = -0.426572, `VerifiedBuild` = 22624
    WHERE `guid` = 12200003 AND `id` = 244537; -- Teleport Pad, 0.2 yd, 20365616
UPDATE `gameobject` SET `position_x` = -779.958, `position_y` = 4415.29, `position_z` = 602.629, `orientation` = 4.02299,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.904454, `rotation3` = -0.426572, `VerifiedBuild` = 22624
    WHERE `guid` = 12200004 AND `id` = 244560; -- Teleport Pad, 0.18 yd, 20365608
UPDATE `gameobject` SET `position_x` = -726.401, `position_y` = 7310.23, `position_z` = 16.4617, `orientation` = 1.97636,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.835026, `rotation3` = 0.550211, `VerifiedBuild` = 22810
    WHERE `guid` = 12201102 AND `id` = 239455; -- Fel Lock, 2.6 yd, 20364655
UPDATE `gameobject` SET `position_x` = -722.894, `position_y` = 7348.09, `position_z` = 17.3533, `orientation` = 4.07872,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.892218, `rotation3` = -0.451605, `VerifiedBuild` = 22810
    WHERE `guid` = 12201103 AND `id` = 239455; -- Fel Lock, 2.46 yd, 20364667
UPDATE `gameobject` SET `position_x` = -758.66, `position_y` = 7327.16, `position_z` = 16.2362, `orientation` = 0.396578,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.196992, `rotation3` = 0.980405, `VerifiedBuild` = 22810
    WHERE `guid` = 12201104 AND `id` = 239455; -- Fel Lock, 2.02 yd, 20364669
UPDATE `gameobject` SET `position_x` = 152.738, `position_y` = 6325.58, `position_z` = -30.5917, `orientation` = 2.04153,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.852508, `rotation3` = 0.522714, `VerifiedBuild` = 22810
    WHERE `guid` = 12201211 AND `id` = 239744; -- Nar'thalas Academy Hat, 0.93 yd, 20365132
UPDATE `gameobject` SET `position_x` = 95.5347, `position_y` = 6273.22, `position_z` = -15.2417, `orientation` = 0.547463,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.270326, `rotation3` = 0.962769, `VerifiedBuild` = 22810
    WHERE `guid` = 12201212 AND `id` = 239745; -- Nar'thalas Academy Wand, 0.68 yd, 20365088
UPDATE `gameobject` SET `position_x` = 178.943, `position_y` = 6482.03, `position_z` = -51.5659, `orientation` = 5.32542,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.460788, `rotation3` = -0.88751, `VerifiedBuild` = 22810
    WHERE `guid` = 12201216 AND `id` = 250372; -- Courtship Rituals of the Skrog, 3.2 yd, 20365128
UPDATE `gameobject` SET `position_x` = 184.654, `position_y` = 6482.55, `position_z` = -52.9349, `orientation` = 5.54233,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.362014, `rotation3` = -0.932173, `VerifiedBuild` = 22810
    WHERE `guid` = 12201217 AND `id` = 250374; -- Draconic Compendium, Volume III, 3.71 yd, 20365129
UPDATE `gameobject` SET `position_x` = 193.226, `position_y` = 6463.8, `position_z` = -53.7778, `orientation` = 2.10765,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.86932, `rotation3` = 0.494249, `VerifiedBuild` = 22810
    WHERE `guid` = 12201218 AND `id` = 250362; -- Sythorne's Podium, 0.56 yd, 20365002
UPDATE `gameobject` SET `position_x` = 303.561, `position_y` = 6260.77, `position_z` = -50.3312, `orientation` = 2.76,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.981854, `rotation3` = 0.189641, `VerifiedBuild` = 22810
    WHERE `guid` = 12201224 AND `id` = 240552; -- Tidestone Core, 0.68 yd, 20365035
UPDATE `gameobject` SET `position_x` = 681.472, `position_y` = 6538.42, `position_z` = 64.0447, `orientation` = 0.966537,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.464676, `rotation3` = 0.885481, `VerifiedBuild` = 22810
    WHERE `guid` = 12202105 AND `id` = 240267; -- Cracked Ley Crystal, 3.41 yd, 20364704
UPDATE `gameobject` SET `position_x` = 1561.6, `position_y` = 1413.02, `position_z` = 217.864, `orientation` = 4.72984,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.70091, `rotation3` = -0.71325, `VerifiedBuild` = 22810
    WHERE `guid` = 12204009 AND `id` = 250677; -- Empowered Nether Crucible, 0.41 yd, 20375052
UPDATE `gameobject` SET `position_x` = -1538.84, `position_y` = 999.922, `position_z` = 313.609, `orientation` = 1.02974,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.492422, `rotation3` = 0.870357, `VerifiedBuild` = 22810
    WHERE `guid` = 12207002 AND `id` = 245433; -- Soul Forge, 0.18 yd, 20374660
UPDATE `gameobject` SET `position_x` = -1578.8, `position_y` = 1097.01, `position_z` = 271.17, `orientation` = 5.79923,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.239623, `rotation3` = -0.970866, `VerifiedBuild` = 22810
    WHERE `guid` = 12207004 AND `id` = 250888; -- Training Troops, 4.82 yd, 20374675
UPDATE `gameobject` SET `position_x` = 4332.15, `position_y` = -582.543, `position_z` = -281.923, `orientation` = 4.96083,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.614047, `rotation3` = -0.78927, `VerifiedBuild` = 22423
    WHERE `guid` = 14680001 AND `id` = 244923; -- Lever, 1.06 yd, 20373017
UPDATE `gameobject` SET `position_x` = 4306.69, `position_y` = -556.427, `position_z` = -281.487, `orientation` = 1.26246,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.590138, `rotation3` = 0.807302, `VerifiedBuild` = 22423
    WHERE `guid` = 14680002 AND `id` = 244588; -- Warden Cell, 0.31 yd, 20373016
UPDATE `gameobject` SET `position_x` = 4358.87, `position_y` = -526.184, `position_z` = -274.635, `orientation` = 2.35653,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.923944, `rotation3` = 0.382528, `VerifiedBuild` = 22423
    WHERE `guid` = 14680003 AND `id` = 244588; -- Warden Cell, 1.05 yd, 20373001
UPDATE `gameobject` SET `position_x` = 4280.25, `position_y` = -524.321, `position_z` = -274.677, `orientation` = 1.71805,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.757206, `rotation3` = 0.653176, `VerifiedBuild` = 22423
    WHERE `guid` = 14680004 AND `id` = 244588; -- Warden Cell, 1.63 yd, 20372994
UPDATE `gameobject` SET `position_x` = 4389.07, `position_y` = -512.552, `position_z` = -281.488, `orientation` = 2.84918,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.989331, `rotation3` = 0.145686, `VerifiedBuild` = 22423
    WHERE `guid` = 14680005 AND `id` = 244588; -- Warden Cell, 0.32 yd, 20373013
UPDATE `gameobject` SET `position_x` = 4293.21, `position_y` = -460.59, `position_z` = -274.612, `orientation` = 5.51066,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.376729, `rotation3` = -0.926324, `VerifiedBuild` = 22423
    WHERE `guid` = 14680007 AND `id` = 244588; -- Warden Cell, 1.29 yd, 20373082
UPDATE `gameobject` SET `position_x` = 4358.74, `position_y` = -460.477, `position_z` = -274.595, `orientation` = 3.89363,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.930134, `rotation3` = -0.36722, `VerifiedBuild` = 22423
    WHERE `guid` = 14680008 AND `id` = 244588; -- Warden Cell, 1.17 yd, 20373064
UPDATE `gameobject` SET `position_x` = 4345.27, `position_y` = -430.285, `position_z` = -281.389, `orientation` = 4.45205,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.792909, `rotation3` = -0.609341, `VerifiedBuild` = 22423
    WHERE `guid` = 14680009 AND `id` = 244588; -- Warden Cell, 0.41 yd, 20373066
UPDATE `gameobject` SET `position_x` = 4253.39, `position_y` = -502.875, `position_z` = -281.299, `orientation` = 1.55532,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.701614, `rotation3` = 0.712557, `VerifiedBuild` = 22423
    WHERE `guid` = 14680050 AND `id` = 244596; -- Warden Cell, 0.32 yd, 20373033
UPDATE `gameobject` SET `position_x` = 4253.51, `position_y` = -483.837, `position_z` = -281.3, `orientation` = 4.69972,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.711572, `rotation3` = -0.702613, `VerifiedBuild` = 22423
    WHERE `guid` = 14680051 AND `id` = 244596; -- Warden Cell, 0.36 yd, 20373101
UPDATE `gameobject` SET `position_x` = 4262.83, `position_y` = -512.472, `position_z` = -269.976, `orientation` = 0.284254,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.141649, `rotation3` = 0.989917, `VerifiedBuild` = 22423
    WHERE `guid` = 14680052 AND `id` = 244596; -- Warden Cell, 0.43 yd, 20373092
UPDATE `gameobject` SET `position_x` = 4262.85, `position_y` = -512.543, `position_z` = -281.59, `orientation` = 0.299444,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.149163, `rotation3` = 0.988813, `VerifiedBuild` = 22423
    WHERE `guid` = 14680053 AND `id` = 244596; -- Warden Cell, 0.24 yd, 20373020
UPDATE `gameobject` SET `position_x` = 4262.99, `position_y` = -474.095, `position_z` = -269.973, `orientation` = 6.01243,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.134964, `rotation3` = -0.99085, `VerifiedBuild` = 22423
    WHERE `guid` = 14680054 AND `id` = 244596; -- Warden Cell, 0.37 yd, 20373076
UPDATE `gameobject` SET `position_x` = 4262.88, `position_y` = -474.106, `position_z` = -281.375, `orientation` = 6.00864,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.136842, `rotation3` = -0.990593, `VerifiedBuild` = 22423
    WHERE `guid` = 14680055 AND `id` = 244596; -- Warden Cell, 0.4 yd, 20373032
UPDATE `gameobject` SET `position_x` = 4279.94, `position_y` = -524.413, `position_z` = -287.463, `orientation` = 1.6473,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.733631, `rotation3` = 0.679548, `VerifiedBuild` = 22423
    WHERE `guid` = 14680056 AND `id` = 244596; -- Warden Cell, 1.58 yd, 20373025
UPDATE `gameobject` SET `position_x` = 4293.23, `position_y` = -526.089, `position_z` = -274.608, `orientation` = 0.781243,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.380763, `rotation3` = 0.924673, `VerifiedBuild` = 22423
    WHERE `guid` = 14680058 AND `id` = 244596; -- Warden Cell, 1.28 yd, 20373023
UPDATE `gameobject` SET `position_x` = 4292.97, `position_y` = -526.214, `position_z` = -287.324, `orientation` = 0.77324,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.37706, `rotation3` = 0.926189, `VerifiedBuild` = 22423
    WHERE `guid` = 14680059 AND `id` = 244596; -- Warden Cell, 1.13 yd, 20372999
UPDATE `gameobject` SET `position_x` = 4292.96, `position_y` = -460.444, `position_z` = -287.325, `orientation` = 5.51456,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.374922, `rotation3` = -0.927056, `VerifiedBuild` = 22423
    WHERE `guid` = 14680060 AND `id` = 244596; -- Warden Cell, 1.14 yd, 20373068
UPDATE `gameobject` SET `position_x` = 4294.83, `position_y` = -447.618, `position_z` = -274.658, `orientation` = 0.102192,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.0510738, `rotation3` = 0.998695, `VerifiedBuild` = 22423
    WHERE `guid` = 14680061 AND `id` = 244596; -- Warden Cell, 1.53 yd, 20373031
UPDATE `gameobject` SET `position_x` = 4294.79, `position_y` = -447.486, `position_z` = -287.458, `orientation` = 0.0898454,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.0449076, `rotation3` = 0.998991, `VerifiedBuild` = 22423
    WHERE `guid` = 14680062 AND `id` = 244596; -- Warden Cell, 1.49 yd, 20373069
UPDATE `gameobject` SET `position_x` = 4294.78, `position_y` = -539.172, `position_z` = -274.661, `orientation` = 6.14442,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.0693269, `rotation3` = -0.997594, `VerifiedBuild` = 22423
    WHERE `guid` = 14680063 AND `id` = 244596; -- Warden Cell, 1.22 yd, 20373027
UPDATE `gameobject` SET `position_x` = 4294.7, `position_y` = -539.028, `position_z` = -287.49, `orientation` = 6.19717,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.0429945, `rotation3` = -0.999075, `VerifiedBuild` = 22423
    WHERE `guid` = 14680064 AND `id` = 244596; -- Warden Cell, 1.1 yd, 20373007
UPDATE `gameobject` SET `position_x` = 4306.67, `position_y` = -556.344, `position_z` = -269.979, `orientation` = 1.24911,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.584736, `rotation3` = 0.811223, `VerifiedBuild` = 22423
    WHERE `guid` = 14680065 AND `id` = 244596; -- Warden Cell, 0.37 yd, 20372993
UPDATE `gameobject` SET `position_x` = 4306.56, `position_y` = -430.285, `position_z` = -269.949, `orientation` = 5.01364,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.592995, `rotation3` = -0.805207, `VerifiedBuild` = 22423
    WHERE `guid` = 14680066 AND `id` = 244596; -- Warden Cell, 0.4 yd, 20373102
UPDATE `gameobject` SET `position_x` = 4306.54, `position_y` = -430.347, `position_z` = -281.419, `orientation` = 5.03726,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.583444, `rotation3` = -0.812154, `VerifiedBuild` = 22423
    WHERE `guid` = 14680067 AND `id` = 244596; -- Warden Cell, 0.36 yd, 20373083
UPDATE `gameobject` SET `position_x` = 4316.5, `position_y` = -565.953, `position_z` = -281.333, `orientation` = 0.0110741,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.00553702, `rotation3` = 0.999985, `VerifiedBuild` = 22423
    WHERE `guid` = 14680068 AND `id` = 244596; -- Warden Cell, 0.31 yd, 20373022
UPDATE `gameobject` SET `position_x` = 4316.4, `position_y` = -420.95, `position_z` = -281.514, `orientation` = 6.28023,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.00147763, `rotation3` = -0.999999, `VerifiedBuild` = 22423
    WHERE `guid` = 14680069 AND `id` = 244596; -- Warden Cell, 0.12 yd, 20373030
UPDATE `gameobject` SET `position_x` = 4335.41, `position_y` = -565.826, `position_z` = -281.322, `orientation` = 3.12698,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.999973, `rotation3` = 0.00730623, `VerifiedBuild` = 22423
    WHERE `guid` = 14680070 AND `id` = 244596; -- Warden Cell, 0.29 yd, 20373021
UPDATE `gameobject` SET `position_x` = 4335.4, `position_y` = -420.743, `position_z` = -281.514, `orientation` = 3.12369,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.99996, `rotation3` = 0.00895126, `VerifiedBuild` = 22423
    WHERE `guid` = 14680071 AND `id` = 244596; -- Warden Cell, 0.13 yd, 20373080
UPDATE `gameobject` SET `position_x` = 4345.25, `position_y` = -430.351, `position_z` = -270.157, `orientation` = 4.35426,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.821743, `rotation3` = -0.569858, `VerifiedBuild` = 22423
    WHERE `guid` = 14680072 AND `id` = 244596; -- Warden Cell, 0.21 yd, 20373070
UPDATE `gameobject` SET `position_x` = 4345.26, `position_y` = -556.352, `position_z` = -269.901, `orientation` = 1.88144,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.807983, `rotation3` = 0.589206, `VerifiedBuild` = 22423
    WHERE `guid` = 14680073 AND `id` = 244596; -- Warden Cell, 0.44 yd, 20373003
UPDATE `gameobject` SET `position_x` = 4345.31, `position_y` = -556.323, `position_z` = -281.4, `orientation` = 1.86043,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.801748, `rotation3` = 0.597662, `VerifiedBuild` = 22423
    WHERE `guid` = 14680074 AND `id` = 244596; -- Warden Cell, 0.38 yd, 20373010
UPDATE `gameobject` SET `position_x` = 4357.12, `position_y` = -447.451, `position_z` = -274.86, `orientation` = 3.07964,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.99952, `rotation3` = 0.0309714, `VerifiedBuild` = 22423
    WHERE `guid` = 14680075 AND `id` = 244596; -- Warden Cell, 1.17 yd, 20373072
UPDATE `gameobject` SET `position_x` = 4356.91, `position_y` = -447.55, `position_z` = -287.673, `orientation` = 3.04731,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.998889, `rotation3` = 0.0471238, `VerifiedBuild` = 22423
    WHERE `guid` = 14680076 AND `id` = 244596; -- Warden Cell, 1.35 yd, 20373065
UPDATE `gameobject` SET `position_x` = 4357.1, `position_y` = -539.059, `position_z` = -274.649, `orientation` = 3.2917,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.997185, `rotation3` = -0.0749832, `VerifiedBuild` = 22423
    WHERE `guid` = 14680077 AND `id` = 244596; -- Warden Cell, 1.49 yd, 20373011
UPDATE `gameobject` SET `position_x` = 4357.08, `position_y` = -538.856, `position_z` = -287.468, `orientation` = 3.17598,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.999852, `rotation3` = -0.0171929, `VerifiedBuild` = 22423
    WHERE `guid` = 14680078 AND `id` = 244596; -- Warden Cell, 1.48 yd, 20373015
UPDATE `gameobject` SET `position_x` = 4359, `position_y` = -526.302, `position_z` = -287.309, `orientation` = 2.37669,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.927753, `rotation3` = 0.373196, `VerifiedBuild` = 22423
    WHERE `guid` = 14680079 AND `id` = 244596; -- Warden Cell, 1.02 yd, 20373026
UPDATE `gameobject` SET `position_x` = 4358.77, `position_y` = -460.358, `position_z` = -287.324, `orientation` = 3.89945,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.929061, `rotation3` = -0.369925, `VerifiedBuild` = 22423
    WHERE `guid` = 14680080 AND `id` = 244596; -- Warden Cell, 1.19 yd, 20373036
UPDATE `gameobject` SET `position_x` = 4371.66, `position_y` = -462.16, `position_z` = -274.686, `orientation` = 4.83828,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.661227, `rotation3` = -0.750186, `VerifiedBuild` = 22423
    WHERE `guid` = 14680081 AND `id` = 244596; -- Warden Cell, 1.47 yd, 20373043
UPDATE `gameobject` SET `position_x` = 4371.69, `position_y` = -462.087, `position_z` = -287.673, `orientation` = 4.78928,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.679406, `rotation3` = -0.733763, `VerifiedBuild` = 22423
    WHERE `guid` = 14680082 AND `id` = 244596; -- Warden Cell, 1.37 yd, 20373086
UPDATE `gameobject` SET `position_x` = 4371.68, `position_y` = -524.58, `position_z` = -274.772, `orientation` = 1.491,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.678339, `rotation3` = 0.734749, `VerifiedBuild` = 22423
    WHERE `guid` = 14680083 AND `id` = 244596; -- Warden Cell, 1.08 yd, 20372997
UPDATE `gameobject` SET `position_x` = 4371.66, `position_y` = -524.365, `position_z` = -287.469, `orientation` = 1.45814,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.666176, `rotation3` = 0.745794, `VerifiedBuild` = 22423
    WHERE `guid` = 14680084 AND `id` = 244596; -- Warden Cell, 1.29 yd, 20373005
UPDATE `gameobject` SET `position_x` = 4388.95, `position_y` = -512.606, `position_z` = -269.996, `orientation` = 2.80835,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.986151, `rotation3` = 0.165851, `VerifiedBuild` = 22423
    WHERE `guid` = 14680085 AND `id` = 244596; -- Warden Cell, 0.36 yd, 20373067
UPDATE `gameobject` SET `position_x` = 4388.87, `position_y` = -473.898, `position_z` = -269.995, `orientation` = 3.45185,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.987992, `rotation3` = -0.154507, `VerifiedBuild` = 22423
    WHERE `guid` = 14680086 AND `id` = 244596; -- Warden Cell, 0.36 yd, 20373078
UPDATE `gameobject` SET `position_x` = 4388.86, `position_y` = -473.976, `position_z` = -281.316, `orientation` = 3.48313,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.985454, `rotation3` = -0.16994, `VerifiedBuild` = 22423
    WHERE `guid` = 14680087 AND `id` = 244596; -- Warden Cell, 0.46 yd, 20373029
UPDATE `gameobject` SET `position_x` = 4398.5, `position_y` = -483.877, `position_z` = -281.514, `orientation` = 4.68907,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.715303, `rotation3` = -0.698814, `VerifiedBuild` = 22423
    WHERE `guid` = 14680088 AND `id` = 244596; -- Warden Cell, 0.16 yd, 20373098
UPDATE `gameobject` SET `position_x` = 4398.55, `position_y` = -502.62, `position_z` = -281.409, `orientation` = 1.54905,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.699377, `rotation3` = 0.714753, `VerifiedBuild` = 22423
    WHERE `guid` = 14680089 AND `id` = 244596; -- Warden Cell, 0.31 yd, 20373079
UPDATE `gameobject` SET `position_x` = 4216.93, `position_y` = -297.733, `position_z` = -281.589, `orientation` = 0,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0, `rotation3` = 1, `VerifiedBuild` = 22423
    WHERE `guid` = 14680200 AND `id` = 244404; -- Illidan's Rest, 0.43 yd, 20373084
UPDATE `gameobject` SET `position_x` = 1864.36, `position_y` = 1148.69, `position_z` = 80.115, `orientation` = 5.76421,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.256585, `rotation3` = -0.966522, `VerifiedBuild` = 22423
    WHERE `guid` = 14810004 AND `id` = 245169; -- 7LG_Legion_Book01 [scale x2], 0.78 yd, 20372982
UPDATE `gameobject` SET `position_x` = 1455.87, `position_y` = 1761.76, `position_z` = 55.652, `orientation` = 2.07669,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.861565, `rotation3` = 0.507647, `VerifiedBuild` = 22423
    WHERE `guid` = 14810005 AND `id` = 245112; -- Tome of Fel Secrets, 4.6 yd, 20372989
UPDATE `gameobject` SET `position_x` = 1231.86, `position_y` = 1344.2, `position_z` = 186.395, `orientation` = 6.01842,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.131996, `rotation3` = -0.99125, `VerifiedBuild` = 22810
    WHERE `guid` = 15120001 AND `id` = 251677; -- Portal to Dalaran, 1.98 yd, 20374742
