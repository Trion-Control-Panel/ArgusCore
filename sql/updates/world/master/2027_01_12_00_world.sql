-- Warlock, round 2 (7.3.5 client data): script bindings for the abilities that were still missing.

-- Soul Leech: the class passive every warlock learns is 108370 (SkillLineAbility), an area aura over the warlock and his
-- summons. The script was bound to 228974 only, which nothing applies, so Soul Leech never produced a shield.
-- The same script now also grants the pet's shield, keeps the pet's Soul Link aura (108446) and pays Soul Link's heal.
DELETE FROM `spell_script_names` WHERE `spell_id` = 108370 AND `ScriptName` = 'spell_warl_soul_leech';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(108370, 'spell_warl_soul_leech');

-- Contagion (196105, dummy aura): 15% more damage against targets carrying the warlock's Unstable Affliction.
-- Direct damage, periodic damage and periodic leech spells of the Affliction warlock.
DELETE FROM `spell_script_names` WHERE `spell_id` = 232670 AND `ScriptName` = 'spell_warl_contagion';
DELETE FROM `spell_script_names` WHERE `spell_id` = 27285 AND `ScriptName` = 'spell_warl_contagion';
DELETE FROM `spell_script_names` WHERE `spell_id` = 48181 AND `ScriptName` = 'spell_warl_contagion';
DELETE FROM `spell_script_names` WHERE `spell_id` = 205246 AND `ScriptName` = 'spell_warl_contagion';
DELETE FROM `spell_script_names` WHERE `spell_id` = 980 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 146739 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233490 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233496 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233497 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233498 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233499 AND `ScriptName` = 'spell_warl_contagion_dots';
DELETE FROM `spell_script_names` WHERE `spell_id` = 63106 AND `ScriptName` = 'spell_warl_contagion_leech';
DELETE FROM `spell_script_names` WHERE `spell_id` = 198590 AND `ScriptName` = 'spell_warl_contagion_leech';
DELETE FROM `spell_script_names` WHERE `spell_id` = 234153 AND `ScriptName` = 'spell_warl_contagion_leech';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(232670, 'spell_warl_contagion'),
(27285, 'spell_warl_contagion'),
(48181, 'spell_warl_contagion'),
(205246, 'spell_warl_contagion'),
(980, 'spell_warl_contagion_dots'),
(146739, 'spell_warl_contagion_dots'),
(233490, 'spell_warl_contagion_dots'),
(233496, 'spell_warl_contagion_dots'),
(233497, 'spell_warl_contagion_dots'),
(233498, 'spell_warl_contagion_dots'),
(233499, 'spell_warl_contagion_dots'),
(63106, 'spell_warl_contagion_leech'),
(198590, 'spell_warl_contagion_leech'),
(234153, 'spell_warl_contagion_leech');

-- Grimoire of Service: the summoned demon gets its damage aura (216187), uses its special ability and attacks the target.
DELETE FROM `spell_script_names` WHERE `spell_id` = 111859 AND `ScriptName` = 'spell_warl_grimoire_of_service';
DELETE FROM `spell_script_names` WHERE `spell_id` = 111895 AND `ScriptName` = 'spell_warl_grimoire_of_service';
DELETE FROM `spell_script_names` WHERE `spell_id` = 111896 AND `ScriptName` = 'spell_warl_grimoire_of_service';
DELETE FROM `spell_script_names` WHERE `spell_id` = 111897 AND `ScriptName` = 'spell_warl_grimoire_of_service';
DELETE FROM `spell_script_names` WHERE `spell_id` = 111898 AND `ScriptName` = 'spell_warl_grimoire_of_service';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(111859, 'spell_warl_grimoire_of_service'),
(111895, 'spell_warl_grimoire_of_service'),
(111896, 'spell_warl_grimoire_of_service'),
(111897, 'spell_warl_grimoire_of_service'),
(111898, 'spell_warl_grimoire_of_service');

-- Grimoire of Sacrifice: Demonic Power (196099) lasts "until you summon a demon".
DELETE FROM `spell_script_names` WHERE `spell_id` = 688 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 697 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 712 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 691 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 30146 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 157757 AND `ScriptName` = 'spell_warl_summon_demon';
DELETE FROM `spell_script_names` WHERE `spell_id` = 157898 AND `ScriptName` = 'spell_warl_summon_demon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(688, 'spell_warl_summon_demon'),
(697, 'spell_warl_summon_demon'),
(712, 'spell_warl_summon_demon'),
(691, 'spell_warl_summon_demon'),
(30146, 'spell_warl_summon_demon'),
(157757, 'spell_warl_summon_demon'),
(157898, 'spell_warl_summon_demon');

