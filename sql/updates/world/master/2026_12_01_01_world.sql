-- Throne of the Tides: bind the boss, add and spell scripts of the four encounters

-- Instance script
UPDATE `instance_template` SET `script`='instance_throne_of_the_tides' WHERE `map`=643;

-- Lady Naz'jar and the adds of her two water phases
UPDATE `creature_template` SET `ScriptName`='boss_lady_nazjar' WHERE `entry`=40586;
UPDATE `creature_template` SET `ScriptName`='npc_nazjar_honor_guard' WHERE `entry`=40633;
UPDATE `creature_template` SET `ScriptName`='npc_nazjar_tempest_witch' WHERE `entry`=44404;

-- Commander Ulthok
UPDATE `creature_template` SET `ScriptName`='boss_commander_ulthok' WHERE `entry`=40765;

-- Erunak Stonespeaker and Mindbender Ghur'sha; the Mind Fog cloud is set up by Ghur'sha's script
UPDATE `creature_template` SET `ScriptName`='boss_erunak_stonespeaker' WHERE `entry`=40825;
UPDATE `creature_template` SET `ScriptName`='boss_mindbender_ghursha' WHERE `entry`=40788;
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=40861 AND `ScriptName`='npc_ghursha_mind_fog';

-- Ozumat: Neptulon runs the event; Deep Murloc Invader and Blight Beast share the invader entrance script
UPDATE `creature_template` SET `ScriptName`='npc_ozumat_neptulon' WHERE `entry`=40792;
UPDATE `creature_template` SET `ScriptName`='boss_ozumat' WHERE `entry`=44566;
UPDATE `creature_template` SET `ScriptName`='npc_ozumat_invader' WHERE `entry` IN (44658, 44841);
UPDATE `creature_template` SET `ScriptName`='npc_ozumat_vicious_mindlasher' WHERE `entry`=44715;
UPDATE `creature_template` SET `ScriptName`='npc_ozumat_unyielding_behemoth' WHERE `entry`=44648;

