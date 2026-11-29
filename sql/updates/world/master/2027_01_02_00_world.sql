-- Demon Hunter: Fel Rush damage (192611) no longer needs its width script, the engine's line check now halves Width itself
DELETE FROM `spell_script_names` WHERE `spell_id` = 192611 AND `ScriptName` = 'spell_dh_fel_rush_damage';
