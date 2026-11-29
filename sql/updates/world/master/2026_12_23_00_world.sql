-- Mage spell pass: script bindings, proc rows and areatrigger scripts for spell_mage.cpp.

-- Scripts that are registered in spell_mage.cpp but have no binding in any update of this repository
-- (they only fire if the base dump happens to carry the row). Rebinding them is a no-op where it does.
DELETE FROM `spell_script_names` WHERE (`spell_id`=120 AND `ScriptName`='spell_mage_cone_of_cold')
    OR (`spell_id`=2120 AND `ScriptName`='spell_mage_flamestrike')
    OR (`spell_id`=11366 AND `ScriptName`='spell_mage_pyroblast')
    OR (`spell_id`=11426 AND `ScriptName`='spell_mage_ice_barrier')
    OR (`spell_id`=32826 AND `ScriptName`='spell_mage_polymorph_visual')
    OR (`spell_id`=33395 AND `ScriptName`='spell_mage_water_elemental_freeze')
    OR (`spell_id`=44457 AND `ScriptName`='spell_mage_living_bomb')
    OR (`spell_id`=82691 AND `ScriptName`='spell_mage_ring_of_frost_freeze');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(120, 'spell_mage_cone_of_cold'),
(2120, 'spell_mage_flamestrike'),
(11366, 'spell_mage_pyroblast'),
(11426, 'spell_mage_ice_barrier'),
(32826, 'spell_mage_polymorph_visual'),
(33395, 'spell_mage_water_elemental_freeze'),
(44457, 'spell_mage_living_bomb'),
(82691, 'spell_mage_ring_of_frost_freeze');

-- Displacement: 212801 is the variant that overrides 195676 (SpecializationSpells), same dummy effect.
DELETE FROM `spell_script_names` WHERE `spell_id`=212801 AND `ScriptName`='spell_mage_displacement';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(212801, 'spell_mage_displacement');

-- Classes removed from spell_mage.cpp, their rows would only log a missing script at startup:
--  spell_mage_firestarter_dots: Firestarter covers Fireball and Pyroblast only, not Ignite (12654); 321712 does
--    not exist in 7.3.5.
--  spell_mage_flurry_damage: applied Winter's Chill on every Flurry hit, now done by spell_mage_flurry and only
--    with Brain Freeze.
--  spell_mage_scorch: the class was removed earlier (guaranteed crit below 30% health is not 7.3.5), the binding
--    added by 2025_08_31_04_world.sql stayed behind.
DELETE FROM `spell_script_names` WHERE (`spell_id`=12654 AND `ScriptName`='spell_mage_firestarter_dots')
    OR (`spell_id`=321712 AND `ScriptName`='spell_mage_firestarter_dots')
    OR (`spell_id`=228354 AND `ScriptName`='spell_mage_flurry_damage')
    OR (`spell_id`=2948 AND `ScriptName`='spell_mage_scorch');

-- Brain Freeze (190447) and Fingers of Frost (112965): the passives have no proc data of their own in 7.3.5.
-- Both proc from the damage of Frostbolt (228597) / Frozen Orb (84721), which are triggered spells, and the
-- scripts match them by id and roll the chance: PROC_FLAG_DEAL_HARMFUL_SPELL, PROC_SPELL_TYPE_DAMAGE,
-- PROC_SPELL_PHASE_HIT, PROC_ATTR_TRIGGERED_CAN_PROC. The previous Fingers of Frost row filtered on family
-- flags of a later expansion.
-- Jouster (214626): same events, from the Ice Lance damage spell (228598).
DELETE FROM `spell_proc` WHERE `SpellId` IN (190447, 112965, 214626);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(190447, 0, 0, 0, 0, 0, 0, 0x10000, 0, 0x1, 0x2, 0, 0x2, 0, 0, 100, 0, 0),
(112965, 0, 0, 0, 0, 0, 0, 0x10000, 0, 0x1, 0x2, 0, 0x2, 0, 0, 100, 0, 0),
(214626, 0, 0, 0, 0, 0, 0, 0x10000, 0, 0x1, 0x2, 0, 0x2, 0, 0, 100, 0, 0);

-- Fingers of Frost buff (44544): its charges are spent by spell_mage_ice_lance, once per cast. The row removed
-- here dropped a stack for a family flag (mask 3, 0x100) taken from a later expansion's Ice Lance.
DELETE FROM `spell_proc` WHERE `SpellId`=44544;

-- Ice Floes (108839): three stacks sharing one proc charge. The proc has to take a stack
-- (PROC_ATTR_USE_STACKS_FOR_CHARGES), spending the charge removes the whole aura on the first cast. Flags are
-- the spell cast flags the row already had, at PROC_SPELL_PHASE_CAST.
DELETE FROM `spell_proc` WHERE `SpellId`=108839;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(108839, 0, 0, 0, 0, 0, 0, 0x15400, 0, 0, 0x1, 0, 0x10, 0, 0, 0, 0, 0);

-- Areatrigger scripts: Frozen Orb (spell 84714) and Rune of Power (spell 116011).
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_mage_frozen_orb' WHERE `Id`=8661 AND `IsCustom`=0;
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_mage_rune_of_power' WHERE `Id`=304 AND `IsCustom`=0;
