-- Demon Hunter proc data, round 2. ProcFlags / Chance / Cooldown left at 0 fall back to the client
-- data of the aura (SpellMgr::LoadSpellProcs).
DELETE FROM `spell_proc` WHERE `SpellId` IN (224509, 247456, 208796, 205598, 201463);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- Frailty (older form and the one the 7.3 Spirit Bomb applies): any damage the enemy takes, also from
-- triggered spells; the script keeps only the damage dealt by the Demon Hunter who applied it.
-- ProcFlags as in the 7.3.5 reference databases (taken melee / ranged / spell / periodic damage).
(224509, 0, 0, 0, 0, 0, 0, 0xA22A8, 0, 0, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
(247456, 0, 0, 0, 0, 0, 0, 0xA22A8, 0, 0, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Jagged Spikes (active while Demon Spikes is): "melee attacks against you"
(208796, 0, 0, 0, 0, 0, 0, 0x28, 0, 0, 0x2, 0x0, 0x0, 0, 0, 0, 0, 0),
-- Awaken the Demon Within: health is checked whenever the Demon Hunter takes damage
(205598, 0, 0, 0, 0, 0, 0, 0xA22A8, 0, 0, 0x2, 0x0, 0x2, 0, 0, 0, 0, 0),
-- Deceiver's Fury: dodged attacks only
(201463, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0, 0x10, 0x0, 0, 0, 0, 0, 0);
