-- Paladin spell pass, round 2: Blessed Hammer (204019) areatrigger.
-- 204019 EFFECT_0 is SPELL_EFFECT_CREATE_AREATRIGGER with MiscValue 6006. Rows of the DestinyCore world dump:
--   spell_areatrigger    (SpellMiscId 6006, AreaTriggerId 10698, no curves, TimeToTarget 5000, TimeToTargetScale 5000, VerifiedBuild 26365)
--   areatrigger_template (Id 10698, Type 0 = sphere, Flags 0, Data0/Data1 = 3 yd, VerifiedBuild 24461)
-- That dump has no circular movement row for it, so the hammer does not spiral outward yet.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(10698, 0, 0, 0, 0, 24461);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(6006, 0, 10698, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 5000, 1, 0, 3, 3, 0, 0, 0, 0, 'areatrigger_pal_blessed_hammer', 26365);

-- If the row was there already it keeps its data and only gets the script.
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_pal_blessed_hammer' WHERE `Id` = 6006 AND `IsCustom` = 0 AND `ScriptName` = '';
