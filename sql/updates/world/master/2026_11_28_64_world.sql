-- Legion Dalaran: the mailboxes and the portals. Positions, facings and rotations are sniffed (VerifiedBuild 22624);
-- the Karazhan portal and the Horde copy of the Shattrath portal have no sniff and stand where the in-game check put
-- them. Karazhan uses template 258721 (type 22) because the type-10 246009 takes no click on this client. Team and
-- class conditions (source 32 group 5) gate the faction and order-hall portals. The Portal to the Hall of the
-- Guardian (247024) is left out: its spell 203976 teleports to a database destination that is not known yet.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 12203001 AND 12203034;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(12203001, 241963, 1220, 7502, 7581, '0', 0, 0, 0, -1, -796.268, 4497.29, 731.759, 4.3982, 0, 0, 0.809, -0.5878, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203002, 241964, 1220, 7502, 7581, '0', 0, 0, 0, -1, -786.622, 4466.53, 734.661, 5.9167, 0, 0, 0.1822, -0.9833, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203003, 241965, 1220, 7502, 7581, '0', 0, 0, 0, -1, -908.437, 4508.29, 732.138, 5.7858, 0, 0, 0.2462, -0.9692, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203004, 241966, 1220, 7502, 7581, '0', 0, 0, 0, -1, -906.21, 4454.8, 735.771, 0.2793, 0, 0, 0.1392, 0.9903, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203005, 241967, 1220, 7502, 7581, '0', 0, 0, 0, -1, -851.383, 4386.28, 738.221, 4.3633, 0, 0, 0.8192, -0.5736, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203006, 242044, 1220, 7502, 7596, '0', 0, 0, 0, -1, -763.023, 4544.17, 728.044, 0.3491, 0, 0, 0.1736, 0.9848, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203007, 242126, 1220, 7502, 7595, '0', 0, 0, 0, -1, -958.367, 4509.78, 733.633, 5.7421, 0, 0, 0.2672, -0.9636, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203008, 242172, 1220, 7502, 7505, '0', 0, 0, 0, -1, -836.332, 4336.2, 744.885, 4.6775, 0, 0, 0.7193, -0.6947, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203009, 242200, 1220, 7502, 7581, '0', 0, 0, 0, -1, -732.248, 4444.61, 733.796, 5.8207, 0, 0, 0.2292, -0.9734, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203010, 242201, 1220, 7502, 7581, '0', 0, 0, 0, -1, -721.62, 4472.55, 733.01, 5.9865, 0, 0, 0.1478, -0.989, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203011, 242216, 1220, 7502, 7596, '0', 0, 0, 0, -1, -848.549, 4558.95, 727.931, 4.7211, 0, 0, 0.704, -0.7102, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203012, 242220, 1220, 7502, 7508, '0', 0, 0, 0, -1, -914.513, 4571.89, 729.237, 0.8814, 0, 0, 0.4266, 0.9045, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203013, 242231, 1220, 7502, 7589, '0', 0, 0, 0, -1, -756.918, 4358.62, 728.852, 5.0178, 0, 0, 0.5913, -0.8064, 300, 255, 1, '', NULL, 22624), -- Mailbox
(12203014, 258721, 1220, 7502, 8045, '0', 0, 0, 0, -1, -871.44, 4501.61, 580.20, 5.11, 0, 0, 0.553526, -0.832832, 300, 255, 1, '', NULL, 0), -- Portal to Karazhan, Chamber of the Guardian (position estimated, no sniff)
(12203015, 246008, 1220, 7502, 8045, '0', 0, 0, 0, -1, -880.408, 4511.73, 580.458, 4.5715, 0, 0, 0.7551, -0.6556, 300, 255, 1, '', NULL, 22624), -- Portal to Dalaran Crater, Chamber of the Guardian
(12203016, 246013, 1220, 7502, 8045, '0', 0, 0, 0, -1, -892.734, 4506.43, 580.458, 5.5616, 0, 0, 0.353, -0.9356, 300, 255, 1, '', NULL, 22624), -- Portal to Wyrmrest Temple, Chamber of the Guardian
(12203017, 246005, 1220, 7502, 8045, '0', 0, 0, 0, -1, -884.354, 4485.43, 580.458, 1.4752, 0, 0, 0.6725, 0.7401, 300, 255, 1, '', NULL, 22624), -- Portal to Caverns of Time, Chamber of the Guardian
(12203018, 246010, 1220, 7502, 8045, '0', 0, 0, 0, -1, -894.521, 4493.54, 580.458, 0.4008, 0, 0, 0.1991, 0.98, 300, 255, 1, '', NULL, 22624), -- Portal to Shattrath, Chamber of the Guardian, Alliance
(12203019, 246011, 1220, 7502, 8045, '0', 0, 0, 0, -1, -883.04, 4486.49, 580.20, 3.01, 0, 0, 0.997836, 0.065749, 300, 255, 1, '', NULL, 0), -- Portal to Shattrath, Chamber of the Guardian, Horde (position estimated, no sniff)
(12203020, 246003, 1220, 7502, 7508, '0', 0, 0, 0, -1, -949.745, 4563.41, 729.271, 0.6335, 0, 0, 0.3115, 0.9502, 300, 255, 1, '', NULL, 22624), -- Portal to Exodar, Greyfang Enclave
(12203021, 245998, 1220, 7502, 7508, '0', 0, 0, 0, -1, -936.689, 4553.03, 729.24, 0.8653, 0, 0, 0.4193, 0.9079, 300, 255, 1, '', NULL, 22624), -- Portal to Ironforge, Greyfang Enclave
(12203022, 246002, 1220, 7502, 7508, '0', 0, 0, 0, -1, -930.149, 4547.72, 729.23, 0.8974, 0, 0, 0.4338, 0.901, 300, 255, 1, '', NULL, 22624), -- Portal to Stormwind, Greyfang Enclave
(12203023, 245997, 1220, 7502, 7508, '0', 0, 0, 0, -1, -943.062, 4558.17, 729.249, 0.7743, 0, 0, 0.3775, 0.926, 300, 255, 1, '', NULL, 22624), -- Portal to Darnassus, Greyfang Enclave
(12203024, 246006, 1220, 7502, 7508, '0', 0, 0, 0, -1, -951.174, 4572.5, 729.328, 5.5408, 0, 0, 0.3627, -0.9319, 300, 255, 1, '', NULL, 22624), -- Portal to Vale of Eternal Blossoms, Greyfang Enclave
(12203030, 251304, 1220, 7502, 7508, '0', 0, 0, 0, -1, -966.731, 4604.5, 735.295, 5.5993, 0, 0, 0.3353, -0.9421, 300, 255, 1, '', NULL, 22624), -- Portal to Sanctum of Light, Greyfang side
(12203031, 251305, 1220, 7502, 7589, '0', 0, 0, 0, -1, -658.766, 4364.83, 748.577, 5.7842, 0, 0, -0.2469, 0.969, 300, 255, 1, '', NULL, 22624), -- Portal to Sanctum of Light, Windrunner's side
(12203032, 251311, 1220, 7502, 7505, '0', 0, 0, 0, -1, -847.587, 4321.37, 744.833, 5.481, 0, 0, 0.3904, -0.9206, 300, 255, 1, '', NULL, 22624), -- Portal to the Maelstrom, Krasus' Landing
(12203033, 251302, 1220, 8392, 7825, '0', 0, 0, 0, -1, -795.991, 4582.38, 700.575, 4.6451, 0, 0, 0.7305, -0.6829, 300, 255, 1, '', NULL, 22624); -- Portal to Dreadscar Rift, the Underbelly Descent

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (258721, 246008, 246013, 246005, 246010, 246011, 246003, 245998, 246002, 245997, 246006, 251304, 251305, 251311, 251302, 245999, 246000, 246001, 246004, 246007);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(32, 5, 246010, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Shattrath, Chamber of the Guardian, Alliance - Alliance only'),
(32, 5, 246011, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Shattrath, Chamber of the Guardian, Horde - Horde only'),
(32, 5, 246003, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Exodar, Greyfang Enclave - Alliance only'),
(32, 5, 245998, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Ironforge, Greyfang Enclave - Alliance only'),
(32, 5, 246002, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Stormwind, Greyfang Enclave - Alliance only'),
(32, 5, 245997, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Darnassus, Greyfang Enclave - Alliance only'),
(32, 5, 246006, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Vale of Eternal Blossoms, Greyfang Enclave - Alliance only'),
(32, 5, 251304, 0, 0, 15, 0, 2, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Sanctum of Light, Greyfang side - paladins only'),
(32, 5, 251305, 0, 0, 15, 0, 2, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Sanctum of Light, Windrunner''s side - paladins only'),
(32, 5, 251311, 0, 0, 15, 0, 64, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to the Maelstrom, Krasus'' Landing - shamans only'),
(32, 5, 251302, 0, 0, 15, 0, 256, 0, 0, '', 0, 0, 0, '', 'Dalaran - Portal to Dreadscar Rift, the Underbelly Descent - warlocks only');
