-- Priest spell pass against the 7.3.5.26972 client data: script bindings.
-- Every pair is deleted and inserted again, so the file applies the same on any state of the table.

-- Bindings left over on spell ids that are not in the 7.3.5 client (later-expansion ids of scripts that exist here),
-- and the bindings of four classes removed from spell_priest.cpp:
--   spell_pri_protective_light was bound to 193063, which in 7.3.5 is the Masochism talent (handled in spell_pri_shadow_mend)
--   spell_pri_rapture cast a free Power Word: Shield; 7.3.5 Rapture (47536) is only "Power Word: Shield has no cooldown"
--   spell_pri_schism sat on Mind Blast; 7.3.5 Schism (214621) is a spell of its own that needs no script
--   spell_pri_train_of_thought was bound to 390693, not a 7.3.5 spell
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(373178, 'spell_pri_lights_wrath'),
(280391, 'spell_pri_sins_of_the_many'),
(262484, 'spell_pri_power_leech_passive'),
(284621, 'spell_pri_power_leech_passive'),
(373129, 'spell_pri_penance_or_dark_reprimand_channeled'),
(400171, 'spell_pri_penance_or_dark_reprimand_channeled'),
(373130, 'spell_pri_power_of_the_dark_side_damage_bonus'),
(400187, 'spell_pri_power_of_the_dark_side_healing_bonus'),
(411097, 'spell_pri_prayer_of_mending_dummy'),
(265259, 'spell_pri_twist_of_fate'),
(193063, 'spell_pri_protective_light'),
(47536, 'spell_pri_rapture'),
(8092, 'spell_pri_schism'),
(390693, 'spell_pri_train_of_thought'));

