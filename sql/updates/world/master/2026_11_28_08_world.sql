-- Eye of Azshara: King Deepbeard (encounter 1812).

UPDATE `creature_template` SET `ScriptName` = 'boss_king_deepbeard' WHERE `entry` = 91797;
-- The Quake stalker is a player's wild summon (193153, properties 64) that casts its damage at the stalker's
-- enemies: faction 16 (the script makes it passive and unattackable).
UPDATE `creature_template` SET `ScriptName` = 'npc_deepbeard_quake', `faction` = 16 WHERE `entry` = 97916;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_deepbeard_gaseous_bubbles', 'spell_deepbeard_ground_slam');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(193018, 'spell_deepbeard_gaseous_bubbles'),
(193093, 'spell_deepbeard_ground_slam');

-- Lines: client broadcast texts. Yells (14); the Call the Seas emote is a boss emote (41).
DELETE FROM `creature_text` WHERE `CreatureID` = 91797;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(91797, 0, 0, 'You weaklings will drown beneath these waves!', 14, 0, 100, 0, 0, 0, 0, 102315, 0, 'King Deepbeard - aggro'),
(91797, 0, 1, 'You killed my son! Your punishment is death!', 14, 0, 100, 0, 0, 0, 0, 102316, 0, 'King Deepbeard - aggro'),
(91797, 1, 0, 'Seas! Obey my command!', 14, 0, 100, 0, 0, 0, 0, 102303, 0, 'King Deepbeard - Call the Seas'),
(91797, 2, 0, 'BUURRRP', 14, 0, 100, 0, 0, 0, 0, 102304, 0, 'King Deepbeard - Gaseous Bubbles'),
(91797, 2, 1, 'How long can you hold your breath, I wonder?', 14, 0, 100, 0, 0, 0, 0, 102305, 0, 'King Deepbeard - Gaseous Bubbles'),
(91797, 2, 2, 'Pity you cannot survive without air!', 14, 0, 100, 0, 0, 0, 0, 102306, 0, 'King Deepbeard - Gaseous Bubbles'),
(91797, 3, 0, 'Before the crashing waves come the quake!', 14, 0, 100, 0, 0, 0, 0, 102307, 0, 'King Deepbeard - Quake'),
(91797, 3, 1, 'The earth trembles before the rising tide!', 14, 0, 100, 0, 0, 0, 0, 102308, 0, 'King Deepbeard - Quake'),
(91797, 4, 0, 'Justice for the son you murdered!', 14, 0, 100, 0, 0, 0, 0, 102313, 0, 'King Deepbeard - killed a player'),
(91797, 4, 1, 'Blood repays blood.', 14, 0, 100, 0, 0, 0, 0, 102314, 0, 'King Deepbeard - killed a player'),
(91797, 5, 0, 'This was as inevitable as the tides, fools.', 14, 0, 100, 0, 0, 0, 0, 102317, 0, 'King Deepbeard - wipe'),
(91797, 6, 0, 'The oceans rest... but the wind still rises against you.', 14, 0, 100, 0, 0, 0, 0, 102309, 0, 'King Deepbeard - death, Serpentrix (the winds) still alive'),
(91797, 6, 1, 'Gaaah... The winds will finish you, intruders.', 14, 0, 100, 0, 0, 0, 0, 102310, 0, 'King Deepbeard - death, Serpentrix (the winds) still alive'),
(91797, 7, 0, 'You haven''t won. She is almost here...', 14, 0, 100, 0, 0, 0, 0, 102311, 0, 'King Deepbeard - death, only the Wrath left'),
(91797, 7, 1, 'I failed... but my Queen will NOT.', 14, 0, 100, 0, 0, 0, 0, 102312, 0, 'King Deepbeard - death, only the Wrath left'),
(91797, 8, 0, '|TInterface\\Icons\\spell_frost_summonwaterelemental:20|t%s begins to cast |cFFFF0000|Hspell:193051|h[Call the Seas]|h|r!', 41, 0, 100, 0, 0, 0, 0, 99824, 0, 'King Deepbeard - Call the Seas boss emote');

-- Call the Seas finds the 35 stalkers by entry; each runs 193054 (area trigger 4968, 20 s).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 193051;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 193051, 0, 0, 31, 0, 3, 97844, 0, 0, 0, 0, '', 'Call the Seas - its stalkers');

-- Area trigger 4968: sphere, radius 4 (calibrate; the client has no shape).
DELETE FROM `areatrigger_template` WHERE `Id` = 4968 AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(4968, 0, 0, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 4968 AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(4968, 0, 4968, 0, 0, 0, 4, 4, 'at_deepbeard_call_the_seas', 0);

-- Loot: the 9 journal items (JournalEncounter 1491), one group with equal chance.
DELETE FROM `creature_loot_template` WHERE `Entry` = 91797;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(91797, 0, 134406, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Mainsail Cloak'),
(91797, 0, 134539, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Braided Silver Ring'),
(91797, 0, 134428, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Rising Ocean Legwraps'),
(91797, 0, 137369, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Giant Ornamental Pearl'),
(91797, 0, 137368, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Breastplate of Ten Lashes'),
(91797, 0, 134456, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Taut Halyard Waistband'),
(91797, 0, 137370, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Heart of the Sea'),
(91797, 0, 137371, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Tumultuous Aftershock'),
(91797, 0, 134514, 0, 0, 1, 1, 1, 1, 'King Deepbeard - Keelhauler Legplates');
UPDATE `creature_template_difficulty` SET `LootID` = 91797 WHERE `Entry` = 91797 AND `DifficultyID` = 0;
