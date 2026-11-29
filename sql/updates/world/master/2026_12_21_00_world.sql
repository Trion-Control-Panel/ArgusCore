-- Druid spell script review: bindings for fixed and newly added scripts (spell_druid.cpp).

-- Berserk (106951) is the Feral cooldown in 7.3.5 (requires Cat Form). spell_dru_berserk was the script of a later
-- Guardian Berserk: it shifted the caster into Bear Form and reset Mangle/Thrash/Growl. The script is removed.
DELETE FROM `spell_script_names` WHERE `spell_id` = 106951 AND `ScriptName` = 'spell_dru_berserk';

-- Predatory Swiftness / Soul of the Forest (Feral) finisher handler was bound to the triggered Savage Roar buff
-- (62071), which spends no combo points; the finishing move is Savage Roar (52610).
DELETE FROM `spell_script_names` WHERE `spell_id` = 62071 AND `ScriptName` = 'spell_dru_predatory_swiftness_savage_roar';
DELETE FROM `spell_script_names` WHERE `spell_id` = 52610 AND `ScriptName` = 'spell_dru_predatory_swiftness_savage_roar';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(52610, 'spell_dru_predatory_swiftness_savage_roar');

-- Starfall (191034) is driven by its areatrigger now (at_dru_starfall); the one-shot dummy script is removed.
DELETE FROM `spell_script_names` WHERE `spell_id` = 191034 AND `ScriptName` = 'spell_dru_starfall_dummy';

-- Sunfire learned through Balance Affinity (197630) has the same dummy effect as Sunfire (93402).
DELETE FROM `spell_script_names` WHERE `spell_id` = 197630 AND `ScriptName` = 'spell_dru_sunfire';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(197630, 'spell_dru_sunfire');

-- Newly added scripts.
DELETE FROM `spell_script_names` WHERE `spell_id` = 102351 AND `ScriptName` = 'spell_dru_cenarion_ward';
DELETE FROM `spell_script_names` WHERE `spell_id` = 203975 AND `ScriptName` = 'spell_dru_earthwarden_absorb';
DELETE FROM `spell_script_names` WHERE `spell_id` = 197721 AND `ScriptName` = 'spell_dru_flourish';
DELETE FROM `spell_script_names` WHERE `spell_id` = 22842 AND `ScriptName` = 'spell_dru_frenzied_regeneration';
DELETE FROM `spell_script_names` WHERE `spell_id` = 164547 AND `ScriptName` = 'spell_dru_lunar_empowerment';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (194153, 197628) AND `ScriptName` = 'spell_dru_lunar_strike';
DELETE FROM `spell_script_names` WHERE `spell_id` = 80313 AND `ScriptName` = 'spell_dru_pulverize';
DELETE FROM `spell_script_names` WHERE `spell_id` = 204053 AND `ScriptName` = 'spell_dru_rend_and_tear';
DELETE FROM `spell_script_names` WHERE `spell_id` = 164545 AND `ScriptName` = 'spell_dru_solar_empowerment';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (164812, 164815, 202347) AND `ScriptName` = 'spell_dru_stellar_empowerment';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(102351, 'spell_dru_cenarion_ward'),
(203975, 'spell_dru_earthwarden_absorb'),
(197721, 'spell_dru_flourish'),
(22842, 'spell_dru_frenzied_regeneration'),
(164547, 'spell_dru_lunar_empowerment'),
(194153, 'spell_dru_lunar_strike'),
(197628, 'spell_dru_lunar_strike'),
(80313, 'spell_dru_pulverize'),
(204053, 'spell_dru_rend_and_tear'),
(164545, 'spell_dru_solar_empowerment'),
(164812, 'spell_dru_stellar_empowerment'),
(164815, 'spell_dru_stellar_empowerment'),
(202347, 'spell_dru_stellar_empowerment');

-- Areatriggers of Starfall (191034, create properties 4756), Solar Beam (78675, 983) and Ursol's Vortex (102793, 314).
-- Rows that already exist keep their shape; only the script name is set. Shapes of missing rows are the ones of the
-- 7.3.5 reference data: Starfall cylinder radius 15 height 7, Solar Beam cylinder radius 5 height 30, Ursol's Vortex
-- sphere radius 8.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(9482, 0, 0, 0, 0, 0),
(4744, 0, 0, 0, 0, 0),
(3020, 0, 0, 0, 0, 0);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `Shape`,
    `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(4756, 0, 9482, 0, 0, 4, 15, 15, 7, 7, 2, 2, '', 0),
(983, 0, 4744, 0, 0, 4, 5, 5, 30, 30, 3, 3, '', 0),
(314, 0, 3020, 0, 0, 0, 8, 8, 0, 0, 0, 0, '', 0);

UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_dru_starfall' WHERE `Id` = 4756 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_dru_solar_beam' WHERE `Id` = 983 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_dru_ursols_vortex' WHERE `Id` = 314 AND `IsCustom` = 0;