-- Atonement (81749): "Plea, Power Word: Shield, Shadow Mend, and Power Word: Radiance also apply Atonement".
-- Shadow Mend was not bound; Renew and Flash Heal are not in that list.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(139, 'spell_pri_atonement_effect'),
(2061, 'spell_pri_atonement_effect'),
(17, 'spell_pri_atonement_effect'),
(186263, 'spell_pri_atonement_effect'),
(194509, 'spell_pri_atonement_effect'),
(200829, 'spell_pri_atonement_effect'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(17, 'spell_pri_atonement_effect'),
(186263, 'spell_pri_atonement_effect'),
(194509, 'spell_pri_atonement_effect'),
(200829, 'spell_pri_atonement_effect');

-- Scripts moved to their 7.3.5 spell:
--   Light's Wrath is 207946 (artifact ability)
--   Sins of the Many is 198074 (the passive), its stacking aura is 198076
--   the Mindbender's leech passive is 123050 (Mana Leech)
--   Shadow Word: Death also exists as 199911 (Reaper of Souls replaces 32379 with it)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(207946, 'spell_pri_lights_wrath'),
(198074, 'spell_pri_sins_of_the_many'),
(123050, 'spell_pri_power_leech_passive'),
(32379, 'spell_pri_shadow_word_death'),
(199911, 'spell_pri_shadow_word_death'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(207946, 'spell_pri_lights_wrath'),
(198074, 'spell_pri_sins_of_the_many'),
(123050, 'spell_pri_power_leech_passive'),
(32379, 'spell_pri_shadow_word_death'),
(199911, 'spell_pri_shadow_word_death');

-- New scripts.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(32546, 'spell_pri_binding_heal'),
(64844, 'spell_pri_divine_hymn'),
(77485, 'spell_pri_echo_of_light'),
(2050, 'spell_pri_enduring_renewal'),
(2060, 'spell_pri_enduring_renewal'),
(2061, 'spell_pri_enduring_renewal'),
(585, 'spell_pri_holy_fire_reset'),
(132157, 'spell_pri_holy_fire_reset'),
(88625, 'spell_pri_holy_word_chastise'),
(34861, 'spell_pri_holy_word_sanctify'),
(73325, 'spell_pri_leap_of_faith'),
(197937, 'spell_pri_lingering_insanity'),
(596, 'spell_pri_prayer_of_healing'),
(47540, 'spell_pri_purge_the_wicked'),
(204215, 'spell_pri_purge_the_wicked_dummy'),
(139, 'spell_pri_renew'),
(204065, 'spell_pri_shadow_covenant'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(32546, 'spell_pri_binding_heal'),            -- Binding Heal: the target and one more ally
(64844, 'spell_pri_divine_hymn'),             -- Divine Hymn (heal): party / raid only, bonus outside a raid
(77485, 'spell_pri_echo_of_light'),           -- Mastery: Echo of Light
(2050, 'spell_pri_enduring_renewal'),         -- Holy Word: Serenity
(2060, 'spell_pri_enduring_renewal'),         -- Heal
(2061, 'spell_pri_enduring_renewal'),         -- Flash Heal
(585, 'spell_pri_holy_fire_reset'),           -- Smite
(132157, 'spell_pri_holy_fire_reset'),        -- Holy Nova
(88625, 'spell_pri_holy_word_chastise'),      -- Holy Word: Chastise: incapacitate, or stun with Censure
(34861, 'spell_pri_holy_word_sanctify'),      -- Holy Word: Sanctify: up to $s2 allies
(73325, 'spell_pri_leap_of_faith'),           -- Leap of Faith: Body and Soul
(197937, 'spell_pri_lingering_insanity'),     -- Lingering Insanity: loses stacks every second
(596, 'spell_pri_prayer_of_healing'),         -- Prayer of Healing: the target and the nearest allies
(47540, 'spell_pri_purge_the_wicked'),        -- Penance spreads Purge the Wicked
(204215, 'spell_pri_purge_the_wicked_dummy'), -- Purge the Wicked (spread)
(139, 'spell_pri_renew'),                     -- Renew: damage reduction only with Perseverance, on the priest
(204065, 'spell_pri_shadow_covenant');        -- Shadow Covenant

-- Scripts of spell_priest.cpp whose spell id and hooks were checked against the client data in this pass. The rows
-- should already be there (base data and earlier updates); they are written again so that none of them depends on it.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(121536, 'spell_pri_angelic_feather_trigger'),
(81749, 'spell_pri_atonement'),
(194384, 'spell_pri_atonement_effect_aura'),
(214206, 'spell_pri_atonement_effect_aura'),
(195178, 'spell_pri_atonement_passive'),
(33110, 'spell_pri_benediction'),
(204883, 'spell_pri_circle_of_healing'),
(246287, 'spell_pri_evangelism'),
(45243, 'spell_pri_focused_will'),
(47788, 'spell_pri_guardian_spirit'),
(63733, 'spell_pri_holy_words'),
(92833, 'spell_pri_leap_of_faith_effect_trigger'),
(1706, 'spell_pri_levitate'),
(32375, 'spell_pri_mass_dispel'),
(205369, 'spell_pri_mind_bomb'),
(47540, 'spell_pri_penance'),
(47757, 'spell_pri_penance_or_dark_reprimand_channeled'),
(47758, 'spell_pri_penance_or_dark_reprimand_channeled'),
(198069, 'spell_pri_power_of_the_dark_side'),
(47666, 'spell_pri_power_of_the_dark_side_damage_bonus'),
(47750, 'spell_pri_power_of_the_dark_side_healing_bonus'),
(194509, 'spell_pri_power_word_radiance'),
(17, 'spell_pri_power_word_shield'),
(129250, 'spell_pri_power_word_solace'),
(41635, 'spell_pri_prayer_of_mending'),
(33076, 'spell_pri_prayer_of_mending_dummy'),
(155793, 'spell_pri_prayer_of_mending_jump'),
(8122, 'spell_pri_psychic_scream'),
(527, 'spell_pri_purify'),
(208771, 'spell_pri_sanctuary_absorb'),
(585, 'spell_pri_sanctuary_trigger'),
(186263, 'spell_pri_shadow_mend'),
(187464, 'spell_pri_shadow_mend_periodic_damage'),
(78203, 'spell_pri_shadowy_apparitions'),
(20711, 'spell_pri_spirit_of_redemption'),
(109186, 'spell_pri_surge_of_light'),
(200128, 'spell_pri_trail_of_light'),
(109142, 'spell_pri_twist_of_fate'),
(15286, 'spell_pri_vampiric_embrace'),
(15290, 'spell_pri_vampiric_embrace_target'),
(34914, 'spell_pri_vampiric_touch'),
(234746, 'spell_pri_void_bolt'),
(228260, 'spell_pri_void_eruption'),
(108968, 'spell_pri_void_shift'),
(194249, 'spell_pri_voidform'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(121536, 'spell_pri_angelic_feather_trigger'),
(81749, 'spell_pri_atonement'),
(194384, 'spell_pri_atonement_effect_aura'),
(214206, 'spell_pri_atonement_effect_aura'),
(195178, 'spell_pri_atonement_passive'),
(33110, 'spell_pri_benediction'),
(204883, 'spell_pri_circle_of_healing'),
(246287, 'spell_pri_evangelism'),
(45243, 'spell_pri_focused_will'),
(47788, 'spell_pri_guardian_spirit'),
(63733, 'spell_pri_holy_words'),
(92833, 'spell_pri_leap_of_faith_effect_trigger'),
(1706, 'spell_pri_levitate'),
(32375, 'spell_pri_mass_dispel'),
(205369, 'spell_pri_mind_bomb'),
(47540, 'spell_pri_penance'),
(47757, 'spell_pri_penance_or_dark_reprimand_channeled'),
(47758, 'spell_pri_penance_or_dark_reprimand_channeled'),
(198069, 'spell_pri_power_of_the_dark_side'),
(47666, 'spell_pri_power_of_the_dark_side_damage_bonus'),
(47750, 'spell_pri_power_of_the_dark_side_healing_bonus'),
(194509, 'spell_pri_power_word_radiance'),
(17, 'spell_pri_power_word_shield'),
(129250, 'spell_pri_power_word_solace'),
(41635, 'spell_pri_prayer_of_mending'),
(33076, 'spell_pri_prayer_of_mending_dummy'),
(155793, 'spell_pri_prayer_of_mending_jump'),
(8122, 'spell_pri_psychic_scream'),
(527, 'spell_pri_purify'),
(208771, 'spell_pri_sanctuary_absorb'),
(585, 'spell_pri_sanctuary_trigger'),
(186263, 'spell_pri_shadow_mend'),
(187464, 'spell_pri_shadow_mend_periodic_damage'),
(78203, 'spell_pri_shadowy_apparitions'),
(20711, 'spell_pri_spirit_of_redemption'),
(109186, 'spell_pri_surge_of_light'),
(200128, 'spell_pri_trail_of_light'),
(109142, 'spell_pri_twist_of_fate'),
(15286, 'spell_pri_vampiric_embrace'),
(15290, 'spell_pri_vampiric_embrace_target'),
(34914, 'spell_pri_vampiric_touch'),
(234746, 'spell_pri_void_bolt'),
(228260, 'spell_pri_void_eruption'),
(108968, 'spell_pri_void_shift'),
(194249, 'spell_pri_voidform');

-- Leap of Faith (73325) is only a script effect on the ally in 7.3.5; the pull is 92833, which the priest casts on
-- that ally (spell_pri_leap_of_faith_effect_trigger then makes the ally jump with 92832).
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` = 73325 AND `spell_effect` = 92833 AND `type` = 0;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(73325, 92833, 0, 'Priest - Leap of Faith: pull the target');
