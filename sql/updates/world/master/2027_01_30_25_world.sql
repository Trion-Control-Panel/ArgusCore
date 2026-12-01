-- Hand-placed creature spawns of the imported content (guid blocks 10000000..16300007) moved onto the sniffed spawn points.
--
-- What was wrong: these rows (VerifiedBuild 0) were placed by hand or from map pins, a few yards off the real spawn.
--
-- Source and Legion evidence: for each row a spawn of the same entry on the same map within 5 yards exists in the
-- AshamaneCore 7.3.5 world dump (the DestinyCore dump has the same rows) with a sniffed Legion VerifiedBuild
-- (22423: 41, 22810: 18, 26972: 1; Legion builds 7.0.3 to 7.3.5, none later than 26972). Each sniffed point is used once, and only
-- where no other spawn of ours already stands on it. Position, orientation are taken from the sniff; guid, phase,
-- difficulty, scripts and everything else stay ours. The comment on each line is: entry name, distance moved in yards,
-- guid of the sniffed row.
-- Rows per map: 1481: 23, 1468: 18, 1220: 15, 1519: 2, 1107: 1, 1512: 1. Total 60.
-- Left alone although a sniff is near: 12205300, 12205318, 14680001, 14680020, 14680118, 14680202, 14680230, 14680234, 14680235, 14680238, 14680245,
-- 14680249, 14680266, 14680267, 14680275 (rows with their own ScriptName, or a guid used by a script, a guid-keyed SmartAI or a conversation actor).
-- Rolled-back dry run on the test database; not tested in game (worth a look: Vault of the Wardens 1468 and Mardum 1481
-- intro scenes, where most of the moved rows are).


UPDATE `creature` SET `position_x` = 3121.29, `position_y` = 1106.27, `position_z` = 286.578, `orientation` = 4.64548, `VerifiedBuild` = 22810
    WHERE `guid` = 11070000 AND `id` = 101097; -- Calydus, 0.4 yd, 20540721
UPDATE `creature` SET `position_x` = -670.21, `position_y` = 7159.02, `position_z` = 28.0428, `orientation` = 1.35817, `VerifiedBuild` = 22810
    WHERE `guid` = 12201004 AND `id` = 86535; -- Overseer Lykill, 0.22 yd, 20501546
UPDATE `creature` SET `position_x` = 611.743, `position_y` = 6672.58, `position_z` = 60.289, `orientation` = 0.289515, `VerifiedBuild` = 22810
    WHERE `guid` = 12202002 AND `id` = 93354; -- Archmage Khadgar, 4.43 yd, 20501880
UPDATE `creature` SET `position_x` = 613.172, `position_y` = 6670.91, `position_z` = 60.2893, `orientation` = 0.471919, `VerifiedBuild` = 22810
    WHERE `guid` = 12202003 AND `id` = 89794; -- Stellagosa, 3.91 yd, 20503815
UPDATE `creature` SET `position_x` = 185.338, `position_y` = 6865.9, `position_z` = 71.9173, `orientation` = 5.02018, `VerifiedBuild` = 22810
    WHERE `guid` = 12204001 AND `id` = 88090; -- Fathom-Commander Zarrin, 0.63 yd, 20504195
UPDATE `creature` SET `position_x` = 199.808, `position_y` = 6539.54, `position_z` = 0.65024, `orientation` = 3.38652, `VerifiedBuild` = 22810
    WHERE `guid` = 12204025 AND `id` = 88099; -- Salteye Hookblade, 4.83 yd, 20505261
UPDATE `creature` SET `position_x` = 41.7129, `position_y` = 6545.3, `position_z` = 1.94695, `orientation` = 5.32974, `VerifiedBuild` = 22810
    WHERE `guid` = 12204030 AND `id` = 88101; -- Salteye Tide-Shaman, 3.35 yd, 20502731
UPDATE `creature` SET `position_x` = -840.583, `position_y` = 4271.51, `position_z` = 746.344, `orientation` = 1.70127, `VerifiedBuild` = 26972
    WHERE `guid` = 12204150 AND `id` = 101441; -- Duke Lankral, 1.51 yd, 602037
