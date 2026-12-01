-- creature_template: seven 7.3.5 creatures that other tables use but that had no template.
--
-- Startup errors removed (7 lines):
--   "Quest N objective N has non existing creature entry N, quest can't be done." for 123564 / 124365 (quests 47221,
--    47835, 48506, 48507 - the Argus "portal taken" kill credits) and 68782 / 68783 (quest 32317) - 6 of the 7 lines;
--    68780 of quest 32317 is in neither reference and stays.
--   "Creature template (CreatureID: N) does not exist but has a record in `creature_equip_template`" for 56234, 70810,
--    70811 - 3 of the 25 lines.
--
-- Source: AshamaneCore and DestinyCore creature_template (the two dumps have identical rows for all seven), converted
-- to this core's layout: modelid1-4 -> creature_template_model (Probability 1), minlevel / maxlevel / expansion /
-- modifiers / type_flags -> creature_template_difficulty (DifficultyID 0), rank -> Classification. Columns that have no
-- counterpart in the reference keep their defaults (CreatureDifficultyID, ContentTuningID, StringId).
-- Validated: every display id is in CreatureDisplayInfo.db2 7.3.5, every faction in FactionTemplate.db2; all flag,
-- loot, gossip, vehicle and script columns of the seven reference rows are 0 / empty, so nothing else is referenced.
-- InhabitType is 3 (ground + water, the default), so no creature_template_movement row is needed.
--
-- These are invisible triggers / kill credits and three unspawned props; none of them is spawned by this file.
-- The four quests only become completable if something grants the credit - that part needs an in-game test.
--
-- Rows: 7 creature_template, 9 creature_template_model, 7 creature_template_difficulty. Validated with a rolled back
-- dry run on the test database.

DELETE FROM `creature_template` WHERE `entry` IN (56234, 68782, 68783, 70810, 70811, 123564, 124365);
INSERT INTO `creature_template` (`entry`, `KillCredit1`, `KillCredit2`, `name`, `femaleName`, `subname`, `TitleAlt`, `IconName`, `RequiredExpansion`,
    `VignetteID`,
    `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `Classification`, `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`,
    `RangeVariance`,
    `unit_class`, `unit_flags`, `unit_flags2`, `unit_flags3`, `family`, `trainer_class`, `type`, `VehicleId`, `AIName`, `MovementType`, `ExperienceModifier`,
    `RacialLeader`, `movementId`, `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(56234, 0, 0, 'Dam Worker', '', 'Temp Model', NULL, '', 0, 0, 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 0, 7, 0, '', 0, 1, 0, 0, 1,
    0, 0, '', NULL, 16048),
(68782, 0, 0, 'Netherstorm Memory', '', '', NULL, '', 0, 0, 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 0, 10, 0, '', 0, 1, 0, 0, 1,
    0, 0, '', NULL, 17614),
(68783, 0, 0, 'Blade\'s Edge Memory', '', '', NULL, '', 0, 0, 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 0, 10, 0, '', 0, 1, 0, 0, 1,
    0, 0, '', NULL, 17614),
(70810, 0, 0, 'Mushroom', '', '', NULL, '', 0, 0, 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 0, 7, 0, '', 0, 1, 0, 0, 1, 0, 0, '',
    NULL, 17614),
(70811, 0, 0, 'Mushroom', '', '', NULL, '', 0, 0, 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 0, 7, 0, '', 0, 1, 0, 0, 1, 0, 0, '',
    NULL, 17614),
(123564, 0, 0, 'Kill Credit: Portal to Stormwind Taken', '', '', NULL, NULL, 0, 0, 7, 0, 1, 1.14286, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, '',
    0, 1, 0, 0, 1, 0, 0, '', NULL, 0),
(124365, 0, 0, 'Kill Credit: Portal to Orgrimmar Taken', '', '', NULL, NULL, 0, 0, 7, 0, 1, 1.14286, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, '',
    0, 1, 0, 0, 1, 0, 0, '', NULL, 0);

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (56234, 68782, 68783, 70810, 70811, 123564, 124365);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`, `VerifiedBuild`) VALUES
(56234, 0, 15374, 1, 16048),
(56234, 1, 37173, 1, 16048),
(56234, 2, 37174, 1, 16048),
(68782, 0, 11686, 1, 17614),
(68783, 0, 11686, 1, 17614),
(70810, 0, 48469, 1, 17614),
(70811, 0, 48481, 1, 17614),
(123564, 0, 11686, 1, 0),
(124365, 0, 11686, 1, 0);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (56234, 68782, 68783, 70810, 70811, 123564, 124365);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `MinLevel`, `MaxLevel`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`,
    `ArmorModifier`, `DamageModifier`, `TypeFlags`, `TypeFlags2`, `VerifiedBuild`) VALUES
(56234, 0, 1, 1, 4, 1, 1, 1, 1, 0, 0, 16048),
(68782, 0, 1, 1, 0, 1, 1, 1, 1, 1024, 0, 17614),
(68783, 0, 1, 1, 0, 1, 1, 1, 1, 1024, 0, 17614),
(70810, 0, 1, 1, 0, 20, 1, 1, 1, 64, 0, 17614),
(70811, 0, 1, 1, 0, 20, 1, 1, 1, 64, 0, 17614),
(123564, 0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0),
(124365, 0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0);
