-- Echo Isles (Darkspear troll starting zone, map 1)

-- An Ancient Enemy: Vol'jin leads the attack on Zar'jira at Spitescale Cove
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_voljin_spitescale_cove' WHERE `entry` = 38225;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_zarjira' WHERE `entry` = 38306;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_manifestation_of_the_sea_witch' WHERE `entry` = 38302;

DELETE FROM `creature_text` WHERE `CreatureID` IN (38306, 38437);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(38306, 0, 0, 'Leave the fire alone, pesky trolls! Just give up and die.', 12, 0, 100, 0, 0, 0, 0, 38819, 0, 'Zar''jira - Fight start'),
(38306, 1, 0, 'No! I will make your death slow and painful, little trolls.', 12, 0, 100, 0, 0, 0, 0, 38820, 0, 'Zar''jira - 50% health'),
(38437, 0, 0, 'Take care of her spirits! We be handlin'' Zar''jira.', 14, 0, 100, 0, 0, 0, 0, 38826, 0, 'Vanira - Fight start');
