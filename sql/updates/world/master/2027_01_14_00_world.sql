-- Demon Hunter spell script bindings, round 2

-- Flaming Soul (238118): the trait is a dummy without proc data, its aura script could never run.
-- The spells it names (Immolation Aura, Soul Carver) extend Fiery Brand from their own hits now.
DELETE FROM `spell_script_names` WHERE `spell_id`=238118 AND `ScriptName`='spell_dh_flaming_soul';

-- Chaotic Onslaught: extra slash of Chaos Strike / Annihilation
DELETE FROM `spell_script_names` WHERE `spell_id`=162794 AND `ScriptName`='spell_dh_chaotic_onslaught';
DELETE FROM `spell_script_names` WHERE `spell_id`=201427 AND `ScriptName`='spell_dh_chaotic_onslaught';
-- Eye Beam damage always critically strikes
DELETE FROM `spell_script_names` WHERE `spell_id`=198030 AND `ScriptName`='spell_dh_eye_beam_damage';
-- Jagged Spikes: reflect aura that is up while Demon Spikes is
DELETE FROM `spell_script_names` WHERE `spell_id`=208796 AND `ScriptName`='spell_dh_jagged_spikes';
-- Consume Soul, Havoc heals: Feast on the Souls
DELETE FROM `spell_script_names` WHERE `spell_id`=178963 AND `ScriptName`='spell_dh_consume_soul_havoc';
DELETE FROM `spell_script_names` WHERE `spell_id`=228532 AND `ScriptName`='spell_dh_consume_soul_havoc';
DELETE FROM `spell_script_names` WHERE `spell_id`=202644 AND `ScriptName`='spell_dh_consume_soul_havoc';
-- Immolation Aura damage (initial burst, periodic) and Soul Carver's off hand hit: Flaming Soul, Fallout
DELETE FROM `spell_script_names` WHERE `spell_id`=187727 AND `ScriptName`='spell_dh_immolation_aura_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=178741 AND `ScriptName`='spell_dh_immolation_aura_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=214743 AND `ScriptName`='spell_dh_immolation_aura_damage';
-- Soul Carver: shatters Lesser Soul Fragments
DELETE FROM `spell_script_names` WHERE `spell_id`=207407 AND `ScriptName`='spell_dh_soul_carver';
-- Frailty as applied by the 7.3 Spirit Bomb
DELETE FROM `spell_script_names` WHERE `spell_id`=247456 AND `ScriptName`='aura_dh_frailty';
-- Eye of Leotheras: the mark makes its caster cast the damage
DELETE FROM `spell_script_names` WHERE `spell_id`=206649 AND `ScriptName`='spell_dh_eye_of_leotheras_mark';
-- Solitude, Awaken the Demon Within, Demonic Origins (Honor Talents)
DELETE FROM `spell_script_names` WHERE `spell_id`=211509 AND `ScriptName`='spell_dh_solitude';
DELETE FROM `spell_script_names` WHERE `spell_id`=205598 AND `ScriptName`='spell_dh_awaken_the_demon_within';
DELETE FROM `spell_script_names` WHERE `spell_id`=235893 AND `ScriptName`='spell_dh_demonic_origins';
DELETE FROM `spell_script_names` WHERE `spell_id`=162264 AND `ScriptName`='spell_dh_metamorphosis_buff';
-- Infernal Strike impact: Rain of Chaos snare
DELETE FROM `spell_script_names` WHERE `spell_id`=189112 AND `ScriptName`='spell_dh_infernal_strike_damage';
-- Consume Magic: Fury / Pain on a successful interrupt
DELETE FROM `spell_script_names` WHERE `spell_id`=183752 AND `ScriptName`='spell_dh_consume_magic';
-- Chaos Nova: Overwhelming Power
DELETE FROM `spell_script_names` WHERE `spell_id`=179057 AND `ScriptName`='spell_dh_overwhelming_power';
-- Deceiver's Fury
DELETE FROM `spell_script_names` WHERE `spell_id`=201463 AND `ScriptName`='spell_dh_deceivers_fury';
-- Fury of the Illidari damage and Rage of the Illidari
DELETE FROM `spell_script_names` WHERE `spell_id`=201628 AND `ScriptName`='spell_dh_fury_of_the_illidari_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=201789 AND `ScriptName`='spell_dh_fury_of_the_illidari_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=217070 AND `ScriptName`='spell_dh_rage_of_the_illidari';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(162794, 'spell_dh_chaotic_onslaught'),
(201427, 'spell_dh_chaotic_onslaught'),
(198030, 'spell_dh_eye_beam_damage'),
(208796, 'spell_dh_jagged_spikes'),
(178963, 'spell_dh_consume_soul_havoc'),
(228532, 'spell_dh_consume_soul_havoc'),
(202644, 'spell_dh_consume_soul_havoc'),
(187727, 'spell_dh_immolation_aura_damage'),
(178741, 'spell_dh_immolation_aura_damage'),
(214743, 'spell_dh_immolation_aura_damage'),
(207407, 'spell_dh_soul_carver'),
(247456, 'aura_dh_frailty'),
(206649, 'spell_dh_eye_of_leotheras_mark'),
(211509, 'spell_dh_solitude'),
(205598, 'spell_dh_awaken_the_demon_within'),
(235893, 'spell_dh_demonic_origins'),
(162264, 'spell_dh_metamorphosis_buff'),
(189112, 'spell_dh_infernal_strike_damage'),
(183752, 'spell_dh_consume_magic'),
(179057, 'spell_dh_overwhelming_power'),
(201463, 'spell_dh_deceivers_fury'),
(201628, 'spell_dh_fury_of_the_illidari_damage'),
(201789, 'spell_dh_fury_of_the_illidari_damage'),
(217070, 'spell_dh_rage_of_the_illidari');
