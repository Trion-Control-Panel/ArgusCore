-- Warlock spell script pass (7.3.5 client data): proc definition and the Demonic Circle caster aura.

-- Immolate passive (193541): procs on the caster's own periodic damage, normal and critical ticks
-- (ProcFlags 0x40000 = deal harmful periodic, SpellTypeMask 1 = damage, SpellPhaseMask 2 = hit, HitMask 3 = normal | critical).
-- The script restricts it to Immolate (157736) and grants the Soul Shard Fragments.
DELETE FROM `spell_proc` WHERE `SpellId` = 193541;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(193541, 0, 5, 0, 0, 0, 0, 0x40000, 0, 1, 2, 3, 0, 0, 0, 100, 0, 0);

-- Demonic Circle: Teleport (48020) has SpellAuraRestrictions.CasterAuraSpell = 62388, a spell with no Spell.db2 record:
-- without that aura on the caster the engine refuses every cast with SPELL_FAILED_CASTER_AURASTATE. 62388 is a server-side
-- aura (plain dummy, permanent, not cancelable) that spell_warl_demonic_circle_summon keeps on the warlock while he is
-- within teleport range of his circle.
DELETE FROM `serverside_spell` WHERE `Id` = 62388;
INSERT INTO `serverside_spell` (`Id`, `DifficultyID`, `Attributes`, `AttributesEx3`, `CastingTimeIndex`, `DurationIndex`, `RangeIndex`, `SchoolMask`, `SpellName`) VALUES
(62388, 0, 0x80000000, 0, 1, 21, 1, 1, 'Demonic Circle: Teleport (48020) - caster aura spell');
DELETE FROM `serverside_spell_effect` WHERE `SpellID` = 62388;
INSERT INTO `serverside_spell_effect` (`SpellID`, `EffectIndex`, `DifficultyID`, `Effect`, `EffectAura`, `ImplicitTarget1`) VALUES
(62388, 0, 0, 6, 4, 1);
