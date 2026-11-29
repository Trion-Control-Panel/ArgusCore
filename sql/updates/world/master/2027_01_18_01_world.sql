-- Monk, second spell pass: area triggers and guardian scripts.

-- Area triggers created by Monk spells (SPELL_EFFECT_CREATE_AREATRIGGER misc value -> area trigger), all spheres.
-- Values are the reference 7.3.5 data for each spell misc, moved to the current table layout:
--   718 -> 3983  Ring of Peace (116844), radius 8
--   383 -> 3319  Afterlife Healing Sphere (117032), radius 3
--  2442 -> 7020  Afterlife Chi Sphere (163271), radius 3, scale time 120000
--  7240 -> 11692 Gift of the Ox, Greater Healing Sphere of Overflow (214418 / 214420), radius 1, scale time 30000
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(3983, 0, 0, 0, 0, 26365),
(3319, 0, 0, 0, 0, 26822),
(7020, 0, 0, 0, 0, 26822),
(11692, 0, 0, 0, 0, 26365);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(718, 0, 3983, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 8, 8, 0, 0, 0, 0, 'at_monk_ring_of_peace', 26365),
(383, 0, 3319, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 3, 3, 0, 0, 0, 0, 'at_monk_afterlife_sphere', 26822),
(2442, 0, 7020, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 120000, 1, 0, 3, 3, 0, 0, 0, 0, 'at_monk_afterlife_sphere', 26822),
(7240, 0, 11692, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 30000, 1, 0, 1, 1, 0, 0, 0, 0, 'at_monk_gift_of_the_ox_sphere', 26365);

-- Rows that already existed keep their data and only get the script (INSERT IGNORE leaves them untouched).
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_monk_ring_of_peace' WHERE `Id` = 718 AND `IsCustom` = 0 AND `ScriptName` = '';
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_monk_afterlife_sphere' WHERE `Id` IN (383, 2442) AND `IsCustom` = 0 AND `ScriptName` = '';
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_monk_gift_of_the_ox_sphere' WHERE `Id` = 7240 AND `IsCustom` = 0 AND `ScriptName` = '';

-- Guardians (pet_monk.cpp): Xuen fires Tiger Lightning, Niuzao taunts and Stomps, the Black Ox Statue pulses threat.
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_monk_xuen' WHERE `entry` = 63508;
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_monk_niuzao' WHERE `entry` = 73967;
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_monk_black_ox_statue' WHERE `entry` = 61146;
