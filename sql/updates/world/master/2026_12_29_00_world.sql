-- Warlock spell script pass (7.3.5 client data): script bindings.

-- Healthstone (6262): its only effect is SPELL_EFFECT_HEAL_PCT, already resolved by the engine against maximum health.
-- The script then multiplied create health by that already-computed heal amount. Script removed.
DELETE FROM `spell_script_names` WHERE `spell_id` = 6262 AND `ScriptName` = 'spell_warl_healthstone_heal';

-- Death's Embrace (234876): "Agony, Corruption, Unstable Affliction ... deal up to $s1% increased damage on targets below
-- $m2% health". The Drain Life piece (heal bonus while the caster is low) is a later expansion's version of the talent.
DELETE FROM `spell_script_names` WHERE `spell_id` = 234153 AND `ScriptName` = 'spell_warl_deaths_embrace_drain_life';

-- Unstable Affliction: the script name was bound to 316099 only, an id that does not exist in 7.3.5. The cast spell is
-- 30108 (two dummy effects), the damage auras are 233490 and 233496-233499.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_warl_unstable_affliction' AND `spell_id` IN (316099, 30108, -30108);
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_warl_unstable_affliction_aura' AND `spell_id` IN (233490, 233496, 233497, 233498, 233499);
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_warl_deaths_embrace_dots' AND `spell_id` IN (233490, 233496, 233497, 233498, 233499);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(30108, 'spell_warl_unstable_affliction'),
(233490, 'spell_warl_unstable_affliction_aura'),
(233496, 'spell_warl_unstable_affliction_aura'),
(233497, 'spell_warl_unstable_affliction_aura'),
(233498, 'spell_warl_unstable_affliction_aura'),
(233499, 'spell_warl_unstable_affliction_aura'),
(233490, 'spell_warl_deaths_embrace_dots'),
(233496, 'spell_warl_deaths_embrace_dots'),
(233497, 'spell_warl_deaths_embrace_dots'),
(233498, 'spell_warl_deaths_embrace_dots'),
(233499, 'spell_warl_deaths_embrace_dots');

-- Health Funnel (755): bound once, by its plain id (the archived binding is the all-ranks form -755).
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_warl_health_funnel' AND `spell_id` IN (755, -755);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(755, 'spell_warl_health_funnel');

-- Soul Swap (Honor Talent): the four scripts work again (the Exhale script failed Validate() on a spell missing from
-- 7.3.5); bindings re-asserted.
DELETE FROM `spell_script_names` WHERE `spell_id` = 86121 AND `ScriptName` = 'spell_warl_soul_swap';
DELETE FROM `spell_script_names` WHERE `spell_id` = 86211 AND `ScriptName` = 'spell_warl_soul_swap_override';
DELETE FROM `spell_script_names` WHERE `spell_id` = 86213 AND `ScriptName` = 'spell_warl_soul_swap_exhale';
DELETE FROM `spell_script_names` WHERE `spell_id` = 92795 AND `ScriptName` = 'spell_warl_soul_swap_dot_marker';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(86121, 'spell_warl_soul_swap'),
(86211, 'spell_warl_soul_swap_override'),
(86213, 'spell_warl_soul_swap_exhale'),
(92795, 'spell_warl_soul_swap_dot_marker');

-- Newly scripted abilities.
--   980    Agony: stack ramp and Soul Shard generation (periodic dummy effect)
--   5782   Fear: dummy effect, applies 118699
--   29722  Incinerate: single target without Fire and Brimstone, Soul Shard Fragments
--   86040  Hand of Gul'dan impact: damage per shard spent, Hand of Doom on every target hit
--   157695 Demonbolt: damage per active demon
--   157736 Immolate periodic: Channel Demonfire enabler aura (228312), Roaring Blaze cleanup
--   193541 Immolate passive: Soul Shard Fragments from Immolate ticks
--   193396 Demonic Empowerment: demons only, Shadowy Inspiration, Power Trip
--   193439 Demonwrath damage: only enemies near a demon, Soul Shard, Demonic Calling
--   205179 Phantom Singularity: periodic area leech
DELETE FROM `spell_script_names` WHERE `spell_id` = 980 AND `ScriptName` = 'spell_warl_agony';
DELETE FROM `spell_script_names` WHERE `spell_id` = 5782 AND `ScriptName` = 'spell_warl_fear';
DELETE FROM `spell_script_names` WHERE `spell_id` = 29722 AND `ScriptName` = 'spell_warl_incinerate';
DELETE FROM `spell_script_names` WHERE `spell_id` = 86040 AND `ScriptName` = 'spell_warl_hand_of_guldan_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 157695 AND `ScriptName` = 'spell_warl_demonbolt';
DELETE FROM `spell_script_names` WHERE `spell_id` = 157736 AND `ScriptName` = 'spell_warl_immolate_periodic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 193541 AND `ScriptName` = 'spell_warl_immolate_fragments';
DELETE FROM `spell_script_names` WHERE `spell_id` = 193396 AND `ScriptName` = 'spell_warl_demonic_empowerment';
DELETE FROM `spell_script_names` WHERE `spell_id` = 193439 AND `ScriptName` = 'spell_warl_demonwrath';
DELETE FROM `spell_script_names` WHERE `spell_id` = 205179 AND `ScriptName` = 'spell_warl_phantom_singularity';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(980, 'spell_warl_agony'),
(5782, 'spell_warl_fear'),
(29722, 'spell_warl_incinerate'),
(86040, 'spell_warl_hand_of_guldan_damage'),
(157695, 'spell_warl_demonbolt'),
(157736, 'spell_warl_immolate_periodic'),
(193541, 'spell_warl_immolate_fragments'),
(193396, 'spell_warl_demonic_empowerment'),
(193439, 'spell_warl_demonwrath'),
(205179, 'spell_warl_phantom_singularity');
