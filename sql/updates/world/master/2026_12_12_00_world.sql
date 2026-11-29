-- Gilneas (map 654): Duskhaven, from Last Chance at Humanity (14375) to Alas, Gilneas! (14467) (zone_gilneas_duskhaven.cpp),
-- plus the quest phases of the rest of the zone up to Keel Harbor

-- Script bindings
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_krennan_aranas_curse' WHERE `entry`=36331;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_lord_godfrey_curse' WHERE `entry`=36330;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_king_genn_greymane_curse' WHERE `entry`=36332;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_krennan_aranas_duskhaven' WHERE `entry`=36132;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_slain_watchman' WHERE `entry`=36205;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_horrid_abomination' WHERE `entry`=36231;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_prince_liam_greymane_duskhaven' WHERE `entry`=36140;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_allens_child' WHERE `entry` IN (36287, 36288, 36289);
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_forsaken_catapult' WHERE `entry`=36283;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_drowning_watchman' WHERE `entry`=36440;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_mountain_horse' WHERE `entry`=36540;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_king_genn_greymane_manor' WHERE `entry`=36743;

DELETE FROM `spell_script_names` WHERE `spell_id`=68638 AND `ScriptName`='spell_gilneas_worgen_intro_completion';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (68596, 68597, 68598) AND `ScriptName`='spell_gilneas_save_the_children';
DELETE FROM `spell_script_names` WHERE `spell_id`=68659 AND `ScriptName`='spell_gilneas_catapult_launch';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(68638, 'spell_gilneas_worgen_intro_completion'),
(68596, 'spell_gilneas_save_the_children'),
(68597, 'spell_gilneas_save_the_children'),
(68598, 'spell_gilneas_save_the_children'),
(68659, 'spell_gilneas_catapult_launch');

