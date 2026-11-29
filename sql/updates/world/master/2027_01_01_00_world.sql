-- Demon Hunter Metamorphosis: the two Leech scripts are removed from the core. The Leech effects of 162264 and
-- 187827 are SPELL_AURA_MOD_LEECH, now applied by the engine, and Soul Rending (204909 / 217996) raises them
-- through its own spell modifier. The scripts added the same amounts a second time.
DELETE FROM `spell_script_names` WHERE `spell_id` = 162264 AND `ScriptName` = 'spell_dh_metamorphosis_buffs';
DELETE FROM `spell_script_names` WHERE `spell_id` = 187827 AND `ScriptName` = 'spell_dh_metamorphosis_buffs_veng';
