-- The two Holy Shock visual scripts play SpellVisual ids 83731 / 83732 / 83880 / 83881, which belong to a later
-- expansion (the highest SpellVisual id in 7.3.5.26972 is 74691), so they fail validation at every startup and were
-- never attached. The 7.3.5 client plays the visuals of 25912 / 25914 itself (SpellXSpellVisual 71330 / 38859).
DELETE FROM `spell_script_names` WHERE `spell_id` = 25912 AND `ScriptName` = 'spell_pal_holy_shock_damage_visual';
DELETE FROM `spell_script_names` WHERE `spell_id` = 25914 AND `ScriptName` = 'spell_pal_holy_shock_heal_visual';
