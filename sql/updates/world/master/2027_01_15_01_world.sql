-- Druid, second pass: honor talents and artifact traits (spell_druid.cpp).

-- Honor talents: Crescent Burn (200567) on Moonfire, Dying Stars (232546) on Moonfire and Sunfire, Freedom of the Herd
-- (213200) on the three Stampeding Roars, Overgrowth (203651).
DELETE FROM `spell_script_names` WHERE `spell_id` = 164812 AND `ScriptName` = 'spell_dru_crescent_burn';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (164812, 164815) AND `ScriptName` = 'spell_dru_dying_stars';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (106898, 77761, 77764) AND `ScriptName` = 'spell_dru_freedom_of_the_herd';
DELETE FROM `spell_script_names` WHERE `spell_id` = 203651 AND `ScriptName` = 'spell_dru_overgrowth';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(164812, 'spell_dru_crescent_burn'),
(164812, 'spell_dru_dying_stars'),
(164815, 'spell_dru_dying_stars'),
(106898, 'spell_dru_freedom_of_the_herd'),
(77761, 'spell_dru_freedom_of_the_herd'),
(77764, 'spell_dru_freedom_of_the_herd'),
(203651, 'spell_dru_overgrowth');

-- Artifact abilities and traits: Ashamane's Frenzy (210722), Rage of the Sleeper (200851), Ashamane's Energy (210579) on
-- Tiger's Fury, Feral Instinct (210631) on Berserk and Incarnation: King of the Jungle, Circadian Invocation (238119) on
-- Moonfire and Sunfire, Deep Rooted (238122) on Rejuvenation, Regrowth and Wild Growth.
DELETE FROM `spell_script_names` WHERE `spell_id` = 210722 AND `ScriptName` = 'spell_dru_ashamanes_frenzy';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200851 AND `ScriptName` = 'spell_dru_rage_of_the_sleeper';
DELETE FROM `spell_script_names` WHERE `spell_id` = 5217 AND `ScriptName` = 'spell_dru_tigers_fury';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (106951, 102543) AND `ScriptName` = 'spell_dru_feral_instinct';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (164812, 164815) AND `ScriptName` = 'spell_dru_circadian_invocation';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (774, 155777, 8936, 48438) AND `ScriptName` = 'spell_dru_deep_rooted';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(210722, 'spell_dru_ashamanes_frenzy'),
(200851, 'spell_dru_rage_of_the_sleeper'),
(5217, 'spell_dru_tigers_fury'),
(106951, 'spell_dru_feral_instinct'),
(102543, 'spell_dru_feral_instinct'),
(164812, 'spell_dru_circadian_invocation'),
(164815, 'spell_dru_circadian_invocation'),
(774, 'spell_dru_deep_rooted'),
(155777, 'spell_dru_deep_rooted'),
(8936, 'spell_dru_deep_rooted'),
(48438, 'spell_dru_deep_rooted');
