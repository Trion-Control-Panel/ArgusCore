-- Temple of the Jade Serpent: bind the instance, boss, event and trash scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_temple_of_jade_serpent' WHERE `map`=960;

-- Wise Mari
UPDATE `creature_template` SET `ScriptName`='boss_wise_mari' WHERE `entry`=56448;
UPDATE `creature_template` SET `ScriptName`='npc_corrupt_living_water' WHERE `entry` IN (56511, 59873);

-- Lorewalker Stonestep: the Champion of the Five Suns and the Trial of the Yaungol
UPDATE `creature_template` SET `ScriptName`='boss_lorewalker_stonestep' WHERE `entry`=56843;
UPDATE `creature_template` SET `ScriptName`='npc_lorewalker_sun' WHERE `entry`=56915;
UPDATE `creature_template` SET `ScriptName`='npc_zao_sunseeker' WHERE `entry`=58826;
UPDATE `creature_template` SET `ScriptName`='npc_haunting_sha' WHERE `entry`=58856;
UPDATE `creature_template` SET `ScriptName`='npc_lorewalker_strife_peril' WHERE `entry` IN (59051, 59726);

-- Lorewalker Stonestep: corrupted figures of the sanctum
UPDATE `creature_template` SET `ScriptName`='npc_nodding_tiger' WHERE `entry`=59544;
UPDATE `creature_template` SET `ScriptName`='npc_golden_beetle' WHERE `entry`=59545;
UPDATE `creature_template` SET `ScriptName`='npc_jiang_xiang' WHERE `entry` IN (59547, 65317);
UPDATE `creature_template` SET `ScriptName`='npc_songbird_queen' WHERE `entry`=59553;
UPDATE `creature_template` SET `ScriptName`='npc_talking_fish' WHERE `entry`=59546;

-- Liu Flameheart, Yu'lon, Dragon Wave, Jade Fire and the courtyard trash
UPDATE `creature_template` SET `ScriptName`='boss_liu_flameheart' WHERE `entry`=56732;
UPDATE `creature_template` SET `ScriptName`='npc_yu_lon' WHERE `entry`=56762;
UPDATE `creature_template` SET `ScriptName`='npc_liu_dragon_wave' WHERE `entry`=56789;
UPDATE `creature_template` SET `ScriptName`='npc_liu_jade_fire' WHERE `entry`=56893;
UPDATE `creature_template` SET `ScriptName`='npc_minion_of_doubt' WHERE `entry`=57109;
UPDATE `creature_template` SET `ScriptName`='npc_lesser_sha' WHERE `entry` IN (58319, 59598);

-- Sha of Doubt
UPDATE `creature_template` SET `ScriptName`='boss_sha_of_doubt' WHERE `entry`=56439;
UPDATE `creature_template` SET `ScriptName`='npc_figment_of_doubt' WHERE `entry`=56792;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(106113, 'spell_sha_of_doubt_touch_of_nothingness'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(106113, 'spell_sha_of_doubt_touch_of_nothingness');

-- Implicit targets: Release Doubt (effect 1) heals only the Sha of Doubt, Lorewalkers' Alacrity buffs only players
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (106112, 122714);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 2, 106112, 0, 0, 31, 0, 3, 56439, 0, '', 0, 0, 0, '', 'Release Doubt - effect 1 heals Sha of Doubt'),
(13, 1, 122714, 0, 0, 31, 0, 4, 0, 0, '', 0, 0, 0, '', 'Lorewalkers'' Alacrity - only players');
