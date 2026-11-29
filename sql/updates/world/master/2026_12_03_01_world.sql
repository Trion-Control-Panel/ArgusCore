-- Well of Eternity: bind the instance, Peroth'arn, Queen Azshara, Mannoroth and the event scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_well_of_eternity' WHERE `map`=939;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_perotharn' WHERE `entry`=55085;
UPDATE `creature_template` SET `ScriptName`='boss_queen_azshara' WHERE `entry`=54853;
UPDATE `creature_template` SET `ScriptName`='boss_mannoroth' WHERE `entry`=54969;

-- Peroth'arn: Eyes of Peroth'arn, Fel Flames Stalker, Illidan Stormrage
UPDATE `creature_template` SET `ScriptName`='npc_perotharn_eye_of_perotharn' WHERE `entry`=55868;
UPDATE `creature_template` SET `ScriptName`='npc_perotharn_fel_flames' WHERE `entry`=57329;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_illidan_1' WHERE `entry`=55500;

-- Queen Azshara: Enchanted Magi and the falling Hammer of Divinity
UPDATE `creature_template` SET `ScriptName`='npc_queen_azshara_enchanted_magus' WHERE `entry` IN (54882, 54883, 54884);
UPDATE `creature_template` SET `ScriptName`='npc_queen_azshara_hammer_of_divinity' WHERE `entry`=54864;

-- Mannoroth: Varo'then, Dreadlord Debilitators, the escort and the demons on the way
UPDATE `creature_template` SET `ScriptName`='npc_mannoroth_varothen' WHERE `entry`=55419;
UPDATE `creature_template` SET `ScriptName`='npc_mannoroth_dreadlord_debilitator' WHERE `entry`=55762;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_illidan_2' WHERE `entry`=55532;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_tyrande' WHERE `entry`=55524;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_doomguard_annihilator' WHERE `entry`=55519;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_abyssal_doombringer' WHERE `entry`=55510;

-- Nozdormu and trash
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_nozdormu' WHERE `entry`=55624;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_legion_demon' WHERE `entry`=55503;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_eternal_champion' WHERE `entry`=54612;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_eye_of_the_legion' WHERE `entry`=54747;
UPDATE `creature_template` SET `ScriptName`='npc_well_of_eternity_enchanted_highmistress' WHERE `entry` IN (56579, 54589);

-- Time Transit Devices
UPDATE `gameobject_template` SET `ScriptName`='go_well_of_eternity_time_transit_device' WHERE `entry` IN (209997, 209998, 209999, 210000);

-- Teleport destinations of the Time Transit Devices (kept if already present)
INSERT IGNORE INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(107934, 0, 0, 939, 3219.32, -4995.56, 194.1, 0, 0),
(107979, 0, 0, 939, 3490.91, -5005.29, 197.63, 0, 0),
(107691, 0, 0, 939, 3067, -5565, 18, 0, 0);

