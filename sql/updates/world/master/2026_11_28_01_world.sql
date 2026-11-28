-- Broken Shore scenario (map 1460): the demons were never sniffed and still had the placeholder faction 35 and
-- level 1, so the whole scenario was fought against friendly level 1 creatures.
-- Felguard Legionnaire 109604 on the same beach has sniffed values (faction 2780, level 98-110); 2780 is hostile
-- to players and is the enemy group of the scenario's Alliance leaders (faction 2879), and 98-110 matches the
-- LevelScalingMin/Max these creatures already have. Use the same values for the rest.
SET @ENTRIES := '90525,90544,90686,90705,91588,91704,91967,91970,94189,94190,94191,94276,97510,101667,102701,102702,102703,102704,102705,102706,103896,103897,103899,105205,109586,109587,109591,109592,110614,110616,110617';

UPDATE `creature_template` SET `faction`=2780 WHERE FIND_IN_SET(`entry`, @ENTRIES);
UPDATE `creature_template_difficulty` SET `MinLevel`=98, `MaxLevel`=110 WHERE `DifficultyID`=0 AND FIND_IN_SET(`Entry`, @ENTRIES);

-- Felfire Imp, Fiery Trickster and Shadowflame Imp had no level scaling range at all.
UPDATE `creature_template_difficulty` SET `LevelScalingMin`=98, `LevelScalingMax`=110 WHERE `DifficultyID`=0 AND `Entry` IN (103896, 103897, 103899);
