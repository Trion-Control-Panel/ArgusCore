-- The Wandering Isle (pandaren starting zone, map 860)

-- Quest starters missing from the base dump (quest givers of the second half of the zone)
DELETE FROM `creature_queststarter` WHERE `quest` IN (29665,29679,29680,29768,29769,29770,29771,29772,29774,29775,29776,29777,29778,29779,29780,29781,29783,29784,29785,29786,29787,29788,29789,29790,29791,29792,29793,29794,29795,29796,29797,29798,29799,29800,30589,30590,30591,30767,31450);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(55940, 29665),
(54975, 29679),
(54975, 29680),
(55477, 29768),
(55477, 29769),
(55479, 29770),
(55478, 29771),
(55477, 29772),
(55477, 29774),
(55477, 29775),
(54786, 29776),
(55588, 29777),
(55583, 29778),
(55583, 29779),
(56134, 29779),
(65558, 29779),
(55583, 29780),
(56134, 29780),
(65558, 29780),
(55583, 29781),
(56134, 29781),
(65558, 29781),
(55585, 29783),
(55583, 29784),
(56134, 29784),
(65558, 29784),
(55595, 29785),
(55595, 29786),
(55586, 29787),
(55672, 29788),
(55672, 29789),
(55672, 29790),
(56662, 29791),
(56012, 29792),
(55942, 29793),
(55944, 29794),
(60042, 29795),
(55942, 29796),
(55944, 29797),
(55940, 29798),
(56418, 29799),
(57739, 29800),
(60042, 30589),
(60055, 30590),
(55943, 30591),
(56416, 30767),
(56013, 31450);

-- Quest chain order (previous/next quest and exclusive groups)
DELETE FROM `quest_template_addon` WHERE `ID` IN (29421,29423,29521,29661,29662,29663,29665,29666,29676,29677,29679,29680,29768,29769,29770,29771,29772,29774,29775,29776,29777,29778,29779,29780,29781,29783,29784,29785,29786,29787,29788,29789,29790,29791,29792,29793,29794,29795,29796,29797,29798,29799,29800,30589,30590,30591,30767,31450);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`, `ScriptName`) VALUES
(29421, 29664, 0, 0, 'quest_only_the_worthy_shall_pass'),
(29423, 29422, 0, 0, 'quest_the_passion_of_shen_zin_su'),
(29521, 29423, 0, 0, ''),
(29661, 29521, 29676, -29661, ''),
(29662, 29423, 29676, -29661, ''),
(29663, 29521, 29676, -29661, ''),
(29665, 29796, 29798, -29665, ''),
(29666, 29676, 29678, -29677, ''),
(29676, 29662, 0, 0, ''),
(29677, 29676, 29678, -29677, ''),
(29679, 29678, 0, 0, ''),
(29680, 29679, 0, 0, ''),
(29768, 29769, 29772, -29768, ''),
(29769, 29680, 0, -29769, ''),
(29770, 29680, 0, -29769, ''),
(29771, 29769, 29772, -29768, ''),
(29772, 0, 0, 0, ''),
(29774, 29772, 0, 0, ''),
(29775, 29774, 0, 0, ''),
(29776, 29775, 0, 0, ''),
(29777, 29776, 0, -29778, ''),
(29778, 29776, 0, -29778, ''),
(29779, 29778, 29784, -29779, ''),
(29780, 29778, 29784, -29779, ''),
(29781, 29778, 29784, -29779, ''),
(29783, 29776, 0, -29778, ''),
(29784, 0, 0, 0, ''),
(29785, 29784, 0, 0, ''),
(29786, 29785, 0, 0, ''),
(29787, 29786, 0, 0, ''),
(29788, 29787, 29790, -29788, ''),
(29789, 29787, 29790, -29788, ''),
(29790, 0, 0, 0, ''),
(29791, 29790, 0, 0, ''),
(29792, 29791, 0, 0, ''),
(29793, 30589, 29796, -29793, ''),
(29794, 29796, 29798, -29665, ''),
(29795, 29792, 30589, -30591, ''),
(29796, 0, 0, 0, ''),
(29797, 29796, 29798, -29665, ''),
(29798, 0, 0, 0, ''),
(29799, 30767, 0, 0, ''),
(29800, 29799, 0, 0, ''),
(30589, 0, 0, 0, ''),
(30590, 30589, 29796, -29793, ''),
(30591, 29792, 30589, -30591, ''),
(30767, 29798, 0, 0, ''),
(31450, 29800, 0, 0, '');
UPDATE `quest_template_addon` SET `ScriptName` = 'quest_the_way_of_the_tushui' WHERE `ID` = 29414;

-- Balance poles and the monks fighting on them (The Lesson of the Balanced Rock / Singing Pools)
UPDATE `creature_template` SET `ScriptName` = 'npc_balance_pole', `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (54993, 55083, 57431);
UPDATE `creature_template` SET `ScriptName` = 'npc_tushui_monk_on_pole' WHERE `entry` IN (55019, 65468);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (54993, 55083, 57431) AND `spell_id` = 102717;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(54993, 102717, 1, 0),
(55083, 102717, 1, 0),
(57431, 102717, 1, 0);

