-- Warlock re-do of The Sixth / The New Blood, staged to the watcher's timeline of Wowhead's acquisition video
-- (warlock re-do, 2026-11-10). The ritual in the Circle, scenario 962's actors and lines, the captives' guards, Nelach in
-- the archive, the Tome on its lectern, Xel'toth at the exit gateway, and Calydus's lines on the landing.
-- Entries from the data: the Circle council and Jagganoth are the copies whose CreatureDifficultyIDs run with Ritssyn
-- 101456 and the Jailer 101460 (101455 Shinfel, 101457 Jubeka, 101468 Jagganoth); 962 keeps 98771 / 99145-99147 / 98831.

-- creature_text: every line from its broadcast_text row, in the order the video plays it
DELETE FROM `creature_text` WHERE `CreatureID` IN (101456, 98797, 101455, 101457, 101468, 98831, 98771, 98836, 101050,
99397, 98878, 99147, 99145, 99146, 99516, 101097);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(101456, 0, 0, 'The sixth is here. Let us begin.', 12, 0, 100, 0, 0, 0, 0, 103743, 0, 'Ritssyn Flamescowl (Circle) - the sixth has come'),
(101456, 1, 0, 'Zelifrax will lead us in the ritual. You have studied the rites, gnome?', 12, 0, 100, 0, 0, 0, 0, 103744, 0, 'Ritssyn Flamescowl (Circle) - Zelifrax leads'),
(101456, 2, 0, 'Keep focused... I sense a being of great power on the other side...', 12, 0, 100, 0, 0, 0, 0, 103753, 0, 'Ritssyn Flamescowl (Circle) - a great power beyond'),
(101456, 3, 0, 'Zelifrax!', 12, 0, 100, 0, 0, 0, 0, 103755, 0, 'Ritssyn Flamescowl (Circle) - snaps the gnome''s name'),
(98797, 0, 0, 'Yeah, yeah. Don''t worry about me, hothead! I know what needs to be done.', 12, 0, 100, 0, 0, 0, 0, 103745, 0, 'Zelifrax Wobblepox - knows the job'),
(98797, 1, 0, 'Akris nor-menoth!', 12, 0, 100, 0, 0, 0, 0, 103746, 0, 'Zelifrax Wobblepox - incantation 1'),
(98797, 2, 0, 'I need everyone to channel on the portal. This ritual requires our unwavering concentration!', 12, 0, 100, 0, 0, 0, 0, 103747, 0, 'Zelifrax Wobblepox - channel on the portal'),
(98797, 3, 0, 'Your power is impressive, warlock. The ritual begins!', 12, 0, 100, 0, 0, 0, 0, 103750, 0, 'Zelifrax Wobblepox - the ritual begins'),
(98797, 4, 0, 'Kirest-alak yrthog norush...', 12, 0, 100, 0, 0, 0, 0, 103764, 0, 'Zelifrax Wobblepox - incantation 2'),
(98797, 5, 0, 'Gal nortalesh da val...', 12, 0, 100, 0, 0, 0, 0, 103752, 0, 'Zelifrax Wobblepox - incantation 3'),
(98797, 6, 0, 'Zor-arik var... um... telosh?', 12, 0, 100, 0, 0, 0, 0, 103754, 0, 'Zelifrax Wobblepox - incantation 4'),
(98797, 7, 0, 'Uh... or was it teloth? I''m always mixing those up!', 12, 0, 100, 0, 0, 0, 0, 103756, 0, 'Zelifrax Wobblepox - mixes the words up'),
(98797, 8, 0, 'It is I, Zelifrax Wobblepox! You will serve me, demon!', 12, 0, 100, 0, 0, 0, 0, 103759, 0, 'Zelifrax Wobblepox - commands the demon'),
(98797, 9, 0, 'Aieeeeee!', 14, 0, 100, 0, 0, 0, 0, 103761, 0, 'Zelifrax Wobblepox - death scream'),
(101455, 0, 0, 'It''s not our concentration that should concern you. Let us hope our newest addition can keep up.', 12, 0, 100, 0, 0, 0, 0, 103748, 0, 'Shinfel Blightsworn (Circle) - worry about the newcomer'),
(101455, 1, 0, 'What are you waiting for, new blood? Begin!', 12, 0, 100, 0, 0, 0, 0, 103749, 0, 'Shinfel Blightsworn (Circle) - begin'),
(101457, 0, 0, 'Be prepared! We''re reaching deeper into the Nether than ever before. Who knows what we may find!', 12, 0, 100, 0, 0, 0, 0, 103751, 0, 'Jubeka Shadowbreaker (Circle) - deeper into the Nether'),
(101457, 1, 0, 'No! The portal!', 12, 0, 100, 0, 0, 0, 0, 103757, 0, 'Jubeka Shadowbreaker (Circle) - the portal'),
(101468, 0, 0, 'Who dares summon me?!', 14, 0, 100, 0, 0, 0, 0, 103758, 0, 'Jagganoth (Circle) - who summons me'),
(101468, 1, 0, 'Trifling gnome! I think not!', 14, 0, 100, 0, 0, 0, 0, 103760, 0, 'Jagganoth (Circle) - scorns the gnome'),
(101468, 2, 0, 'Foolish mortals! You think yourselves worthy to enslave the mighty Jagganoth?', 14, 0, 100, 0, 0, 0, 0, 103762, 0, 'Jagganoth (Circle) - foolish mortals'),
(101468, 3, 0, 'It is you who will be made to serve!', 14, 0, 100, 0, 0, 0, 0, 103763, 0, 'Jagganoth (Circle) - you will serve me'),
(98771, 0, 0, 'So, the new blood awakens. You were spared the brunt of the pit lord''s assault. A pity the rest of us... weren''t so lucky...', 12, 0, 100, 0, 0, 0, 0, 100640, 0, 'Ritssyn Flamescowl (prisoner) - the new blood wakes'),
(98771, 1, 0, 'We would seem to be Jagganoth''s prisoners on some forsaken Legion world. Imagine the horrors he has planned for us...', 12, 0, 100, 0, 0, 0, 0, 100641, 0, 'Ritssyn Flamescowl (prisoner) - Jagganoth''s prisoners'),
(98771, 2, 0, 'Personally, I would prefer to avoid such torment.', 12, 0, 100, 0, 0, 0, 0, 100642, 0, 'Ritssyn Flamescowl (prisoner) - skip the torment'),
(98771, 3, 0, 'Ungh! Pain... hard to... focus...', 12, 0, 100, 0, 0, 0, 0, 100673, 0, 'Ritssyn Flamescowl (prisoner) - barely focus'),
(98771, 4, 0, 'Quickly! Before our jailer turns his attention to us. You may be able to control him long enough...', 12, 0, 100, 0, 0, 0, 0, 100674, 0, 'Ritssyn Flamescowl (prisoner) - control the jailer'),
(98771, 5, 0, 'A scream sounds from the top of the pit.', 41, 0, 100, 0, 0, 0, 0, 100680, 0, 'Ritssyn Flamescowl (prisoner) - a scream from the top of the pit'),
(98771, 6, 0, 'That was Jubeka! The others might yet live!', 12, 0, 100, 0, 0, 0, 0, 100681, 0, 'Ritssyn Flamescowl (prisoner) - that was Jubeka'),
(98771, 7, 0, 'I am... too wounded to go with you, warlock. Find the others. Together... you might survive this.', 12, 0, 100, 0, 0, 0, 0, 100682, 0, 'Ritssyn Flamescowl (prisoner) - find the others'),
(98771, 8, 0, 'Leave me! Ritssyn Flamescowl is no one''s burden!', 12, 0, 100, 0, 0, 0, 0, 100683, 0, 'Ritssyn Flamescowl (prisoner) - leave me'),
(98836, 0, 0, 'I... obey...', 12, 0, 100, 0, 0, 0, 0, 101101, 0, 'Beshtal - obeys'),
(98836, 1, 0, 'What trickery is this? No one escapes my cells!', 14, 0, 100, 0, 0, 0, 0, 100678, 0, 'Beshtal - a prisoner left his cells'),
(98836, 2, 0, 'Jagganoth will... end you...', 12, 0, 100, 0, 0, 0, 0, 122631, 0, 'Beshtal - dying'),
(101050, 0, 0, 'Wait! Please don''t hurt Calydus!', 12, 0, 100, 0, 0, 0, 0, 100800, 0, 'Calydus (prison) - don''t hurt Calydus'),
(101050, 1, 0, 'Calydus is servant to the cruel, cruel Jagganoth. He abuses and mocks poor Calydus. But you! You could be his undoing!', 12, 0, 100, 0, 0, 0, 0, 100802, 0, 'Calydus (prison) - servant to Jagganoth'),
(101050, 2, 0, 'Calydus will distract sentries. Find your friends. We will meet again soon!', 12, 0, 100, 0, 0, 0, 0, 100803, 0, 'Calydus (prison) - will distract the guards'),
(101050, 3, 0, 'This way! Over here!', 14, 0, 100, 0, 0, 0, 0, 100907, 0, 'Calydus (prison) - this way'),
(101050, 4, 0, 'Calydus is a friend, you will see! Jagganoth hunts powerful weapons. Friend could use these weapons to rule this place!', 12, 0, 100, 0, 0, 0, 0, 100909, 0, 'Calydus (prison) - a friend'),
(101050, 5, 0, 'You must trust Calydus! Come to the archives! It''s not far!', 12, 0, 100, 0, 0, 0, 0, 100913, 0, 'Calydus (prison) - the archives are close'),
(101050, 6, 0, 'Here! This is the tome you seek, friend!', 12, 0, 100, 0, 0, 0, 0, 103457, 0, 'Calydus (prison) - here is the tome'),
(101050, 7, 0, 'Take it! Then we can leave this place before Jagganoth finds us!', 12, 0, 100, 0, 0, 0, 0, 103458, 0, 'Calydus (prison) - take it and go'),
(101050, 8, 0, 'Flee, friend! We must escape through the gateway!', 14, 0, 100, 0, 0, 0, 0, 103429, 0, 'Calydus (prison) - flee through the gateway'),
(101050, 9, 0, 'The path is clear! Hurry!', 14, 0, 100, 0, 0, 0, 0, 103433, 0, 'Calydus (prison) - the way is open'),
(99397, 0, 0, 'A prisoner has escaped!', 14, 0, 100, 0, 0, 0, 0, 100804, 0, 'Dreadscar Sunderer - a prisoner escaped'),
(98878, 0, 0, 'Your silence cannot last forever, worgen!', 12, 0, 100, 0, 0, 0, 0, 100868, 0, 'Dreadscar Torturer - the silent worgen'),
(98878, 1, 0, 'Savor your words while your mind can still form them, worm!', 12, 0, 100, 0, 0, 0, 0, 100866, 0, 'Dreadscar Torturer - her mind'),
(99147, 0, 0, 'I was... nearly food for the hounds. Thank you.', 12, 0, 100, 0, 0, 0, 0, 100871, 0, 'Jubeka Shadowbreaker - nearly hound food'),
(99147, 1, 0, 'Wait... where is Ritssyn?', 12, 0, 100, 0, 0, 0, 0, 100893, 0, 'Jubeka Shadowbreaker - where is Ritssyn'),
(99147, 2, 0, 'Then it''s decided. Let''s keep moving.', 12, 0, 100, 0, 0, 0, 0, 100897, 0, 'Jubeka Shadowbreaker - keep moving'),
(99147, 3, 0, 'Slow down, Shinfel. How do we know we can trust this thing?', 12, 0, 100, 0, 0, 0, 0, 100912, 0, 'Jubeka Shadowbreaker - can we trust it'),
(99147, 4, 0, 'I don''t know. I''ve got a bad feeling about this.', 12, 0, 100, 0, 0, 0, 0, 100969, 0, 'Jubeka Shadowbreaker - a bad feeling'),
(99147, 5, 0, 'This is amazing! Think of all we could learn from these tomes!', 12, 0, 100, 0, 0, 0, 0, 103455, 0, 'Jubeka Shadowbreaker - what the tomes could teach'),
(99147, 6, 0, 'Shinfel! No!', 14, 0, 100, 0, 0, 0, 0, 103359, 0, 'Jubeka Shadowbreaker - Shinfel'),
(99147, 7, 0, 'Zinnin, look out!', 14, 0, 100, 0, 0, 0, 0, 103422, 0, 'Jubeka Shadowbreaker - warns Zinnin'),
(99147, 8, 0, 'Zinnin...', 12, 0, 100, 0, 0, 0, 0, 103431, 0, 'Jubeka Shadowbreaker - Zinnin'),
(99147, 9, 0, 'Oh no!', 14, 0, 100, 0, 0, 0, 0, 103440, 0, 'Jubeka Shadowbreaker - dismay'),
(99147, 10, 0, 'Ungh! Press on, warlock... close the portal!', 12, 0, 100, 0, 0, 0, 0, 103364, 0, 'Jubeka Shadowbreaker - close the portal'),
(99145, 0, 0, '...', 12, 0, 100, 0, 0, 0, 0, 100869, 0, 'Zinnin Smythe - silence (pillar)'),
(99145, 1, 0, '...', 12, 0, 100, 0, 0, 0, 0, 100895, 0, 'Zinnin Smythe - silence (passage)'),
(99146, 0, 0, 'Is that the best you''ve got, demon? I thought your kind knew how to torture. Pathetic!', 12, 0, 100, 0, 0, 0, 0, 100865, 0, 'Shinfel Blightsworn - weak torture'),
(99146, 1, 0, 'I appreciate the assistance, warlock. These demons are dreadfully boring.', 12, 0, 100, 0, 0, 0, 0, 100867, 0, 'Shinfel Blightsworn - thanks'),
(99146, 2, 0, 'The orc was gravely injured and cannot follow. No matter. We four should suffice to control that pit lord. That is still our goal, yes?', 12, 0, 100, 0, 0, 0, 0, 100894, 0, 'Shinfel Blightsworn - the orc is too hurt'),
(99146, 3, 0, 'Fine, stubborn worgen! Escape shall be our first priority. But if the opportunity to enslave the demon presents itself, I say we take it!', 12, 0, 100, 0, 0, 0, 0, 100896, 0, 'Shinfel Blightsworn - enslave him if we can'),
(99146, 4, 0, 'What is this miserable creature?', 12, 0, 100, 0, 0, 0, 0, 100908, 0, 'Shinfel Blightsworn - what is this wretched thing'),
(99146, 5, 0, 'Rule? I like the sound of that.', 12, 0, 100, 0, 0, 0, 0, 100911, 0, 'Shinfel Blightsworn - ruling'),
(99146, 6, 0, 'Not to mention the power they could give us...', 12, 0, 100, 0, 0, 0, 0, 103456, 0, 'Shinfel Blightsworn - the power'),
(99146, 7, 0, 'It would appear we''ve been discovered.', 12, 0, 100, 0, 0, 0, 0, 103355, 0, 'Shinfel Blightsworn - discovered'),
(99146, 8, 0, 'Ungh... Unhand me, wretch!', 12, 0, 100, 0, 0, 0, 0, 103357, 0, 'Shinfel Blightsworn - struggles'),
(99516, 0, 0, 'I see... intruders!', 14, 0, 100, 0, 0, 0, 0, 103453, 0, 'Nelach, the All-Seeing - intruders'),
(99516, 1, 0, 'I see... nothing...', 12, 0, 100, 0, 0, 0, 0, 103454, 0, 'Nelach, the All-Seeing - death'),
(98831, 0, 0, 'Insolent wretches!', 14, 0, 100, 0, 0, 0, 0, 103354, 3, 'Jagganoth (962) - insolent'),
(98831, 1, 0, 'Did you think you could escape my grasp so easily?', 14, 0, 100, 0, 0, 0, 0, 103356, 3, 'Jagganoth (962) - slip away'),
(98831, 2, 0, 'Haughty warlocks! You presume to issue commands to my kind! Face the consequences for your insolence!', 14, 0, 100, 0, 0, 0, 0, 103358, 3, 'Jagganoth (962) - command my kind'),
(98831, 3, 0, 'I will smash you like the insignificant gnats you are!', 14, 0, 100, 0, 0, 0, 0, 103360, 3, 'Jagganoth (962) - like gnats'),
(98831, 4, 0, 'Burn! Burn in fel fire!', 14, 0, 100, 0, 0, 0, 0, 103361, 3, 'Jagganoth (962) - fel fire'),
(98831, 5, 0, 'Your skull will make a fine trophy!', 14, 0, 100, 0, 0, 0, 0, 103363, 3, 'Jagganoth (962) - a skull trophy (talking head in the video)'),
(98831, 6, 0, 'I will burn you to cinders!', 14, 0, 100, 0, 0, 0, 0, 103365, 3, 'Jagganoth (962) - burn to ash (talking head in the video)'),
(98831, 7, 0, 'This is not over, warlock! I will see the end of you!', 14, 0, 100, 0, 0, 0, 0, 103366, 3, 'Jagganoth (962) - not over (talking head in the video)'),
(101097, 0, 0, 'You did it, friend! The portal is closed! He cannot pursue us here.', 12, 0, 100, 0, 0, 0, 0, 103567, 0, 'Calydus (Circle) - they did it'),
(101097, 1, 0, 'We must find the weapon so that Jagganoth can be defeated! The book is the key!', 12, 0, 100, 0, 0, 0, 0, 103568, 0, 'Calydus (Circle) - find the weapon');

