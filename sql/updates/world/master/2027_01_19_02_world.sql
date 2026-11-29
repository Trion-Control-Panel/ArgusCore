-- Rogue, second pass: Bag of Tricks (artifact trait 192657)
-- 192661 creates an areatrigger with spell misc 4928, which had no create properties, so nothing appeared.
-- Areatrigger 9645 and its cylinder (radius 6, height 2), lasting 3 sec, as sniffed for 7.3.5 (build 26654).
-- INSERT IGNORE keeps rows that are already there.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(9645, 0, 0, 0, 0, 26654);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`,
    `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`,
    `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(4928, 0, 9645, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 3000, 1, 4, 6, 6, 2, 2, 0.3, 0.3, 'areatrigger_rog_bag_of_tricks', 26654); -- 192661 Bag of Tricks

-- If the row was there already it keeps its data and only gets the script.
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_rog_bag_of_tricks' WHERE `Id` = 4928 AND `IsCustom` = 0 AND `ScriptName` = '';

DELETE FROM `spell_script_names` WHERE `spell_id`=192657 AND `ScriptName`='spell_rog_bag_of_tricks';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192657, 'spell_rog_bag_of_tricks');