-- Training Bell pole: only ride the landing bunny when close and not already excluded
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (13, 17) AND `SourceEntry` = 107049;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 107049, 0, 0, 29, 0, 56869, 8, 0, '', 0, 0, 0, '', 'Ride Vehicle - Balance Pole Landing Bunny within 8 yards'),
(17, 0, 107049, 0, 0, 1, 0, 133381, 0, 0, '', 1, 0, 0, '', 'Ride Vehicle - player has no Training Bell Pole Exit Exclusion Aura'),
(13, 1, 107049, 0, 0, 31, 0, 3, 56869, 0, '', 0, 0, 0, '', 'Ride Vehicle - target Balance Pole Landing Bunny');

-- Singing Pools curses and the Training Bell areatrigger
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (6986, 6987, 6988, 6989, 6990, 6991, 6992, 7011, 7012, 8628);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(6986, 'at_singing_pools_transform'),
(6987, 'at_singing_pools_transform'),
(6988, 'at_singing_pools_transform'),
(6989, 'at_singing_pools_transform'),
(6990, 'at_singing_pools_transform'),
(6991, 'at_singing_pools_transform'),
(6992, 'at_singing_pools_transform'),
(7011, 'at_singing_pools_transform'),
(7012, 'at_singing_pools_transform'),
(8628, 'at_singing_pools_training_bell');

-- A New Friend: Shu plays in the Pool of Reflection, Aysa comments
UPDATE `creature_template` SET `ScriptName` = 'npc_shu_playing' WHERE `entry` = 65493;
UPDATE `creature_template` SET `ScriptName` = 'npc_water_spout_bunny' WHERE `entry` = 60488;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 128576;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 128576, 0, 0, 31, 0, 3, 65493, 0, '', 0, 0, 0, '', 'Water Spout Laugh Trigger - target Shu');
DELETE FROM `creature_text` WHERE `CreatureID` = 54975;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(54975, 0, 0, 'I have to admit, that looked pretty fun!', 12, 0, 100, 0, 0, 27394, 0, 66056, 1, 'Aysa Cloudsinger to Player'),
(54975, 1, 0, 'And it looks to me like you made a new friend.', 12, 0, 100, 0, 0, 27395, 0, 66057, 1, 'Aysa Cloudsinger to Player');

-- Do No Evil: Ruk-Ruk
UPDATE `creature_template` SET `ScriptName` = 'npc_ruk_ruk' WHERE `entry` = 55634;
UPDATE `creature_template` SET `ScriptName` = 'npc_ruk_ruk_rocket' WHERE `entry` = 64322;

-- An Ancient Evil: Aysa and Vordraka at the Wreck of the Skyseeker
UPDATE `creature_template` SET `ScriptName` = 'npc_aysa_vordraka_fight' WHERE `entry` = 56416;
UPDATE `creature_template` SET `ScriptName` = 'npc_vordraka' WHERE `entry` = 56009;
DELETE FROM `creature_text` WHERE `CreatureID` = 56416;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(56416, 0, 0, 'Thank Shen-zin Su that you''re here.  I could use your help!', 12, 0, 100, 0, 0, 27384, 0, 64848, 0, 'Aysa Cloudsinger to Vordraka, the Deep Sea Nightmare'),
(56416, 1, 0, 'Get clear when it when it raises its weapon, it''s even stronger than it looks.', 12, 0, 100, 0, 0, 27385, 0, 64849, 0, 'Aysa Cloudsinger to Vordraka, the Deep Sea Nightmare'),
(56416, 2, 0, 'It''s calling allies!  I''ll keep him busy while you handle them.', 12, 0, 100, 0, 0, 27386, 0, 64850, 0, 'Aysa Cloudsinger to Vordraka, the Deep Sea Nightmare'),
(56416, 3, 0, 'We''re wearing him down.  Keep it up!', 12, 0, 100, 0, 0, 27387, 0, 64852, 0, 'Aysa Cloudsinger to Vordraka, the Deep Sea Nightmare'),
(56416, 4, 0, 'I don''t know what I would have done without you.  It''s good that you came.', 12, 0, 100, 0, 0, 27388, 0, 64853, 0, 'Aysa Cloudsinger to Vordraka, the Deep Sea Nightmare');

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(103069, 'spell_rock_jump_a'),
(117033, 'spell_shu_jump_to_rock'),
(117034, 'spell_shu_jump_to_rock'),
(117035, 'spell_shu_jump_to_rock'),
(117036, 'spell_shu_jump_to_rock'),
(117054, 'spell_water_spout_quest_credit'),
(128589, 'spell_aysa_congrats_timer'),
(128588, 'spell_aysa_congrats_trigger_aura'),
(104126, 'spell_monkey_wisdom_text'),
(125699, 'spell_ruk_ruk_ooksplosions'),
(117275, 'spell_tempered_fury'),
(117783, 'spell_healing_of_shen_zin_su'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(103069, 'spell_rock_jump_a'),
(117033, 'spell_shu_jump_to_rock'),
(117034, 'spell_shu_jump_to_rock'),
(117035, 'spell_shu_jump_to_rock'),
(117036, 'spell_shu_jump_to_rock'),
(117054, 'spell_water_spout_quest_credit'),
(128589, 'spell_aysa_congrats_timer'),
(128588, 'spell_aysa_congrats_trigger_aura'),
(104126, 'spell_monkey_wisdom_text'),
(125699, 'spell_ruk_ruk_ooksplosions'),
(117275, 'spell_tempered_fury'),
(117783, 'spell_healing_of_shen_zin_su');