-- Texts used by the scripts (and by the Forsaken Assassin's SmartAI below)
DELETE FROM `creature_text` WHERE `CreatureID` IN (36331, 36330, 36332, 36132, 34571, 36207, 36231, 36287, 36288, 36289, 36283, 36440);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`,
`BroadcastTextId`, `TextRange`, `comment`) VALUES
(36331, 0, 0, 'I am not giving up on you.  I don''t have a cure for the Curse yet... but there are treatments.  You will have control again.', 12, 0, 100,
274, 0, 20919, 36344, 0, 'Krennan Aranas - Last Chance at Humanity'),
(36330, 0, 0, 'Give it up, Krennan.  It''s time to put this one down.  It''s protocol.', 12, 0, 100, 274, 0, 19635, 36336, 0,
'Lord Godfrey - Last Chance at Humanity'),
(36332, 0, 0, 'Tell me, Godfrey.  Those that stayed in Gilneas City so that we could live.  Were they following protocol?', 12, 0, 100, 1, 0, 19721, 36340,
0, 'King Genn Greymane - Last Chance at Humanity'),
(36332, 1, 0, 'I didn''t think so.  Now hand me that potion, Krennan... and double the dosage.', 12, 0, 100, 1, 0, 19722, 36341, 0,
'King Genn Greymane - Last Chance at Humanity'),
(36132, 0, 0, 'Do exercise caution.  Don''t expect anyone to invite you to their homes just yet.  But at least they won''t shoot you outright.', 12, 0,
100, 1, 0, 0, 36617, 0, 'Krennan Aranas - Among Humans Again rewarded'),
(34571, 0, 0,
'Welcome back, $n.  You were fortunate.  Krennan''s treatment doesn''t always work this well on people who''ve had the Curse as long as you.', 12, 0, 100,
1, 0, 0, 36618, 0, 'Gwen Armstead - Among Humans Again rewarded'),
(36207, 0, 0, 'Gilneas will soon belong to the Forsaken!', 12, 0, 100, 0, 0, 0, 36209, 0, 'Forsaken Assassin - Just summoned'),
(36231, 0, 0, 'Barrel smell like gunpowder...', 12, 0, 100, 0, 0, 20909, 36311, 0, 'Horrid Abomination - Keg placed'),
(36231, 0, 1, 'GAH!!!!  I CAN''T SEE IN HERE!!!!', 12, 0, 100, 0, 0, 20908, 36310, 0, 'Horrid Abomination - Keg placed'),
(36231, 0, 2, 'Uh-oh... this gonna hurts me...', 12, 0, 100, 0, 0, 20911, 36313, 0, 'Horrid Abomination - Keg placed'),
(36231, 0, 3, 'This not be good...', 12, 0, 100, 0, 0, 20910, 36312, 0, 'Horrid Abomination - Keg placed'),
(36231, 0, 4, 'I gots bad feeling...', 12, 0, 100, 0, 0, 20912, 36314, 0, 'Horrid Abomination - Keg placed'),
(36287, 0, 0, 'You are scary!  I just want my mommy!', 12, 0, 100, 0, 0, 0, 36325, 0, 'Cynthia - Rescued'),
(36288, 0, 0, 'Are you one of the good worgen, $g mister:ma''am;?  Did you see Cynthia hiding in the sheds outside?', 12, 0, 100, 0, 0, 0, 36326, 0,
'Ashley - Rescued'),
(36289, 0, 0, 'Don''t hurt me!  I was just looking for my sisters!  I think Ashley''s inside that house!', 12, 0, 100, 0, 0, 0, 36324, 0, 'James - Rescued'),
(36283, 0, 0, 'You must return to the Duskmist Shore!', 42, 0, 100, 0, 0, 0, 50651, 0, 'Forsaken Catapult - Too far from the shore'),
(36440, 0, 0, 'I... I thought I was a goner.  Thanks.', 12, 0, 100, 0, 0, 0, 36418, 0, 'Drowning Watchman - Saved'),
(36440, 0, 1, 'Thank you... *gasp*   I owe you my life.', 12, 0, 100, 0, 0, 0, 36417, 0, 'Drowning Watchman - Saved'),
(36440, 0, 2, 'The land gave way from under our feet...  I thought I was dead.  I owe you one.', 12, 0, 100, 0, 0, 0, 36419, 0, 'Drowning Watchman - Saved');

-- Implicit spell targets
-- 68638 Worgen Intro Completion effect 1: the Last Chance at Humanity scene (the script keeps the caster's own summons)
-- 68558 Abomination Kill Me: Prince Liam in Duskhaven
-- 69296 Invasion Camera (reward of 14320): the camera next to the crate, which plays its cinematic (168) when opened
-- 69257 Gilneas Test Telescope (reward of 14467): only King Greymane's Telescope, never another object nearby
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=68638 AND `ConditionTypeOrReference`=31
AND `ConditionValue2` IN (36331, 36330, 36332);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=68558
AND `ConditionTypeOrReference`=31 AND `ConditionValue2`=36140;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=69296
AND `ConditionTypeOrReference`=31 AND `ConditionValue2`=197337;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=69257
AND `ConditionTypeOrReference`=31 AND `ConditionValue2`=197334;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
`ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 2, 68638, 0, 0, 31, 0, 3, 36331, 0, 0, 'Worgen Intro Completion - target Krennan Aranas'),
(13, 2, 68638, 0, 1, 31, 0, 3, 36330, 0, 0, 'Worgen Intro Completion - target Lord Godfrey'),
(13, 2, 68638, 0, 2, 31, 0, 3, 36332, 0, 0, 'Worgen Intro Completion - target King Genn Greymane'),
(13, 1, 68558, 0, 0, 31, 0, 3, 36140, 0, 0, 'Abomination Kill Me - target Prince Liam Greymane'),
(13, 2, 69296, 0, 0, 31, 0, 5, 197337, 0, 0, 'Invasion Camera - target Gilneas Invasion Camera'),
(13, 2, 69257, 0, 0, 31, 0, 5, 197334, 0, 0, 'Gilneas Test Telescope - target King Greymane''s Telescope');

