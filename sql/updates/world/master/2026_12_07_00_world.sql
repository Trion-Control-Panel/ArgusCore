-- Gilneas City (map 654): worgen starting zone up to the move to Duskhaven (zone_gilneas_city.cpp)

-- Script bindings
UPDATE `gameobject_template` SET `ScriptName`='go_gilneas_merchant_square_door' WHERE `entry`=195327;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_frightened_citizen' WHERE `entry` IN (34981, 35836);
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_rampaging_worgen' WHERE `entry`=35660;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_lord_darius_crowley_prison' WHERE `entry`=35077;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_worgen_runt' WHERE `entry` IN (35188, 35456, 35170, 35167);
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_bloodfang_worgen' WHERE `entry`=35118;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_josiah_avery_worgen' WHERE `entry`=35370;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_josiah_event_trigger' WHERE `entry`=50415;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_lorna_crowley' WHERE `entry`=35378;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_gilnean_mastiff' WHERE `entry`=35631;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_bloodfang_lurker' WHERE `entry`=35463;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_king_genn_greymane_barricades' WHERE `entry`=35550;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_greymanes_horse' WHERE `entry`=35905;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_krennan_aranas_rescued' WHERE `entry`=35907;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_lord_godfrey_krennan' WHERE `entry`=35906;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_crowleys_horse' WHERE `entry` IN (35231, 44428);
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_crowley_rider' WHERE `entry`=35230;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_bloodfang_stalker' WHERE `entry`=35229;
UPDATE `creature_template` SET `ScriptName`='npc_gilneas_lord_darius_crowley_last_stand' WHERE `entry`=35566;

