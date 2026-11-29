-- Paladin spell pass: spell_proc.
-- 2026_08_07_08 / 2026_08_08_05 added rows holding only a SpellId for several of these auras. Such a row takes its
-- ProcFlags from the client data but has no SpellPhaseMask, so every spell based proc of the aura is rejected.
-- ProcFlags 87312 = 0x15510 (done melee/ranged ability, helpful/harmful ability, helpful/harmful spell).

DELETE FROM `spell_proc` WHERE `SpellId` IN (85043, 152261, 53651, 177173, 196941, 205191, 216860);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(85043, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1075, 0, 0, 0, 0, 0, 0),  -- Grand Crusader: hit phase; normal/crit/absorb (ability used) and dodge/parry (attack avoided), told apart by the script
(152261, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 8256, 2, 0, 0, 0, 0, 0), -- Holy Shield: blocked attacks only
(53651, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 2, 0, 0, 0, 0, 0),     -- Light's Beacon: heals, also from triggered spells (Holy Shock, Light of Dawn)
(177173, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 2, 0, 0, 0, 0, 0),    -- Light's Beacon (Beacon of Faith): same
(196941, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 0, 0, 0, 0),    -- Judgment of Light (debuff): attacks taken, charges from client data
(205191, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),    -- Eye for an Eye
(216860, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0);    -- Judgments of the Pure

-- Procs from Holy Power spenders: once per cast.
DELETE FROM `spell_proc` WHERE `SpellId` IN (234299, 238062);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(234299, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0), -- Fist of Justice (Retribution)
(238062, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0); -- Righteous Verdict

-- "Next ability" buffs: one charge, dropped only by the cast that used their spell modifier (PROC_ATTR_REQ_SPELLMOD).
-- 223819 and 216413 have no SpellAuraOptions (no proc flags, chance or charges) in client data, 209785 has no charges.
DELETE FROM `spell_proc` WHERE `SpellId` IN (209785, 223819, 216411, 216413, 238996);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(209785, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1), -- The Fires of Justice (buff)
(223819, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1), -- Divine Purpose (Retribution buff)
(216411, 0, 0, 0, 0, 0, 0, 81920, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1), -- Divine Purpose (Holy Shock buff)
(216413, 0, 0, 0, 0, 0, 0, 81920, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1), -- Divine Purpose (Light of Dawn buff)
(238996, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1); -- Righteous Verdict (buff)

-- Awakening: once per Light of Dawn cast (family mask taken from the Light of Dawn cost modifier of 216413), the
-- chance is rolled by the script. The previous row used the hit phase, one roll per unit healed.
DELETE FROM `spell_proc` WHERE `SpellId` = 248033;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(248033, 0, 10, 0, 0, 262144, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);

-- Divine Purpose (Holy talent): once per Holy Shock / Light of Dawn cast, chance from client data (15%).
-- Family masks from the cost modifiers of 216411 (Holy Shock) and 216413 (Light of Dawn).
DELETE FROM `spell_proc` WHERE `SpellId` = 197646;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(197646, 0, 10, 2097152, 0, 262144, 0, 81920, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);

-- Righteous Protector has no proc data in client data: proc when a melee class ability (Shield of the Righteous,
-- checked by the script) is cast.
DELETE FROM `spell_proc` WHERE `SpellId` = 204074;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(204074, 0, 0, 0, 0, 0, 0, 16, 0, 0, 1, 0, 0, 0, 0, 100, 0, 0);

-- Infusion of Light: the Holy Shock heal/damage (25914/25912) are triggered spells, let them proc it.
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 2 WHERE `SpellId` = 53576;
