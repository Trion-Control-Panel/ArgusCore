-- Mythic Keystone dungeons (ChallengeMode.Enable): the challenge mode scenario (Scenario.db2 Type 1) that replaces the
-- dungeon scenario while a keystone is active, keyed by difficulty 8 (Mythic Keystone). A map without a row here can
-- not be started. Left out on purpose: Cathedral of Eternal Night (two candidate scenarios, 1323 and 1335) and Return
-- to Karazhan (one map, two challenges).
DELETE FROM `scenarios` WHERE `difficulty`=8 AND `map` IN (1456, 1458, 1466, 1477, 1492, 1493, 1501, 1516, 1571, 1753);
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES
(1456, 8, 1169, 1169), -- Eye of Azshara
(1458, 8, 1174, 1174), -- Neltharion's Lair
(1466, 8, 1172, 1172), -- Darkheart Thicket
(1477, 8, 1046, 1046), -- Halls of Valor
(1492, 8, 1175, 1175), -- Maw of Souls
(1493, 8, 1173, 1173), -- Vault of the Wardens
(1501, 8, 1166, 1166), -- Black Rook Hold
(1516, 8, 1177, 1177), -- The Arcway
(1571, 8, 1178, 1178), -- Court of Stars
(1753, 8, 1428, 1428); -- Seat of the Triumvirate
