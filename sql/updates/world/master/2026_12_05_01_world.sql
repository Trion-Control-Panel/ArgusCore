-- Stormstout Brewery: bind the instance, boss, event and trash scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_stormstout_brewery' WHERE `map`=961;

-- Ook-Ook, the Hozen Hollerers and their Rolling Barrels
UPDATE `creature_template` SET `ScriptName`='boss_ook_ook' WHERE `entry`=56637;
UPDATE `creature_template` SET `ScriptName`='npc_sb_hozen_hollerer' WHERE `entry`=56783;
UPDATE `creature_template` SET `ScriptName`='npc_sb_rolling_barrel' WHERE `entry`=56682;

-- Hozen Party: partygoers, entertainers and Habanero Brews
UPDATE `creature_template` SET `ScriptName`='npc_sb_hozen_party_animal' WHERE `entry` IN (57097, 56927, 59684);
UPDATE `creature_template` SET `ScriptName`='npc_sb_aqua_dancer' WHERE `entry`=56865;
UPDATE `creature_template` SET `ScriptName`='npc_sb_fiery_trickster' WHERE `entry`=56867;
UPDATE `creature_template` SET `ScriptName`='npc_sb_habanero_brew' WHERE `entry`=56731;

-- Hoptallus, his carrot, the Boppers and their hammers, Nibbler
UPDATE `creature_template` SET `ScriptName`='boss_hoptallus' WHERE `entry`=56717;
UPDATE `creature_template` SET `ScriptName`='npc_sb_tracking_carrot' WHERE `entry`=59018;
UPDATE `creature_template` SET `ScriptName`='npc_sb_bopper' WHERE `entry` IN (59426, 59551);
UPDATE `creature_template` SET `ScriptName`='npc_sb_big_ol_hammer' WHERE `entry`=59539;
UPDATE `creature_template` SET `ScriptName`='npc_sb_nibbler' WHERE `entry`=65392;

-- Uncle Gao, Yan-Zhu the Uncasked, Bubble Shields and Fizzy Bubbles
UPDATE `creature_template` SET `ScriptName`='npc_sb_uncle_gao' WHERE `entry`=59074;
UPDATE `creature_template` SET `ScriptName`='boss_yan_zhu' WHERE `entry`=59479;
UPDATE `creature_template` SET `ScriptName`='npc_sb_bubble_shield' WHERE `entry`=65522;
UPDATE `creature_template` SET `ScriptName`='npc_sb_fizzy_bubble' WHERE `entry`=59799;

-- Spell scripts (the old 106787 binding pointed at a script that does not exist; the chain is handled by the brew and 107205)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(106787, 'spell_stormstout_brewery_habanero_beer'),
(107205, 'spell_sb_spicy_explosion'),
(111666, 'spell_hoptallus_smash'),
(106851, 'spell_yan_zhu_blackout_brew'),
(114386, 'spell_yan_zhu_carbonation'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(107205, 'spell_sb_spicy_explosion'),
(111666, 'spell_hoptallus_smash'),
(106851, 'spell_yan_zhu_blackout_brew'),
(114386, 'spell_yan_zhu_carbonation');

-- Spell clicks: a Fizzy Bubble gives its clicker Fizzy Bubbles, a Habanero Brew casts Spicy Explosion on itself
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`, `spell_id`) IN ((59799, 114459), (56731, 107205));
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(59799, 114459, 3, 0),
(56731, 107205, 0, 0);

-- Implicit targets of the area-entry, nearby-entry and cone-entry effects
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (107351, 106784, 106648, 112944, 112945, 112993);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 7, 107351, 0, 0, 31, 0, 3, 56637, 0, '', 0, 0, 0, '', 'Brew Explosion (barrel) - only Ook-Ook'),
(13, 3, 106784, 0, 0, 31, 0, 3, 56637, 0, '', 0, 0, 0, '', 'Brew Explosion (barrel) - only Ook-Ook'),
(13, 7, 106648, 0, 0, 31, 0, 4, 0, 0, '', 0, 0, 0, '', 'Brew Explosion (barrel) - only players'),
(13, 1, 112944, 0, 0, 31, 0, 3, 59018, 0, '', 0, 0, 0, '', 'Carrot Breath - channel on the Tracking Carrot'),
(13, 7, 112945, 0, 0, 31, 0, 4, 0, 0, '', 0, 0, 0, '', 'Carrot Breath - only players'),
(13, 1, 112993, 0, 0, 31, 0, 4, 0, 0, '', 0, 0, 0, '', 'Furlwind - only players');
