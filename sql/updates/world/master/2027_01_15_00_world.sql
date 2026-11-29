-- Druid, second pass: bindings for the spell scripts added to spell_druid.cpp, and two proc rows.

-- Warrior of Elune (202425): "Your next $u Lunar Strikes are instant cast" with $u = 3. The row from 2022_06_16_01 left
-- Charges at 0, which falls back to the single charge of the spell data, so only one Lunar Strike was instant.
DELETE FROM `spell_proc` WHERE `SpellId` = 202425;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(202425, 0x00, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x0, 0x0, 0x1, 0x0, 0x8, 0x0, 0, 0, 0, 3);

-- Lunar Empowerment (164547) increases the damage of Lunar Strike, whose family flag is 0x4 (class mask of its own effects
-- and of every other aura that names Lunar Strike). The row from 2026_08_12_05 had 0x2, the flag of Moonfire and Sunfire, so
-- the empowerment was used up by those and never by Lunar Strike.
DELETE FROM `spell_proc` WHERE `SpellId` = 164547;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(164547, 0, 7, 0x00000004, 0x00000000, 0x00000000, 0x00000000, 65536, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);

-- Owlkin Frenzy (157228, "Your next Lunar Strike is instant cast") is granted by Moonkin Form (Rank 2) through the new script
-- spell_dru_owlkin_frenzy. Its spell data has neither proc flags nor charges, so without a row nothing ever used it up:
-- one charge, taken by the cast of a spell it modifies (Lunar Strike, family flag 0x4).
DELETE FROM `spell_proc` WHERE `SpellId` = 157228;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(157228, 0, 7, 0x00000004, 0x00000000, 0x00000000, 0x00000000, 65536, 0, 0, 1, 0, 0x8, 0, 0, 0, 0, 1);

-- Balance: Nature's Balance on Solar Wrath, Fury of Elune and its recast, Owlkin Frenzy on Moonkin Form.
DELETE FROM `spell_script_names` WHERE `spell_id` = 24858 AND `ScriptName` = 'spell_dru_owlkin_frenzy';
DELETE FROM `spell_script_names` WHERE `spell_id` = 190984 AND `ScriptName` = 'spell_dru_solar_wrath';
DELETE FROM `spell_script_names` WHERE `spell_id` = 202770 AND `ScriptName` = 'spell_dru_fury_of_elune';
DELETE FROM `spell_script_names` WHERE `spell_id` = 211547 AND `ScriptName` = 'spell_dru_fury_of_elune_move';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(190984, 'spell_dru_solar_wrath'),
(202770, 'spell_dru_fury_of_elune'),
(211547, 'spell_dru_fury_of_elune_move'),
(24858, 'spell_dru_owlkin_frenzy');

-- Feral: Rake's bleed keeps the stealth bonus, Predator on the Bleed effects, Blood Scent on the melee abilities of Cat Form.
DELETE FROM `spell_script_names` WHERE `spell_id` = 155722 AND `ScriptName` = 'spell_dru_rake_bleed';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (155722, 1079, 106830, 210723) AND `ScriptName` = 'spell_dru_predator';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (5221, 1822, 106785, 202028, 106830, 22568, 22570) AND `ScriptName` = 'spell_dru_blood_scent';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(155722, 'spell_dru_rake_bleed'),
(155722, 'spell_dru_predator'),
(1079, 'spell_dru_predator'),
(106830, 'spell_dru_predator'),
(210723, 'spell_dru_predator'),
(5221, 'spell_dru_blood_scent'),
(1822, 'spell_dru_blood_scent'),
(106785, 'spell_dru_blood_scent'),
(202028, 'spell_dru_blood_scent'),
(106830, 'spell_dru_blood_scent'),
(22568, 'spell_dru_blood_scent'),
(22570, 'spell_dru_blood_scent');

-- Restoration: Mastery: Harmony on the direct heals and on the heal over time effects, Soul of the Forest (granted by
-- Swiftmend, used up by Regrowth, Rejuvenation and Wild Growth), Regrowth (Rank 2).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (8936, 5185, 18562, 33778, 81269, 157982, 189800) AND `ScriptName` = 'spell_dru_mastery_harmony';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (774, 155777, 8936, 33763, 48438, 102352, 200389, 207386) AND `ScriptName` = 'spell_dru_mastery_harmony_periodic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 18562 AND `ScriptName` = 'spell_dru_soul_of_the_forest_restoration';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (774, 155777, 8936, 48438) AND `ScriptName` = 'spell_dru_soul_of_the_forest_restoration_bonus';
DELETE FROM `spell_script_names` WHERE `spell_id` = 8936 AND `ScriptName` = 'spell_dru_regrowth';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8936, 'spell_dru_mastery_harmony'),
(5185, 'spell_dru_mastery_harmony'),
(18562, 'spell_dru_mastery_harmony'),
(33778, 'spell_dru_mastery_harmony'),
(81269, 'spell_dru_mastery_harmony'),
(157982, 'spell_dru_mastery_harmony'),
(189800, 'spell_dru_mastery_harmony'),
(774, 'spell_dru_mastery_harmony_periodic'),
(155777, 'spell_dru_mastery_harmony_periodic'),
(8936, 'spell_dru_mastery_harmony_periodic'),
(33763, 'spell_dru_mastery_harmony_periodic'),
(48438, 'spell_dru_mastery_harmony_periodic'),
(102352, 'spell_dru_mastery_harmony_periodic'),
(200389, 'spell_dru_mastery_harmony_periodic'),
(207386, 'spell_dru_mastery_harmony_periodic'),
(18562, 'spell_dru_soul_of_the_forest_restoration'),
(774, 'spell_dru_soul_of_the_forest_restoration_bonus'),
(155777, 'spell_dru_soul_of_the_forest_restoration_bonus'),
(8936, 'spell_dru_soul_of_the_forest_restoration_bonus'),
(48438, 'spell_dru_soul_of_the_forest_restoration_bonus'),
(8936, 'spell_dru_regrowth');

-- Scripts that gained a hook in this pass and whose binding comes from the base data: stated again so the hooks run.
DELETE FROM `spell_script_names` WHERE `spell_id` = 29166 AND `ScriptName` = 'spell_dru_innervate';
DELETE FROM `spell_script_names` WHERE `spell_id` = 48438 AND `ScriptName` = 'spell_dru_wild_growth';
DELETE FROM `spell_script_names` WHERE `spell_id` = 1822 AND `ScriptName` = 'spell_dru_rake';
DELETE FROM `spell_script_names` WHERE `spell_id` = 1079 AND `ScriptName` = 'spell_dru_rip';
DELETE FROM `spell_script_names` WHERE `spell_id` = 5487 AND `ScriptName` = 'spell_dru_bear_form';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(29166, 'spell_dru_innervate'),
(48438, 'spell_dru_wild_growth'),
(1822, 'spell_dru_rake'),
(1079, 'spell_dru_rip'),
(5487, 'spell_dru_bear_form');
