-- Mage, round 2: bindings and proc rows of the abilities added to spell_mage.cpp.

-- spell_mage_arcane_blast was removed: it took a second charge of Presence of Mind (205025) for every Arcane Blast,
-- on top of the one the engine spends through the spell mod proc of 205025.
DELETE FROM `spell_script_names` WHERE `spell_id`=30451 AND `ScriptName`='spell_mage_arcane_blast';

DELETE FROM `spell_script_names` WHERE (`spell_id`=12051 AND `ScriptName`='spell_mage_evocation')
    OR (`spell_id`=224968 AND `ScriptName`='spell_mage_mark_of_aluneth')
    OR (`spell_id`=211076 AND `ScriptName`='spell_mage_mark_of_aluneth_detonate')
    OR (`spell_id`=114923 AND `ScriptName`='spell_mage_nether_tempest')
    OR (`spell_id`=114954 AND `ScriptName`='spell_mage_nether_tempest_damage')
    OR (`spell_id`=210805 AND `ScriptName`='spell_mage_time_anomaly')
    OR (`spell_id`=236788 AND `ScriptName`='spell_mage_dampened_magic')
    OR (`spell_id`=133 AND `ScriptName`='spell_mage_fireball')
    OR (`spell_id`=12654 AND `ScriptName`='spell_mage_conflagration_flare_up')
    OR (`spell_id`=226757 AND `ScriptName`='spell_mage_conflagration_flare_up')
    OR (`spell_id`=203286 AND `ScriptName`='spell_mage_greater_pyroblast')
    OR (`spell_id`=194466 AND `ScriptName`='spell_mage_phoenixs_flames')
    OR (`spell_id`=224637 AND `ScriptName`='spell_mage_phoenixs_flames_splash')
    OR (`spell_id`=215773 AND `ScriptName`='spell_mage_phoenix_reborn')
    OR (`spell_id`=238091 AND `ScriptName`='spell_mage_warmth_of_the_phoenix')
    OR (`spell_id`=2948 AND `ScriptName`='spell_mage_scorched_earth')
    OR (`spell_id`=1953 AND `ScriptName`='spell_mage_cauterizing_blink')
    OR (`spell_id`=212653 AND `ScriptName`='spell_mage_cauterizing_blink')
    OR (`spell_id`=76613 AND `ScriptName`='spell_mage_mastery_icicles')
    OR (`spell_id` IN (148012, 148013, 148014, 148015, 148016) AND `ScriptName`='spell_mage_icicle_storage')
    OR (`spell_id`=148023 AND `ScriptName`='spell_mage_icicle_periodic')
    OR (`spell_id`=148022 AND `ScriptName`='spell_mage_icicle_damage')
    OR (`spell_id`=199786 AND `ScriptName`='spell_mage_glacial_spike')
    OR (`spell_id`=228600 AND `ScriptName`='spell_mage_glacial_spike_damage')
    OR (`spell_id`=205027 AND `ScriptName`='spell_mage_bone_chilling')
    OR (`spell_id`=205766 AND `ScriptName`='spell_mage_bone_chilling_buff')
    OR (`spell_id`=198120 AND `ScriptName`='spell_mage_frostbite')
    OR (`spell_id`=206431 AND `ScriptName`='spell_mage_burst_of_cold')
    OR (`spell_id`=198064 AND `ScriptName`='spell_mage_prismatic_cloak')
    OR (`spell_id`=122 AND `ScriptName`='spell_mage_chilled_to_the_bone')
    OR (`spell_id`=33395 AND `ScriptName`='spell_mage_chilled_to_the_bone')
    OR (`spell_id`=198127 AND `ScriptName`='spell_mage_chilled_to_the_bone_damage')
    OR (`spell_id`=228597 AND `ScriptName`='spell_mage_deep_shatter')
    OR (`spell_id`=214634 AND `ScriptName`='spell_mage_ebonbolt')
    OR (`spell_id`=228599 AND `ScriptName`='spell_mage_ebonbolt_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
-- Arcane
(12051, 'spell_mage_evocation'), -- Aegwynn's Ascendance
(224968, 'spell_mage_mark_of_aluneth'),
(211076, 'spell_mage_mark_of_aluneth_detonate'), -- Aluneth's Avarice
(114923, 'spell_mage_nether_tempest'),
(114954, 'spell_mage_nether_tempest_damage'),
(210805, 'spell_mage_time_anomaly'),
(236788, 'spell_mage_dampened_magic'),
(198064, 'spell_mage_prismatic_cloak'),
-- Fire
(133, 'spell_mage_fireball'), -- Firestarter (honor talent)
(12654, 'spell_mage_conflagration_flare_up'), -- Ignite
(226757, 'spell_mage_conflagration_flare_up'), -- Conflagration
(203286, 'spell_mage_greater_pyroblast'),
(194466, 'spell_mage_phoenixs_flames'),
(224637, 'spell_mage_phoenixs_flames_splash'),
(215773, 'spell_mage_phoenix_reborn'),
(238091, 'spell_mage_warmth_of_the_phoenix'),
(2948, 'spell_mage_scorched_earth'), -- Scorch
(1953, 'spell_mage_cauterizing_blink'), -- Blink
(212653, 'spell_mage_cauterizing_blink'), -- Shimmer
-- Frost
(76613, 'spell_mage_mastery_icicles'),
(148012, 'spell_mage_icicle_storage'),
(148013, 'spell_mage_icicle_storage'),
(148014, 'spell_mage_icicle_storage'),
(148015, 'spell_mage_icicle_storage'),
(148016, 'spell_mage_icicle_storage'),
(148023, 'spell_mage_icicle_periodic'),
(148022, 'spell_mage_icicle_damage'),
(199786, 'spell_mage_glacial_spike'),
(228600, 'spell_mage_glacial_spike_damage'),
(205027, 'spell_mage_bone_chilling'),
(205766, 'spell_mage_bone_chilling_buff'),
(198120, 'spell_mage_frostbite'),
(206431, 'spell_mage_burst_of_cold'),
(122, 'spell_mage_chilled_to_the_bone'), -- Frost Nova
(33395, 'spell_mage_chilled_to_the_bone'), -- Freeze (Water Elemental)
(198127, 'spell_mage_chilled_to_the_bone_damage'),
(228597, 'spell_mage_deep_shatter'), -- Frostbolt (damage)
(214634, 'spell_mage_ebonbolt'),
(228599, 'spell_mage_ebonbolt_damage'); -- Glacial Eruption

-- Proc rows. The scripts pick the triggering spell by id, the rows only decide which events reach them.
--  76613 Mastery: Icicles: damage of Frostbolt (228597, a triggered spell): PROC_FLAG_DEAL_HARMFUL_SPELL,
--    PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_ATTR_TRIGGERED_CAN_PROC.
--  205027 Bone Chilling: every Chilled (205708) or Cone of Cold slow (212792) cast on a target, both triggered and
--    without damage: PROC_FLAG_DEAL_HARMFUL_ABILITY | PROC_FLAG_DEAL_HARMFUL_SPELL | PROC_FLAG_DEAL_HARMFUL_PERIODIC
--    (whichever of the three the engine gives the cast), PROC_SPELL_PHASE_HIT, PROC_ATTR_TRIGGERED_CAN_PROC.
--  79684 Arcane Missiles: "each damaging spell cast", so once per cast (PROC_SPELL_PHASE_CAST) and not once per
--    target hit. The proc flags stay those of the spell, as in the row of 2026_08_07_08_world.sql this replaces.
--    The chance is rolled by the script.
--  215773 Phoenix Reborn: ticks of Ignite: PROC_FLAG_DEAL_HARMFUL_PERIODIC, PROC_SPELL_TYPE_DAMAGE,
--    PROC_SPELL_PHASE_HIT. Chance (10) and cooldown (3 sec) stay those of the spell.
--  238091 Warmth of the Phoenix: a Phoenix's Flames cast, once per cast (same three flags, PROC_SPELL_PHASE_CAST).
--    Chance (50) stays that of the spell.
--  198120 Frostbite: as Bone Chilling. Chance (15) stays that of the spell.
--  206431 Burst of Cold: a Frost Nova cast, once per cast.
--  198064 Prismatic Cloak: a Blink or Shimmer cast, a helpful spell on the mage itself:
--    PROC_FLAG_DEAL_HELPFUL_ABILITY | PROC_FLAG_DEAL_HELPFUL_SPELL, PROC_SPELL_PHASE_CAST.
DELETE FROM `spell_proc` WHERE `SpellId` IN (76613, 205027, 79684, 215773, 238091, 198120, 206431, 198064);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(76613, 0, 0, 0, 0, 0, 0, 0x10000, 0, 0x1, 0x2, 0, 0x2, 0, 0, 100, 0, 0),
(205027, 0, 0, 0, 0, 0, 0, 0x51000, 0, 0, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
(79684, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(215773, 0, 0, 0, 0, 0, 0, 0x40000, 0, 0x1, 0x2, 0, 0, 0, 0, 0, 0, 0),
(238091, 0, 0, 0, 0, 0, 0, 0x51000, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(198120, 0, 0, 0, 0, 0, 0, 0x51000, 0, 0, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
(206431, 0, 0, 0, 0, 0, 0, 0x51000, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(198064, 0, 0, 0, 0, 0, 0, 0x4400, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0);
