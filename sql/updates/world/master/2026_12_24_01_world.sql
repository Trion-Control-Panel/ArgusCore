-- Monk - Gift of the Ox healing sphere (spells 124503 / 124506, SPELL_EFFECT_CREATE_AREATRIGGER misc 373).
-- Neither the create properties nor the area trigger existed, so the spheres were never created and
-- at_monk_gift_of_the_ox_sphere was never bound. Values are the reference 7.3.5 data for this spell misc
-- (area trigger 3282, a sphere of radius 1, scale time 30000), moved to the current table layout.
DELETE FROM `areatrigger_template` WHERE `Id` = 3282 AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(3282, 0, 0, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` = 373 AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(373, 0, 3282, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 30000, 1, 0, 1, 1, 0, 0, 0, 0, 'at_monk_gift_of_the_ox_sphere', 0);
