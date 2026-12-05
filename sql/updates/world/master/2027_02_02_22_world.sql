-- Trial of Valor: script bindings of Helya's Mythic Corrupted Axion / Corrupted.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (232450, 232350);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(232450, 'spell_helya_corrupted_axion_aura'),
(232350, 'spell_helya_corrupted');
