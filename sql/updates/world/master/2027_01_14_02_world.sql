-- Demon Hunter - Fury of the Illidari (201467, SPELL_EFFECT_CREATE_AREATRIGGER misc 5758).
-- Values are the 7.3.5 reference data for this spell misc (area trigger 10470: cylinder, radius 6, height 4,
-- z offset 0.3; move curve 1700, scale time 2848; VerifiedBuild 26365), moved to the current table layout.
-- INSERT IGNORE: rows that already exist are kept, only the script name is set.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(10470, 0, 0, 0, 0, 26365);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(5758, 0, 10470, 0, 0, 1700, 0, 0, 0, -1, 0, 0, NULL, 2848, 1, 4, 6, 6, 4, 4, 0.3, 0.3, 'areatrigger_dh_fury_of_the_illidari', 26365);

UPDATE `areatrigger_create_properties` SET `ScriptName`='areatrigger_dh_fury_of_the_illidari' WHERE `Id`=5758 AND `IsCustom`=0;
