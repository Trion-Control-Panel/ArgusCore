-- Demon Hunter: Fel Rush damage (192611) hit a line twice as wide as its Width (10 yd): limit it to half the width per side
DELETE FROM `spell_script_names` WHERE `spell_id` = 192611 AND `ScriptName` = 'spell_dh_fel_rush_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192611, 'spell_dh_fel_rush_damage');
