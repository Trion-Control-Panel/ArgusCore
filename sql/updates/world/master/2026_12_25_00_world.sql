-- Paladin spell pass: spell_script_names.

-- The Fires of Justice: the proc gate belongs on the talent (203316, SPELL_AURA_PROC_TRIGGER_SPELL -> 209785),
-- not on the cost reduction buff it triggers (209785), where it prevented the buff from ever being consumed.
DELETE FROM `spell_script_names` WHERE `spell_id` = 209785 AND `ScriptName` = 'spell_pal_the_fires_of_justice';
DELETE FROM `spell_script_names` WHERE `spell_id` = 203316 AND `ScriptName` = 'spell_pal_the_fires_of_justice';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(203316, 'spell_pal_the_fires_of_justice');

-- Light of Dawn: 185984 is not the heal of 85222 (that is 225311, cast from spell_pal_light_of_dawn);
-- spell_pal_light_of_dawn_trigger no longer exists.
DELETE FROM `spell_script_names` WHERE `spell_id` = 185984 AND `ScriptName` = 'spell_pal_light_of_dawn_trigger';

-- Grand Crusader is not a ranked spell: bind the real id instead of "all ranks of 85043".
DELETE FROM `spell_script_names` WHERE `spell_id` = -85043 AND `ScriptName` = 'spell_pal_grand_crusader';
DELETE FROM `spell_script_names` WHERE `spell_id` = 85043 AND `ScriptName` = 'spell_pal_grand_crusader';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(85043, 'spell_pal_grand_crusader');

-- New scripts.
DELETE FROM `spell_script_names` WHERE `spell_id` = 197646 AND `ScriptName` = 'spell_pal_divine_purpose_holy';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (221883, 221885, 221886, 221887) AND `ScriptName` = 'spell_pal_divine_steed_mount';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (25912, 25914) AND `ScriptName` = 'spell_pal_holy_shock_crit';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200025 AND `ScriptName` = 'spell_pal_beacon_of_virtue';
DELETE FROM `spell_script_names` WHERE `spell_id` = 184689 AND `ScriptName` = 'spell_pal_shield_of_vengeance_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 217020 AND `ScriptName` = 'spell_pal_zeal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 210291 AND `ScriptName` = 'spell_pal_aura_of_mercy';
DELETE FROM `spell_script_names` WHERE `spell_id` = 203797 AND `ScriptName` = 'spell_pal_retribution_aura';
DELETE FROM `spell_script_names` WHERE `spell_id` = 183435 AND `ScriptName` = 'spell_pal_retribution';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(197646, 'spell_pal_divine_purpose_holy'),          -- Divine Purpose (Holy talent)
(221883, 'spell_pal_divine_steed_mount'),           -- Divine Steed (Human, Dwarf)
(221885, 'spell_pal_divine_steed_mount'),           -- Divine Steed (Tauren)
(221886, 'spell_pal_divine_steed_mount'),           -- Divine Steed (Blood Elf)
(221887, 'spell_pal_divine_steed_mount'),           -- Divine Steed (Draenei)
(25912, 'spell_pal_holy_shock_crit'),               -- Holy Shock (damage)
(25914, 'spell_pal_holy_shock_crit'),               -- Holy Shock (heal)
(200025, 'spell_pal_beacon_of_virtue'),             -- Beacon of Virtue (target selection)
(184689, 'spell_pal_shield_of_vengeance_damage'),   -- Shield of Vengeance (damage)
(217020, 'spell_pal_zeal'),                         -- Zeal
(210291, 'spell_pal_aura_of_mercy'),                -- Aura of Mercy (heal)
(203797, 'spell_pal_retribution_aura'),            -- Retribution Aura
(183435, 'spell_pal_retribution');                  -- Retribution

-- Script driven absorb effects that must not act as real absorb shields.
-- 183416 was bound to 'spell_pal_aura_of_sacrifice' by 2026_07_30_05 but the script had been removed since.
DELETE FROM `spell_script_names` WHERE `spell_id` = 183416 AND `ScriptName` = 'spell_pal_aura_of_sacrifice';
DELETE FROM `spell_script_names` WHERE `spell_id` = 203791 AND `ScriptName` = 'spell_pal_last_defender';
DELETE FROM `spell_script_names` WHERE `spell_id` = 229976 AND `ScriptName` = 'spell_pal_blessed_hammer_absorb';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(183416, 'spell_pal_aura_of_sacrifice'),            -- Aura of Sacrifice (EFFECT_4)
(203791, 'spell_pal_last_defender'),                -- Last Defender (EFFECT_3)
(229976, 'spell_pal_blessed_hammer_absorb');        -- Blessed Hammer passive (EFFECT_0)

-- Consecration: the Retribution talent version (205228) has the same effects as 26573 and needs the same script.
DELETE FROM `spell_script_names` WHERE `spell_id` = 205228 AND `ScriptName` = 'spell_pal_consecration';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(205228, 'spell_pal_consecration');

-- Bindings the damage/heal of these abilities depends on, last set by very old updates: make sure they exist.
DELETE FROM `spell_script_names` WHERE `spell_id` = 53385 AND `ScriptName` = 'spell_pal_divine_storm';
DELETE FROM `spell_script_names` WHERE `spell_id` = 85256 AND `ScriptName` = 'spell_pal_templar_s_verdict';
DELETE FROM `spell_script_names` WHERE `spell_id` = 20473 AND `ScriptName` = 'spell_pal_holy_shock';
DELETE FROM `spell_script_names` WHERE `spell_id` = 20271 AND `ScriptName` = 'spell_pal_judgment';
DELETE FROM `spell_script_names` WHERE `spell_id` = 6940 AND `ScriptName` = 'spell_pal_hand_of_sacrifice';
DELETE FROM `spell_script_names` WHERE `spell_id` = 53651 AND `ScriptName` = 'spell_pal_light_s_beacon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(53385, 'spell_pal_divine_storm'),
(85256, 'spell_pal_templar_s_verdict'),
(20473, 'spell_pal_holy_shock'),
(20271, 'spell_pal_judgment'),
(6940, 'spell_pal_hand_of_sacrifice'),
(53651, 'spell_pal_light_s_beacon');