UPDATE `creature` SET `position_x` = 183.503, `position_y` = 6342.24, `position_z` = -30.6273, `orientation` = 1.96077, `VerifiedBuild` = 22810
    WHERE `guid` = 12204156 AND `id` = 89660; -- Thyrillion, 1.4 yd, 20504415
UPDATE `creature` SET `position_x` = 182.639, `position_y` = 6344.26, `position_z` = -30.6273, `orientation` = 5.13017, `VerifiedBuild` = 22810
    WHERE `guid` = 12204157 AND `id` = 89849; -- Andellis, 4.6 yd, 20504408
UPDATE `creature` SET `position_x` = 201.533, `position_y` = 6470.87, `position_z` = -52.8034, `orientation` = 4.44148, `VerifiedBuild` = 22810
    WHERE `guid` = 12204158 AND `id` = 89661; -- Instructor Nidriel, 1.02 yd, 20504350
UPDATE `creature` SET `position_x` = 86.0867, `position_y` = 6334.84, `position_z` = -13.3521, `orientation` = 2.88898, `VerifiedBuild` = 22810
    WHERE `guid` = 12204163 AND `id` = 89834; -- Ancient Tome, 4.97 yd, 20505289
UPDATE `creature` SET `position_x` = 191.351, `position_y` = 6463.49, `position_z` = -53.6945, `orientation` = 0, `VerifiedBuild` = 22810
    WHERE `guid` = 12204167 AND `id` = 107334; -- Sythorne, 0.32 yd, 20504351
UPDATE `creature` SET `position_x` = -1507.17, `position_y` = 1048.09, `position_z` = 260.487, `orientation` = 1.82391, `VerifiedBuild` = 22810
    WHERE `guid` = 12207001 AND `id` = 93437; -- Highlord Darion Mograine, 0.25 yd, 20545774
UPDATE `creature` SET `position_x` = -1538.39, `position_y` = 1005.96, `position_z` = 313.734, `orientation` = 4.63915, `VerifiedBuild` = 22810
    WHERE `guid` = 12207003 AND `id` = 97072; -- Grand Master Siegesmith Corvus, 3.77 yd, 20545861
UPDATE `creature` SET `position_x` = -1509.02, `position_y` = 1054.08, `position_z` = 260.483, `orientation` = 5.28177, `VerifiedBuild` = 22810
    WHERE `guid` = 12207004 AND `id` = 93568; -- Siouxsie the Banshee, 0.09 yd, 20545794
UPDATE `creature` SET `position_x` = 4339.06, `position_y` = -590.076, `position_z` = -281.241, `orientation` = 3.3436, `VerifiedBuild` = 22423
    WHERE `guid` = 14680004 AND `id` = 103658; -- Kayn's Cell, 4.58 yd, 20542616
UPDATE `creature` SET `position_x` = 4328.26, `position_y` = -520.517, `position_z` = -287.721, `orientation` = 4.05376, `VerifiedBuild` = 22423
    WHERE `guid` = 14680037 AND `id` = 92782; -- Savage Felstalker, 3.01 yd, 20542621
UPDATE `creature` SET `position_x` = 4238.04, `position_y` = -290.144, `position_z` = -281.311, `orientation` = 3.36936, `VerifiedBuild` = 22423
    WHERE `guid` = 14680040 AND `id` = 96665; -- Kayn Sunfury, 2.78 yd, 20542897
UPDATE `creature` SET `position_x` = 4325.87, `position_y` = -523.601, `position_z` = -287.598, `orientation` = 1.28996, `VerifiedBuild` = 22423
    WHERE `guid` = 14680042 AND `id` = 96847; -- Drelanim Whisperwind, 2.06 yd, 20542626
UPDATE `creature` SET `position_x` = 4307.46, `position_y` = -448.269, `position_z` = -289.41, `orientation` = 1.99674, `VerifiedBuild` = 22423
    WHERE `guid` = 14680151 AND `id` = 99501; -- Legion Portal, 2.9 yd, 20542855
