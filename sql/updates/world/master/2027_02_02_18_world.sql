-- Trial of Valor: script bindings, tentacle summon group and pool areatriggers of the Helya encounter.

UPDATE `creature_template` SET `ScriptName` = 'boss_helya_tov' WHERE `entry` = 114537;
UPDATE `creature_template` SET `ScriptName` = 'npc_orb_of_corruption' WHERE `entry` = 114523;
UPDATE `creature_template` SET `ScriptName` = 'npc_orb_of_corrosion' WHERE `entry` = 114566;
UPDATE `creature_template` SET `ScriptName` = 'npc_bilewater_slime' WHERE `entry` = 114553;
UPDATE `creature_template` SET `ScriptName` = 'npc_striking_tentacle' WHERE `entry` = 114881;
UPDATE `creature_template` SET `ScriptName` = 'npc_gripping_tentacle' WHERE `entry` = 114900;
UPDATE `creature_template` SET `ScriptName` = 'npc_grimelord' WHERE `entry` = 114709;
UPDATE `creature_template` SET `ScriptName` = 'npc_night_watch_mariner' WHERE `entry` = 114809;
UPDATE `creature_template` SET `ScriptName` = 'npc_decaying_minion' WHERE `entry` = 114568;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (228054, 228730, 232449, 232452, 228838, 228633);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(228054, 'spell_helya_taint_of_the_sea'),
(228730, 'spell_helya_tentacle_strike'),
(232449, 'spell_helya_corrupted_axion'),
(232452, 'spell_helya_corrupted_axion_raid'),
(228838, 'spell_helya_fetid_rot_selector'),
(228633, 'spell_helya_give_no_quarter_selector');

-- Gripping Tentacles of stage 2. Source: LegionCore (uWoW 7.3.5) creature_summon_groups, group 3 of Helya;
-- the nine 114900 points are the same as in the DestinyCore script. 114901 / 114905 are the parts of the
-- same tentacles that are not attackable. Summon type 6: despawn 5 seconds after death.
DELETE FROM `creature_summon_groups` WHERE `summonerId` = 114537 AND `summonerType` = 0 AND `groupId` = 3;
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(114537, 0, 3, 114900, 543.917, 676.76, 2.9607, 4.20624, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 487.924, 701.253, 25.0983, 3.19395, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 482.585, 606.337, 2.87736, 1.43117, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 501.754, 601.943, 2.87736, 1.43117, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 556.79, 674.844, 18.2333, 5.20108, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 579.972, 667.925, 21.1616, 3.21141, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 468.806, 616.033, 2.87736, 2.40855, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 500.231, 698.972, 2.87736, 4.18879, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114900, 473.892, 721.271, 22.4441, 4.4855, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle'),
(114537, 0, 3, 114901, 556.79, 674.844, 18.3167, 5.20108, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114901, 468.806, 616.033, 2.9607, 2.40855, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114901, 500.231, 698.972, 2.9607, 4.18879, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114901, 473.892, 721.271, 22.5274, 4.4855, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114905, 482.585, 606.337, 2.9607, 1.43117, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114905, 543.917, 676.76, 2.9607, 4.20624, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114905, 501.754, 601.943, 2.9607, 1.43117, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114905, 487.924, 701.253, 25.1816, 3.19395, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)'),
(114537, 0, 3, 114905, 579.972, 667.925, 21.2449, 3.21141, 6, 5000, 'Helya - Stage 2 - Gripping Tentacle (part)');

-- Pool areatriggers. Source: the LegionCore and DestinyCore world databases (DestinyCore marks its rows as
-- sniffed on build 26365). Not sniffed by this project.
--   8823 Bilewater Liquefaction pool (spell 227992): sphere that shrinks from 5 to 1 yard over 3 minutes
--   8835 Decay (spell 228121):                       sphere, radius 8
-- (the areatrigger_template rows 12892 and 12904 already exist)
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (8823, 8835) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(8823, 0, 12892, 0, 2, 0, 0, 0, 0, -1, 0, 105, NULL, 180000, 1, 0, 5, 1, 0, 0, 0, 0, 'at_helya_bilewater_pool', 0),
(8835, 0, 12904, 0, 0, 0, 0, 0, 0, -1, 0, 87, NULL, 0, 1, 0, 8, 8, 0, 0, 0, 0, 'at_helya_decay_pool', 0);
