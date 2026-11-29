-- Demon Hunter proc data. ProcFlags / Chance / Cooldown left at 0 fall back to the client data
-- of the aura (SpellMgr::LoadSpellProcs).
-- A `spell_proc` row with SpellPhaseMask 0 never matches a spell event
-- (SpellMgr::CanSpellTriggerProcOnEvent), so the SpellId-only rows of these auras kept their
-- scripts from ever running on spell hits.
DELETE FROM `spell_proc` WHERE `SpellId` IN (197125, 206475, 192939, 203556, 206473, 213010, 222703, 207685, 247254);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Chaos Strike (Passive): Fury refund on critical strikes of Chaos Strike / Annihilation only.
-- The row in place carried a later expansion's family mask and no crit requirement.
(197125, 0, 107, 0x00004000, 0x00000000, 0x00000000, 0x80000000, 0, 0, 0, 0x2, 0x2, 0x2, 0, 0, 0, 0, 0),
-- Chaos Cleave: hits of Chaos Strike / Annihilation (triggered spells, so triggered-can-proc)
(206475, 0, 107, 0x00004000, 0x00000800, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Fel Mastery: Fury when Fel Rush's damage (192611, a triggered spell) hits; script filters the spell
(192939, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Master of the Glaive: snare on Throw Glaive hits; script filters the spell
(203556, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x2, 0x0, 0x0, 0, 0, 0, 0, 0),
-- Bloodlet: bleed from Throw Glaive hits; script filters the spell
(206473, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0x0, 0x0, 0, 0, 0, 0, 0),
-- Charred Warblades: heal from Fire damage dealt, most of it by triggered spells; script filters the school
(213010, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Fel Barrage (Passive): charge from Havoc damage spells incl. triggered hits; script filters the spells
(222703, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Sigil of Misery: disorient counts damage taken to break; same defaults a generated entry gets for a fear aura
(207685, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Blade Turning (7.3 talent 247254 -> 247253): parried attacks only
(247254, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0, 0x20, 0x0, 0, 0, 0, 0, 0);