UPDATE `creature` SET `position_x` = 4369.3, `position_y` = -476.839, `position_z` = -289.325, `orientation` = 0.361751, `VerifiedBuild` = 22423
    WHERE `guid` = 14680153 AND `id` = 99501; -- Legion Portal, 3.71 yd, 20542737
UPDATE `creature` SET `position_x` = 4279.66, `position_y` = -511.887, `position_z` = -289.372, `orientation` = 3.61022, `VerifiedBuild` = 22423
    WHERE `guid` = 14680156 AND `id` = 99501; -- Legion Portal, 3.64 yd, 20542748
UPDATE `creature` SET `position_x` = 4235.61, `position_y` = -292.957, `position_z` = -281.312, `orientation` = 3.31505, `VerifiedBuild` = 22423
    WHERE `guid` = 14680200 AND `id` = 92718; -- Maiev Shadowsong, 0.09 yd, 20542899
UPDATE `creature` SET `position_x` = 4435.05, `position_y` = -295.068, `position_z` = -246.878, `orientation` = 3.8807, `VerifiedBuild` = 22423
    WHERE `guid` = 14680220 AND `id` = 97070; -- Jace Darkweaver, 2.79 yd, 20542968
UPDATE `creature` SET `position_x` = 4437.87, `position_y` = -283.043, `position_z` = -244.754, `orientation` = 3.89583, `VerifiedBuild` = 22423
    WHERE `guid` = 14680221 AND `id` = 96659; -- Vampiric Felbat, 2.91 yd, 20542969
UPDATE `creature` SET `position_x` = 4456.74, `position_y` = -395.531, `position_z` = 126.091, `orientation` = 1.51637, `VerifiedBuild` = 22423
    WHERE `guid` = 14680222 AND `id` = 97643; -- Kor'vas Bloodthorn, 4.98 yd, 20542987
UPDATE `creature` SET `position_x` = 4458.16, `position_y` = -393.34, `position_z` = 125.982, `orientation` = 3.20927, `VerifiedBuild` = 22423
    WHERE `guid` = 14680260 AND `id` = 96675; -- Allari the Souleater, 0.54 yd, 20542988
UPDATE `creature` SET `position_x` = 4238.65, `position_y` = -452.602, `position_z` = 106.031, `orientation` = 0, `VerifiedBuild` = 22423
    WHERE `guid` = 14680261 AND `id` = 96681; -- Ash'golm, 1.36 yd, 20543262
UPDATE `creature` SET `position_x` = 4244.66, `position_y` = -486.847, `position_z` = 106.627, `orientation` = 0, `VerifiedBuild` = 22423
    WHERE `guid` = 14680268 AND `id` = 99709; -- Countermeasures, 0.37 yd, 20543234
UPDATE `creature` SET `position_x` = 4203.37, `position_y` = -451.682, `position_z` = 106.63, `orientation` = 0, `VerifiedBuild` = 22423
    WHERE `guid` = 14680269 AND `id` = 99731; -- Countermeasures, 0.49 yd, 20543246
UPDATE `creature` SET `position_x` = 4244.7, `position_y` = -416.891, `position_z` = 106.629, `orientation` = 0, `VerifiedBuild` = 22423
    WHERE `guid` = 14680270 AND `id` = 99732; -- Countermeasures, 4.54 yd, 20543242
UPDATE `creature` SET `position_x` = 4184.44, `position_y` = -627.781, `position_z` = 255.487, `orientation` = 4.75367, `VerifiedBuild` = 22423
    WHERE `guid` = 14680283 AND `id` = 96783; -- Bastillax, 0.6 yd, 20543426
UPDATE `creature` SET `position_x` = 4160.99, `position_y` = -855.743, `position_z` = 291.19, `orientation` = 4.2055, `VerifiedBuild` = 22423
    WHERE `guid` = 14680286 AND `id` = 96666; -- Kayn Sunfury, 2.52 yd, 20543501
