-- Death Knight spell pass: script bindings for the fixes in spell_dk.cpp.

-- Sudden Doom: the Death Coil gate belongs on the buff (81340, "your next Death Coil costs no
-- Runic Power"), not on the passive (49530), whose proc comes from auto attacks. Bound to the
-- passive it rejected every auto attack, so Sudden Doom never triggered.
DELETE FROM `spell_script_names` WHERE `spell_id` = 49530 AND `ScriptName` = 'spell_dk_sudden_doom';
DELETE FROM `spell_script_names` WHERE `spell_id` = 81340 AND `ScriptName` = 'spell_dk_sudden_doom';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(81340, 'spell_dk_sudden_doom');

-- Asphyxiate: the script is removed. The stun is the spell's own effect; the script made the
-- Death Knight cast a self-targeted root + stun (93422) and so stunned himself.
DELETE FROM `spell_script_names` WHERE `spell_id` = 108194 AND `ScriptName` = 'spell_dk_asphyxiate';

-- Frost Fever (195621): the script is removed. It rolled the effect value (5, the Runic Power of
-- the tooltip) as a second chance on top of the aura's 20% proc chance. The spell_proc row stays.
DELETE FROM `spell_script_names` WHERE `spell_id` = 195621 AND `ScriptName` = 'spell_dk_frost_fever_proc';

-- Outbreak: the miasma aura on the target (196782) pulses the spread spell 196780, which was
-- bound already but never cast. Debilitating Infestation's slow (208278) has a positive value.
DELETE FROM `spell_script_names` WHERE `spell_id` = 196782 AND `ScriptName` = 'spell_dk_outbreak_periodic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 208278 AND `ScriptName` = 'spell_dk_debilitating_infestation';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(196782, 'spell_dk_outbreak_periodic'),
(208278, 'spell_dk_debilitating_infestation');

-- Scourge Strike: its Shadow half (70890) and the talent that replaces it (Clawing Shadows,
-- 207311) share the script: wound burst for 207311, single target outside Death and Decay for all.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (70890, 207311) AND `ScriptName` = 'spell_dk_scourge_strike';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(70890, 'spell_dk_scourge_strike'),
(207311, 'spell_dk_scourge_strike');

-- Frost: Howling Blast's area damage, Frostscythe consuming Killing Machine, Icecap, and
-- Remorseless Winter's damage pulse (slow, Winter is Coming).
DELETE FROM `spell_script_names` WHERE `spell_id` = 237680 AND `ScriptName` = 'spell_dk_howling_blast_aoe';
DELETE FROM `spell_script_names` WHERE `spell_id` = 207230 AND `ScriptName` = 'spell_dk_frostscythe';
DELETE FROM `spell_script_names` WHERE `spell_id` = 207126 AND `ScriptName` = 'spell_dk_icecap';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196771 AND `ScriptName` = 'spell_dk_remorseless_winter_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(237680, 'spell_dk_howling_blast_aoe'),
(207230, 'spell_dk_frostscythe'),
(207126, 'spell_dk_icecap'),
(196771, 'spell_dk_remorseless_winter_damage');

-- "Gain a Rune" effects: Horn of Winter, Murderous Efficiency, Blood Tap (instant energize) and
-- Hungering Rune Weapon (periodic energize). The energize effects only change the power value,
-- the scripts ready the runes themselves.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (57330, 207062, 221699) AND `ScriptName` = 'spell_dk_gain_runes';
DELETE FROM `spell_script_names` WHERE `spell_id` = 207127 AND `ScriptName` = 'spell_dk_hungering_rune_weapon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(57330, 'spell_dk_gain_runes'),
(207062, 'spell_dk_gain_runes'),
(221699, 'spell_dk_gain_runes'),
(207127, 'spell_dk_hungering_rune_weapon');

-- Death and Decay's ground effect (create properties 4485, SpellEffect 43265 MiscValue): the
-- earlier at_dk_death_and_decay only served later-expansion talents and was unbound. The new one
-- gives the Death Knight the "Death and Decay" aura (188290) while he stands in it.
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_dk_death_and_decay' WHERE `Id` = 4485 AND `IsCustom` = 0;
