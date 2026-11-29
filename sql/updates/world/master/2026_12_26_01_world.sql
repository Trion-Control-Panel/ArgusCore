-- Priest spell pass: spell_proc rows.
--
-- 2026_08_07_08, 2026_08_08_06 and 2026_08_08_07 inserted rows with only the SpellId set for several Priest auras.
-- Such a row takes its ProcFlags from the client data but keeps SpellPhaseMask 0, and SpellMgr::CanSpellTriggerProcOnEvent
-- refuses every "spell done" event when the phase mask is 0, so those auras could not proc at all (the startup log says
-- "doesn't have any SpellPhaseMask value defined ... Proc will not be triggered"). That includes Atonement, the whole
-- Discipline healing model. The rows are written here in full. ProcFlags stay 0 (taken from SpellAuraOptions), as do
-- Chance / ProcsPerMinute / Cooldown / Charges.
--
-- SpellFamilyMask values are the 7.3.5.26972 SpellClassOptions of the spells named in each tooltip:
--   Shadow Word: Pain 0x8000 (mask 0), Purge the Wicked 0x100000 (mask 0), Flash Heal 0x800 (mask 0),
--   Holy Word: Serenity 0x400 + Holy Word: Sanctify 0x10000000 (mask 0), Mind Flay 0x40 + its Mind Sear damage 0x40000 (mask 2)
-- SpellTypeMask: 1 damage, 2 heal. SpellPhaseMask: 1 cast, 2 hit. HitMask 2: critical.
DELETE FROM `spell_proc` WHERE `SpellId` IN (15286, 26169, 63733, 70770, 77485, 78203, 81749, 109142, 109186, 162452, 195178, 197031, 198068, 200128, 205371);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`,
    `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(15286, 32, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),                -- Vampiric Embrace: Shadow damage
(26169, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),                 -- Oracle Healing Bonus
(63733, 0, 6, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0),                 -- Serendipity: "when you cast"
(70770, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),                 -- Item - Priest T10 Healer 2P Bonus
(77485, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),                 -- Mastery: Echo of Light: direct heals
(78203, 0, 6, 32768, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 0),             -- Shadowy Apparitions: Shadow Word: Pain crits
(81749, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),                 -- Atonement: spell damage
(109142, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0),                -- Twist of Fate: damage or healing
(109186, 0, 6, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),                -- Surge of Light: Priest heals and Smite
(162452, 0, 6, 32768, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),            -- Shadowy Insight: Shadow Word: Pain periodic damage
(195178, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),                -- Atonement (pet passive)
(197031, 0, 6, 268436480, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),        -- Divinity: healing Holy Words
(198068, 0, 6, 1081344, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),          -- Power of the Dark Side: Shadow Word: Pain / Purge the Wicked
(200128, 0, 6, 2048, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),             -- Trail of Light: Flash Heal
(205371, 0, 6, 0, 0, 262208, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0);           -- Void Ray: Mind Flay and its Mind Sear damage
