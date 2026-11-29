-- Rogue, second pass: spell_proc rows
-- Riposte (199754): "each time you parry an attack you will riposte the target". Client proc flags are "melee
-- attack / melee ability taken" with a 1 sec cooldown; without a row the strike 199753 fired on every hit taken.
-- Blademaster (202631, artifact trait): "you gain 1 Combo Point each time you parry an attack" while Riposte is up.
-- ProcFlags, Chance, Cooldown and Charges stay 0 = taken from the client data; HitMask 0x20 = PROC_HIT_PARRY.
DELETE FROM `spell_proc` WHERE `SpellId` IN (199754, 202631);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(199754, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 32, 0, 0, 0, 0, 0, 0), -- Riposte
(202631, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 32, 0, 0, 0, 0, 0, 0); -- Blademaster
