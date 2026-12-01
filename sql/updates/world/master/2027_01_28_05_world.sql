-- spell_alysrazor_molten_feather_script was bound to 97734 (Summon Unbound Flamerager Aura), a digit slip for 98734
-- (Molten Feather): 98734 is the script effect that 97128 EFFECT_0 triggers, and the id the script's own enum names.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_alysrazor_molten_feather_script';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(98734, 'spell_alysrazor_molten_feather_script');
