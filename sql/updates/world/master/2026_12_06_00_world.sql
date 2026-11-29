-- Mogu'shan Palace: bind the instance, Trial of the King, Gekkan and Xin the Weaponmaster scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_mogu_shan_palace' WHERE `map`=994;

-- Trial of the King: the three clan leaders, Mu'Shiba, Xin's image, the Whirling Dervish and the watching clans
UPDATE `creature_template` SET `ScriptName`='boss_ming_the_cunning' WHERE `entry`=61444;
UPDATE `creature_template` SET `ScriptName`='boss_kuai_the_brute' WHERE `entry`=61442;
UPDATE `creature_template` SET `ScriptName`='boss_haiyan_the_unstoppable' WHERE `entry`=61445;
UPDATE `creature_template` SET `ScriptName`='npc_mu_shiba' WHERE `entry`=61453;
UPDATE `creature_template` SET `ScriptName`='npc_xin_the_weaponmaster_trigger' WHERE `entry`=61884;
UPDATE `creature_template` SET `ScriptName`='npc_mogushan_whirling_dervish' WHERE `entry`=61626;
UPDATE `creature_template` SET `ScriptName`='npc_mogushan_trial_crowd' WHERE `entry` IN (61447, 61449, 61450);

-- Gekkan and his four guards
UPDATE `creature_template` SET `ScriptName`='boss_gekkan' WHERE `entry`=61243;
UPDATE `creature_template` SET `ScriptName`='npc_glintrok_ironhide' WHERE `entry`=61337;
UPDATE `creature_template` SET `ScriptName`='npc_glintrok_skulker' WHERE `entry`=61338;
UPDATE `creature_template` SET `ScriptName`='npc_glintrok_oracle' WHERE `entry`=61339;
UPDATE `creature_template` SET `ScriptName`='npc_glintrok_hexxer' WHERE `entry`=61340;

-- Xin the Weaponmaster and the Animated Staves
UPDATE `creature_template` SET `ScriptName`='boss_xin_the_weaponmaster' WHERE `entry`=61398;
UPDATE `creature_template` SET `ScriptName`='npc_animated_staff' WHERE `entry`=61433;

-- Stream of Blades: only the narrow line in front of a corner launcher is hit
DELETE FROM `spell_script_names` WHERE `spell_id`=119311 AND `ScriptName`='spell_xin_stream_of_blades';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(119311, 'spell_xin_stream_of_blades');
