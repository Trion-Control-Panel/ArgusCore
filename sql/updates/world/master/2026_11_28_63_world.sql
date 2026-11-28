-- Legion Dalaran: the inns, the banks and the services. None of these stood in the city; their Legion templates were
-- bare (faction 35, npcflag 0). Faction and unit flags are the sniffed 7.3.5 values; npcflag likewise, without the
-- bits above 0x80000000 this core does not load. Spawn positions are sniffed (VerifiedBuild 22624) except the two
-- engineers' auctioneers, which have no sniff. The Alliance and Horde inn staff carry a team condition.

UPDATE `creature_template` SET `faction`=2007, `npcflag`=66177, `unit_flags`=32768, `subname`='Innkeeper' WHERE `entry`=96806;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=65536, `unit_flags`=32768, `subname`='Assistant Innkeeper' WHERE `entry`=96807;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=642, `unit_flags`=33024, `subname`='Bartender' WHERE `entry`=96809;
UPDATE `creature_template` SET `faction`=2027, `npcflag`=65536, `unit_flags`=33536, `subname`='Assistant Innkeeper' WHERE `entry`=96789;
UPDATE `creature_template` SET `faction`=2027, `npcflag`=66179, `unit_flags`=33536, `subname`='Innkeeper' WHERE `entry`=96790;
UPDATE `creature_template` SET `faction`=2123, `npcflag`=66179, `unit_flags`=33536, `subname`='Innkeeper' WHERE `entry`=96796;
UPDATE `creature_template` SET `faction`=2123, `npcflag`=65536, `unit_flags`=33536, `subname`='Assistant Innkeeper' WHERE `entry`=96799;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131073, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96817;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131073, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96818;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131073, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96819;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96820;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96821;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96822;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96823;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96825;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=131072, `unit_flags`=32768, `subname`='Banker' WHERE `entry`=96826;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=786433, `unit_flags`=32768, `subname`='Guild Master' WHERE `entry`=96811; -- gossip | petitioner | tabard designer
UPDATE `creature_template` SET `faction`=35, `npcflag`=536870912, `unit_flags`=32768, `subname`='Void Storage' WHERE `entry`=85290; -- vaultkeeper
UPDATE `creature_template` SET `faction`=35, `npcflag`=268435585, `unit_flags`=32768, `subname`='Transmogrifier' WHERE `entry`=99867;
UPDATE `creature_template` SET `faction`=2007, `npcflag`=1, `unit_flags`=32768, `subname`='Barber' WHERE `entry`=96781; -- gossip only: this core has no barber flag, 7.3.5 barbers are their chairs
UPDATE `creature_template` SET `faction`=2007, `npcflag`=4194433, `unit_flags`=32768, `subname`='Stable Master' WHERE `entry`=96507;

-- Gossip menus: 99867 and 96507 take their own menus. Amisi takes the Wrath Lounge menu 10201 (the Lounge's greeting), the two others the plain inn menu 342.
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (99867, 96507, 96806, 96790, 96796);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (99867, 21043, 48676), (96507, 9821, 48676), (96806, 10201, 0), (96790, 342, 0), (96796, 342, 0);
-- Option 1 of 10201 is a duplicate browse row whose broadcast text is the bind line, so the client showed the bind line twice.
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10201 AND `OptionID`=1;
-- Aludane's other lines (Val'sharah, Faronaar, Stormheim, Suramar) belong to quest flights that are not built; hidden until they are (level = 255 never holds).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=18723 AND `SourceEntry` IN (1, 3, 4, 5);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 18723, 1, 0, 0, 27, 0, 255, 0, 0, '', 0, 0, 0, '', 'Aludane Whitecloud - quest flight line hidden until its quest is built'),
(15, 18723, 3, 0, 0, 27, 0, 255, 0, 0, '', 0, 0, 0, '', 'Aludane Whitecloud - quest flight line hidden until its quest is built'),
(15, 18723, 4, 0, 0, 27, 0, 255, 0, 0, '', 0, 0, 0, '', 'Aludane Whitecloud - quest flight line hidden until its quest is built'),
(15, 18723, 5, 0, 0, 27, 0, 255, 0, 0, '', 0, 0, 0, '', 'Aludane Whitecloud - quest flight line hidden until its quest is built');
DELETE FROM `creature_equip_template` WHERE `CreatureID`=96809;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `AppearanceModID1`, `ItemVisual1`, `ItemID2`, `AppearanceModID2`, `ItemVisual2`, `ItemID3`, `AppearanceModID3`, `ItemVisual3`, `VerifiedBuild`) VALUES (96809, 1, 13861, 0, 0, 0, 0, 0, 0, 0, 0, 66337);
DELETE FROM `creature_template_addon` WHERE `entry`=96507;
INSERT INTO `creature_template_addon` (`entry`, `PathId`, `mount`, `MountCreatureID`, `StandState`, `AnimTier`, `VisFlags`, `SheathState`, `PvPFlags`, `emote`, `aiAnimKit`, `movementAnimKit`, `meleeAnimKit`, `visibilityDistanceType`, `auras`) VALUES (96507, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, '');