UPDATE `creature` SET `position_x` = 1590.79, `position_y` = 2713.33, `position_z` = 19.3174, `orientation` = 5.56466, `VerifiedBuild` = 22423
    WHERE `guid` = 14810001 AND `id` = 93221; -- Doom Commander Beliash, 2.29 yd, 20541414
UPDATE `creature` SET `position_x` = 1382.39, `position_y` = 1452.39, `position_z` = 33.4543, `orientation` = 1.25881, `VerifiedBuild` = 22423
    WHERE `guid` = 14810003 AND `id` = 96732; -- Legion Devastator, 4.21 yd, 20541592
UPDATE `creature` SET `position_x` = 1460.23, `position_y` = 1773.33, `position_z` = 54.5285, `orientation` = 4.12288, `VerifiedBuild` = 22423
    WHERE `guid` = 14810006 AND `id` = 96652; -- Mannethrel Darkstar, 3.85 yd, 20541586
UPDATE `creature` SET `position_x` = 1569.95, `position_y` = 1413.47, `position_z` = 237.109, `orientation` = 3.14687, `VerifiedBuild` = 22423
    WHERE `guid` = 14810009 AND `id` = 93802; -- Brood Queen Tyranna, 4.24 yd, 20542608
UPDATE `creature` SET `position_x` = 1560.84, `position_y` = 1127.91, `position_z` = 68.2961, `orientation` = 3.38781, `VerifiedBuild` = 22423
    WHERE `guid` = 14811019 AND `id` = 96277; -- Queen's Centurion, 4.64 yd, 20542038
UPDATE `creature` SET `position_x` = 1467.35, `position_y` = 1122.52, `position_z` = 70.6162, `orientation` = 5.97272, `VerifiedBuild` = 22423
    WHERE `guid` = 14811024 AND `id` = 96277; -- Queen's Centurion, 3.97 yd, 20541961
UPDATE `creature` SET `position_x` = 1379.06, `position_y` = 1117.8, `position_z` = 87.167, `orientation` = 3.46395, `VerifiedBuild` = 22423
    WHERE `guid` = 14811027 AND `id` = 96277; -- Queen's Centurion, 4.45 yd, 20541944
UPDATE `creature` SET `position_x` = 1341.93, `position_y` = 1110.23, `position_z` = 94.0701, `orientation` = 0.659636, `VerifiedBuild` = 22423
    WHERE `guid` = 14811028 AND `id` = 96277; -- Queen's Centurion, 2.97 yd, 20541949
UPDATE `creature` SET `position_x` = 1446.89, `position_y` = 1080.08, `position_z` = 71.2652, `orientation` = 3.67317, `VerifiedBuild` = 22423
    WHERE `guid` = 14811030 AND `id` = 96277; -- Queen's Centurion, 2.28 yd, 20542043
UPDATE `creature` SET `position_x` = 1433.99, `position_y` = 1014.02, `position_z` = 73.356, `orientation` = 2.86189, `VerifiedBuild` = 22423
    WHERE `guid` = 14811034 AND `id` = 96277; -- Queen's Centurion, 0.75 yd, 20541993
UPDATE `creature` SET `position_x` = 1817.26, `position_y` = 1628.3, `position_z` = 81.1484, `orientation` = 5.19058, `VerifiedBuild` = 22423
    WHERE `guid` = 14811039 AND `id` = 96278; -- Burning Soulstalker, 4.24 yd, 20542209
UPDATE `creature` SET `position_x` = 1898.42, `position_y` = 1533.39, `position_z` = 96.0699, `orientation` = 0.965424, `VerifiedBuild` = 22423
    WHERE `guid` = 14811044 AND `id` = 96278; -- Burning Soulstalker, 2.37 yd, 20542167
UPDATE `creature` SET `position_x` = 1979.79, `position_y` = 1479.39, `position_z` = 94.4739, `orientation` = 2.10184, `VerifiedBuild` = 22423
    WHERE `guid` = 14811047 AND `id` = 96278; -- Burning Soulstalker, 3.18 yd, 20542170
