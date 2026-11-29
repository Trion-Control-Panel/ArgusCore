-- Monk spell script bindings, 7.3.5 pass.

-- Scripts removed from spell_monk.cpp (their rows would point at missing scripts):
--  130654 Chi Burst heal: the script added the attack power coefficient on top of the engine's own
--  115175 Soothing Mist: only cast a visual (125955) that does not exist in this build
--  116694 Effuse: pre-Legion Surging Mist redirect to the Soothing Mist target
--  140023 Ring of Peace: pre-Legion silence/disarm version, the id does not exist in this build
--  116849 / 399230 Burst of Life: later-expansion talent, script removed earlier but still bound
DELETE FROM `spell_script_names` WHERE `spell_id` = 130654 AND `ScriptName` = 'spell_monk_chi_burst_heal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 115175 AND `ScriptName` = 'spell_monk_soothing_mist';
DELETE FROM `spell_script_names` WHERE `spell_id` = 116694 AND `ScriptName` = 'spell_monk_surging_mist';
DELETE FROM `spell_script_names` WHERE `spell_id` = 140023 AND `ScriptName` = 'spell_monk_ring_of_peace_aura';
DELETE FROM `spell_script_names` WHERE `spell_id` = 116849 AND `ScriptName` = 'spell_monk_burst_of_life';
DELETE FROM `spell_script_names` WHERE `spell_id` = 399230 AND `ScriptName` = 'spell_monk_burst_of_life_heal';

-- Brewmaster: Ironskin Brew buff (215479), brew cooldown reduction on Tiger Palm, Fortifying Brew health,
-- nearest-target pick for Expel Harm's damage
DELETE FROM `spell_script_names` WHERE `spell_id` = 115308 AND `ScriptName` = 'spell_monk_ironskin_brew';
DELETE FROM `spell_script_names` WHERE `spell_id` = 100780 AND `ScriptName` = 'spell_monk_tiger_palm';
DELETE FROM `spell_script_names` WHERE `spell_id` = 120954 AND `ScriptName` = 'spell_monk_fortifying_brew_aura';
DELETE FROM `spell_script_names` WHERE `spell_id` = 115129 AND `ScriptName` = 'spell_monk_expel_harm_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115308, 'spell_monk_ironskin_brew'),
(100780, 'spell_monk_tiger_palm'),
(120954, 'spell_monk_fortifying_brew_aura'),
(115129, 'spell_monk_expel_harm_damage');

-- Windwalker: Combo Strikes state holder on the mastery aura (replaces a file-scope map), Combo Breaker,
-- and the aura (196742) that makes Whirling Dragon Punch castable, granted from Fists of Fury / Rising Sun Kick
DELETE FROM `spell_script_names` WHERE `spell_id` = 115636 AND `ScriptName` = 'spell_monk_mastery_combo_strikes_aura';
DELETE FROM `spell_script_names` WHERE `spell_id` = 137384 AND `ScriptName` = 'spell_monk_combo_breaker';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (113656, 107428) AND `ScriptName` = 'spell_monk_whirling_dragon_punch_enabler';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115636, 'spell_monk_mastery_combo_strikes_aura'),
(137384, 'spell_monk_combo_breaker'),
(113656, 'spell_monk_whirling_dragon_punch_enabler'),
(107428, 'spell_monk_whirling_dragon_punch_enabler');

-- Mistweaver: Mastery: Gust of Mists
DELETE FROM `spell_script_names` WHERE `spell_id` = 117907 AND `ScriptName` = 'spell_monk_mastery_gust_of_mists';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(117907, 'spell_monk_mastery_gust_of_mists');

-- Proc conditions for the two new proc scripts; the scripts filter by spell id themselves.
--  137384 Combo Breaker: harmful abilities done (0x10 melee class | 0x1000 no class | 0x10000 magic class), on hit
--  117907 Mastery: Gust of Mists: helpful spells done (0x400 no class | 0x4000 magic class), on hit
DELETE FROM `spell_proc` WHERE `SpellId` IN (137384, 117907);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(137384,0,53,0,0,0,0,69648,0,0,2,0,0,0,0,0,0,0),
(117907,0,53,0,0,0,0,17408,0,0,2,0,0,0,0,0,0,0);
