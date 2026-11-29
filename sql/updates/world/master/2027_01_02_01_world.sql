-- Shaman: Flame Shock (188389) gets its Maelstrom duration from the engine now, its script had nothing else to do
DELETE FROM `spell_script_names` WHERE `spell_id` = 188389 AND `ScriptName` = 'spell_sha_flame_shock';
