-- Shado-Pan Monastery: bind the instance, boss, event and trash scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_shadopan_monastery' WHERE `map`=959;

-- Gu Cloudstrike and the Azure Serpent
UPDATE `creature_template` SET `ScriptName`='boss_gu_cloudstrike' WHERE `entry`=56747;
UPDATE `creature_template` SET `ScriptName`='npc_azure_serpent' WHERE `entry`=56754;

-- Master Snowdrift: the gauntlet of his pupils, his mirror images and the Balls of Fire
UPDATE `creature_template` SET `ScriptName`='boss_master_snowdrift' WHERE `entry`=56541;
UPDATE `creature_template` SET `ScriptName`='npc_snowdrift_novice' WHERE `entry`=56395;
UPDATE `creature_template` SET `ScriptName`='npc_snowdrift_miniboss' WHERE `entry` IN (56472, 56473);
UPDATE `creature_template` SET `ScriptName`='npc_snowdrift_clone' WHERE `entry`=56713;
UPDATE `creature_template` SET `ScriptName`='npc_snowdrift_ball_of_fire' WHERE `entry`=59225;

-- Sha of Violence
UPDATE `creature_template` SET `ScriptName`='boss_sha_of_violence' WHERE `entry`=56719;

-- Taran Zhu and the Gripping Hatred
UPDATE `creature_template` SET `ScriptName`='boss_taran_zhu' WHERE `entry`=56884;
UPDATE `creature_template` SET `ScriptName`='npc_gripping_hatred' WHERE `entry`=59804;

-- Trash: ambushers, the two archery ranges and the hatreds of the fallen defenders
UPDATE `creature_template` SET `ScriptName`='npc_shadopan_ambusher' WHERE `entry`=59752;
UPDATE `creature_template` SET `ScriptName`='npc_shadopan_archery' WHERE `entry` IN (64549, 56767);
UPDATE `creature_template` SET `ScriptName`='npc_shadopan_hatred' WHERE `entry` IN (58803, 58807, 58810);

-- Area triggers: Gu Cloudstrike's courtyard, the ice archers' range (8271-8272) and the fire archers' range (7121-7126)
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (7656, 8271, 8272, 7121, 7126);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(7656, 'at_gu_intro'),
(8271, 'areatrigger_at_shadopan_archery'),
(8272, 'areatrigger_at_shadopan_archery'),
(7121, 'areatrigger_at_shadopan_archery'),
(7126, 'areatrigger_at_shadopan_archery');

-- Spell scripts (114927 replaces the older binding name spell_kill_guardians)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(114927, 'spell_kill_guardians'),
(114927, 'spell_gu_cloudstrike_lightning_purge'),
(107085, 'spell_taran_zhu_hate'),
(107200, 'spell_taran_zhu_meditation'),
(115010, 'spell_taran_zhu_grip_of_hate'),
(111698, 'spell_shadopan_apparitions'),
(115055, 'spell_shadopan_explosion'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(114927, 'spell_gu_cloudstrike_lightning_purge'),
(107085, 'spell_taran_zhu_hate'),
(107200, 'spell_taran_zhu_meditation'),
(115010, 'spell_taran_zhu_grip_of_hate'),
(111698, 'spell_shadopan_apparitions'),
(115055, 'spell_shadopan_explosion');
