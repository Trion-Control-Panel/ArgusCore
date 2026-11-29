-- Warrior, missing abilities: spell_proc.
-- ProcFlags / Chance / Cooldown are left at 0 wherever the client data supplies them (SpellMgr::LoadSpellProcs falls
-- back to SpellAuraOptions). Family masks are the SpellClassOptions masks of the triggering abilities:
-- Battle Cry [0] 0x10, Thunder Clap [0] 0x80, Revenge [0] 0x400, Demoralizing Shout [0] 0x20000,
-- Mortal Strike [0] 0x02000000, Execute [0] 0x20000000, Whirlwind [1] 0x4, Devastate / Devastator [1] 0x40,
-- Bloodthirst [1] 0x400, Raging Blow [1] 0x2000, Bladestorm [1] 0x4000, Colossus Smash [1] 0x40000000,
-- Ravager [3] 0x800, Rampage [3] 0x1000, Warbreaker [3] 0x8000.

DELETE FROM `spell_proc` WHERE `SpellId` IN (205484, 115768, 198817, 199202, 213857, 213871, 236308);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Inspiring Presence (area aura on every raid member): damage dealt by that member, triggered hits included
(205484, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- Deep Wounds: Devastate, Devastator (a triggered cast) and Revenge. Without a row every melee ability applied the bleed.
(115768, 0, 4, 0x00000400, 0x00000040, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- Sharpen Blade (honor talent): the row of 2026_08_12_05 had no family mask, so any ability spent the charge.
-- Spent when Mortal Strike hits.
(198817, 0, 4, 0x02000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Thirst for Battle (honor talent): Bloodthirst only
(199202, 0, 4, 0x00000000, 0x00000400, 0x00000000, 0x00000000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Battle Trance (honor talent): the Raging Blow cast (its two weapon strikes are triggered casts and do not count)
(213857, 0, 4, 0x00000000, 0x00002000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Bodyguard (honor talent): Physical damage taken by the protected ally
(213871, 1, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0, 0),
-- Storm of Destruction (honor talent): Mortal Wounds from Bladestorm and Ravager hits (triggered casts)
(236308, 0, 4, 0x00000000, 0x00004000, 0x00000000, 0x00000800, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0);

-- Arms artifact traits (Strom'kar, the Warbreaker).
DELETE FROM `spell_proc` WHERE `SpellId` IN (209541, 209548, 209566, 209567, 248580, 248625);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Touch of Zakajz: damage of Mortal Strike
(209541, 0, 4, 0x02000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Will of the First King: critical strikes of Whirlwind (its damage casts are triggered spells)
(209548, 0, 4, 0x00000000, 0x00000004, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0x2, 0x2, 0, 0, 0, 0, 0),
-- Corrupted Blood of Zakajz: the trait is triggered by Battle Cry, the buff by any damage dealt
(209566, 0, 4, 0x00000010, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(209567, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- Shattered Defenses: triggered by Colossus Smash / Warbreaker; the buff ("your next Mortal Strike or Execute") has
-- no charge in the client data and was never spent, the row of 2026_08_12_05 had no family mask
(248580, 0, 4, 0x00000000, 0x40000000, 0x00000000, 0x00008000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(248625, 0, 4, 0x22000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 1);

-- Fury artifact traits (Warswords of the Valarjar).
DELETE FROM `spell_proc` WHERE `SpellId` IN (200845, 200863, 200979, 200872, 200986, 200875, 238076);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Rage of the Valarjar: Rampage and Execute
(200845, 0, 4, 0x20000000, 0x00000000, 0x00000000, 0x00001000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Sense Death: Execute; the buff ("your next Execute will cost 0 rage") is spent by Execute only (the row of
-- 2026_08_12_05 had no family mask)
(200863, 0, 4, 0x20000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
(200979, 0, 4, 0x20000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Odyn's Champion: the trait is triggered by Rampage, the buff once per ability cast
(200872, 0, 4, 0x00000000, 0x00000000, 0x00000000, 0x00001000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
(200986, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Juggernaut: Execute
(200875, 0, 4, 0x20000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Pulse of Battle: critical strikes of Raging Blow's weapon strikes (triggered casts)
(238076, 0, 4, 0x00000000, 0x00002000, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0x2, 0x2, 0, 0, 0, 0, 0);

-- Protection artifact traits (Scale of the Earth-Warder).
DELETE FROM `spell_proc` WHERE `SpellId` IN (188778, 189059, 203576, 238149);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Might of the Vrykul: Demoralizing Shout
(188778, 0, 4, 0x00020000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Scales of Earth ("critical blocks have a chance") and Dragon Scales ("blocking an attack has a chance"): blocked
-- attacks only. The proc system has no hit flag for a critical block, so Scales of Earth rolls on every block.
(189059, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0, 0, 0, 0, 0, 0),
(203576, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0, 0, 0, 0, 0, 0),
-- Neltharion's Thunder: Thunder Clap
(238149, 0, 4, 0x00000080, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0, 0, 0, 0, 0, 0, 0);