-- Texts used by the scripts
DELETE FROM `creature_text` WHERE `CreatureID` IN
(34981, 35836, 35660, 35456, 35167, 35118, 35463, 35229, 50415, 35378, 35550, 35905, 35753, 35907, 35906, 35230);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`,
`BroadcastTextId`, `TextRange`, `comment`) VALUES
(34981, 0, 0, 'What in the world?  Let''s get out of here!', 12, 0, 100, 1, 0, 0, 35235, 0, 'Frightened Citizen to Player'),
(34981, 0, 1, 'Let''s go!', 12, 0, 100, 1, 0, 0, 35236, 0, 'Frightened Citizen to Player'),
(34981, 0, 2, 'No time to waste!', 12, 0, 100, 1, 0, 0, 35237, 0, 'Frightened Citizen to Player'),
(34981, 0, 3, 'Worgen!  Worgen everywhere!', 12, 0, 100, 1, 0, 0, 35238, 0, 'Frightened Citizen to Player'),
(34981, 0, 4, 'Flee!  They''re everywhere!', 12, 0, 100, 1, 0, 0, 35240, 0, 'Frightened Citizen to Player'),
(34981, 0, 5, 'This place isn''t safe.  Let''s leave!', 12, 0, 100, 1, 0, 0, 35239, 0, 'Frightened Citizen to Player'),
(34981, 0, 6, 'Protect me, please!', 12, 0, 100, 1, 0, 0, 35234, 0, 'Frightened Citizen to Player'),
(35836, 0, 0, 'It''s coming right for me!', 12, 0, 100, 1, 0, 0, 36037, 0, 'Frightened Citizen to Player'),
(35836, 0, 1, 'Help me, please!', 12, 0, 100, 1, 0, 0, 36038, 0, 'Frightened Citizen to Player'),
(35836, 0, 2, 'There''s one after me!', 12, 0, 100, 1, 0, 0, 36039, 0, 'Frightened Citizen to Player'),
(35836, 0, 3, 'Help!', 12, 0, 100, 1, 0, 0, 36040, 0, 'Frightened Citizen to Player'),
(35836, 0, 4, 'I don''t want to die!', 12, 0, 100, 1, 0, 0, 36041, 0, 'Frightened Citizen to Player'),
(35660, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Rampaging Worgen - Enrage'),
(35456, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Worgen Runt - Enrage'),
(35167, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Worgen Alpha - Enrage'),
(35118, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Bloodfang Worgen - Enrage'),
(35463, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Bloodfang Lurker - Enrage'),
(35229, 0, 0, '%s becomes enraged!', 16, 0, 100, 0, 0, 0, 7798, 0, 'Bloodfang Stalker - Enrage'),
(50415, 0, 0,
'You''ve been bitten by a worgen.  It''s probably nothing, but it sure stings a little.$B$B|TInterface\\Icons\\INV_Misc_monsterfang_02.blp:32|t',
42, 0, 100, 0, 0, 0, 50192, 0, 'Josiah Event Trigger to Player'),
(35378, 0, 0, 'This mastiff will help you find the hidden worgen.', 12, 0, 100, 0, 0, 0, 38744, 0, 'Lorna Crowley to Player'),
(35550, 0, 0, 'Keep them back!', 14, 0, 100, 0, 0, 19712, 36092, 0, 'King Genn Greymane'),
(35550, 0, 1, 'Fire!', 14, 0, 100, 0, 0, 19710, 36091, 0, 'King Genn Greymane'),
(35550, 0, 2, 'Hold the barricades!  Do not give them an inch!', 14, 0, 100, 0, 0, 19709, 36090, 0, 'King Genn Greymane'),
(35905, 0, 0, 'Rescue Krennan Aranas by using your vehicle''s ability.$B|TInterface\\Icons\\inv_misc_groupneedmore.blp:64|t',
42, 0, 100, 0, 0, 0, 36078, 0, 'King Greymane''s Horse to Player'),
(35753, 0, 0, 'Help!  Up here!', 14, 0, 100, 0, 0, 20921, 46756, 0, 'Krennan Aranas to Player'),
(35907, 0, 0, 'Thank you!  I owe you my life.', 12, 0, 100, 0, 0, 20922, 38729, 0, 'Krennan Aranas'),
(35906, 0, 0, 'We''ve got Aranas!  Fire at will!', 14, 0, 100, 0, 0, 19634, 36099, 0, 'Lord Godfrey to Player'),
(35230, 0, 0, 'Let''s round up as many of them as we can.  Every worgen chasing us is one less worgen chasing the survivors!',
12, 0, 100, 0, 0, 19506, 35498, 0, 'Lord Darius Crowley'),
(35230, 1, 0, 'You''ll never catch us, you blasted mongrels!', 14, 0, 100, 0, 0, 19505, 35497, 0, 'Lord Darius Crowley');

-- Implicit spell targets
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup` IN (1, 4) AND `SourceEntry`=67350 AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (67805, 68228) AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=7 AND `SourceEntry`=67063 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
`ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 67350, 0, 0, 31, 0, 3, 35374, 0, 0, 'Summon Josiah - target Generic Trigger LAB'),
(13, 4, 67350, 0, 0, 31, 0, 3, 35374, 0, 0, 'Summon Josiah - target Generic Trigger LAB'),
(13, 1, 67805, 0, 0, 31, 0, 3, 35463, 0, 0, 'Attack Lurker - target Bloodfang Lurker'),
(13, 1, 68228, 0, 0, 31, 0, 3, 35753, 0, 0, 'Rescue Krennan - target Krennan Aranas'),
(13, 7, 67063, 0, 0, 31, 0, 3, 35229, 0, 0, 'Throw Torch - target Bloodfang Stalker');

-- Quest 14212 Sacrifices: Crowley's Horses near Crowley and at the rebel camp
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`=44427 AND `spell_id`=67001) OR (`npc_entry`=44429 AND `spell_id`=82992);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(44427, 67001, 3, 0),
(44429, 82992, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18
AND ((`SourceGroup`=44427 AND `SourceEntry`=67001) OR (`SourceGroup`=44429 AND `SourceEntry`=82992));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
`ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 44427, 67001, 0, 0, 9, 0, 14212, 0, 0, 0, 'Crowley''s Horse - spellclick needs Sacrifices taken'),
(18, 44429, 82992, 0, 0, 9, 0, 14212, 0, 0, 0, 'Crowley''s Horse - spellclick needs Sacrifices taken');

-- Crowley rides along on the first horse
DELETE FROM `vehicle_template_accessory` WHERE `entry`=35231 AND `seat_id`=1;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(35231, 35230, 1, 1, 'Crowley''s Horse - Lord Darius Crowley', 5, 0);

-- Phases after The Rebel Lord's Arsenal: 171 (Worgen Bite) -> 172 (Infected Bite) -> 179 (Hideous Bite Wound).
-- 49416: Krennan Aranas waits in his tree with Generic Quest Invisibility 1, seen only while Save Krennan Aranas is incomplete
DELETE FROM `spell_area` WHERE `spell`=72870 AND `area` IN (4757, 4758);
DELETE FROM `spell_area` WHERE `spell`=72872 AND `area` IN (4755, 4757, 4758, 4759, 4761);
DELETE FROM `spell_area` WHERE `spell`=76642 AND `area` IN (4757, 4758, 4759, 4761);
DELETE FROM `spell_area` WHERE `spell`=49416 AND `area`=4757;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`,
`quest_start_status`, `quest_end_status`) VALUES
(72870, 4757, 14159, 14293, 0, 0, 2, 3, 64, 1|2|8|32),
(72870, 4758, 14159, 14293, 0, 0, 2, 3, 64, 1|2|8|32),
(72872, 4755, 14293, 14221, 0, 0, 2, 3, 64, 1|2|8|32),
(72872, 4757, 14293, 14221, 0, 0, 2, 3, 64, 1|2|8|32),
(72872, 4758, 14293, 14221, 0, 0, 2, 3, 64, 1|2|8|32),
(72872, 4759, 14293, 14221, 0, 0, 2, 3, 64, 1|2|8|32),
(72872, 4761, 14293, 14221, 0, 0, 2, 3, 64, 1|2|8|32),
(76642, 4757, 14221, 14222, 0, 0, 2, 3, 64, 1|2|8|32),
(76642, 4758, 14221, 14222, 0, 0, 2, 3, 64, 1|2|8|32),
(76642, 4759, 14221, 14222, 0, 0, 2, 3, 64, 1|2|8|32),
(76642, 4761, 14221, 14222, 0, 0, 2, 3, 64, 1|2|8|32),
(49416, 4757, 14293, 0, 0, 0, 2, 3, 8, 0);

-- Lord Darius Crowley at the cathedral ends Never Surrender (phase 172) and Last Stand (phase 179): phase group 460 = 172 + 179
UPDATE `creature` SET `PhaseId`=0, `PhaseGroup`=460 WHERE `id`=35566 AND `map`=654 AND `PhaseId`=172;
