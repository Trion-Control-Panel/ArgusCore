-- Firelands: Ragnaros heroic phase four (Malfurion, Cenarius, Hamuul, Dreadflame, Cloudburst, Breadth of Frost, Entrapping Roots, Empower Sulfuras)

-- Script bindings
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_archdruid' WHERE `entry` IN (53872, 53875, 53876);
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_dreadflame' WHERE `entry`=54127;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_breadth_of_frost' WHERE `entry`=53953;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_entrapping_roots' WHERE `entry`=54074;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_cloudburst' WHERE `entry`=54147;

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(100594, 'spell_ragnaros_superheated'),
(100503, 'spell_ragnaros_breadth_of_frost'),
(100653, 'spell_ragnaros_entrapping_roots'),
(100628, 'spell_ragnaros_empowered_sulfuras'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(100594, 'spell_ragnaros_superheated'),
(100503, 'spell_ragnaros_breadth_of_frost'),
(100653, 'spell_ragnaros_entrapping_roots'),
(100628, 'spell_ragnaros_empowered_sulfuras');

-- Draw Out Firelord and Entrapping Roots hit Ragnaros; Breadth of Frost and Cenarius' Freeze hit the Living Meteors
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (100342, 100344, 100345, 100653, 100567, 100907) AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 100342, 0, 0, 31, 0, 3, 52409, 0, 0, 0, 0, '', 'Malfurion Stormrage - Draw Out Firelord targets Ragnaros'),
(13, 1, 100344, 0, 0, 31, 0, 3, 52409, 0, 0, 0, 0, '', 'Archdruid Hamuul Runetotem - Draw Out Firelord targets Ragnaros'),
(13, 1, 100345, 0, 0, 31, 0, 3, 52409, 0, 0, 0, 0, '', 'Cenarius - Draw Out Firelord targets Ragnaros'),
(13, 3, 100653, 0, 0, 31, 0, 3, 52409, 0, 0, 0, 0, '', 'Entrapping Roots - targets Ragnaros'),
(13, 7, 100567, 0, 0, 31, 0, 3, 53500, 0, 0, 0, 0, '', 'Breadth of Frost - freezes Living Meteors'),
(13, 1, 100907, 0, 0, 31, 0, 3, 53500, 0, 0, 0, 0, '', 'Cenarius - Freeze targets Living Meteors');

-- Texts: Ragnaros heroic lines (groups 0-5 are the normal encounter) and the archdruids
DELETE FROM `creature_text` WHERE `CreatureID`=52409 AND `GroupID` BETWEEN 6 AND 11;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(52409, 6, 0, 'Too soon...', 14, 0, 100, 0, 0, 24528, 52219, 3, 'Ragnaros - Submerge Heroic'),
(52409, 7, 0, 'Arrggh, outsiders - this is not your realm!', 14, 0, 100, 0, 0, 24527, 52220, 3, 'Ragnaros - Emerge Heroic'),
(52409, 8, 0, 'When I finish this, your pathetic mortal world will burn with my vengeance!', 14, 0, 100, 0, 0, 24526, 52221, 3, 'Ragnaros - Break Free'),
(52409, 9, 0, '|TInterface\\Icons\\inv_mace_2h_sulfuras_d_01.blp:20|t%s begins to cast |cFFFF6600|Hspell:100604|h[Empower Sulfuras]|h|r!', 41, 0, 100, 0, 0, 0, 52709, 3, 'Ragnaros - Announce Empower Sulfuras'),
(52409, 10, 0, '|TInterface\\Icons\\ability_mage_firestarter.blp:20|t%s casts |cFFFF0000|Hspell:100675|h[Dreadflame]|h|r!', 41, 0, 100, 0, 0, 0, 52849, 3, 'Ragnaros - Announce Dreadflame'),
(52409, 11, 0, 'No, noooo- This was to be my hour of triumph...', 14, 0, 100, 0, 0, 24518, 52222, 3, 'Ragnaros - Death Heroic');

DELETE FROM `creature_text` WHERE `CreatureID` IN (53872, 53875, 53876);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(53872, 0, 0, 'No, fiend. Your time is NOW.', 14, 0, 100, 0, 0, 25159, 52569, 3, 'Cenarius - Draw Out Ragnaros'),
(53872, 1, 0, 'Perhaps...', 14, 0, 100, 0, 0, 25160, 52572, 3, 'Cenarius - Outro 1'),
(53872, 2, 0, 'Ragnaros has perished.  But the primal powers he represents can never be vanquished.  Another will rise to power, someday.', 14, 0, 100, 0, 0, 25158, 52574, 3, 'Cenarius - Outro 2'),
(53872, 3, 0, 'Indeed.', 14, 0, 100, 0, 0, 25161, 52576, 3, 'Cenarius - Outro 3'),
(53875, 0, 0, 'Heroes! He is bound. Finish him!', 14, 0, 100, 0, 0, 25169, 52570, 3, 'Malfurion Stormrage - Ragnaros Bound'),
(53875, 1, 0, 'It is finished then!', 14, 0, 100, 0, 0, 25170, 52571, 3, 'Malfurion Stormrage - Outro 1'),
(53875, 2, 0, 'Heroes, the world owes you a great debt.', 14, 0, 100, 0, 0, 25171, 52573, 3, 'Malfurion Stormrage - Outro 2'),
(53876, 1, 0, 'Yes Cenarius, we must maintain a constant vigil over this realm.  But let us celebrate this day and the great victory we have earned here.', 14, 0, 100, 0, 0, 25168, 52575, 3, 'Archdruid Hamuul Runetotem - Outro');