-- Spell scripts (also drop the names the 7.3.5 reference core used for the same spells)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(104906, 'spell_perotharn_drain_essence_dmg'),
(107536, 'spell_perotharn_punishing_flames_dmg'),
(104905, 'spell_perotharn_drain_essence'),
(104906, 'spell_perotharn_drain_essence_damage'),
(107536, 'spell_perotharn_punishing_flames'),
(102465, 'spell_queen_azshara_coldflame'),
(104998, 'spell_mannoroth_gift_of_sargeras'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(104905, 'spell_perotharn_drain_essence'),
(107536, 'spell_perotharn_punishing_flames'),
(102465, 'spell_queen_azshara_coldflame'),
(104998, 'spell_mannoroth_gift_of_sargeras');

-- Implicit targets of the area and nearby-entry spells used by the encounters
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND (`SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`) IN
((1, 107536, 32), (2, 105353, 32), (1, 108217, 32), (3, 105509, 31), (1, 105496, 1), (3, 105543, 31), (1, 104961, 31), (1, 104678, 31),
(1, 103992, 32), (3, 103954, 32), (1, 103918, 32), (7, 105009, 32), (1, 104688, 31), (1, 105073, 31), (1, 105075, 31));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 107536, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Peroth''arn - Punishing Flames - target players'),
(13, 2, 105353, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Peroth''arn - Hunting Channel - target players'),
(13, 1, 108217, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Fel Flames Stalker - Fel Flames - target players'),
(13, 3, 105509, 0, 0, 31, 0, 3, 55085, 0, '', 0, 'Attack Me Peroth''arn - target Peroth''arn'),
(13, 1, 105496, 0, 0, 1, 0, 105493, 0, 0, '', 0, 'Peroth''arn - Tracked Lock on Player - target with Easy Prey'),
(13, 3, 105543, 0, 0, 31, 0, 3, 55085, 0, '', 0, 'Illidan Stormrage - Absorb Fel Energy - target Peroth''arn'),
(13, 1, 104961, 0, 0, 31, 0, 3, 55419, 0, '', 0, 'Mannoroth - Fel Drain - target Captain Varo''then'),
(13, 1, 104678, 0, 0, 31, 0, 3, 55524, 0, '', 0, 'Dreadlord Debilitator - Debilitating Flay - target Tyrande Whisperwind'),
(13, 1, 103992, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Abyssal Doombringer - Abyssal Flames - target players'),
(13, 3, 103954, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Illidan Stormrage - Waters of Eternity - target players'),
(13, 1, 103918, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Tyrande Whisperwind - Blessing of Elune - target players'),
(13, 7, 105009, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Illidan Stormrage - Gift of Sargeras - target players'),
(13, 1, 104688, 0, 0, 31, 0, 3, 56001, 0, '', 0, 'Tyrande Whisperwind - Lunar Shot - target demons'),
(13, 1, 104688, 0, 1, 31, 0, 3, 56002, 0, '', 0, 'Tyrande Whisperwind - Lunar Shot - target demons'),
(13, 1, 104688, 0, 2, 31, 0, 3, 57410, 0, '', 0, 'Tyrande Whisperwind - Lunar Shot - target demons'),
(13, 1, 105073, 0, 0, 31, 0, 3, 56001, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons'),
(13, 1, 105073, 0, 1, 31, 0, 3, 56002, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons'),
(13, 1, 105073, 0, 2, 31, 0, 3, 57410, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons'),
(13, 1, 105075, 0, 0, 31, 0, 3, 56001, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons'),
(13, 1, 105075, 0, 1, 31, 0, 3, 56002, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons'),
(13, 1, 105075, 0, 2, 31, 0, 3, 57410, 0, '', 0, 'Tyrande Whisperwind - Wrath of Elune - target demons');

-- Texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (55624, 55085, 55500, 54853, 54969, 55419, 55532, 55524, 55570);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55624, 0, 0, 'I see you''ve arrived. This is the eve of the sundering, when the collapse of the Well of Eternity fractured the continents of the world.', 12, 0, 100, 0, 0, 25961, 55271, 0, 'Nozdormu - Intro 1'),
(55624, 1, 0, 'Here, we will snatch up the Dragon Soul before it is lost to the mists of time.', 12, 0, 100, 0, 0, 25962, 55304, 0, 'Nozdormu - Intro 2'),
(55624, 2, 0, 'But first, you must bring down the protective wards of Azshara''s Highborne lackeys. You will find them within the palace. I will scout on ahead.', 12, 0, 100, 0, 0, 25963, 55305, 0, 'Nozdormu - Intro 3'),
(55624, 3, 0, 'Good luck, heroes!', 12, 0, 100, 0, 0, 25964, 55306, 0, 'Nozdormu - Intro 4'),
(55085, 0, 0, 'None will reach the palace without besting Peroth''arn, first of fel-touched!', 14, 0, 100, 0, 0, 26128, 54834, 0, 'Peroth''arn - Intro'),
(55085, 1, 0, 'No mortal may stand before me and live!', 14, 0, 100, 0, 0, 26112, 54778, 0, 'Peroth''arn - Aggro'),
(55085, 2, 0, 'Your essence... is MINE.', 14, 0, 100, 0, 0, 26132, 54546, 0, 'Peroth''arn - Drain Essence'),
(55085, 3, 0, 'The shadows serve ME, now...', 14, 0, 100, 0, 0, 26133, 54816, 0, 'Peroth''arn - Camouflage'),
(55085, 4, 0, 'Let''s make a game of this, hmmm? Hide well, worms, and you may yet live a little longer...', 14, 0, 100, 0, 0, 26114, 54776, 0, 'Peroth''arn - Hunt'),
(55085, 5, 0, 'I can see you.', 14, 0, 100, 0, 0, 26122, 54790, 0, 'Peroth''arn - Hunt taunt'),
(55085, 5, 1, 'You hide well, worms.  But how long you can delay your doom?', 14, 0, 100, 0, 0, 26123, 54766, 0, 'Peroth''arn - Hunt taunt'),
(55085, 5, 2, 'I will find you!', 14, 0, 100, 0, 0, 26124, 54817, 0, 'Peroth''arn - Hunt taunt'),
(55085, 5, 3, 'The shadows will not save you.', 14, 0, 100, 0, 0, 26125, 54818, 0, 'Peroth''arn - Hunt taunt'),
(55085, 5, 4, 'Cower in hiding, heh.', 14, 0, 100, 0, 0, 26126, 54819, 0, 'Peroth''arn - Hunt taunt'),
(55085, 6, 0, 'ENOUGH! It is time to end this game!', 14, 0, 100, 0, 0, 26117, 54812, 0, 'Peroth''arn - Player found'),
(55085, 7, 0, 'You dare deny me?!', 14, 0, 100, 0, 0, 26116, 54777, 0, 'Peroth''arn - Nobody found'),
(55085, 8, 0, 'Nooooo... how can this be?', 14, 0, 100, 0, 0, 26113, 56991, 0, 'Peroth''arn - Death'),
(55500, 0, 0, 'Come with me if you''d like to live long enough to see me save this world!', 12, 0, 100, 0, 0, 26065, 54284, 0, 'Illidan Stormrage - Intro'),
(55500, 1, 0, 'We''re leaving. Stay close.', 12, 0, 100, 0, 0, 26055, 54511, 0, 'Illidan Stormrage - Escort start'),
(55500, 2, 0, 'Attack. I don''t like to be kept waiting.', 12, 0, 100, 0, 0, 26081, 54304, 0, 'Illidan Stormrage - At Peroth''arn'),
(55500, 3, 0, 'Nothing will stop me. Not even you, demon.', 12, 0, 100, 0, 0, 26049, 54829, 0, 'Illidan Stormrage - Peroth''arn aggro'),
(55500, 4, 0, 'Your magic is pathetic. Let me show you mine.', 12, 0, 100, 0, 0, 26053, 54775, 0, 'Illidan Stormrage - Absorb Fel Energy'),
(55500, 5, 0, 'Return to the shadows!', 12, 0, 100, 0, 0, 26048, 54831, 0, 'Illidan Stormrage - Peroth''arn hides'),
(55500, 6, 0, 'The hunter became the prey.', 12, 0, 100, 0, 0, 26051, 54838, 0, 'Illidan Stormrage - Peroth''arn dead 1'),
(55500, 7, 0, 'You did well, but for now I must continue alone.  Good hunting.', 12, 0, 100, 0, 0, 26052, 54839, 0, 'Illidan Stormrage - Peroth''arn dead 2'),
(54853, 0, 0, 'Ah, welcome. You are here to join us in the coming celebration? No? A pity.', 14, 0, 100, 0, 0, 26013, 55919, 0, 'Queen Azshara - Aggro'),
(54853, 1, 0, 'I have no time for such diversions. Keepers of Eternity, will you stand for your queen?', 14, 0, 100, 0, 0, 26027, 53300, 0, 'Queen Azshara - Magi 1'),
(54853, 2, 0, 'Still these strangers would oppose your queen''s will. Who will stop them?', 14, 0, 100, 0, 0, 26028, 53301, 0, 'Queen Azshara - Magi 2'),
(54853, 3, 0, 'I beseech of you, my beloved subjects: Put an end to these miscreants.', 14, 0, 100, 0, 0, 26029, 53299, 0, 'Queen Azshara - Magi 3'),
(54853, 4, 0, 'I am unimpressed.', 14, 0, 100, 0, 0, 26021, 53294, 0, 'Queen Azshara - Slay'),
(54853, 4, 1, 'Your conduct was inexcusable.', 14, 0, 100, 0, 0, 26022, 53302, 0, 'Queen Azshara - Slay'),
(54853, 4, 2, 'Unfortunate, but deserved.', 14, 0, 100, 0, 0, 26023, 53303, 0, 'Queen Azshara - Slay'),
(54853, 5, 0, 'To prepare for a world of perfection, the imperfect must be swept away.', 14, 0, 100, 0, 0, 26020, 53304, 0, 'Queen Azshara - Wipe'),
(54853, 6, 0, 'Enough! As much as I adore playing hostess, I have more pressing matters to attend to.', 14, 0, 100, 0, 0, 26017, 53280, 0, 'Queen Azshara - End 1'),
(54853, 7, 0, 'Riders, to me!', 14, 0, 100, 0, 0, 26018, 53281, 0, 'Queen Azshara - End 2'),
(54853, 8, 0, 'My noble Varo''then, do return and dispose of this murderous band.', 14, 0, 100, 0, 0, 26019, 55910, 0, 'Queen Azshara - End 3'),
(54969, 0, 0, 'Come Stormrage, and I will show you what happens to those that betray the lord of the Legion!', 14, 0, 100, 0, 0, 26478, 54223, 0, 'Mannoroth - Aggro'),
(54969, 1, 0, 'Lord Sargeras, I will not fail you! Sweep your molten fist through this world, so that it may be reborn in flames and darkness!', 14, 0, 100, 0, 0, 26481, 54256, 0, 'Mannoroth - 85%'),
(54969, 2, 0, 'Rrraaaghhh!!', 14, 0, 100, 0, 0, 26482, 54555, 0, 'Mannoroth - Embedded Blade'),
(54969, 3, 0, 'Yes...yes! I can feel his burning eyes upon me, he is close...so close! And then your world will be unmade, your lives as nothing!', 14, 0, 100, 0, 0, 26484, 54259, 0, 'Mannoroth - 50%'),
(54969, 4, 0, 'Fall and DIE before me!', 14, 0, 100, 0, 0, 26485, 56641, 0, 'Mannoroth - Slay'),
(54969, 4, 1, 'SQUIRM! SCREAM!', 14, 0, 100, 0, 0, 26486, 56642, 0, 'Mannoroth - Slay'),
(54969, 4, 2, 'Useless!', 14, 0, 100, 0, 0, 26487, 56643, 0, 'Mannoroth - Slay'),
(54969, 5, 0, 'No...no! This victory will not be ripped from my grasp! I will not return to him in failure! I will not be torn from this pitiful world! No...NOOOOOOOO!!!', 14, 0, 100, 0, 0, 26479, 54271, 0, 'Mannoroth - Defeated'),
(55419, 0, 0, 'For you, Azshara.', 14, 0, 100, 0, 0, 26134, 54225, 0, 'Captain Varo''then - Aggro'),
(55419, 1, 0, 'Light of lights...I have failed you. I am sorry...my Azshara...', 14, 0, 100, 0, 0, 26135, 54253, 0, 'Captain Varo''then - Death'),
(55532, 0, 0, 'Can you close the portal, brother?', 12, 0, 100, 0, 0, 26084, 54103, 0, 'Illidan Stormrage - Intro 1'),
(55532, 1, 0, 'Very well, we shall break it for you.', 12, 0, 100, 0, 0, 26086, 54104, 0, 'Illidan Stormrage - Intro 2'),
(55532, 2, 0, 'Let them come.', 12, 0, 100, 0, 0, 26085, 54105, 0, 'Illidan Stormrage - Intro 3'),
(55532, 3, 0, 'Weak, pitiful creatures. Hardly worthy of being called a legion.', 12, 0, 100, 0, 0, 26088, 54111, 0, 'Illidan Stormrage - Doomguards dead'),
(55532, 4, 0, 'Oh this will be fun...', 12, 0, 100, 0, 0, 26089, 54112, 0, 'Illidan Stormrage - Doombringer 1'),
(55532, 5, 0, 'Wait, I have an idea.', 12, 0, 100, 0, 0, 26090, 54113, 0, 'Illidan Stormrage - Doombringer 2'),
(55532, 6, 0, 'What our people could not.', 12, 0, 100, 0, 0, 26091, 54116, 0, 'Illidan Stormrage - Doombringer 3'),
(55532, 7, 0, 'Yes...YES. I can feel the raw power of the Well of Eternity! It is time to end this charade!', 12, 0, 100, 0, 0, 26092, 54117, 0, 'Illidan Stormrage - Waters of Eternity'),
(55532, 8, 0, 'Handle Varo''then. Mannoroth is mine.', 12, 0, 100, 0, 0, 26094, 54184, 0, 'Illidan Stormrage - Varo''then'),
(55532, 9, 0, 'The sword has pierced his infernal armor! Strike him down!', 12, 0, 100, 0, 0, 26095, 54254, 0, 'Illidan Stormrage - Embedded Blade'),
(55532, 10, 0, 'He is still connected to the Well somehow! Focus your attacks on Mannoroth, we must disrupt his concentration!', 12, 0, 100, 0, 0, 26099, 54257, 0, 'Illidan Stormrage - Mannoroth 85%'),
(55532, 11, 0, 'You are not the sole wielder of Sargeras'' power, Mannoroth! Behold!', 14, 0, 100, 0, 0, 26096, 54261, 0, 'Illidan Stormrage - Gift of Sargeras 1'),
(55532, 12, 0, '[Demonic] Revos ill ok mordanas archim maz naztheros! Archim xi ante maz-re mishun te nagas!', 14, 0, 100, 0, 0, 26097, 54266, 0, 'Illidan Stormrage - Gift of Sargeras 2'),
(55532, 13, 0, 'I will be the savior of our people! I WILL FULFILL MY DESTINY!', 14, 0, 100, 0, 0, 26098, 54264, 0, 'Illidan Stormrage - Gift of Sargeras 3'),
(55524, 0, 0, 'He knows what we attempt. We have not much time, the forest crawls with his demons.', 12, 0, 100, 0, 0, 25993, 54108, 0, 'Tyrande Whisperwind - Intro 1'),
(55524, 1, 0, 'Mother moon, guide us through this darkness.', 12, 0, 100, 0, 0, 25994, 54110, 0, 'Tyrande Whisperwind - Intro 2'),
(55524, 2, 0, 'Illidan, what is in that vial? What are you doing?', 12, 0, 100, 0, 0, 25995, 54114, 0, 'Tyrande Whisperwind - Doombringer'),
(55524, 3, 0, 'I will handle the demons. Elune, guide my arrows!', 12, 0, 100, 0, 0, 25997, 54227, 0, 'Tyrande Whisperwind - Mannoroth aggro'),
(55524, 4, 0, 'Light of Elune, save me!', 12, 0, 100, 0, 0, 25998, 54229, 0, 'Tyrande Whisperwind - Debilitating Flay'),
(55524, 5, 0, 'I will hold them back for now!', 12, 0, 100, 0, 0, 25999, 54231, 0, 'Tyrande Whisperwind - Debilitators dead'),
(55524, 6, 0, 'Illidan, I am out of arrows! Moon goddess, protect us from the darkness, that we may see your light again another night!', 12, 0, 100, 0, 0, 26000, 54258, 0, 'Tyrande Whisperwind - Hand of Elune'),
(55524, 7, 0, 'Illidan...you musn''t!', 14, 0, 100, 0, 0, 26001, 54262, 0, 'Tyrande Whisperwind - Gift of Sargeras 1'),
(55524, 8, 0, 'No! Illidan!', 14, 0, 100, 0, 0, 26002, 54265, 0, 'Tyrande Whisperwind - Gift of Sargeras 2'),
(55524, 9, 0, 'There are too many of them!', 12, 0, 100, 0, 0, 26004, 54609, 0, 'Tyrande Whisperwind - Wrath of Elune'),
(55524, 10, 0, 'Malfurion, he has done it! The portal is collapsing!', 12, 0, 100, 0, 0, 26003, 54270, 0, 'Tyrande Whisperwind - Mannoroth defeated'),
(55570, 0, 0, 'It is being maintained by the will of a powerful demon...Mannoroth.', 12, 0, 100, 0, 0, 26494, 54106, 0, 'Malfurion Stormrage - Intro 1'),
(55570, 1, 0, 'I cannot break his will alone...', 12, 0, 100, 0, 0, 26495, 54107, 0, 'Malfurion Stormrage - Intro 2');
