-- Rogue spell_proc rows.
-- 2026_08_07_08_world.sql added rows holding only the SpellId for these auras. Such a row replaces the proc
-- entry the server generates for a proc aura (which has SpellPhaseMask = PROC_SPELL_PHASE_HIT) with one whose
-- SpellPhaseMask is 0, and SpellMgr::CanSpellTriggerProcOnEvent rejects every spell-caused "done" event for it
-- ("doesn't have any SpellPhaseMask value defined ... Proc will not be triggered" at startup). All of these
-- are triggered by abilities / finishing moves, so none of them could proc.
-- ProcFlags, Chance, Cooldown and Charges stay 0 = taken from the client data.
DELETE FROM `spell_proc` WHERE `SpellId` IN (13877, 14161, 58423, 76806, 79096, 185314, 192759, 193537, 193539);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(13877, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),  -- Blade Flurry
(14161, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),  -- Ruthlessness
(58423, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),  -- Relentless Strikes
(76806, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),  -- Mastery: Main Gauche
(79096, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),  -- Restless Blades
(185314, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0), -- Deepening Shadows
(192759, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0), -- Kingsbane
(193537, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0), -- Weaponmaster: damaging abilities only
(193539, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0); -- Alacrity

-- Seal Fate (14190): the server refuses to generate a proc entry for it (SPELL_ATTR3_CAN_PROC_FROM_PROCS, no
-- restriction, no cooldown), so the passive never worked. Damaging hit, critical strikes only; which abilities
-- count is checked by spell_rog_seal_fate.
DELETE FROM `spell_proc` WHERE `SpellId`=14190;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(14190, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 0);
