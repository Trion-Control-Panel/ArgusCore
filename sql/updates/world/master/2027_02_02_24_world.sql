-- The Emerald Nightmare: Ursoc - script bindings, texts and the miasma areatrigger of his Nightmare Images.

UPDATE `creature_template` SET `ScriptName` = 'boss_ursoc' WHERE `entry` = 100497;
UPDATE `creature_template` SET `ScriptName` = 'npc_ursoc_nightmare_image' WHERE `entry` = 100576;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (197942, 199237, 198109, 197969);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(197942, 'spell_ursoc_rend_flesh'),
(199237, 'spell_ursoc_trampling_slam'),
(198109, 'spell_ursoc_barreling_impact'),
(197969, 'spell_ursoc_roaring_cacophony');

-- Texts and sounds: 7.3.5 client data (BroadcastText); which line belongs to which moment: LegionCore creature_text.
DELETE FROM `creature_text` WHERE `CreatureID` = 100497;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(100497, 0, 0, 'You should have fled! Now I''ll feed your bones to the storm crows!', 14, 0, 100, 0, 0, 58379, 0, 106101, 0, 'Ursoc - Aggro'),
(100497, 1, 0, '|TInterface\\Icons\\spell_druid_bearhug:20|t%s targets |cFFFF0000$n|r with an intense |cFFFF0000|Hspell:198006|h[Focused Gaze]|h|r!', 41, 0, 100, 0, 0, 0, 0, 106100, 0, 'Ursoc - Focused Gaze warning'),
(100497, 2, 0, 'STAMP AND TRAMPLE! CRUSH AND CRUMPLE!', 14, 0, 100, 0, 0, 58386, 0, 106106, 0, 'Ursoc - Focused Gaze'),
(100497, 2, 1, 'I WILL FLATTEN YOU LIKE SAPLINGS!', 14, 0, 100, 0, 0, 58385, 0, 108500, 0, 'Ursoc - Focused Gaze'),
(100497, 3, 0, 'THE NIGHTMARE GROWS! THE NIGHTMARE DEVOURS!', 14, 0, 100, 0, 0, 58387, 0, 106107, 0, 'Ursoc - Roaring Cacophony'),
(100497, 3, 1, 'THE WILDS TREMBLE BEFORE MY FURY!', 14, 0, 100, 0, 0, 58390, 0, 108501, 0, 'Ursoc - Roaring Cacophony'),
(100497, 3, 2, 'By the will of the Nightmare Lord!', 14, 0, 100, 0, 0, 58382, 0, 106104, 0, 'Ursoc - Roaring Cacophony'),
(100497, 3, 3, 'RRAAAUUUGHHHH!', 14, 0, 100, 0, 0, 58388, 0, 108502, 0, 'Ursoc - Roaring Cacophony'),
(100497, 4, 0, 'The Nightmare''s veil is lifted... I return at last... to the long slumber.', 14, 0, 100, 0, 0, 58383, 0, 106102, 0, 'Ursoc - Death'),
(100497, 4, 1, 'You are free of this place... how I envy you!', 14, 0, 100, 0, 0, 58381, 0, 106103, 0, 'Ursoc - Death'),
(100497, 5, 0, '|TInterface\\Icons\\ability_deathwing_assualtaspects:20|t%s goes into a crazed |cFFFF0000|Hspell:198388|h[Blood Frenzy]|h|r!', 41, 0, 100, 0, 0, 0, 0, 106113, 0, 'Ursoc - Blood Frenzy'),
(100497, 6, 0, 'Should have fled. SHOULD HAVE LISTENED!', 14, 0, 100, 0, 0, 58389, 0, 106105, 0, 'Ursoc - Killed a player');

-- Miasma around a Nightmare Image (spell 197960): sphere of 20 yards attached to the image.
-- Source: LegionCore world database (areatrigger_template 6134 -> 10813).
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 6134 AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(6134, 0, 10813, 0, 4, 0, 0, 0, 0, -1, 0, 11, NULL, 0, 1, 0, 20, 20, 0, 0, 0, 0, 'at_ursoc_miasma', 0);
