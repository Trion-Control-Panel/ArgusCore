-- Priest, round 2: abilities that needed a script and had none. Bindings for the new scripts of spell_priest.cpp.
-- Every pair is deleted and inserted again, so the file applies the same on any state of the table.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(197862, 'spell_pri_archangel'),
(152118, 'spell_pri_clarity_of_will'),
(197871, 'spell_pri_dark_archangel'),
(19236, 'spell_pri_desperate_prayer'),
(47585, 'spell_pri_dispersion'),
(199259, 'spell_pri_driven_to_madness'),
(196419, 'spell_pri_focus_in_the_light'),
(205065, 'spell_pri_insanity_drain_pause'),
(219772, 'spell_pri_insanity_drain_pause'),
(193173, 'spell_pri_mania'),
(15407, 'spell_pri_mind_flay'),
(237388, 'spell_pri_mind_sear_damage'),
(33206, 'spell_pri_pain_suppression'),
(196489, 'spell_pri_power_of_the_naaru'),
(215768, 'spell_pri_searing_light'),
(124430, 'spell_pri_shadowy_insight'),
(197766, 'spell_pri_speed_of_the_pious'),
(194093, 'spell_pri_unleash_the_shadows'),
(197711, 'spell_pri_vestments_of_discipline'),
(199145, 'spell_pri_void_shield'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(197862, 'spell_pri_archangel'),               -- Archangel (Honor Talent): refreshes the priest's Atonements
(152118, 'spell_pri_clarity_of_will'),         -- Clarity of Will: absorb amount, the spell has no points of its own
(197871, 'spell_pri_dark_archangel'),          -- Dark Archangel (Honor Talent): 197874 on allies with Atonement
(19236, 'spell_pri_desperate_prayer'),         -- Desperate Prayer: the maximum health bonus decays every second
(47585, 'spell_pri_dispersion'),               -- Dispersion: no Voidform drain, Pure Shadow, Thrive in the Shadows
(199259, 'spell_pri_driven_to_madness'),       -- Driven to Madness (Honor Talent): not in Voidform
(196419, 'spell_pri_focus_in_the_light'),      -- Focus in the Light (artifact)
(205065, 'spell_pri_insanity_drain_pause'),    -- Void Torrent: no Voidform drain during the channel
(219772, 'spell_pri_insanity_drain_pause'),    -- Sustained Sanity (Pure Shadow): no Voidform drain
(193173, 'spell_pri_mania'),                   -- Mania: movement speed from Insanity
(15407, 'spell_pri_mind_flay'),                -- Mind Flay: Mind Sear (234702) damage around the target
(237388, 'spell_pri_mind_sear_damage'),        -- Mind Sear damage: Insanity per target hit
(33206, 'spell_pri_pain_suppression'),         -- Pain Suppression: Tyranny of Pain (artifact)
(196489, 'spell_pri_power_of_the_naaru'),      -- Power of the Naaru (artifact): Holy Word: Sanctify -> 196490
(215768, 'spell_pri_searing_light'),           -- Searing Light (Honor Talent): Smite shortens Penance's cooldown
(124430, 'spell_pri_shadowy_insight'),         -- Shadowy Insight: resets Mind Blast
(197766, 'spell_pri_speed_of_the_pious'),      -- Speed of the Pious (artifact): Penance -> 197767
(194093, 'spell_pri_unleash_the_shadows'),     -- Unleash the Shadows (artifact): Vampiric Touch crits
(197711, 'spell_pri_vestments_of_discipline'), -- Vestments of Discipline (artifact): Fade -> 216135
(199145, 'spell_pri_void_shield');             -- Void Shield (Honor Talent): heal from damage dealt

-- Three proc auras whose 7.3.5 proc flags are wider than their tooltip and that need no script, only a filter.
-- ProcFlags, Chance and Cooldown stay 0 (taken from SpellAuraOptions). SpellFamilyMask values are the 7.3.5.26972
-- SpellClassOptions of Heal (0x1000, mask 0) and Flash Heal (0x800, mask 0).
-- SpellTypeMask 2: heal. SpellPhaseMask 2: hit. HitMask 2: critical, 4096: interrupt.
--   Blessing of T'uure (artifact): "Critical heals with Heal or Flash Heal have a chance to ..." (any helpful spell fired it)
--   Greater Heal (Honor Talent): "your Heal also causes Inspiration on the target" (any helpful spell fired it)
--   Holy Concentration (Honor Talent): "After being interrupted while casting a spell ..." (any hit taken fired it)
DELETE FROM `spell_proc` WHERE `SpellId` IN (196578, 215960, 221661);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`,
    `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(196578, 0, 6, 6144, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0),             -- Blessing of T'uure: Heal / Flash Heal crits
(215960, 0, 6, 4096, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),             -- Greater Heal: Heal
(221661, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4096, 0, 0, 0, 0, 0, 0);             -- Holy Concentration: interrupted
