-- Warrior spell pass: spell_proc.
-- A spell_proc row with SpellPhaseMask = 0 can never proc on a "done" spell event
-- (SpellMgr::CanSpellTriggerProcOnEvent), which is what the SpellId-only rows of 2026_08_07_08 are.
-- ProcFlags / Chance / Cooldown / Charges are left at 0 on purpose wherever the client data supplies
-- them (SpellMgr::LoadSpellProcs falls back to SpellAuraOptions).

DELETE FROM `spell_proc` WHERE `SpellId` IN (184361, 152278, 184783, 238111, 206315, 206313, 207982, 248579, 200860, 60503, 5301);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Enrage: Bloodthirst ([1] 0x400) and Rampage ([3] 0x1000, the flag Massacre/Carnage use to change its cost;
-- the old row had 0x08000000, which no 7.3.5 Warrior spell carries). Finish phase, crit is checked in the script.
(184361, 0, 4, 0x00000000, 0x00000400, 0x00000000, 0x00001000, 0, 0, 0, 0x4, 0, 0, 0, 0, 0, 0, 0),
-- Anger Management / Tactician / Soul of the Slaughter: once per cast that spent a resource
(152278, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0x4, 0, 0, 0, 0, 0),
(184783, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0x4, 0, 0, 0, 0, 0),
(238111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0x4, 0, 0, 0, 0, 0),
-- Massacre: critical hits only (the script restricts it to Execute)
(206315, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x2, 0x2, 0, 0, 0, 0, 0, 0),
-- Frenzy (script: Furious Slash)
(206313, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Focused Rage: the buff is spent by Mortal Strike ([0] 0x02000000, its own effect class mask)
(207982, 0, 4, 0x02000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Precise Strikes (script: Colossus Smash / Warbreaker)
(248579, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Unrivaled Strength (script: Battle Cry)
(200860, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Overpower!: the charge is spent when Overpower is cast (script)
(60503, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Revenge Trigger: dodge and parry only (a taken-hit proc without HitMask means normal + critical hits)
(5301, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x30, 0, 0, 0, 0, 0, 0);

-- Auras that had no row and either never procced or procced from everything.
DELETE FROM `spell_proc` WHERE `SpellId` IN (12950, 85739, 202288, 215538, 12292, 203179, 248621);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Whirlwind (Rank 2) grants Meat Cleaver from Whirlwind only ([1] 0x4); its damage casts are triggered spells
(12950, 0, 4, 0x00000000, 0x00000004, 0x00000000, 0x00000000, 0, 0, 0, 0x3, 0, 0x2, 0, 0, 0, 0, 0),
-- Meat Cleaver: spent by Bloodthirst / Rampage
(85739, 0, 4, 0x00000000, 0x00000400, 0x00000000, 0x00001000, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),
-- Renewed Fury: Ignore Pain only ([3] 0x2000)
(202288, 0, 4, 0x00000000, 0x00000000, 0x00000000, 0x00002000, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0),
-- Trauma: damage of Slam ([0] 0x00200000), Execute ([0] 0x20000000) and Whirlwind ([1] 0x4, triggered casts)
(215538, 0, 4, 0x20200000, 0x00000004, 0x00000000, 0x00000000, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- Bloodbath: any damage dealt, including triggered hits (Rampage, Whirlwind)
(12292, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- Opportunity Strikes: damaging hits, including triggered ones (Whirlwind)
(203179, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
-- In For The Kill (script: Colossus Smash / Warbreaker)
(248621, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x2, 0, 0, 0, 0, 0, 0, 0);

-- Single charge spellmod buffs: the rows of 2026_08_12_05 had no family mask, so any melee ability
-- (or any helpful ability) spent the charge. The masks are each buff's own effect class mask.
DELETE FROM `spell_proc` WHERE `SpellId` IN (5302, 202573, 202574, 206316, 202225);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(5302, 0, 4, 0x00000400, 0x00000000, 0x00000000, 0x00000000, 4112, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),    -- Revenge!: Revenge
(202573, 0, 4, 0x00000400, 0x00000000, 0x00000000, 0x00000000, 16, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),    -- Vengeance: Revenge
(202574, 0, 4, 0x00000000, 0x00000000, 0x00000000, 0x00002000, 1024, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),  -- Vengeance: Ignore Pain
(206316, 0, 4, 0x00000000, 0x00000000, 0x00000000, 0x00001000, 16, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0),    -- Massacre: Rampage
-- Furious Charge: the Bloodthirst heal ([2] 0x10000), which is a triggered cast
(202225, 0, 4, 0x00000000, 0x00000000, 0x00010000, 0x00000000, 17424, 0, 0, 0x1, 0, 0x2, 0, 0, 0, 0, 0);