-- levels: the new actors were level 1 with no scaling (the warlock opening's shape)
UPDATE `creature_template_difficulty` SET `MinLevel`=110, `MaxLevel`=110, `LevelScalingMin`=98, `LevelScalingMax`=110
WHERE `DifficultyID`=0 AND `Entry` IN (98878, 99397, 99516, 101468);

-- 962 spawns. The captives hang 3 yd up on their spike pillars; 98831 is summoned at the archive now; the archive's
-- Raider becomes Nelach; Xel'toth stands before the exit gateway
DELETE FROM `creature` WHERE `guid` = 15220009;
UPDATE `creature` SET `position_z` = 224.21 WHERE `guid` = 15220002;
UPDATE `creature` SET `position_z` = 224.40 WHERE `guid` = 15220003;
UPDATE `creature` SET `position_z` = 225.95 WHERE `guid` = 15220004;
UPDATE `creature` SET `id` = 99516, `ScriptName` = 'npc_nelach_the_all_seeing' WHERE `guid` = 15220008;
UPDATE `creature` SET `position_x` = 3087.00, `position_y` = 858.00, `position_z` = 244.50, `orientation` = 1.57 WHERE `guid` = 15220007;
DELETE FROM `creature` WHERE `guid` BETWEEN 15220011 AND 15220014;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(15220011, 99397, 1522, 0, 0, '12', 0, 0, 0, -1, 0, 0, 3012.50, 1166.50, 221.35, 3.80, 86400, 0, 0, 0, 0, 0, 0, 0, 'npc_dreadscar_captive_guard', NULL, 0),
(15220012, 98813, 1522, 0, 0, '12', 0, 0, 0, -1, 0, 0, 3008.50, 1165.50, 221.30, 3.80, 86400, 0, 0, 0, 0, 0, 0, 0, 'npc_dreadscar_captive_guard', NULL, 0),
(15220013, 98878, 1522, 0, 0, '12', 0, 0, 0, -1, 0, 0, 3019.20, 1147.00, 221.40, 1.40, 86400, 0, 0, 0, 0, 0, 0, 0, 'npc_dreadscar_captive_guard', NULL, 0),
(15220014, 98878, 1522, 0, 0, '12', 0, 0, 0, -1, 0, 0, 3034.50, 1113.50, 222.60, 0.90, 86400, 0, 0, 0, 0, 0, 0, 0, 'npc_dreadscar_captive_guard', NULL, 0);

-- the fel-flame wall across the passage (the data's "Fel Wall" 243492, display 26055 6fx_firewall_doorfel) and the Tome
-- on the archive's central lectern (custom chest, display 27637 7lg_legion_book02; not selectable until Nelach falls)
DELETE FROM `gameobject_template` WHERE `entry` = 1522002;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `Data2`, `Data3`, `ScriptName`, `VerifiedBuild`) VALUES
(1522002, 3, 27637, 'Tome of Blighted Implements', '', '', '', 1, 43, 1522002, 0, 1, '', 0);
DELETE FROM `gameobject_template_addon` WHERE `entry` = 1522002;
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES (1522002, 0, 16);
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 1522002;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(1522002, 0, 132512, 100, 0, 1, 0, 1, 1, 'Tome of Blighted Implements');
DELETE FROM `gameobject` WHERE `guid` IN (15220001, 15220002);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(15220001, 243492, 1522, 0, 0, '12', 0, 0, 0, -1, 3045.00, 1086.50, 226.50, 5.84, 0, 0, 0.219784, -0.975549, 86400, 255, 1, '', NULL, 0),
(15220002, 1522002, 1522, 0, 0, '12', 0, 0, 0, -1, 3062.00, 925.50, 251.50, 3.30, 0, 0, 0.996865, -0.079121, 86400, 255, 1, '', NULL, 0);

-- the new 962 actors are hidden on The Heart of the Dreadscar (998 shares the map), like the rest of 962
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND ((`SourceGroup` = 3 AND `SourceEntry` IN (99397, 98813, 98878, 99516))
  OR (`SourceGroup` = 5 AND `SourceEntry` IN (243492, 1522002)));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(32, 3, 99397, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Dreadscar Sunderer: not in 998'),
(32, 3, 98813, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Bloodscent Felhound: not in 998'),
(32, 3, 98878, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Dreadscar Torturer: not in 998'),
(32, 3, 99516, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Nelach: not in 998'),
(32, 5, 243492, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Fel Wall: not in 998'),
(32, 5, 1522002, 0, 0, 47, 0, 40731, 8, 0, 1, '962 Tome of Blighted Implements: not in 998');

-- spell targets: the council's Fel Ritual channels on the World Trigger in the gateway; Jagganoth's Grab Zelifrax
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (199426, 200016);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 199426, 0, 0, 31, 0, 3, 22515, 0, 0, 'Fel Ritual: the World Trigger in the ritual gateway'),
(13, 1, 200016, 0, 0, 31, 0, 3, 98797, 0, 0, 'Grab Zelifrax: Zelifrax');

-- Exit Teleport lands on the grate's centre, beside Calydus (13:20)
UPDATE `spell_target_position` SET `PositionX` = -855.50, `PositionY` = 4452.00, `PositionZ` = 696.70, `Orientation` = 2.10
WHERE `ID` = 196340 AND `EffectIndex` = 1;
