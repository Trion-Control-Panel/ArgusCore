-- Warlock, round 2 (7.3.5 client data): proc definitions and the Dimensional Rift tears.

-- Soul Leech (108370): SpellAuraOptions.ProcTypeMask 0x51014 = deal melee swing | melee ability | harmful ability |
-- harmful spell | harmful periodic. Damage only (SpellTypeMask 1), on hit (SpellPhaseMask 2).
DELETE FROM `spell_proc` WHERE `SpellId` = 108370;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(108370, 0, 0, 0, 0, 0, 0, 0x51014, 0, 1, 2, 0, 0, 0, 0, 100, 0, 0);

-- Curse of Shadows (234877, on the cursed target): SpellAuraOptions.ProcTypeMask 0x80000 = take harmful periodic.
DELETE FROM `spell_proc` WHERE `SpellId` = 234877;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(234877, 0, 0, 0, 0, 0, 0, 0x80000, 0, 1, 2, 0, 0, 0, 0, 100, 0, 0);

-- Dimensional Rift: Shadowy Tear (99887, summoned by 196639), Chaos Tear (108493, by 215276), Unstable Tear (94584, by 187370).
UPDATE `creature_template` SET `ScriptName` = 'npc_warl_dimensional_rift' WHERE `entry` IN (99887, 108493, 94584);
