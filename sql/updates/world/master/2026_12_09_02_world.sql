-- Elwynn Forest (human starting zone, map 0)

-- Brother Paxton heals the Northshire infantry
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_brother_paxton' WHERE `entry` = 951;

-- Wanted: Hogger - Hogger surrenders and General Hammond Clay takes him into custody
DELETE FROM `smart_scripts` WHERE `entryorguid` = 448 AND `source_type` = 0;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_hogger' WHERE `entry` = 448;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_general_hammond_clay' WHERE `entry` = 65153;

DELETE FROM `creature_text` WHERE `CreatureID` IN (448, 65153, 46943);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(448, 0, 0, 'More bones to gnaw on...', 12, 0, 100, 0, 0, 0, 0, 1871, 0, 'Hogger - Aggro'),
(448, 0, 1, 'Grrrr... fresh meat!', 12, 0, 100, 0, 0, 0, 0, 1870, 0, 'Hogger - Aggro'),
(448, 1, 0, 'Yipe!  Help Hogger!', 14, 0, 100, 0, 0, 0, 0, 46936, 0, 'Hogger - Summon Minions'),
(448, 2, 0, 'No hurt Hogger!', 14, 0, 100, 0, 0, 0, 0, 47000, 0, 'Hogger - Surrender'),
(448, 3, 0, 'Hogger is stunned!', 14, 0, 100, 0, 0, 0, 0, 46940, 0, 'Hogger - Upset Stomach'),
(448, 4, 0, 'Hogger is eating!  Stop him!', 14, 0, 100, 0, 0, 0, 0, 46939, 0, 'Hogger - Eating'),
(448, 5, 0, 'Grrr...', 12, 0, 100, 0, 0, 0, 0, 46937, 0, 'Hogger - Custody scene'),
(448, 6, 0, 'Nooooo...', 12, 0, 100, 0, 0, 0, 0, 46938, 0, 'Hogger - Custody scene'),
(65153, 0, 0, 'Hold your blade, adventurer!', 14, 0, 100, 0, 0, 0, 0, 47004, 0, 'General Hammond Clay - Arrival'),
(65153, 1, 0, 'This beast leads the Riverpaw gnoll gang and may be the key to ending gnoll aggression in Elwynn.', 12, 0, 100, 0, 0, 0, 0, 47007, 0, 'General Hammond Clay - Custody scene'),
(65153, 2, 0, 'We''re taking him into custody in the name of King Varian Wrynn.', 12, 0, 100, 0, 0, 0, 0, 47008, 0, 'General Hammond Clay - Custody scene'),
(65153, 3, 0, 'Take us to the Stockades, Andromath.', 12, 0, 100, 0, 0, 0, 0, 47009, 0, 'General Hammond Clay - Custody scene'),
(46943, 0, 0, 'General Hammond Clay!', 12, 0, 100, 0, 0, 0, 0, 47005, 0, 'Ragamuffin - Custody scene'),
(46943, 1, 0, 'Wow!', 12, 0, 100, 0, 0, 0, 0, 47006, 0, 'Ragamuffin - Custody scene');
