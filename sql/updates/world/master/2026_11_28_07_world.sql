-- Eye of Azshara: Lady Hatecoil (encounter 1811).

UPDATE `creature_template` SET `ScriptName` = 'boss_lady_hatecoil' WHERE `entry` = 91789;
UPDATE `creature_template` SET `ScriptName` = 'npc_hatecoil_saltsea_globule' WHERE `entry` = 98293;
-- Monsoon casts its knockback at players: faction 16 (the script makes it unattackable and passive).
UPDATE `creature_template` SET `ScriptName` = 'npc_hatecoil_monsoon', `faction` = 16 WHERE `entry` = 99852;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hatecoil_static_nova', 'spell_hatecoil_excess_lightning',
 'spell_hatecoil_beckon_storm', 'spell_hatecoil_curse_selector', 'spell_hatecoil_curse_of_the_witch', 'spell_hatecoil_monsoon_selector');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(193597, 'spell_hatecoil_static_nova'),
(193625, 'spell_hatecoil_excess_lightning'),
(193682, 'spell_hatecoil_beckon_storm'),
(193712, 'spell_hatecoil_curse_selector'),
(193716, 'spell_hatecoil_curse_selector'),
(193717, 'spell_hatecoil_curse_selector'),
(193698, 'spell_hatecoil_curse_of_the_witch'),
(196634, 'spell_hatecoil_monsoon_selector');

-- Lines: client broadcast texts; her lines are in the female columns (Text1, SoundKitID2).
DELETE FROM `creature_text` WHERE `CreatureID` = 91789;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(91789, 0, 0, 'Continue the ritual! I will handle these fools!', 14, 0, 100, 0, 0, 0, 0, 100227, 0, 'Lady Hatecoil - aggro'),
(91789, 1, 0, 'There is no escape!', 14, 0, 100, 0, 0, 0, 0, 100236, 0, 'Lady Hatecoil - Static Nova'),
(91789, 2, 0, 'Fry, landwalkers!', 14, 0, 100, 0, 0, 0, 0, 100235, 0, 'Lady Hatecoil - Focused Lightning'),
(91789, 3, 0, 'A storm is gathering...', 14, 0, 100, 0, 0, 0, 0, 100245, 0, 'Lady Hatecoil - Beckon Storm'),
(91789, 3, 1, 'The waters rise...', 14, 0, 100, 0, 0, 0, 0, 100237, 0, 'Lady Hatecoil - Beckon Storm'),
(91789, 4, 0, 'Just you wait...', 14, 0, 100, 0, 0, 0, 0, 100244, 0, 'Lady Hatecoil - Curse of the Witch'),
(91789, 5, 0, 'Can you feel the winds? They come for you...', 14, 0, 100, 0, 0, 0, 0, 100228, 0, 'Lady Hatecoil - Monsoon'),
(91789, 6, 0, 'Too much to handle?', 14, 0, 100, 0, 0, 0, 0, 100230, 0, 'Lady Hatecoil - killed a player'),
(91789, 6, 1, 'Pitiful.', 14, 0, 100, 0, 0, 0, 0, 100231, 0, 'Lady Hatecoil - killed a player'),
(91789, 7, 0, 'The Hatecoil prove superior!', 14, 0, 100, 0, 0, 0, 0, 100463, 0, 'Lady Hatecoil - wipe'),
(91789, 8, 0, 'You are too late! The Wrath of Azshara has arrived!', 14, 0, 100, 0, 0, 0, 0, 100458, 0, 'Lady Hatecoil - death');

-- Entry-area targets. Excess Lightning: 193624 hurts players beside the struck player; 193625 finds Sand
-- Dunes. The curse's release: 193700 knocks players back, 193720 kills Saltsea Globules.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (193624, 193625, 193700, 193720);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 193624, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Excess Lightning - players'),
(13, 1, 193625, 0, 0, 31, 0, 3, 97853, 0, 0, 0, 0, '', 'Excess Lightning - Sand Dunes'),
(13, 1, 193700, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Curse of the Witch release - players'),
(13, 1, 193720, 0, 0, 31, 0, 3, 98293, 0, 0, 0, 0, '', 'Curse of the Witch release - Saltsea Globules');

-- Loot: the 12 journal items (JournalEncounter 1490), one group with equal chance.
DELETE FROM `creature_loot_template` WHERE `Entry` = 91789;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(91789, 0, 134525, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Seal of the Nazjatar Empire'),
(91789, 0, 137367, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Stormsinger Fulmination Charge'),
(91789, 0, 137364, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Crashing Oceantide Mantle'),
(91789, 0, 134238, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Brinewashed Leather Pants'),
(91789, 0, 134230, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Coralplate Wristguard'),
(91789, 0, 137365, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Condensed Saltsea Globule'),
(91789, 0, 134253, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Sea Stalker''s Gloves'),
(91789, 0, 134263, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Seawitch Robes'),
(91789, 0, 134471, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Helm of Endless Dunes'),
(91789, 0, 134433, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Cord of the Sea-Caller'),
(91789, 0, 134505, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Horizon Line Warboots'),
(91789, 0, 137366, 0, 0, 1, 1, 1, 1, 'Lady Hatecoil - Gift of the Ocean Empress');
UPDATE `creature_template_difficulty` SET `LootID` = 91789 WHERE `Entry` = 91789 AND `DifficultyID` = 0;
