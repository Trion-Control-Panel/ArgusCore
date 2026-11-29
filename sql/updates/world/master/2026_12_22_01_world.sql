-- Hunter spell pass: trap areatriggers (spell_hunter.cpp)

-- Freezing Trap (187651): the create properties (4424) are there but had no script, so the trap never fired
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_freezing_trap' WHERE `Id` = 4424 AND `IsCustom` = 0;

-- Explosive Trap (13813, misc 1613), Caltrops (194278, misc 5084), Binding Shot (109248, misc 1524): no create properties,
-- so SPELL_EFFECT_CREATE_AREATRIGGER created nothing. Areatrigger ids and cylinder shapes as sniffed for 7.3.5
-- (builds 26365 / 26654). INSERT IGNORE keeps rows that are already there.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(6094, 0, 0, 0, 0, 26365),
(9805, 0, 0, 0, 0, 26365),
(5972, 0, 0, 0, 0, 26654);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`,
    `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`,
    `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(1613, 0, 6094, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 60000, 1, 4, 3, 3, 4, 4, 1, 1, 'areatrigger_hun_explosive_trap', 26365), -- 13813 Explosive Trap
(5084, 0, 9805, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 15000, 1, 4, 6, 6, 10, 10, 5, 5, 'areatrigger_hun_caltrops', 26365), -- 194278 Caltrops
(1524, 0, 5972, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 10000, 1, 4, 5, 5, 2, 2, 0.3, 0.3, 'areatrigger_hun_binding_shot', 26654); -- 109248 Binding Shot

UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_explosive_trap' WHERE `Id` = 1613 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_caltrops' WHERE `Id` = 5084 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_hun_binding_shot' WHERE `Id` = 1524 AND `IsCustom` = 0;
