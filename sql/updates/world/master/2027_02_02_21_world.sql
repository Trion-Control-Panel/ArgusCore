-- Trial of Valor: script bindings of the Mythic mechanics of Odyn and Helya.

UPDATE `creature_template` SET `ScriptName` = 'npc_helarjar_mistwatcher' WHERE `entry` = 116335;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (231384, 231350, 231357);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(231384, 'spell_odyn_runic_brand_energy'),
(231350, 'spell_odyn_radiant_smite'),
(231357, 'spell_odyn_echo_of_radiance');