-- Spell scripts (the first two pairs are bindings to scripts that do not exist in this core or sit on the wrong spell)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(76047, 'spell_ulthok_dark_fissure'),
(76207, 'spell_mindbender_enslave'),
(90484, 'spell_nazjar_waterspout'),
(90444, 'spell_nazjar_waterspout_targeting'),
(91371, 'spell_ulthok_dark_fissure'),
(83518, 'spell_ozumat_blight_of_ozumat'),
(76953, 'spell_ozumat_purify'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(90484, 'spell_nazjar_waterspout'),
(90444, 'spell_nazjar_waterspout_targeting'),
(91371, 'spell_ulthok_dark_fissure'),
(83518, 'spell_ozumat_blight_of_ozumat'),
(76953, 'spell_ozumat_purify');

-- Implicit targets: Waterspout Shield and Geyser hit Naz'jar's adds, Ulthok's voice spells whisper players,
-- Purify cleanses the world triggers, Pure Water strikes Ozumat and Entangling Grasp binds Neptulon
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (75690, 94046, 94481, 94483, 94484, 76953, 84037, 83463);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 2, 75690, 0, 0, 31, 0, 3, 40633, 0, 0, 0, 0, '', 'Waterspout - Naz''jar Honor Guard'),
(13, 2, 75690, 0, 1, 31, 0, 3, 44404, 0, 0, 0, 0, '', 'Waterspout - Naz''jar Tempest Witch'),
(13, 3, 94046, 0, 0, 31, 0, 3, 40633, 0, 0, 0, 0, '', 'Geyser - Naz''jar Honor Guard'),
(13, 3, 94046, 0, 1, 31, 0, 3, 44404, 0, 0, 0, 0, '', 'Geyser - Naz''jar Tempest Witch'),
(13, 1, 94481, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Ulthok VO - players'),
(13, 1, 94483, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Ulthok VO - players'),
(13, 1, 94484, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Ulthok VO - players'),
(13, 1, 76953, 0, 0, 31, 0, 3, 36171, 0, 0, 0, 0, '', 'Purify - World Trigger (Infinite AOI)'),
(13, 1, 84037, 0, 0, 31, 0, 3, 44566, 0, 0, 0, 0, '', 'Pure Water - Ozumat'),
(13, 1, 83463, 0, 0, 31, 0, 3, 40792, 0, 0, 0, 0, '', 'Entangling Grasp - Neptulon');

-- Boss lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (40586, 40765, 40788, 40825, 40792);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(40586, 0, 0, 'You have interfered with our plans for the last time, mortals!', 14, 0, 100, 0, 0, 0, 50505, 0, 'Lady Naz''jar - Aggro'),
(40586, 1, 0, 'Depths take you!', 14, 0, 100, 0, 0, 0, 50506, 0, 'Lady Naz''jar - Slay'),
(40586, 2, 0, 'Take arms, minions! Rise from the icy depths!', 14, 0, 100, 0, 0, 0, 50513, 0, 'Lady Naz''jar - Summon Adds'),
(40586, 2, 1, 'Destroy these intruders! Leave them for the great dark beyond!', 14, 0, 100, 0, 0, 0, 50514, 0, 'Lady Naz''jar - Summon Adds'),
(40586, 3, 0, 'Ulthok, stop them...', 14, 0, 100, 0, 0, 0, 50509, 0, 'Lady Naz''jar - Death'),
(40765, 0, 0, 'Iilth vwah, uhn''agth fhssh za.', 14, 0, 100, 0, 0, 0, 50522, 0, 'Commander Ulthok - Aggro'),
(40765, 1, 0, 'Where one falls, many shall take its place...', 15, 0, 100, 0, 0, 0, 50523, 0, 'Commander Ulthok - Aggro Whisper'),
(40765, 2, 0, 'Gul''kafh an''shel.', 14, 0, 100, 0, 0, 0, 50525, 0, 'Commander Ulthok - Slay'),
(40765, 3, 0, 'Gaze into the void.', 15, 0, 100, 0, 0, 0, 50526, 0, 'Commander Ulthok - Slay Whisper'),
(40765, 4, 0, 'Ywaq maq oou.', 14, 0, 100, 0, 0, 0, 50529, 0, 'Commander Ulthok - Death'),
(40765, 5, 0, 'They do not die.', 15, 0, 100, 0, 0, 0, 50527, 0, 'Commander Ulthok - Death Whisper'),
(40788, 0, 0, 'A new host must be found.', 14, 0, 100, 0, 0, 0, 50534, 0, 'Mindbender Ghur''sha - Leaves Erunak'),
(40788, 1, 0, 'There is only Ghur''sha.', 14, 0, 100, 0, 0, 0, 50540, 0, 'Mindbender Ghur''sha - Enslave'),
(40788, 1, 1, 'Give in...', 14, 0, 100, 0, 0, 0, 50541, 0, 'Mindbender Ghur''sha - Enslave'),
(40788, 1, 2, 'Who are your allies?', 14, 0, 100, 0, 0, 0, 50542, 0, 'Mindbender Ghur''sha - Enslave'),
(40788, 2, 0, 'They are outside the cycle...', 14, 0, 100, 0, 0, 0, 50538, 0, 'Mindbender Ghur''sha - Slay'),
(40788, 2, 1, 'Only your memory remains...', 14, 0, 100, 0, 0, 0, 50536, 0, 'Mindbender Ghur''sha - Slay'),
(40788, 3, 0, 'Is. This. Reality?', 14, 0, 100, 0, 0, 0, 50543, 0, 'Mindbender Ghur''sha - Death'),
(40825, 0, 0, 'I thank you, my friends. Forgive me. I... I have grown too weak to be of any assistance.', 14, 0, 100, 0, 0, 0, 50533, 0, 'Erunak Stonespeaker - Freed'),
(40825, 1, 0, 'I am... weary. You must carry on without me. I shall take my leave once my strength has returned.', 14, 0, 100, 0, 0, 0, 50648, 0, 'Erunak Stonespeaker - Ghur''sha defeated'),
(40792, 0, 0, 'Ahh - my fearless assistants, I assume.', 14, 0, 100, 0, 0, 0, 44263, 0, 'Neptulon - Intro 1'),
(40792, 1, 0, 'You may yet regret your presence here.', 14, 0, 100, 0, 0, 0, 44264, 0, 'Neptulon - Intro 2'),
(40792, 2, 0, 'As I purify these waters, the servants of filth will surely be stirred. Beware!', 14, 0, 100, 0, 0, 0, 44265, 0, 'Neptulon - Purify Waters 1'),
(40792, 3, 0, 'Patience, guests. The waters are nearly cleansed.', 14, 0, 100, 0, 0, 0, 44269, 0, 'Neptulon - Purify Waters 2'),
(40792, 4, 0, 'The beast has returned! It must not pollute my waters!', 14, 0, 100, 0, 0, 0, 44270, 0, 'Neptulon - Ozumat Returned'),
(40792, 5, 0, 'Augh... Their filthiness stains me!', 14, 0, 100, 0, 0, 0, 44266, 0, 'Neptulon - Stunned'),
(40792, 6, 0, 'My waters are cleansed! Drink in their power!', 14, 0, 100, 0, 0, 0, 44272, 0, 'Neptulon - Waters Cleansed 1'),
(40792, 7, 0, 'Behold the power of pure water!', 14, 0, 100, 0, 0, 0, 44271, 0, 'Neptulon - Waters Cleansed 2'),
(40792, 8, 0, 'Ozumat is vulnerable, strike now!', 41, 0, 100, 0, 0, 0, 50863, 0, 'Neptulon - Announce Ozumat Vulnerable');
