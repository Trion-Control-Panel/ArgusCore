-- Hour of Twilight: bind the instance, Arcurion, Asira Dawnslayer, Archbishop Benedictus, Thrall and the trash

-- Instance script
UPDATE `instance_template` SET `script`='instance_hour_of_twilight' WHERE `map`=940;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_arcurion' WHERE `entry`=54590;
UPDATE `creature_template` SET `ScriptName`='boss_asira_dawnslayer' WHERE `entry`=54968;
UPDATE `creature_template` SET `ScriptName`='boss_archbishop_benedictus' WHERE `entry`=54938;

-- Thrall (entrance, Arcurion, Asira Dawnslayer, way down to the temple, Archbishop Benedictus)
UPDATE `creature_template` SET `ScriptName`='npc_hour_of_twilight_thrall' WHERE `entry` IN (54548, 55779, 54972, 54634, 54971);

-- Arcurion: Frozen Servitors on the ledges and the Icy Tomb holding Thrall
UPDATE `creature_template` SET `ScriptName`='npc_arcurion_frozen_servitor' WHERE `entry`=54600;
UPDATE `creature_template` SET `ScriptName`='npc_arcurion_icy_tomb' WHERE `entry`=54995;

-- Asira Dawnslayer: Thrall's Rising Fire Totem
UPDATE `creature_template` SET `ScriptName`='npc_asira_rising_fire_totem' WHERE `entry`=55474;

-- Archbishop Benedictus: orbs, the patches they leave, the waves and Thrall's Water Shell
UPDATE `creature_template` SET `ScriptName`='npc_benedictus_orb' WHERE `entry` IN (55377, 55467);
UPDATE `creature_template` SET `ScriptName`='npc_benedictus_blast' WHERE `entry` IN (55427, 55468);
UPDATE `creature_template` SET `ScriptName`='npc_benedictus_wave' WHERE `entry` IN (55441, 55469);
UPDATE `creature_template` SET `ScriptName`='npc_hour_of_twilight_water_shell' WHERE `entry`=55447;

-- Trash
UPDATE `creature_template` SET `ScriptName`='npc_hour_of_twilight_trash' WHERE `entry` IN (54555, 55559, 55106, 55107, 55109, 55111, 55112, 54632, 54633, 54686);

-- Spell scripts (also drop the names the 7.3.5 reference core used for these spells)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(102480, 'spell_icy_boulder'),
(102726, 'spell_mark_of_silence'),
(103419, 'spell_blade_barrier'),
(103558, 'spell_choking_smoke_bomb'),
(103597, 'spell_throw_knife'),
(103678, 'spell_wave_of_virtue'),
(103819, 'spell_rising_fire_totem'),
(104516, 'spell_seaping_light'),
(108374, 'spell_rising_fire_totem'),
(102726, 'spell_asira_mark_of_silence'),
(103558, 'spell_asira_choking_smoke_bomb'),
(103419, 'spell_asira_blade_barrier'),
(103562, 'spell_asira_blade_barrier'),
(103684, 'spell_benedictus_wave_of_virtue'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(102726, 'spell_asira_mark_of_silence'),
(103558, 'spell_asira_choking_smoke_bomb'),
(103419, 'spell_asira_blade_barrier'),
(103562, 'spell_asira_blade_barrier'),
(103684, 'spell_benedictus_wave_of_virtue');

-- Engulfing Twilight only stuns Thrall
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=103762 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 103762, 0, 0, 31, 0, 3, 54971, 0, '', 0, 'Archbishop Benedictus - Engulfing Twilight - target Thrall');

-- Texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (54590, 54968, 54938, 54548, 55779, 54972, 54634, 54971);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(54590, 0, 0, 'Shaman! The Dragon Soul is not yours. Give it up, and you may yet walk away with your life.', 14, 0, 100, 0, 0, 25798, 53797, 0, 'Arcurion - Intro'),
(54590, 1, 0, 'Destroy them all, but bring the Shaman to me!', 14, 0, 100, 0, 0, 25799, 53798, 0, 'Arcurion - Aggro'),
(54590, 2, 0, 'You will go nowhere, Shaman.', 14, 0, 100, 0, 0, 25800, 53803, 0, 'Arcurion - Icy Tomb'),
(54590, 3, 0, 'The Hour of Twilight falls - the end of all things - you cannot stop it. You are nothing. NOTHING!', 14, 0, 100, 0, 0, 25801, 54097, 0, 'Arcurion - Torrent of Frost'),
(54590, 4, 0, 'Mere mortals.', 14, 0, 100, 0, 0, 25803, 54499, 0, 'Arcurion - Slay'),
(54590, 4, 1, 'You''re a mere mortal. It is time you died like one.', 14, 0, 100, 0, 0, 25804, 54495, 0, 'Arcurion - Slay'),
(54590, 4, 2, 'Your Shaman can''t protect you.', 14, 0, 100, 0, 0, 25805, 54500, 0, 'Arcurion - Slay'),
(54590, 4, 3, 'The Aspects misplaced their trust.', 14, 0, 100, 0, 0, 25806, 54501, 0, 'Arcurion - Slay'),
(54590, 5, 0, 'Nothing! Nothing....', 14, 0, 100, 0, 0, 25797, 54502, 0, 'Arcurion - Death'),
(54968, 0, 0, 'Where do you think you''re going, little lizard?', 14, 0, 100, 0, 0, 25818, 53825, 0, 'Asira Dawnslayer - Intro 1'),
(54968, 1, 0, '...and with that out of the way, you and your flock of fumbling friends are next on my list. Mmm, I thought you''d never get here!', 14, 0, 100, 0, 0, 25819, 53751, 0, 'Asira Dawnslayer - Intro 2'),
(54968, 2, 0, 'Let''s get to work, shall we?', 14, 0, 100, 0, 0, 25816, 53268, 0, 'Asira Dawnslayer - Aggro'),
(54968, 3, 0, 'Surprise.', 14, 0, 100, 0, 0, 25827, 54827, 0, 'Asira Dawnslayer - Choking Smoke Bomb'),
(54968, 3, 1, 'Now you see me...', 14, 0, 100, 0, 0, 25826, 54828, 0, 'Asira Dawnslayer - Choking Smoke Bomb'),
(54968, 4, 0, 'Tch!  So soon?', 14, 0, 100, 0, 0, 25821, 54822, 0, 'Asira Dawnslayer - Slay'),
(54968, 4, 1, 'I hope your friends can do better.', 14, 0, 100, 0, 0, 25822, 54823, 0, 'Asira Dawnslayer - Slay'),
(54968, 4, 2, 'Good night...', 14, 0, 100, 0, 0, 25824, 54825, 0, 'Asira Dawnslayer - Slay'),
(54968, 4, 3, 'Bye-bye.', 14, 0, 100, 0, 0, 25825, 54826, 0, 'Asira Dawnslayer - Slay'),
(54968, 5, 0, 'You''re much... better... than I thought...', 14, 0, 100, 0, 0, 25817, 54821, 0, 'Asira Dawnslayer - Death'),
(54938, 0, 0, 'And now, Shaman, you will give the Dragon Soul to ME.', 14, 0, 100, 0, 0, 25867, 53255, 0, 'Archbishop Benedictus - Intro 1'),
(54938, 1, 0, 'I looked into the eyes of The Dragon, and despaired...', 14, 0, 100, 0, 0, 25865, 56538, 0, 'Archbishop Benedictus - Intro 2'),
(54938, 2, 0, 'The Light will consume you!', 14, 0, 100, 0, 0, 25868, 56542, 0, 'Archbishop Benedictus - Wave of Virtue'),
(54938, 3, 0, 'Drown in Shadow!', 14, 0, 100, 0, 0, 25869, 56543, 0, 'Archbishop Benedictus - Wave of Twilight'),
(54548, 0, 0, 'Heroes, we have the Dragon Soul. The Aspects await us within Wyrmrest. Hurry -  come with me!', 12, 0, 100, 0, 0, 25870, 53046, 0, 'Thrall - Entrance'),
(55779, 0, 0, 'What magic is this?', 12, 0, 100, 0, 0, 25872, 53050, 0, 'Thrall - Arcurion arrive'),
(55779, 1, 0, 'Show yourself!', 12, 0, 100, 0, 0, 25877, 53049, 0, 'Thrall - Arcurion reveal'),
(55779, 2, 0, 'We''re surrounded - dispatch the ascendant while I keep the ambushers at bay.', 12, 0, 100, 0, 0, 25878, 54177, 0, 'Thrall - Arcurion aggro'),
(55779, 3, 0, 'You''ve almost got him! Og''nor ka Lok''tar - Now we finish this!', 12, 0, 100, 0, 0, 25881, 53963, 0, 'Thrall - Arcurion Torrent of Frost'),
(55779, 4, 0, 'We''ve been discovered. I know you''re tired, but we cannot keep the Aspects waiting!', 12, 0, 100, 0, 0, 25882, 54294, 0, 'Thrall - Arcurion defeated'),
(54972, 0, 0, 'An assassin! Quickly, ready yourselves for battle!', 12, 0, 100, 0, 0, 25889, 53913, 0, 'Thrall - Asira reveal'),
(54972, 1, 0, 'I haven''t come to be stopped by the likes of you.', 12, 0, 100, 0, 0, 25890, 53968, 0, 'Thrall - Asira aggro'),
(54972, 2, 0, 'Well done, Let us see to our friend...', 12, 0, 100, 0, 0, 25891, 53986, 0, 'Thrall - Asira defeated 1'),
(54972, 3, 0, 'The rest of the drakes should be here shortly. I''ll fly on ahead; catch up when you can.', 12, 0, 100, 0, 0, 25892, 53987, 0, 'Thrall - Asira defeated 2'),
(54634, 0, 0, 'Hurry - we must keep moving.', 12, 0, 100, 0, 0, 25874, 53048, 0, 'Thrall - Move on'),
(54971, 0, 0, 'I will NOT, Archbishop. It will never be yours.', 12, 0, 100, 0, 0, 25893, 53275, 0, 'Thrall - Benedictus intro 1'),
(54971, 1, 0, 'You were a figurehead of the Light, Benedictus. How could you betray your own people?', 12, 0, 100, 0, 0, 25894, 53279, 0, 'Thrall - Benedictus intro 2');
