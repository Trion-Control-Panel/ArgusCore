-- Shaman proc data for the scripts of 2026_12_28_00. Family flags come from the EffectSpellClassMask of 7.3.5 spells that
-- modify the spell in question: Chain Heal 0x100 (mask 0: 231780, 157154), Riptide 0x10 (mask 2: 231725, 200072),
-- Healing Surge 0x80 (mask 0) and Healing Wave 0x10000 (mask 2) (53390 itself).
-- ProcFlags: 0x4 melee swing, 0x10 melee ability, 0x100 ranged ability, 0x400 helpful ability, 0x1000 harmful ability,
-- 0x4000 helpful spell, 0x10000 harmful spell, 0x40000 harmful periodic, 0x200000 helpful periodic.
DELETE FROM `spell_proc` WHERE `SpellId` IN (16196, 51564, 53390, 77756, 114052, 194084, 210707);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
-- Resurgence: direct heals on hit, normal and critical (the script wants the crit, or Bottomless Depths)
(16196,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x4400,0x0,0x2,0x2,0x0,0x0,0x0,0,0,0,0),
-- Tidal Waves: once per Chain Heal or Riptide cast (on hit Chain Heal procced once per target, the Riptide HoT is out)
(51564,0x00,11,0x00000100,0x00000000,0x00000010,0x00000000,0x4400,0x0,0x0,0x1,0x0,0x0,0x0,0,0,0,0),
-- Tidal Waves (buff): a stack is spent by the Healing Wave or Healing Surge it modified (REQ_SPELLMOD, USE_STACKS_FOR_CHARGES)
(53390,0x00,11,0x00000080,0x00000000,0x00010000,0x00000000,0x4400,0x0,0x0,0x1,0x0,0x18,0x0,0,0,0,0),
-- Lava Surge: periodic damage only (the script keeps Flame Shock), chance from the aura (10%)
(77756,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x40000,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
-- Ascendance (Restoration): every heal done, periodic and triggered ones included
(114052,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x204400,0x0,0x2,0x2,0x0,0x2,0x0,0,0,0,0),
-- Flametongue: weapon attacks, also triggered ones (Stormstrike and Windfury hits are triggered spells)
(194084,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x14,0x0,0x1,0x2,0x0,0x2,0x0,0,0,0,0),
-- Aftershock: any spell cast that has a power cost (the script keeps those that spent Maelstrom)
(210707,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x15510,0x0,0x0,0x1,0x0,0x4,0x0,0,0,0,0);
