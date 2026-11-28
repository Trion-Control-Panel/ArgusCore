-- Enter the Illidari: Coilskar (40379): the Ashtongue Mystic (99914) had its gossip flag but no menu linked, so the
-- flag was hidden and the Mystic could not be talked to. Menu 19015, its option and scripts already exist.
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=99914 AND `MenuID`=19015;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(99914, 19015, 0);

-- Azurewing Repose: both versions of Senegos were shown at once, because the phase of the healed one (4439) was
-- true for players who still see him in pain (4438). Show 4439 once The Nightborne Prince (37861) is rewarded.
-- The Senegos in pain (89975) gives Those Who Remember (37690).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=4439 AND `SourceEntry`=7334 AND `ElseGroup`=0 AND `ConditionValue1`=37861;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(26, 4439, 7334, 0, 0, 47, 0, 37861, 64, 0, 0, 'Apply Phase 4439 if Quest 37861 is rewarded');

DELETE FROM `creature_queststarter` WHERE `id`=89975 AND `quest`=37690;
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(89975, 37690, 0);

-- Karazhan, Archmage Khadgar (113986): only had the quest giver flag, so a click never opened menu 20457, which In
-- the Blink of an Eye (44663 / 44184) needs. Option 1 of that menu cast 227861, which requires area 7881 and fails
-- silently here because the city's spot over Deadwind Pass is read as Karazhan; play its scene 1449 directly.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=113986;
UPDATE `smart_scripts` SET `action_type`=129, `action_param1`=1449, `action_param2`=0, `comment`='Archmage Khadgar - On gossip option 1 selected - Play Teleport Dalaran Scene' WHERE `entryorguid`=113986 AND `source_type`=0 AND `id`=1;
