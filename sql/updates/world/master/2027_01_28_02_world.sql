-- Fel Barrage (211053) has no charges in 7.3.5: the damage spell 211052 no longer needs a script that scaled it by
-- the number of banked charges (spell_dh_fel_barrage_damage was removed from the core).
DELETE FROM `spell_script_names` WHERE `spell_id` = 211052 AND `ScriptName` = 'spell_dh_fel_barrage_damage';
