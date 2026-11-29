-- Death Knight: Horn of Winter, Murderous Efficiency and Blood Tap ready their runes through the engine's energize effect now
DELETE FROM `spell_script_names` WHERE `spell_id` IN (57330, 207062, 221699) AND `ScriptName` = 'spell_dk_gain_runes';
