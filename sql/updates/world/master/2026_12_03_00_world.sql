-- End Time: bind the instance, echo, Murozond and event scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_end_time' WHERE `map`=938;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_echo_of_baine' WHERE `entry`=54431;
UPDATE `creature_template` SET `ScriptName`='boss_echo_of_sylvanas' WHERE `entry`=54123;
UPDATE `creature_template` SET `ScriptName`='boss_echo_of_jaina' WHERE `entry`=54445;
UPDATE `creature_template` SET `ScriptName`='boss_echo_of_tyrande' WHERE `entry`=54544;
UPDATE `creature_template` SET `ScriptName`='boss_murozond' WHERE `entry`=54432;

-- Echo of Baine: thrown totem
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_baine_totem' WHERE `entry`=54434;

-- Echo of Jaina: blink targets
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_jaina_blink_target' WHERE `entry`=54542;

-- Echo of Sylvanas: ghoul summoners, risen ghouls, blighted arrows
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_sylvanas_ghoul_summoner' WHERE `entry`=54197;
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_sylvanas_risen_ghoul' WHERE `entry`=54191;
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_sylvanas_blighted_arrows' WHERE `entry`=54403;

-- Echo of Tyrande: moonlances and Eyes of Elune
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_tyrande_moonlance' WHERE `entry`=54574;
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_tyrande_moonlance_fork' WHERE `entry` IN (54580, 54581, 54582);
UPDATE `creature_template` SET `ScriptName`='npc_echo_of_tyrande_eye_of_elune' WHERE `entry` IN (54594, 54597);

-- Murozond: mirror images and Nozdormu of the Bronze Dragonshrine
UPDATE `creature_template` SET `ScriptName`='npc_murozond_mirror_image' WHERE `entry`=54435;
UPDATE `creature_template` SET `ScriptName`='npc_end_time_nozdormu' WHERE `entry`=54751;

-- Gameobjects: Time Transit Devices, Fragments of Jaina's Staff, Hourglass of Time
UPDATE `gameobject_template` SET `ScriptName`='go_end_time_time_transit_device' WHERE `entry` IN (209437, 209438, 209439, 209440, 209441, 209442, 209443);
UPDATE `gameobject_template` SET `ScriptName`='go_end_time_fragment_of_jainas_staff' WHERE `entry`=209318;
UPDATE `gameobject_template` SET `ScriptName`='go_murozond_hourglass_of_time' WHERE `entry`=209249;