DELETE FROM `creature` WHERE `guid` BETWEEN 12203001 AND 12203023;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(12203001, 96806, 1220, 7502, 8140, '0', 0, 0, 0, -1, 0, 0, -803.668, 4463.42, 735.097, 0.4157, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Amisi Azuregaze, Innkeeper, the Legerdemain Lounge
(12203002, 96807, 1220, 7502, 8140, '0', 0, 0, 0, -1, 0, 0, -812.573, 4473.84, 745.989, 2.7122, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Afsaneh Asrar, Assistant Innkeeper
(12203003, 96809, 1220, 7502, 8140, '0', 0, 0, 0, -1, 0, 0, -790.116, 4484.18, 735.096, 3.1765, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Arille Azuregaze, Bartender, upstairs
(12203004, 96790, 1220, 7502, 7508, '0', 0, 0, 0, -1, 0, 0, -933.17, 4509.6, 733.336, 5.9265, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Isirami Fairwind, Innkeeper, Greyfang Enclave (Alliance)
(12203005, 96789, 1220, 7502, 7508, '0', 0, 0, 0, -1, 0, 0, -976.131, 4553.48, 741.037, 4.7065, 300, 10, 0, 100, 1, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Caliel Brightwillow, Assistant Innkeeper, Greyfang Enclave (Alliance)
(12203006, 96796, 1220, 7502, 7589, '0', 0, 0, 0, -1, 0, 0, -760.07, 4334.9, 729.155, 2.0282, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Uda the Beast, Innkeeper, Windrunner's Sanctuary (Horde)
(12203007, 96799, 1220, 7502, 7589, '0', 0, 0, 0, -1, 0, 0, -777.946, 4320.9, 743.112, 5.3582, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Abohba, Assistant Innkeeper, Windrunner's Sanctuary (Horde)
(12203008, 96817, 1220, 7502, 8532, '0', 0, 0, 0, -1, 0, 0, -662.085, 4442.35, 738.725, 2.8045, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Rames, the Bank of Dalaran
(12203009, 96818, 1220, 7502, 8532, '0', 0, 0, 0, -1, 0, 0, -665.012, 4435.02, 738.766, 2.7695, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Hanners
(12203010, 96819, 1220, 7502, 8532, '0', 0, 0, 0, -1, 0, 0, -667.783, 4427.7, 738.725, 2.7912, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Hoag
(12203011, 96820, 1220, 7502, 8532, '0', 0, 0, 0, -1, 0, 0, -660.415, 4436.85, 738.194, 5.959, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Paymaster Alstein
(12203012, 85290, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -994.184, 4525.14, 739.578, 3.8312, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Vaultkeeper Sarniv, Void Storage
(12203013, 96821, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -1025.27, 4523, 740.132, 5.8608, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Gee, the western bank
(12203014, 96822, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -1028.42, 4515.74, 740.091, 5.9341, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Almeida
(12203015, 96823, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -1021.89, 4529.98, 740.091, 5.8343, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Teller Plushner
(12203016, 96825, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -1031.16, 4519.61, 739.563, 2.1209, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Paymaster Chang
(12203017, 96826, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -1026.1, 4529.79, 739.563, 3.0337, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Paymaster Amadi
(12203018, 96811, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -881.193, 4455.24, 737.677, 3.6657, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Andrew Matthews, Guild Master
(12203019, 99867, 1220, 7502, 7596, '0', 0, 0, 0, -1, 0, 0, -807.783, 4550.47, 729.651, 2.5281, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Warpweaver Tuviss, Transmogrifier
(12203020, 96781, 1220, 7502, 7502, '0', 0, 0, 0, -1, 0, 0, -756.929, 4446.41, 736.967, 2.4684, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Kizi Copperclip, Barber
(12203021, 96507, 1220, 7502, 7581, '0', 0, 0, 0, -1, 0, 0, -789.797, 4385.63, 740.241, 2.3866, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Tassia Whisperglen, Stable Master
(12203022, 35594, 1220, 7502, 7596, '0', 0, 0, 0, -1, 0, 0, -728.68, 4555.14, 729.64, 3.82, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0), -- Brassbolt Mechawrench, Steam-Powered Auctioneer (position estimated, no sniff)
(12203023, 35607, 1220, 7502, 7596, '0', 0, 0, 0, -1, 0, 0, -726.50, 4553.50, 729.64, 3.53, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0); -- Reginald Arcfire, Steam-Powered Auctioneer (position estimated, no sniff)

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=3 AND `SourceEntry` IN (96789, 96790, 96796, 96799);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(32, 3, 96790, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Isirami Fairwind - Alliance only'),
(32, 3, 96789, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Dalaran - Caliel Brightwillow - Alliance only'),
(32, 3, 96796, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Dalaran - Uda the Beast - Horde only'),
(32, 3, 96799, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Dalaran - Abohba - Horde only');
