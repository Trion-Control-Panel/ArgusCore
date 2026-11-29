-- Demon Hunter spell script bindings

-- Chaos Nova (179057): damage comes from the spell's own attack power coefficient (1.25),
-- the script doubled it and was removed
DELETE FROM `spell_script_names` WHERE `spell_id`=179057 AND `ScriptName`='spell_dh_chaos_nova';

-- Fel Devastation heal (212106): heals by its own attack power coefficient (2.5), script removed
DELETE FROM `spell_script_names` WHERE `spell_id`=212106 AND `ScriptName`='spell_dh_fel_devastation_heal';

-- Fiery Brand (204022): the absorb script hooked SPELL_AURA_SCHOOL_ABSORB on a PERIODIC_DUMMY effect
-- and could never run; script removed
DELETE FROM `spell_script_names` WHERE `spell_id`=204022 AND `ScriptName`='spell_dh_fiery_brand_absorb';

-- Burning Alive: talent aura remembers the branded target, 207771 spreads the brand from it
DELETE FROM `spell_script_names` WHERE `spell_id`=207739 AND `ScriptName`='spell_dh_burning_alive_talent';
DELETE FROM `spell_script_names` WHERE `spell_id`=207771 AND `ScriptName`='spell_dh_fiery_brand_dot';
-- Chaos Cleave (Havoc talent)
DELETE FROM `spell_script_names` WHERE `spell_id`=206475 AND `ScriptName`='spell_dh_chaos_cleave';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(207739, 'spell_dh_burning_alive_talent'),
(207771, 'spell_dh_fiery_brand_dot'),
(206475, 'spell_dh_chaos_cleave');