-- Spell scripts (also drop the names the 7.3.5 reference core used for the same spells)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(101625, 'spell_pulverize'),
(101588, 'spell_flarecore'),
(101588, 'spell_flarecore_periodic'),
(100865, 'spell_wracking_pain_link'),
(101625, 'spell_echo_of_baine_pulverize'),
(107897, 'spell_echo_of_jaina_face_highest_threat_target'),
(101337, 'spell_echo_of_jaina_frost_blade'),
(101540, 'spell_echo_of_jaina_disable_stalker_search'),
(101812, 'spell_echo_of_jaina_blink'),
(101944, 'spell_echo_of_jaina_flarecore'),
(101616, 'spell_echo_of_jaina_flarecore_triggered'),
(101588, 'spell_echo_of_jaina_flarecore_periodic'),
(100865, 'spell_echo_of_sylvanas_wracking_pain_link'),
(101590, 'spell_murozond_rewind_time'),
(101591, 'spell_murozond_rewind_time_triggered'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(101625, 'spell_echo_of_baine_pulverize'),
(107897, 'spell_echo_of_jaina_face_highest_threat_target'),
(101337, 'spell_echo_of_jaina_frost_blade'),
(101540, 'spell_echo_of_jaina_disable_stalker_search'),
(101812, 'spell_echo_of_jaina_blink'),
(101944, 'spell_echo_of_jaina_flarecore'),
(101616, 'spell_echo_of_jaina_flarecore_triggered'),
(101588, 'spell_echo_of_jaina_flarecore_periodic'),
(100865, 'spell_echo_of_sylvanas_wracking_pain_link'),
(101590, 'spell_murozond_rewind_time'),
(101591, 'spell_murozond_rewind_time_triggered');

-- Implicit targets: Jaina's Blink and stalker search, Tyrande's area spells hit players only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND (`SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`) IN
((1, 101812, 31), (2, 101540, 31), (1, 102173, 32), (3, 102149, 32), (3, 102183, 32), (1, 102242, 32));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 101812, 0, 0, 31, 0, 3, 54542, 0, '', 0, 'Echo of Jaina - Blink - target Blink Target'),
(13, 2, 101540, 0, 0, 31, 0, 3, 54445, 0, '', 0, 'Blink Target - Disable Stalker Search - target Echo of Jaina'),
(13, 1, 102173, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Echo of Tyrande - Stardust - target players'),
(13, 3, 102149, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Moonlance - Moonlance - target players'),
(13, 3, 102183, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Eye of Elune - Piercing Gaze of Elune - target players'),
(13, 1, 102242, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Echo of Tyrande - Tears of Elune - target players');

-- Texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (54445, 54123, 54432, 54751);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(54445, 0, 0, 'I don''t know who you are, but I''ll defend this shrine with my life. Leave, now, before we come to blows.', 12, 0, 100, 0, 0, 25920, 56573, 0, 'Echo of Jaina - Intro'),
(54445, 1, 0, 'You asked for it.', 14, 0, 100, 0, 0, 25917, 53040, 0, 'Echo of Jaina - Aggro'),
(54445, 2, 0, 'Why won''t you give up?!', 14, 0, 100, 0, 0, 25926, 56580, 0, 'Echo of Jaina - Blink'),
(54445, 2, 1, 'Perhaps this will cool your heads...', 14, 0, 100, 0, 0, 25924, 56578, 0, 'Echo of Jaina - Blink'),
(54445, 2, 2, 'A little ice ought to quench the fire in your hearts...', 14, 0, 100, 0, 0, 25925, 56579, 0, 'Echo of Jaina - Blink'),
(54445, 3, 0, 'I understand, now. Farewell, and good luck.', 12, 0, 100, 0, 0, 25919, 56574, 0, 'Echo of Jaina - Death'),
(54445, 4, 0, 'You forced my hand.', 14, 0, 100, 0, 0, 25921, 56575, 0, 'Echo of Jaina - Slay'),
(54445, 4, 1, 'I didn''t want to do that.', 14, 0, 100, 0, 0, 25922, 56576, 0, 'Echo of Jaina - Slay'),
(54445, 4, 2, 'I wish you''d surrendered.', 14, 0, 100, 0, 0, 25923, 56577, 0, 'Echo of Jaina - Slay'),
(54123, 0, 0, 'Another band of Deathwing''s converts? I''ll be sure your death is especially painful.', 14, 0, 100, 0, 0, 25966, 54769, 0, 'Echo of Sylvanas - Aggro'),
(54123, 1, 0, 'Watch, heathens, as death surrounds you!', 14, 0, 100, 0, 0, 25970, 54773, 0, 'Echo of Sylvanas - Calling of the Highborne'),
(54123, 2, 0, 'This... isn''t how it''s supposed to... end.', 14, 0, 100, 0, 0, 25967, 54774, 0, 'Echo of Sylvanas - Death'),
(54123, 3, 0, 'And so ends your story.', 14, 0, 100, 0, 0, 25968, 54772, 0, 'Echo of Sylvanas - Slay'),
(54432, 0, 0, 'The "End Time," I once called this place. I had not seen, by then; I did not know. You hope to... what? Stop me, here? Change the fate I worked so tirelessly to weave?', 14, 0, 100, 0, 0, 25934, 55981, 3, 'Murozond - Intro 1'),
(54432, 1, 0, 'You crawl unwitting, like a blind, writhing worm, towards endless madness and despair. I have witnessed the true End Time. This? This is a blessing you simply cannot comprehend.', 14, 0, 100, 0, 0, 25935, 55982, 3, 'Murozond - Intro 2'),
(54432, 2, 0, 'So be it.', 14, 0, 100, 0, 0, 25927, 55744, 0, 'Murozond - Aggro'),
(54432, 3, 0, 'The powers of the Hourglass do nothing to me!', 14, 0, 100, 0, 0, 25929, 53183, 0, 'Murozond - Rewind Time 1'),
(54432, 4, 0, 'To repeat the same action and expect different results is madness.', 14, 0, 100, 0, 0, 25930, 55750, 0, 'Murozond - Rewind Time 2'),
(54432, 5, 0, 'Another chance will make no difference. You will fail.', 14, 0, 100, 0, 0, 25931, 55751, 0, 'Murozond - Rewind Time 3'),
(54432, 6, 0, 'Again...? Is this your plot, your scheme?', 14, 0, 100, 0, 0, 25932, 55752, 0, 'Murozond - Rewind Time 4'),
(54432, 7, 0, 'The Hourglass'' power is exhausted. No more games, mortals. Relent, or perish.', 14, 0, 100, 0, 0, 25933, 55753, 0, 'Murozond - Rewind Time 5'),
(54432, 8, 0, 'You know not what you have done. Aman''Thul... What I... have... seen...', 14, 0, 100, 0, 0, 25928, 55745, 0, 'Murozond - Death'),
(54751, 0, 0, 'Mortals! I cannot follow you any further - accept my blessing and use the Hourglass of Time to defeat Murozond!', 14, 0, 100, 0, 0, 25943, 53105, 3, 'Nozdormu - Murozond intro'),
(54751, 1, 0, 'At last it has come to pass. The moment of my demise. The loop is closed. My future self will cause no more harm.', 12, 0, 100, 0, 0, 25944, 55977, 3, 'Nozdormu - Murozond outro 1'),
(54751, 2, 0, 'Still, in time, I will... fall to madness. And you, heroes... will vanquish me. The cycle will repeat. So it goes.', 12, 0, 100, 0, 0, 25945, 55978, 3, 'Nozdormu - Murozond outro 2'),
(54751, 3, 0, 'What matters is that Azeroth did not fall; that we survived to fight another day.', 12, 0, 100, 0, 0, 25946, 55979, 3, 'Nozdormu - Murozond outro 3'),
(54751, 4, 0, 'All that matters... is this moment.', 12, 0, 100, 0, 0, 25947, 55980, 3, 'Nozdormu - Murozond outro 4');
