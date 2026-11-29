-- Siege of Orgrimmar, Vale of Eternal Sorrows: instance script, trash, Immerseus, the Fallen Protectors, Norushen and the Sha of Pride
-- (the wing's spawns are in 2026_12_15_01_world.sql)

-- ============================================================
-- Siege of Orgrimmar: instance script, Vale of Eternal Sorrows trash, Lorewalker Cho and the pressure plate

-- Instance script (map 1136 has no instance_template row in the base DB)
DELETE FROM `instance_template` WHERE `map`=1136;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(1136, 870, 'instance_siege_of_orgrimmar');

-- Vale of Eternal Sorrows trash
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_ooze_controller' WHERE `entry`=73222;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_tormented_initiate' WHERE `entry`=73349;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_fallen_pool_tender' WHERE `entry`=73342;
-- Aqueous Defender: the C++ script replaces its SmartAI (Rushing Waters and Vortex are both kept)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_aqueous_defender' WHERE `entry`=73191;
DELETE FROM `smart_scripts` WHERE `entryorguid`=73191 AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_lesser_sha_puddle' WHERE `entry` IN (73226, 73197);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_lesser_contaminated_puddle' WHERE `entry` IN (73283, 73260);

-- Lorewalker Cho at the entrance
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_lorewalker_cho_1' WHERE `entry`=73330;

-- Sha-corrupted trash before Norushen: Fragment of Pride, Amalgamated Hubris, Vanity, Arrogance and Zeal
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_fragment_of_pride' WHERE `entry`=72655;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_amalgamated_hubris' WHERE `entry`=72658;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_vanity' WHERE `entry`=72662;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_arrogance' WHERE `entry`=72663;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_zeal' WHERE `entry`=72661;

-- Lorewalker Cho's intro areatrigger (AreaTrigger 9355, map 1136)
DELETE FROM `areatrigger_scripts` WHERE `entry`=9355;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(9355, 'at_soo_lorewalker_cho_intro');

-- Pressure Plate
DELETE FROM `spell_script_names` WHERE `spell_id`=147626 AND `ScriptName`='spell_soo_pressure_plate';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(147626, 'spell_soo_pressure_plate');

-- ============================================================
-- Siege of Orgrimmar: Immerseus (boss_immerseus.cpp)

-- Boss and adds
UPDATE `creature_template` SET `ScriptName`='boss_immerseus' WHERE `entry`=71543;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_sha_bolt' WHERE `entry`=71544;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_swirl' WHERE `entry`=71548;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_swirl_target' WHERE `entry`=71550;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_sha_puddle' WHERE `entry`=71603;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_contaminated_puddle' WHERE `entry`=71604;
UPDATE `creature_template` SET `ScriptName`='npc_immerseus_sha_pool' WHERE `entry`=71611;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(143290, 'spell_immerseus_sha_bolt_aoe'),
(143020, 'spell_immerseus_split'),
(143469, 'spell_immerseus_reform'),
(143538, 'spell_immerseus_congealing'),
(143309, 'spell_immerseus_swirl'),
(143412, 'spell_immerseus_swirl_damage'),
(143413, 'spell_immerseus_swirl_damage'),
(143436, 'spell_immerseus_corrosive_blast'),
(143498, 'spell_immerseus_erupting_sha'),
(145377, 'spell_immerseus_erupting_sha'),
(143574, 'spell_immerseus_swelling_corruption'),
(143462, 'spell_immerseus_sha_pool'),
(143460, 'spell_immerseus_sha_pool_damage'),
(143461, 'spell_immerseus_sha_pool_shrink'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(143290, 'spell_immerseus_sha_bolt_aoe'),
(143020, 'spell_immerseus_split'),
(143469, 'spell_immerseus_reform'),
(143538, 'spell_immerseus_congealing'),
(143309, 'spell_immerseus_swirl'),
(143412, 'spell_immerseus_swirl_damage'),
(143413, 'spell_immerseus_swirl_damage'),
(143436, 'spell_immerseus_corrosive_blast'),
(143498, 'spell_immerseus_erupting_sha'),
(145377, 'spell_immerseus_erupting_sha'),
(143574, 'spell_immerseus_swelling_corruption'),
(143462, 'spell_immerseus_sha_pool'),
(143460, 'spell_immerseus_sha_pool_damage'),
(143461, 'spell_immerseus_sha_pool_shrink');

-- Swirl (143309) effect 0 is TARGET_UNIT_NEARBY_ENTRY: the Swirl Target
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=143309;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 143309, 0, 0, 31, 0, 3, 71550, 0, 0, 0, 0, '', 'Immerseus - Swirl - Swirl Target');

-- Area triggers 1016 (Seeping Sha), 1017 (Sha Splash), 1018 (Swirl beam) and 1024 (ground Swirl) need
-- areatrigger_create_properties rows (AreaTriggerId and shape) that no 7.3.5 dump provides. Once they exist, bind
-- at_immerseus_seeping_sha, at_immerseus_sha_splash, at_immerseus_swirl_target and at_immerseus_swirl in their ScriptName.

-- ============================================================
-- Siege of Orgrimmar: The Fallen Protectors (Rook Stonetoe, He Softfoot, Sun Tenderheart)

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_rook_stonetoe' WHERE `entry`=71475;
UPDATE `creature_template` SET `ScriptName`='boss_he_softfoot' WHERE `entry`=71479;
UPDATE `creature_template` SET `ScriptName`='boss_sun_tenderheart' WHERE `entry`=71480;

-- Desperate Measures adds
UPDATE `creature_template` SET `ScriptName`='npc_rook_stonetoe_embodied_misery' WHERE `entry`=71476;
UPDATE `creature_template` SET `ScriptName`='npc_rook_stonetoe_embodied_sorrow' WHERE `entry`=71481;
UPDATE `creature_template` SET `ScriptName`='npc_rook_stonetoe_embodied_gloom' WHERE `entry`=71477;
UPDATE `creature_template` SET `ScriptName`='npc_he_softfoot_embodied_anguish' WHERE `entry`=71478;
UPDATE `creature_template` SET `ScriptName`='npc_sun_tenderheart_embodied_despair' WHERE `entry`=71474;
UPDATE `creature_template` SET `ScriptName`='npc_sun_tenderheart_embodied_desperation' WHERE `entry`=71482;
UPDATE `creature_template` SET `ScriptName`='npc_sun_tenderheart_spawn' WHERE `entry` IN (71712, 71993);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(143491, 'spell_sun_tenderheart_calamity'),
(143446, 'spell_sun_tenderheart_shadow_word_bane'),
(143438, 'spell_sun_tenderheart_shadow_word_bane_jump'),
(143434, 'spell_sun_tenderheart_shadow_word_bane_dmg'),
(143724, 'spell_sun_tenderheart_spirit_bound'),
(143019, 'spell_rook_stonetoe_corrupted_brew_aoe'),
(143962, 'spell_rook_stonetoe_inferno_strike'),
(143027, 'spell_rook_stonetoe_clash_aoe'),
(143958, 'spell_rook_stonetoe_corruption_shock_aoe'),
(145655, 'spell_rook_stonetoe_shared_torment'),
(144396, 'spell_rook_stonetoe_vengeful_strikes'),
(143330, 'spell_he_softfoot_gouge'),
(143262, 'spell_he_softfoot_shadowstep'),
(143822, 'spell_he_softfoot_mark_of_anguish_aoe'),
(143842, 'spell_he_softfoot_mark_of_anguish_transfer'),
(144081, 'spell_he_softfoot_shadow_weakness_aoe'),
(143840, 'spell_he_softfoot_mark_of_anguish'),
(144079, 'spell_he_softfoot_shadow_weakness'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(143491, 'spell_sun_tenderheart_calamity'),
(143446, 'spell_sun_tenderheart_shadow_word_bane'),
(143438, 'spell_sun_tenderheart_shadow_word_bane_jump'),
(143434, 'spell_sun_tenderheart_shadow_word_bane_dmg'),
(143724, 'spell_sun_tenderheart_spirit_bound'),
(143019, 'spell_rook_stonetoe_corrupted_brew_aoe'),
(143962, 'spell_rook_stonetoe_inferno_strike'),
(143027, 'spell_rook_stonetoe_clash_aoe'),
(143958, 'spell_rook_stonetoe_corruption_shock_aoe'),
(145655, 'spell_rook_stonetoe_shared_torment'),
(144396, 'spell_rook_stonetoe_vengeful_strikes'),
(143330, 'spell_he_softfoot_gouge'),
(143262, 'spell_he_softfoot_shadowstep'),
(143822, 'spell_he_softfoot_mark_of_anguish_aoe'),
(143842, 'spell_he_softfoot_mark_of_anguish_transfer'),
(144081, 'spell_he_softfoot_shadow_weakness_aoe'),
(143840, 'spell_he_softfoot_mark_of_anguish'),
(144079, 'spell_he_softfoot_shadow_weakness');

-- Inferno Strike "divides $m2*$m1 Fire damage among all targets" (tooltip): split effect 1 between the targets hit
-- (SPELL_ATTR0_CU_SHARE_DAMAGE = 0x8); spell_rook_stonetoe_inferno_strike applies the m1 multiplier
DELETE FROM `spell_custom_attr` WHERE `entry`=143962;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(143962, 8);

-- No creature_text: neither 7.3.5 dump (DestinyCore, AshamaneCore) nor SkyFire 5.4.8 has rows for 71475/71479/71480,
-- and the local BroadcastText extract does not contain the encounter lines, so the Talk() groups stay unbound.
-- No areatrigger_create_properties for 1013 (Noxious Poison), 1032 (Dark Meditation) or 1053 (Defiled Ground):
-- no source has their shape/size, so at_he_softfoot_noxious_poison, at_sun_tenderheart_dark_meditation and
-- at_rook_stonetoe_defiled_ground are not bound.

-- ============================================================
-- Siege of Orgrimmar: Norushen / Amalgam of Corruption

-- Norushen and the Amalgam of Corruption (the Amalgam is summoned by Norushen's script)
UPDATE `creature_template` SET `ScriptName`='npc_norushen' WHERE `entry`=71967;
UPDATE `creature_template` SET `ScriptName`='boss_norushen_amalgam_of_corruption' WHERE `entry`=72276;

-- Encounter helpers: Blind Hatred beam target, Purifying Light, Residual Corruption
UPDATE `creature_template` SET `ScriptName`='npc_norushen_blind_hatred' WHERE `entry`=72565;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_purifying_light' WHERE `entry`=72065;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_residual_corruption' WHERE `entry`=72550;

-- Real world adds (Frayed / failed tests)
UPDATE `creature_template` SET `ScriptName`='npc_norushen_manifestation_of_corruption_2' WHERE `entry`=72264;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_essence_of_corruption_2' WHERE `entry`=72263;

-- Look Within tests: Serenity (damage dealers), Reliance (healers), Confidence (tanks)
UPDATE `creature_template` SET `ScriptName`='npc_norushen_manifestation_of_corruption_1' WHERE `entry`=71977;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_essence_of_corruption_1' WHERE `entry`=71976;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_greater_corruption' WHERE `entry`=72001;
UPDATE `creature_template` SET `ScriptName`='npc_norushen_titanic_corruption' WHERE `entry`=72051;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(145214, 'spell_norushen_unleashed_anger'),
(144849, 'spell_norushen_test'),
(144850, 'spell_norushen_test'),
(144851, 'spell_norushen_test'),
(145573, 'spell_norushen_blind_hatred_periodic'),
(145227, 'spell_norushen_blind_hatred_damage'),
(144421, 'spell_norushen_corruption'),
(145735, 'spell_norushen_icy_fear_damage'),
(145765, 'spell_norushen_fusion'),
(146173, 'spell_norushen_unleashed'),
(146174, 'spell_norushen_unleashed'),
(144452, 'spell_norushen_purified'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(145214, 'spell_norushen_unleashed_anger'),
(144849, 'spell_norushen_test'),
(144850, 'spell_norushen_test'),
(144851, 'spell_norushen_test'),
(145573, 'spell_norushen_blind_hatred_periodic'),
(145227, 'spell_norushen_blind_hatred_damage'),
(144421, 'spell_norushen_corruption'),
(145735, 'spell_norushen_icy_fear_damage'),
(145765, 'spell_norushen_fusion'),
(146173, 'spell_norushen_unleashed'),
(146174, 'spell_norushen_unleashed'),
(144452, 'spell_norushen_purified');

-- Implicit targets: the "nearby entry" effects aim at the Amalgam / the Blind Hatred trigger,
-- and the "area entry" damage spells only hit players (they would otherwise hit the Amalgam and its adds too)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (145226, 145143, 145064, 146173, 146174) AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=3 AND `SourceEntry` IN (145227, 147082, 145073) AND `ConditionTypeOrReference`=32;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 145226, 0, 0, 31, 0, 3, 72565, 0, '', 0, 'Amalgam of Corruption - Blind Hatred - target Blind Hatred'),
(13, 1, 145143, 0, 0, 31, 0, 3, 72276, 0, '', 0, 'Norushen - Extract Corruption - target Amalgam of Corruption'),
(13, 1, 145064, 0, 0, 31, 0, 3, 72276, 0, '', 0, 'Essence of Corruption - Expel Corruption - target Amalgam of Corruption'),
(13, 1, 146173, 0, 0, 31, 0, 3, 72276, 0, '', 0, 'Manifestation of Corruption - Unleashed - target Amalgam of Corruption'),
(13, 1, 146174, 0, 0, 31, 0, 3, 72276, 0, '', 0, 'Essence of Corruption - Unleashed - target Amalgam of Corruption'),
(13, 3, 145227, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Amalgam of Corruption - Blind Hatred - only players'),
(13, 3, 147082, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Manifestation of Corruption - Burst of Anger - only players'),
(13, 3, 145073, 0, 0, 32, 0, 16, 0, 0, '', 0, 'Residual Corruption - Residual Corruption - only players');

-- No creature_text: neither 7.3.5 dump (nor the 5.4.8 data) has Norushen's lines (groups 0, 1, 2, 8, 9 are used by the script).
-- No areatrigger_create_properties: the server-side area triggers 1080 (144479), 1106 (145064) and 1107 (145074) are in no
-- dump, so at_norushen_expel_corruption, at_norushen_expel_corruption_amalgam and at_norushen_residual_corruption stay unbound.

-- ============================================================
-- Siege of Orgrimmar: Sha of Pride (boss_sha_of_pride.cpp)

-- Sha of Pride, Norushen and the adds
UPDATE `creature_template` SET `ScriptName`='boss_sha_of_pride' WHERE `entry`=71734;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_norushen' WHERE `entry`=71965;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_lingering_corruption' WHERE `entry`=72791;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_manifestation_of_pride' WHERE `entry`=71946;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_reflection' WHERE `entry`=72172;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_rift_of_corruption' WHERE `entry`=72846;

-- Outro: Jaina, Lor'themar and the portals to the Galakras area
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_jaina_proudmoore' WHERE `entry`=73598;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_lorthemar_theron' WHERE `entry`=73605;
UPDATE `creature_template` SET `ScriptName`='npc_sha_of_pride_portal_to_orgrimmar' WHERE `entry` IN (73535, 73536);

-- Shadow Prison floor traps (A/B/C of the west, north, east and south prisons)
UPDATE `gameobject_template` SET `ScriptName`='go_sha_of_pride_shadow_prison_trap' WHERE `entry` IN
(221750, 221751, 221752, 221753, 221754, 221755, 221756, 221757, 221758, 221759, 221760, 221761);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(149207, 'spell_sha_of_pride_corrupted_touch'),
(144400, 'spell_sha_of_pride_swelling_pride'),
(144351, 'spell_sha_of_pride_mark_of_arrogance'),
(144911, 'spell_sha_of_pride_add_pride'),
(145320, 'spell_sha_of_pride_add_pride'),
(146818, 'spell_sha_of_pride_add_pride'),
(144379, 'spell_sha_of_pride_add_pride'),
(144788, 'spell_sha_of_pride_add_pride'),
(144615, 'spell_sha_of_pride_add_pride'),
(144836, 'spell_sha_of_pride_add_pride'),
(147198, 'spell_sha_of_pride_add_pride'),
(147388, 'spell_sha_of_pride_add_pride'),
(145066, 'spell_sha_of_pride_projection_missile'),
(144343, 'spell_sha_of_pride_pride'),
(144358, 'spell_sha_of_pride_wounded_pride'),
(144370, 'spell_sha_of_pride_last_word'),
(144800, 'spell_sha_of_pride_self_reflection'),
(144574, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144636, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144683, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144684, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144832, 'spell_sha_of_pride_unleashed'),
(146595, 'spell_sha_of_pride_gift_of_the_titans'),
(144359, 'spell_sha_of_pride_gift_of_the_titans_aura'),
(147183, 'spell_sha_of_pride_unstable_corruption'),
(147389, 'spell_sha_of_pride_unstable_corruption_rift'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(149207, 'spell_sha_of_pride_corrupted_touch'),
(144400, 'spell_sha_of_pride_swelling_pride'),
(144351, 'spell_sha_of_pride_mark_of_arrogance'),
(144911, 'spell_sha_of_pride_add_pride'),
(145320, 'spell_sha_of_pride_add_pride'),
(146818, 'spell_sha_of_pride_add_pride'),
(144379, 'spell_sha_of_pride_add_pride'),
(144788, 'spell_sha_of_pride_add_pride'),
(144615, 'spell_sha_of_pride_add_pride'),
(144836, 'spell_sha_of_pride_add_pride'),
(147198, 'spell_sha_of_pride_add_pride'),
(147388, 'spell_sha_of_pride_add_pride'),
(145066, 'spell_sha_of_pride_projection_missile'),
(144343, 'spell_sha_of_pride_pride'),
(144358, 'spell_sha_of_pride_wounded_pride'),
(144370, 'spell_sha_of_pride_last_word'),
(144800, 'spell_sha_of_pride_self_reflection'),
(144574, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144636, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144683, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144684, 'spell_sha_of_pride_corrupted_prison_periodic'),
(144832, 'spell_sha_of_pride_unleashed'),
(146595, 'spell_sha_of_pride_gift_of_the_titans'),
(144359, 'spell_sha_of_pride_gift_of_the_titans_aura'),
(147183, 'spell_sha_of_pride_unstable_corruption'),
(147389, 'spell_sha_of_pride_unstable_corruption_rift');

-- Implicit targets: Unleashed kills Norushen; the *_AREA_ENTRY damage and pride spells hit players only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (144832, 144615, 145320, 146818, 147198, 147388, 149209, 144854);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 144832, 0, 0, 31, 0, 3, 71965, 0, 0, 0, 0, '', 'Unleashed - target Norushen'),
(13, 2, 144615, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Corrupted Prison knockback damage - players'),
(13, 1, 145320, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Projection damage - players'),
(13, 1, 146818, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Aura of Pride damage - players'),
(13, 1, 147198, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Unstable Corruption damage - players'),
(13, 1, 147388, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Collapsing Rift damage - players'),
(13, 1, 149209, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Corrupted Touch damage - players'),
(13, 1, 144854, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Final Gift - players');

-- Corrupted Prison teleports the prisoner into its prison (effect 0, TARGET_DEST_DB). No dump has these rows: the
-- positions are the prison centres used by the reference script for the Shadow Prison trigger.
DELETE FROM `spell_target_position` WHERE `ID` IN (144574, 144636, 144683, 144684) AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(144574, 0, 0, 1136, 764.30, 1137.92, 356.08, 4.17, 0),
(144636, 0, 0, 1136, 772.71, 1096.25, 356.08, 2.53, 0),
(144683, 0, 0, 1136, 731.98, 1087.30, 356.08, 0.93, 0),
(144684, 0, 0, 1136, 722.91, 1128.89, 356.08, 5.65, 0);
