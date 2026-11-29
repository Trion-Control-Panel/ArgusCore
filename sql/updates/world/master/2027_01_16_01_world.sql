-- Hunter spell pass, round 2: areatriggers and the Spitting Cobra (spell_hunter.cpp, pet_hunter.cpp)

-- Steel Trap (162496, misc 2392), Flare (132950, misc 510), Explosive Shot (212431, misc 7019): no create properties, so
-- SPELL_EFFECT_CREATE_AREATRIGGER created nothing. Areatrigger ids, shapes and the path of the Explosive Shot munition as
-- sniffed for 7.3.x (builds 25549 / 26365). INSERT IGNORE keeps rows that are already there.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(6966, 0, 0, 0, 0, 25549),
(3678, 0, 0, 0, 0, 25549),
(11492, 0, 0, 0, 0, 26365);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`,
    `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`,
    `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(2392, 0, 6966, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 60000, 1, 4, 3, 3, 4, 4, 0.3, 0.3, 'areatrigger_hun_steel_trap', 25549), -- 162496 Steel Trap
(510, 0, 3678, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 20000, 1, 4, 10, 10, 7, 7, 3, 3, 'areatrigger_hun_flare', 25549), -- 132950 Flare
-- the munition flies 42 yards straight ahead in 2250 ms (speed 42 / 2.25) and faces its movement direction (flag 0x8)
(7019, 0, 11492, 0, 8, 1843, 0, 0, 0, -1, 0, 0, NULL, 4000, 18.6667, 0, 5, 5, 0, 0, 0, 0, '', 26365); -- 212431 Explosive Shot

INSERT IGNORE INTO `areatrigger_create_properties_spline_point` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `X`, `Y`, `Z`) VALUES
(7019, 0, 0, 0, 0, 0),
(7019, 0, 1, 42, 0, 0);

UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_steel_trap' WHERE `Id` = 2392 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_flare' WHERE `Id` = 510 AND `IsCustom` = 0;

-- Spitting Cobra (194407 summons 104493): the guardian had no script and never cast Cobra Spit (206685)
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_hunter_spitting_cobra' WHERE `entry` = 104493 AND `ScriptName` = '';
