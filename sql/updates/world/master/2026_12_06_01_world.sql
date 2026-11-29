-- Gate of the Setting Sun: bind the instance, the four bosses, their adds and the wall walk scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_gate_setting_sun' WHERE `map`=962;

-- Wall walk: defenders, bombardiers, the first gate and the elevator up to Ga'dok
UPDATE `creature_template` SET `ScriptName`='npc_serpent_spine_defender' WHERE `entry` IN (56889, 58146, 60502, 65111, 65337);
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_bombardier' WHERE `entry`=56706;
UPDATE `gameobject_template` SET `ScriptName`='go_gss_elevator_lever' WHERE `entry`=211284;
DELETE FROM `areatrigger_scripts` WHERE `entry`=8359;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(8359, 'at_gss_first_door');

-- Saboteur Kip'tilak and the blast waves of his munitions
UPDATE `creature_template` SET `ScriptName`='boss_saboteur_kiptilak' WHERE `entry`=56906;
UPDATE `creature_template` SET `ScriptName`='npc_munition_explosion_bunny' WHERE `entry` IN (56911, 56918, 56919, 56920, 59205, 59206, 59207, 59208);

-- Striker Ga'dok, the circling Krik'thik and the flak cannons
UPDATE `creature_template` SET `ScriptName`='boss_striker_gadok' WHERE `entry`=56589;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_striker' WHERE `entry`=59778;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_disruptor' WHERE `entry`=59794;
UPDATE `creature_template` SET `ScriptName`='npc_flak_cannon' WHERE `entry`=60415;

-- Commander Ri'mok, the add generators on the wall and the viscous fluid
UPDATE `creature_template` SET `ScriptName`='boss_commander_rimok' WHERE `entry`=56636;
UPDATE `creature_template` SET `ScriptName`='npc_add_generator' WHERE `entry`=59834;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_swarmer' WHERE `entry`=59835;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_saboteur' WHERE `entry`=60447;
UPDATE `creature_template` SET `ScriptName`='npc_viscous_fluid' WHERE `entry`=56883;

-- Raigonn, his weak spot, the courtyard adds and the two kinds of artillery
UPDATE `creature_template` SET `ScriptName`='boss_raigonn' WHERE `entry`=56877;
UPDATE `creature_template` SET `ScriptName`='npc_raigonn_weak_spot' WHERE `entry`=56895;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_protectorate' WHERE `entry`=56929;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_engulfer' WHERE `entry`=56912;
UPDATE `creature_template` SET `ScriptName`='npc_krikthik_swarm_bringer' WHERE `entry`=56930;
UPDATE `creature_template` SET `ScriptName`='npc_gss_artillery' WHERE `entry`=59819;
UPDATE `creature_template` SET `ScriptName`='npc_gss_artillery_to_wall' WHERE `entry`=66904;

-- Spell scripts; the old Ri'mok saboteur bombard binding and the old Prey Time name are replaced.
-- 120202 also drives the Bombard of the Sik'thik Amberwing in the Siege of Niuzao Temple.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (106933, 107268, 107343, 120202, 120552, 120559) AND `ScriptName` IN
('spell_prey_time', 'spell_gadok_prey_time', 'spell_kiptilak_sabotage', 'spell_gadok_strafing', 'spell_kiptilak_munitions_explosion',
'spell_rimok_saboteur_bombard', 'spell_mantid_bombard', 'spell_amberwing_bombard_vojak');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(106933, 'spell_gadok_prey_time'),
(107268, 'spell_kiptilak_sabotage'),
(107343, 'spell_gadok_strafing'),
(120202, 'spell_mantid_bombard'),
(120552, 'spell_kiptilak_munitions_explosion');

-- Spell clicks of the two kinds of artillery and of the flak cannons (values of the 7.3.5 reference dumps)
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`, `spell_id`) IN ((59819, 46598), (66904, 46598), (60415, 116554));
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(59819, 46598, 0, 0),
(66904, 46598, 1, 0),
(60415, 116554, 0, 0);