UPDATE `creature` SET `position_x` = 1745.84, `position_y` = 1638.71, `position_z` = 66.5141, `orientation` = 2.977, `VerifiedBuild` = 22423
    WHERE `guid` = 14811073 AND `id` = 96280; -- Volatile Minion, 1.97 yd, 20542244
UPDATE `creature` SET `position_x` = 1491.09, `position_y` = 1084.85, `position_z` = 72.877, `orientation` = 2.57316, `VerifiedBuild` = 22423
    WHERE `guid` = 14811093 AND `id` = 96402; -- Hulking Forgefiend, 1.07 yd, 20541994
UPDATE `creature` SET `position_x` = 1376.08, `position_y` = 1111.47, `position_z` = 86.9559, `orientation` = 1.46206, `VerifiedBuild` = 22423
    WHERE `guid` = 14811119 AND `id` = 97034; -- Fury Champion, 4.15 yd, 20541946
UPDATE `creature` SET `position_x` = 1525.46, `position_y` = 1107.9, `position_z` = 62.6063, `orientation` = 3.32636, `VerifiedBuild` = 22423
    WHERE `guid` = 14811120 AND `id` = 97034; -- Fury Champion, 4.43 yd, 20542008
UPDATE `creature` SET `position_x` = 1329.21, `position_y` = 1353.53, `position_z` = 51.3681, `orientation` = 2.73356, `VerifiedBuild` = 22423
    WHERE `guid` = 14811132 AND `id` = 97706; -- Fel Weaver, 3.51 yd, 20541812
UPDATE `creature` SET `position_x` = 1245.98, `position_y` = 1527.3, `position_z` = 58.4582, `orientation` = 0.309189, `VerifiedBuild` = 22423
    WHERE `guid` = 14811147 AND `id` = 99759; -- Fiendish Creeper, 2.4 yd, 20541786
UPDATE `creature` SET `position_x` = 1276, `position_y` = 1395.01, `position_z` = 60.878, `orientation` = 2.5064, `VerifiedBuild` = 22423
    WHERE `guid` = 14811154 AND `id` = 99759; -- Fiendish Creeper, 1.6 yd, 20541796
UPDATE `creature` SET `position_x` = 1225.21, `position_y` = 1383.28, `position_z` = 67.7993, `orientation` = 1.35227, `VerifiedBuild` = 22423
    WHERE `guid` = 14811155 AND `id` = 99759; -- Fiendish Creeper, 0.95 yd, 20541826
UPDATE `creature` SET `position_x` = 1324.06, `position_y` = 1328.6, `position_z` = 59.5563, `orientation` = 3.37545, `VerifiedBuild` = 22423
    WHERE `guid` = 14811158 AND `id` = 99759; -- Fiendish Creeper, 3.16 yd, 20541817
UPDATE `creature` SET `position_x` = 1814.98, `position_y` = 1625.15, `position_z` = 80.4558, `orientation` = 6.03191, `VerifiedBuild` = 22423
    WHERE `guid` = 14811188 AND `id` = 102724; -- Vile Soulmaster, 2.37 yd, 20542196
UPDATE `creature` SET `position_x` = 1335.12, `position_y` = 1344.29, `position_z` = 177.221, `orientation` = 6.27298, `VerifiedBuild` = 22810
    WHERE `guid` = 15120004 AND `id` = 102589; -- Command Map, 0.27 yd, 20545940
UPDATE `creature` SET `position_x` = 1551.46, `position_y` = 1410.89, `position_z` = 237.192, `orientation` = 0.221411, `VerifiedBuild` = 22810
    WHERE `guid` = 15191001 AND `id` = 103761; -- Kor'vas Bloodthorn, 1.47 yd, 20546996
UPDATE `creature` SET `position_x` = 1575.94, `position_y` = 1408.19, `position_z` = 237.192, `orientation` = 2.91496, `VerifiedBuild` = 22810
    WHERE `guid` = 15191002 AND `id` = 98632; -- Matron Mother Malevolence, 0.2 yd, 20547061
