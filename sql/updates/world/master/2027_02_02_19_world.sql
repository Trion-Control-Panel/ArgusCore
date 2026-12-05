-- Trial of Valor: Cleansing Flame, the Fury of the Maw wave, and Odyn's gossip that leads down to Helheim.

-- Cleansing Flame (spells 227448, 227455, 227456). All three use areatrigger 12851: a polygon that covers the
-- room outside a circle of about 29 yards around its centre, with a gap towards Odyn's throne.
-- Source: DestinyCore world database (areatrigger_template_polygon_vertices, marked there as sniffed on build
-- 26365); LegionCore maps the same three spells to the same areatrigger. Not sniffed by this project.
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (8767, 8769, 8771, 8829) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(8767, 0, 12851, 0, 1, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 3, 0, 0, 0, 0, 0, 0, 'at_odyn_cleansing_flame', 0),
(8769, 0, 12851, 0, 1, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 3, 0, 0, 0, 0, 0, 0, 'at_odyn_cleansing_flame', 0),
(8771, 0, 12851, 0, 1, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 3, 0, 0, 0, 0, 0, 0, 'at_odyn_cleansing_flame', 0),
-- Fury of the Maw wave (spell 228027): box of 22.5 x 100 x 3.5 yards (half extents) that the script moves across
-- the platform. Source: LegionCore world database (areatrigger_template); its wind force is not implemented.
(8829, 0, 12897, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 1, 22.5, 100, 3.5, 22.5, 100, 3.5, 'at_helya_fury_of_the_maw', 0);

DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId` IN (8767, 8769, 8771) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `VerticeX`, `VerticeY`, `VerticeTargetX`, `VerticeTargetY`, `VerifiedBuild`) VALUES
(8767, 0, 0, 29.4026, -0.043396, NULL, NULL, 0),
(8767, 0, 1, 28.0867, -8.22394, NULL, NULL, 0),
(8767, 0, 2, 25.0452, -15.243, NULL, NULL, 0),
(8767, 0, 3, 20.033, -20.9965, NULL, NULL, 0),
(8767, 0, 4, 14.2898, -25.4549, NULL, NULL, 0),
(8767, 0, 5, 7.86963, -28.2552, NULL, NULL, 0),
(8767, 0, 6, 0.244629, -29.0121, NULL, NULL, 0),
(8767, 0, 7, -7.48096, -28.3438, NULL, NULL, 0),
(8767, 0, 8, -14.8005, -25.0521, NULL, NULL, 0),
(8767, 0, 9, -23.6199, -17.934, NULL, NULL, 0),
(8767, 0, 10, -69.0173, -52.0677, NULL, NULL, 0),
(8767, 0, 11, 91.874, -52.8299, NULL, NULL, 0),
(8767, 0, 12, 92.2673, 54.3299, NULL, NULL, 0),
(8767, 0, 13, -69.8594, 52.5364, NULL, NULL, 0),
(8767, 0, 14, -23.2571, 17.5903, NULL, NULL, 0),
(8767, 0, 15, -15.2935, 24.6858, NULL, NULL, 0),
(8767, 0, 16, -8.73804, 27.3038, NULL, NULL, 0),
(8767, 0, 17, -1.93408, 28.9514, NULL, NULL, 0),
(8767, 0, 18, 8.04517, 28.2448, NULL, NULL, 0),
(8767, 0, 19, 14.696, 25.3229, NULL, NULL, 0),
(8767, 0, 20, 21.2031, 20.4202, NULL, NULL, 0),
(8767, 0, 21, 25.0381, 15.0746, NULL, NULL, 0),
(8767, 0, 22, 28.104, 7.40625, NULL, NULL, 0),
(8769, 0, 0, 29.4026, -0.043396, NULL, NULL, 0),
(8769, 0, 1, 28.0867, -8.22394, NULL, NULL, 0),
(8769, 0, 2, 25.0452, -15.243, NULL, NULL, 0),
(8769, 0, 3, 20.033, -20.9965, NULL, NULL, 0),
(8769, 0, 4, 14.2898, -25.4549, NULL, NULL, 0),
(8769, 0, 5, 7.86963, -28.2552, NULL, NULL, 0),
(8769, 0, 6, 0.244629, -29.0121, NULL, NULL, 0),
(8769, 0, 7, -7.48096, -28.3438, NULL, NULL, 0),
(8769, 0, 8, -14.8005, -25.0521, NULL, NULL, 0),
(8769, 0, 9, -23.6199, -17.934, NULL, NULL, 0),
(8769, 0, 10, -69.0173, -52.0677, NULL, NULL, 0),
(8769, 0, 11, 91.874, -52.8299, NULL, NULL, 0),
(8769, 0, 12, 92.2673, 54.3299, NULL, NULL, 0),
(8769, 0, 13, -69.8594, 52.5364, NULL, NULL, 0),
(8769, 0, 14, -23.2571, 17.5903, NULL, NULL, 0),
(8769, 0, 15, -15.2935, 24.6858, NULL, NULL, 0),
(8769, 0, 16, -8.73804, 27.3038, NULL, NULL, 0),
(8769, 0, 17, -1.93408, 28.9514, NULL, NULL, 0),
(8769, 0, 18, 8.04517, 28.2448, NULL, NULL, 0),
(8769, 0, 19, 14.696, 25.3229, NULL, NULL, 0),
(8769, 0, 20, 21.2031, 20.4202, NULL, NULL, 0),
(8769, 0, 21, 25.0381, 15.0746, NULL, NULL, 0),
(8769, 0, 22, 28.104, 7.40625, NULL, NULL, 0),
(8771, 0, 0, 29.4026, -0.043396, NULL, NULL, 0),
(8771, 0, 1, 28.0867, -8.22394, NULL, NULL, 0),
(8771, 0, 2, 25.0452, -15.243, NULL, NULL, 0),
(8771, 0, 3, 20.033, -20.9965, NULL, NULL, 0),
(8771, 0, 4, 14.2898, -25.4549, NULL, NULL, 0),
(8771, 0, 5, 7.86963, -28.2552, NULL, NULL, 0),
(8771, 0, 6, 0.244629, -29.0121, NULL, NULL, 0),
(8771, 0, 7, -7.48096, -28.3438, NULL, NULL, 0),
(8771, 0, 8, -14.8005, -25.0521, NULL, NULL, 0),
(8771, 0, 9, -23.6199, -17.934, NULL, NULL, 0),
(8771, 0, 10, -69.0173, -52.0677, NULL, NULL, 0),
(8771, 0, 11, 91.874, -52.8299, NULL, NULL, 0),
(8771, 0, 12, 92.2673, 54.3299, NULL, NULL, 0),
(8771, 0, 13, -69.8594, 52.5364, NULL, NULL, 0),
(8771, 0, 14, -23.2571, 17.5903, NULL, NULL, 0),
(8771, 0, 15, -15.2935, 24.6858, NULL, NULL, 0),
(8771, 0, 16, -8.73804, 27.3038, NULL, NULL, 0),
(8771, 0, 17, -1.93408, 28.9514, NULL, NULL, 0),
(8771, 0, 18, 8.04517, 28.2448, NULL, NULL, 0),
(8771, 0, 19, 14.696, 25.3229, NULL, NULL, 0),
(8771, 0, 20, 21.2031, 20.4202, NULL, NULL, 0),
(8771, 0, 21, 25.0381, 15.0746, NULL, NULL, 0),
(8771, 0, 22, 28.104, 7.40625, NULL, NULL, 0);

-- Odyn's gossip once the encounter is over: "I will fight her in your name, Odyn!" (BroadcastText 123259) casts
-- Sky Jump (231166) on the player. Menu 20502 and text 30698 are from the LegionCore world database (text row
-- sniffed on build 23420); both texts exist in the 7.3.5 client data.
DELETE FROM `npc_text` WHERE `ID` = 30698;
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`, `Probability6`, `Probability7`,
  `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`, `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(30698, 1, 0, 0, 0, 0, 0, 0, 0, 123260, 0, 0, 0, 0, 0, 0, 0, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` = 20502;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(20502, 30698, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 20502;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(20502, 0, 0, 'I will fight her in your name, Odyn!', 123259, 0, 0, 0, 0, '', 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 114263;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(114263, 20502, 0);

-- Where Sky Jump lands in Helheim. Source: LegionCore world database (spell_target_position).
DELETE FROM `spell_target_position` WHERE `ID` = 231166;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(231166, 0, 0, 1648, 3296.33, 5932.27, 446.26, 5.48697, 0);

-- The two triggers that connect the halves of Helheim. Server-side areatriggers (custom ids 1648001 / 1648002);
-- their positions and 5 yard radius are the LegionCore "eventobject" rows 725 and 724, their destinations the
-- WorldSafeLocs 5827 and 5828.
DELETE FROM `areatrigger_template` WHERE `Id` IN (1648001, 1648002) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(1648001, 1, 1, 0, 0, 0),
(1648002, 1, 1, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (1648001, 1648002) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(1648001, 1, 1648001, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, 'at_tov_helheim_target', 0),
(1648002, 1, 1648002, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, 'at_tov_helheim_exit', 0);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (1648001, 1648002);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(1648001, 1648001, 1, 1648, '14,15,16,17', 3660.36, 5553.79, -12.6257, 5.44753, 0, 0, 0, '', 'Trial of Valor - Helheim Target (to Guarm''s shore)', 0),
(1648002, 1648002, 1, 1648, '14,15,16,17', 335.96, 344.964, 30.6799, 4.21171, 0, 0, 0, '', 'Trial of Valor - Helheim Exit (back to the first shore)', 0);
