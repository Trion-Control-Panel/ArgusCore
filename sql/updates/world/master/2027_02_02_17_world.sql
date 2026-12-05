-- Trial of Valor: script bindings and areatriggers of the Odyn encounter.

UPDATE `creature_template` SET `ScriptName` = 'boss_odyn_tov' WHERE `entry` = 114263;
UPDATE `creature_template` SET `ScriptName` = 'npc_hymdall_tov' WHERE `entry` = 114361;
UPDATE `creature_template` SET `ScriptName` = 'npc_hyrja_tov' WHERE `entry` = 114360;
UPDATE `creature_template` SET `ScriptName` = 'npc_valarjar_runebearer_tov' WHERE `entry` = 114996;
UPDATE `creature_template` SET `ScriptName` = 'npc_spear_of_light_tov' WHERE `entry` = 114467;
UPDATE `creature_template` SET `ScriptName` = 'npc_dancing_blade_tov' WHERE `entry` = 114560;
UPDATE `creature_template` SET `ScriptName` = 'npc_raging_tempest_tov' WHERE `entry` = 114485;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (227503, 227629, 229254, 227808, 228030, 228874, 228012, 228029);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(227503, 'spell_odyn_draw_power'),
(227629, 'spell_odyn_unerring_blast'),
(229254, 'spell_odyn_arcing_storm'),
(227808, 'spell_tov_players_only'),        -- Storm of Justice
(228030, 'spell_tov_players_only'),        -- Expel Light
(228874, 'spell_tov_other_players_only'),  -- Horn of Valor (resonance)
(228012, 'spell_hymdall_horn_of_valor'),
(228029, 'spell_hyrja_expel_light');

-- Areatrigger shapes: taken from the DestinyCore 7.3.5 world database (spell_areatrigger and
-- areatrigger_template rows marked there as sniffed on build 26365). Not sniffed by this project.
--   8810 Glowing Fragment (spell 227782): cylinder, radius 1, height 5
--   8825 Dancing Blade (spell 228006):    sphere, radius 6, attached to the blade
--   8813 Raging Tempest (spell 227804):   cylinder, radius 2, height 6, attached to the tempest
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (8810, 8825, 8813) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(8810, 0, 12879, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 4, 1, 1, 5, 5, 2.5, 2.5, 'at_odyn_glowing_fragment', 0),
(8825, 0, 12893, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 6, 6, 0, 0, 0, 0, 'at_hymdall_dancing_blade', 0),
(8813, 0, 12882, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 4, 2, 2, 6, 6, 0.3, 0.3, 'at_odyn_raging_tempest', 0);
