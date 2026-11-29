-- Paladin spell pass, round 2: spell_proc.
-- The proc flags of these auras cannot be read from the local client data export, so every row names its own.
-- 87312 = 0x15510: done melee/ranged ability, helpful/harmful ability, helpful/harmful spell. The ability that may
-- trigger each aura is checked by its script.

-- Honor talents with a dummy aura.
DELETE FROM `spell_proc` WHERE `SpellId` IN (199428, 199441, 216331, 204914);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(199428, 0, 0, 0, 0, 0, 0, 2147518464, 0, 2, 2, 0, 2, 0, 0, 0, 0, 0), -- Luminescence: heals taken (0x80008800: helpful ability/spell/periodic), also from triggered spells
(199441, 0, 0, 0, 0, 0, 0, 87312, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0),      -- Avenging Light: heal done (Holy Light)
(216331, 0, 0, 0, 0, 0, 0, 87312, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0),      -- Avenging Crusader: damage done (Crusader Strike, Judgment)
(204914, 0, 0, 0, 0, 0, 0, 87312, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0);      -- Divine Punisher: Judgment hit

-- Artifact traits.
DELETE FROM `spell_proc` WHERE `SpellId` IN (200302, 200482, 209341, 209332, 209539, 209474, 238133, 200373, 200430);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(200302, 0, 0, 0, 0, 0, 0, 87312, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0), -- Knight of the Silver Hand: Judgment hit
(200482, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0), -- Second Sunrise: once per Light of Dawn cast, the chance is rolled by the script
(209341, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0), -- Painful Truths: Ardent Defender cast
(209332, 0, 0, 0, 0, 0, 0, 40, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),    -- Painful Truths (buff): melee attacks taken (swing, ability)
(209539, 0, 0, 0, 0, 0, 0, 87312, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0), -- Light of the Titans: Light / Hand of the Protector heal
(209474, 0, 0, 0, 0, 0, 0, 87312, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0), -- Tyr's Enforcer: each target hit by Avenger's Shield
(238133, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0), -- Blessed Stalwart: Judgment cast
(200373, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0), -- Vindicator: Avenging Wrath cast
(200430, 0, 0, 0, 0, 0, 0, 87312, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0); -- Protection of Tyr: Aura Mastery cast

-- Guarded by the Light: Flash of Light heal, the buff goes to the healed unit.
DELETE FROM `spell_proc` WHERE `SpellId` = 216855;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(216855, 0, 0, 0, 0, 0, 0, 87312, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0);

-- "Next ability" buffs that 2026_08_12_05 gave a row without attributes: any matching cast used up their single
-- charge. They are dropped only by the cast that used their spell modifier (PROC_ATTR_REQ_SPELLMOD), the proc flags
-- of that file (taken from the startup log, i.e. client data) are kept.
DELETE FROM `spell_proc` WHERE `SpellId` IN (210391, 242869);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(210391, 0, 0, 0, 0, 0, 0, 16384, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1),  -- Darkest before the Dawn (buff): next Light of Dawn
(242869, 0, 0, 0, 0, 0, 0, 331792, 0, 0, 1, 0, 8, 0, 0, 100, 0, 1); -- Blessed Stalwart (buff): next Shield of the Righteous