-- Shadow Bite Rank 2 (231799) and Firebolt Rank 2 (231795): damage bonus of the Felhunter's and the Imp's basic attack.
DELETE FROM `spell_script_names` WHERE `spell_id` = 54049 AND `ScriptName` = 'spell_warl_shadow_bite';
DELETE FROM `spell_script_names` WHERE `spell_id` = 3110 AND `ScriptName` = 'spell_warl_firebolt';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(54049, 'spell_warl_shadow_bite'),
(3110, 'spell_warl_firebolt');

-- Drain Life (234153): Devourer of Life (artifact trait 196301).
DELETE FROM `spell_script_names` WHERE `spell_id` = 234153 AND `ScriptName` = 'spell_warl_drain_life';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(234153, 'spell_warl_drain_life');

-- Honor talents.
--   221711 Essence Drain: debuff 221715 on the drained target per tick of Drain Soul / Drain Life
--   212282 Cremation: its proc (212327) only from Conflagrate / Shadowburn; 212327 deals a share of maximum health
--   234877 Curse of Shadows: extra Shadow strike (236615) for every magical periodic damage tick taken
--   212356 Soulshatter: nearest five enemies, consumes the warlock's damage over time effects, share of maximum health
--   212623 Singe Magic: needs the Imp, which casts 212620; 212620 deals a share of maximum health
--   212619 Call Felhunter: not while the pet is a Felhunter
DELETE FROM `spell_script_names` WHERE `spell_id` = 198590 AND `ScriptName` = 'spell_warl_essence_drain';
DELETE FROM `spell_script_names` WHERE `spell_id` = 234153 AND `ScriptName` = 'spell_warl_essence_drain';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212282 AND `ScriptName` = 'spell_warl_cremation';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212327 AND `ScriptName` = 'spell_warl_cremation_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 234877 AND `ScriptName` = 'spell_warl_curse_of_shadows';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212356 AND `ScriptName` = 'spell_warl_soulshatter_honor';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212356 AND `ScriptName` = 'spell_warl_soulshatter_honor_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212623 AND `ScriptName` = 'spell_warl_singe_magic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212620 AND `ScriptName` = 'spell_warl_singe_magic_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212619 AND `ScriptName` = 'spell_warl_call_felhunter';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(198590, 'spell_warl_essence_drain'),
(234153, 'spell_warl_essence_drain'),
(212282, 'spell_warl_cremation'),
(212327, 'spell_warl_cremation_damage'),
(234877, 'spell_warl_curse_of_shadows'),
(212356, 'spell_warl_soulshatter_honor'),
(212356, 'spell_warl_soulshatter_honor_damage'),
(212623, 'spell_warl_singe_magic'),
(212620, 'spell_warl_singe_magic_damage'),
(212619, 'spell_warl_call_felhunter');

-- Artifact abilities.
--   216698 Reap Souls: consumes Tormented Souls (216695) into Deadwind Harvester (216708)
--   231489 Compounding Horror: damage per stack of 199281
--   211714 Thal'kiel's Consumption: drains the demons, blast 211715 for the life stolen
--   196586 Dimensional Rift: opens a Shadowy, Chaos or Unstable Tear (the quest script on the same spell stays bound)
--   196659 / 187385: the tears' channels fire 196657 / 187394 at the tear's target
--   215279 Chaos Bolt of the Chaos Tear: always a critical strike, scaled by the warlock's critical strike chance
DELETE FROM `spell_script_names` WHERE `spell_id` = 216698 AND `ScriptName` = 'spell_warl_reap_souls';
DELETE FROM `spell_script_names` WHERE `spell_id` = 231489 AND `ScriptName` = 'spell_warl_compounding_horror_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 211714 AND `ScriptName` = 'spell_warl_thalkiels_consumption';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196586 AND `ScriptName` = 'spell_warl_dimensional_rift';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196659 AND `ScriptName` = 'spell_warl_shadowy_tear_shadow_barrage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 187385 AND `ScriptName` = 'spell_warl_unstable_tear_chaos_barrage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 215279 AND `ScriptName` = 'spell_warl_chaos_bolt';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(216698, 'spell_warl_reap_souls'),
(231489, 'spell_warl_compounding_horror_damage'),
(211714, 'spell_warl_thalkiels_consumption'),
(196586, 'spell_warl_dimensional_rift'),
(196659, 'spell_warl_shadowy_tear_shadow_barrage'),
(187385, 'spell_warl_unstable_tear_chaos_barrage'),
(215279, 'spell_warl_chaos_bolt');
