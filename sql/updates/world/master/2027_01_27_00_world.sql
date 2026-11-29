-- Pandaren faction choice (quest 31450 "A New Fate")
-- 108897 opens the faction selection frame, 113244 / 113245 are cast once the player chose and
-- trigger the bind + teleport spell of the chosen capital when their screen effect expires
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pandaren_faction_choice', 'spell_faction_choice_trigger');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(108897, 'spell_pandaren_faction_choice'),
(113244, 'spell_faction_choice_trigger'),
(113245, 'spell_faction_choice_trigger');

-- 116957 Pandaren Alliance Teleport / 116962 Pandaren Horde Teleport: destination of the bind (effect 0)
-- and of the teleport (effect 1); only added when missing
INSERT IGNORE INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `VerifiedBuild`) VALUES
(116957, 0, 0, -9128.09, 388.54, 91.163, 0),
(116957, 1, 0, -9128.09, 388.54, 91.163, 0),
(116962, 0, 1, 1361.95, -4375.25, 26.0891, 20886),
(116962, 1, 1, 1361.95, -4375.25, 26.0891, 20886);
