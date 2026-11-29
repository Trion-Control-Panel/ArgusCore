-- Blackrock Caverns: bind the boss mechanics ported from the 4.3.4 encounter design (ids checked against 7.3.5 client data)

-- Corla's Twilight Zealots (summoned by Corla, not spawned by the world database)
UPDATE `creature_template` SET `ScriptName`='npc_corla_twilight_zealot' WHERE `entry`=50284;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(75272, 'spell_romogg_quake'),
(75539, 'spell_romogg_chains_of_woe'),
(75464, 'spell_romogg_chains_of_woe_teleport_dest'),
(82137, 'spell_romogg_call_for_help'),
(75676, 'spell_corla_nether_beam'),
(75697, 'spell_corla_evolution'),
(75854, 'spell_karsh_quicksilver_armor'),
(75846, 'spell_karsh_superheated_quicksilver_armor'),
(76015, 'spell_karsh_superheated_quicksilver_armor_proc'),
(76031, 'spell_beauty_magma_spit'),
(76167, 'spell_obsidius_twitchy'),
(76196, 'spell_obsidius_transformation'),
(76242, 'spell_obsidius_transformation_not_selectable'),
(76200, 'spell_obsidius_transformation_scale'),
(76164, 'spell_obsidius_shadow_of_obsidius'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(75272, 'spell_romogg_quake'),
(75539, 'spell_romogg_chains_of_woe'),
(75464, 'spell_romogg_chains_of_woe_teleport_dest'),
(82137, 'spell_romogg_call_for_help'),
(75676, 'spell_corla_nether_beam'),
(75697, 'spell_corla_evolution'),
(75854, 'spell_karsh_quicksilver_armor'),
(75846, 'spell_karsh_superheated_quicksilver_armor'),
(76015, 'spell_karsh_superheated_quicksilver_armor_proc'),
(76031, 'spell_beauty_magma_spit'),
(76167, 'spell_obsidius_twitchy'),
(76196, 'spell_obsidius_transformation'),
(76242, 'spell_obsidius_transformation_not_selectable'),
(76200, 'spell_obsidius_transformation_scale'),
(76164, 'spell_obsidius_shadow_of_obsidius');

-- Implicit targets: heroic Skullcracker (effect 1) also hits Angered Earth and the chains, Nether Beam visual and Bound Flames
-- go to the invisible stalkers, Obsidius' Transformation picks one of his shadows
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=75428;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (75677, 93499, 76196);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 2, 75428, 0, 0, 31, 0, 3, 50376, 0, 0, 'The Skullcracker - target Angered Earth'),
(13, 2, 75428, 0, 1, 31, 0, 3, 40447, 0, 0, 'The Skullcracker - target Chains of Woe'),
(13, 1, 75677, 0, 0, 31, 0, 3, 39842, 0, 0, 'Nether Beam - target Invisible Stalker'),
(13, 1, 93499, 0, 0, 31, 0, 3, 39842, 0, 0, 'Bound Flames - target Invisible Stalker'),
(13, 1, 76196, 0, 0, 31, 0, 3, 40817, 0, 0, 'Transformation - target Shadow of Obsidius');

-- Achievements: Crushing Bones and Cracking Skulls, Arrested Development, Too Hot to Handle
DELETE FROM `criteria_data` WHERE `criteria_id` IN (15943, 15944, 15947) AND `type`=11;
INSERT INTO `criteria_data` (`criteria_id`, `type`, `value1`, `value2`, `ScriptName`) VALUES
(15943, 11, 0, 0, 'achievement_crushing_bones_and_cracking_skulls'),
(15944, 11, 0, 0, 'achievement_arrested_development'),
(15947, 11, 0, 0, 'achievement_too_hot_to_handle');
