-- creature_trainer: six Legion trainers that were left out of 2027_01_31_64 because their spell list could not be matched.
-- The owner confirmed on warcraft.wiki.gg (2026-12-01) what each of them trains and that they were added in 7.0.3; our
-- own sniffed creature_template subnames say the same (Mining / Engineering / Archaeology / Portal Trainer).
-- Each is bound to the trainer id that the same profession's existing trainers use here (the spell lists are our own
-- rows), in the (creature, trainer, 0, 0) form of the other Legion trainers:
--   93189 Mama Diggs (Dalaran) and 93691 Ronos Ironhorn (Highmountain) - mining, trainer 91 (as Gelman Stonehand 5513)
--   92194 Timofey Oshenko (Dalaran) - engineering, trainer 407 (as Lilliam Sparkspindle 5518)
--   93538 Dariness the Learned (Dalaran) - archaeology, trainer 373 (as Harrison Jones 44238)
--   108825 Conjurer Margoss (Margoss's Retreat) - fishing, trainer 10 (as Arnold Leland 5493)
--   96786 Archmage Celindra (Dalaran) - portals, trainer 114 through gossip menu 9777, exactly like her Northrend copy 29156
-- Binding to these trainer ids is an inference from the profession, not sniffed per NPC.
DELETE FROM `creature_trainer` WHERE `CreatureID` IN (93189, 93691, 92194, 93538, 108825, 96786);
INSERT INTO `creature_trainer` (`CreatureID`, `TrainerID`, `MenuID`, `OptionID`) VALUES
(93189, 91, 0, 0),
(93691, 91, 0, 0),
(92194, 407, 0, 0),
(93538, 373, 0, 0),
(108825, 10, 0, 0),
(96786, 114, 9777, 0);

-- trainer flag (16) for the two mining trainers that only had the quest giver flag
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16 WHERE `entry` IN (93189, 93691);