-- Spellclicks only for the quest that needs them
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=36287 AND `SourceEntry`=68597;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=36288 AND `SourceEntry`=68598;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=36289 AND `SourceEntry`=68596;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=36440 AND `SourceEntry`=68735;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=36540 AND `SourceEntry`=94654;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
`ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 36287, 68597, 0, 0, 9, 0, 14368, 0, 0, 0, 'Cynthia - spellclick needs Save the Children! taken'),
(18, 36288, 68598, 0, 0, 9, 0, 14368, 0, 0, 0, 'Ashley - spellclick needs Save the Children! taken'),
(18, 36289, 68596, 0, 0, 9, 0, 14368, 0, 0, 0, 'James - spellclick needs Save the Children! taken'),
(18, 36440, 68735, 0, 0, 9, 0, 14395, 0, 0, 0, 'Drowning Watchman - spellclick needs Gasping for Breath taken'),
(18, 36440, 68735, 0, 0, 28, 0, 14395, 0, 0, 1, 'Drowning Watchman - spellclick needs Gasping for Breath not complete'),
(18, 36540, 94654, 0, 0, 9, 0, 14416, 0, 0, 0, 'Mountain Horse - spellclick needs The Hungry Ettin taken');

-- Last Chance at Humanity: Godfrey (68632) and Genn (68634) appear at the two scene triggers (36198, guids 255423 / 255421)
DELETE FROM `spell_target_position` WHERE `ID` IN (68632, 68634) AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(68632, 0, 0, 654, -1844.04, 2289.63, 42.4066, 0, 0),
(68634, 0, 0, 654, -1846.71, 2288.75, 42.4066, 0.698132, 0);

-- 36207 Forsaken Assassin (summoned on accepting Invasion): announces itself and attacks its summoner
DELETE FROM `smart_scripts` WHERE `entryorguid`=36207 AND `source_type`=0 AND `id` IN (1, 2);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
`event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`,
`action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`,
`target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(36207, 0, 1, 2, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0,
'Forsaken Assassin - On Just Summoned - Say Line 0'),
(36207, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0,
'Forsaken Assassin - On Just Summoned - Attack Summoner');

-- Gwen Armstead in Duskhaven ends Holding Steady and gives The Allens' Storm Cellar in phase 182 too: phase group 429 = 181 + 182
UPDATE `creature` SET `PhaseId`=0, `PhaseGroup`=429 WHERE `guid`=255442 AND `id`=34571 AND `PhaseId`=181;

-- Quest phases of the zone (whole zone 4714; every spawn after Last Stand is phased). Windows follow the quest givers and
-- enders of each phase's spawns:
-- 181 (68481) Duskhaven: Last Chance at Humanity rewarded, until Kill or Be Killed is taken
-- 182 (68482) Forsaken invasion: Kill or Be Killed taken, until Leader of the Pack is rewarded
-- 183 (68483) after the land shatters: Leader of the Pack rewarded, until Exodus is rewarded
-- 184 (69077) Queen Mia at Greymane Manor: To Greymane Manor taken, until The King's Observatory is rewarded
-- 186 (69484) countryside, Stormglen, Tal'doren: Alas, Gilneas! rewarded, until The Battle for Gilneas City is taken
-- 187 (69485) battle for Gilneas City: The Battle for Gilneas City taken, until Vengeance or Survival is rewarded
-- 190 (70696) Greymane Court after the battle: The Battle for Gilneas City rewarded, until Knee-Deep is rewarded
-- 188 (69486) after the battle: Vengeance or Survival rewarded, until Keel Harbor is rewarded
-- 189 (70695) Keel Harbor: Keel Harbor taken, to the end
DELETE FROM `spell_area` WHERE `spell` IN (68481, 68482, 68483, 69077, 69484, 69485, 70696, 69486, 70695) AND `area`=4714;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`,
`quest_start_status`, `quest_end_status`) VALUES
(68481, 4714, 14375, 14336, 0, 0, 2, 3, 64, 1),
(68482, 4714, 14336, 14386, 0, 0, 2, 3, 2|8|64, 1|2|8|32),
(68483, 4714, 14386, 24438, 0, 0, 2, 3, 64, 1|2|8|32),
(69077, 4714, 14465, 14466, 0, 0, 2, 3, 2|8|64, 1|2|8|32),
(69484, 4714, 14467, 24904, 0, 0, 2, 3, 64, 1),
(69485, 4714, 24904, 24903, 0, 0, 2, 3, 2|8|64, 1|2|8|32),
(70696, 4714, 24904, 24678, 0, 0, 2, 3, 64, 1|2|8|32),
(69486, 4714, 24903, 24680, 0, 0, 2, 3, 64, 1|2|8|32),
(70695, 4714, 24680, 0, 0, 0, 2, 3, 2|8|64, 0);

-- Chapter 1 fix: King Greymane's Horse and Crowley's Horses are ridden by the scripts but had no vehicle
UPDATE `creature_template` SET `VehicleId`=494 WHERE `entry`=35905 AND `VehicleId`=0;
UPDATE `creature_template` SET `VehicleId`=463 WHERE `entry`=35231 AND `VehicleId`=0;
UPDATE `creature_template` SET `VehicleId`=1025 WHERE `entry`=44428 AND `VehicleId`=0;
