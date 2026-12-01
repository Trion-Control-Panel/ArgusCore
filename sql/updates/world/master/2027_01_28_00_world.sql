-- Spell mod buffs with proc charges ("your next ...") whose spell_proc row came from 2026_08_12_05 without any filter:
-- every cast that matched the proc flags took a charge, whether or not the buff applied to that spell.
-- Each row gets the buff's own family and the union of the EffectSpellClassMask of its aura effects (7.3.5.26972
-- SpellEffect / SpellClassOptions), i.e. exactly the spells its modifiers apply to. Proc flags, phase and charges are
-- kept. A row is only changed while it is still unfiltered, so the statements can be applied again and never
-- overwrite a row that a later update has already reworked.

-- Mage (family 3)
-- Profound Magic: Arcane Blast
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x20000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145252 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Fiery Adept: Pyroblast
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x00400000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145261 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Arcane Charge: Arcane Barrage, Arcane Blast, Arcane Missiles, Scorch, Zangarmarsh Arcane Missiles
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x20200010, `SpellFamilyMask1` = 0x00008000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145433 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Frozen Thoughts: Cone of Cold
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x00000200, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 146557 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Frostbite: Fireball, Frostbolt, Frostbolt, Improved
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x00000020, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000800
WHERE `SpellId` = 171345 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Burst of Cold: Cone of Cold
UPDATE `spell_proc` SET `SpellFamilyName` = 3,
    `SpellFamilyMask0` = 0x00000200, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 228366 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Warrior (family 4)
-- Warrior's Wrath: Blade Dance, Blade Strike, Bladestorm, Bladestorm Off-Hand, Bloodthirst and 50 more
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0xEE604EEE, `SpellFamilyMask1` = 0x0000C644, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 21887 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Revenge: Bloodthirst, Cleave, Clubbed, Concussion Blow, Concussive Throw and 38 more
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0x2A604CCE, `SpellFamilyMask1` = 0x00000504, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37517 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Spirits of the Lost: Avatar, Battle Cry, Battle Shout, Berserker Rage, Blade Dance and 97 more
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0xFE7FFEFE, `SpellFamilyMask1` = 0x000BC7E7, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 61571 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Slam GCD Reduced: Concussion Blow, Concussive Throw, Pass Judgment, Slam, The Painhammer
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0x00200000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 71072 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Vicious Strike: Mortal Strike
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0x02000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 165638 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Vicious Strike: Bloodthirst
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000400, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 165640 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Vicious Strike: Shield Slam
UPDATE `spell_proc` SET `SpellFamilyName` = 4,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000200, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 165642 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Warlock (family 5)
-- Demonic Soul: Haunt, Incinerate, Shadow Bolt
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x00000001, `SpellFamilyMask1` = 0x00000040, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000020
WHERE `SpellId` = 61595 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Demonic Rebirth: Confused Cansis, Confused Ogre, Dance Trance, Mad Seduced, Mad Seduction and 17 more
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x7C000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x0000001F
WHERE `SpellId` = 88448 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Conflagration of Chaos: Conflagrate, Shadowburn
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x00000080, `SpellFamilyMask1` = 0x00800000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 196546 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Shadowy Inspiration: Demonbolt, Shadow Bolt
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x00000001, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000040, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 196606 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Stolen Power: Demonbolt, Shadow Bolt
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x00000001, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000040, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 211583 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Nightfall: Seed of Corruption
UPDATE `spell_proc` SET `SpellFamilyName` = 5,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000010, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 248814 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Priest (family 6)
-- Retributive Smite: Smite
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00000080, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 21091 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Binding Heal, Blazing Light, Circle of Healing, Flash Heal, Flash of Light and 18 more
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x10041A40, `SpellFamilyMask1` = 0x00000024, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37706 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Accelerated: Heal, Heal Brethren, Heal Self
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00001000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 55742 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Binding Heal, Blazing Light, Circle of Healing, Desperate Prayer, Flash Heal and 20 more
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x11041A40, `SpellFamilyMask1` = 0x00800024, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 60514 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Empowered Shadows: Mind Blast, Mind Spike, Shadow Word: Death
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00002000, `SpellFamilyMask1` = 0x00000002, `SpellFamilyMask2` = 0x00010000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145180 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Devout Faith: Heal, Heal Brethren, Heal Self, Prayer of Healing
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00001200, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145327 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Borrowed Time: Light's Wrath, Penance, Smite
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00000080, `SpellFamilyMask1` = 0x00000200, `SpellFamilyMask2` = 0x00000080, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 197763 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Borrowed Time: Heal, Heal Brethren, Heal Self
UPDATE `spell_proc` SET `SpellFamilyName` = 6,
    `SpellFamilyMask0` = 0x00001000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 213642 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Druid (family 7)
-- Nurture: Deft Touch, Healing Touch
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000020, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37316 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Mend: Deft Touch, Healing Touch
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000020, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37325 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Cleansing Aura, Deft Touch, Havoc, Healing Touch, Lifebloom and 9 more
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x000000F0, `SpellFamilyMask1` = 0x00000012, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37721 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Wrath of Elune: L1 Arcane Charge, L4 Arcane Charge, L5 Arcane Charge, Lunar Strike, Starfall and 1 more
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000004, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 46833 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Cleansing Aura, Deft Touch, Havoc, Healing Touch, Lifebloom and 10 more
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x000000F0, `SpellFamilyMask1` = 0x04000012, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 60512 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Elune's Wrath: L1 Arcane Charge, L4 Arcane Charge, L5 Arcane Charge, Lunar Strike, Starfall and 1 more
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000004, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 64823 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Improved Regeneration: Frenzied Regeneration, Might of Ursoc
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x40000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 138217 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Tiger's Fury: Ferocious Bite, Shred, Swipe
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00008000, `SpellFamilyMask1` = 0x00100000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00001000
WHERE `SpellId` = 138358 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Bloodtalons: Brutal Slash, Enraged Maim, Enraged Mangle, Enraged Maul, Ferocious Bite and 7 more
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00018800, `SpellFamilyMask1` = 0x001000C0, `SpellFamilyMask2` = 0x08000400, `SpellFamilyMask3` = 0x00001008
WHERE `SpellId` = 145152 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Dream of Cenarius: Deft Touch, Healing Touch, Rebirth
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x10000020, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145162 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Nature's Wisdom: Wild Growth
UPDATE `spell_proc` SET `SpellFamilyName` = 7,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x04000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 167715 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Rogue (family 8)
-- Revealed Flaw: Backstab, Hemorrhage, Mutilate, Mutilate Off-Hand, Sinister Strike
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x02000006, `SpellFamilyMask1` = 0x00000006, `SpellFamilyMask2` = 0x00000100, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 28815 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Deadly Scheme: Envenom, Eviscerate, Finality: Eviscerate
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00020000, `SpellFamilyMask1` = 0x00000008, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 90472 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Deceit: Run Through
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00010000
WHERE `SpellId` = 166878 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Cold Blood: Envenom, Mutilate, Mutilate Off-Hand
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x0000000E, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 170882 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Cold Blood: Ambush, Between the Eyes, Run Through, Saber Slash
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000200, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00018004
WHERE `SpellId` = 182304 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Swordplay: Saber Slash
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000004
WHERE `SpellId` = 211669 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Feeding Frenzy: Death from Above, Eviscerate, Finality: Eviscerate, Finality: Nightblade, Kidney Shot and 3 more
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00220000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x10000000, `SpellFamilyMask3` = 0x00100010
WHERE `SpellId` = 242705 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Backstab: Backstab
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000004, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 245689 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Eviscerate: Eviscerate, Finality: Eviscerate
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00020000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 245691 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Gloomblade: Gloomblade
UPDATE `spell_proc` SET `SpellFamilyName` = 8,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00002000
WHERE `SpellId` = 246332 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Hunter (family 9)
-- Burning Adrenaline: Aimed Shot, Aimed Shot Copy, Arcane Shot, Assassinate, Black Shot and 31 more
UPDATE `spell_proc` SET `SpellFamilyName` = 9,
    `SpellFamilyMask0` = 0x00021A00, `SpellFamilyMask1` = 0x80020800, `SpellFamilyMask2` = 0x00008001, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 99060 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Trick Shot: Aimed Shot, Aimed Shot Copy, Giant's Bane
UPDATE `spell_proc` SET `SpellFamilyName` = 9,
    `SpellFamilyMask0` = 0x00020000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 227272 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Precision: Aimed Shot, Aimed Shot Copy, Giant's Bane
UPDATE `spell_proc` SET `SpellFamilyName` = 9,
    `SpellFamilyMask0` = 0x00020000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 246153 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Paladin (family 10)
-- Healing Trance: Flash of Light, Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37723 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Enlightenment: Flash of Light, Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 43837 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Flash of Light, Holy Light, Holy Shock
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00010000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 60513 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Holiness: Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 70757 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Grand Crusader: Avenger's Shield, Dan's Avenger's Shield
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x00004000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 85416 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Unyielding Faith: Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000600, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 144624 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Lawful Words: Flash of Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 166780 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Light's Favor: Light of Dawn
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00040000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 166781 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Magnifying Light: Flash of Light, Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 185100 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Divine Favor: Flash of Light, Holy Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000400, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 210294 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Seraphim's Blessing: Flash of Light
UPDATE `spell_proc` SET `SpellFamilyName` = 10,
    `SpellFamilyMask0` = 0x40000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 248878 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Shaman (family 11)
-- Charged: Healing Surge, Lesser Healing Wave, Swelling Waves
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000080, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37234 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Invigorated: Healing Surge, Lesser Healing Wave, Swelling Waves
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000080, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37240 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Chain Heal, Deluge, Healing Surge, Healing Wave, Lesser Healing Wave and 1 more
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000180, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00010000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 37722 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Wave Trance: Healing Wave
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00010000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 39950 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Healing Trance: Chain Heal, Deluge, Healing Surge, Healing Wave, Lesser Healing Wave and 2 more
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000180, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00010010, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 60515 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Volcano: Lava Bolt, Lava Burst
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00001000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 99207 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Tidebringer: Chain Heal, Deluge
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000100, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 236502 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Force of the Mountain: Rockbiter
UPDATE `spell_proc` SET `SpellFamilyName` = 11,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00040000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 254308 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Death Knight (family 15)
-- Sudden Doom: Death Coil
UPDATE `spell_proc` SET `SpellFamilyName` = 15,
    `SpellFamilyMask0` = 0x00002000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 81340 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Bone Wall: Bone Shield, Ignite Flesh, Shield of Bones
UPDATE `spell_proc` SET `SpellFamilyName` = 15,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000040, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 144948 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Deathbringer: Death Strike, Death Strike Off-Hand
UPDATE `spell_proc` SET `SpellFamilyName` = 15,
    `SpellFamilyMask0` = 0x00000010, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 144953 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Monk (family 53)
-- Purifier: Purifying Brew
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000004, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 138237 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Focus of Xuen: Blackout Kick, Blackout Strike, Fists of Fury, Item - Monk T17 Windwalker2P Bonus, Rising Sun Kick
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000010, `SpellFamilyMask1` = 0x00800080, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 145024 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Chi-ji's Guidance: Renewing Mist
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000002
WHERE `SpellId` = 167717 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Uplifting Trance: Vivify
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x04000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 197206 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Lifecycles (Vivify): Vivify
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x04000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 197916 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Lifecycles (Enveloping Mist): Enveloping Mist
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00008000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 197919 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- The Black Flame's Gamble: Renewing Mist
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000002
WHERE `SpellId` = 216509 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- The Black Flame's Gamble: Enveloping Mist
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00008000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 216995 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- The Black Flame's Gamble: Thunder Focus Tea
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000001, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 217000 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- The Black Flame's Gamble: Vivify
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x04000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 217006 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
-- Surge of Mists: Enveloping Mist
UPDATE `spell_proc` SET `SpellFamilyName` = 53,
    `SpellFamilyMask0` = 0x00000000, `SpellFamilyMask1` = 0x00000000, `SpellFamilyMask2` = 0x00008000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 246328 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;

-- Demon Hunter (family 107)
-- Blade Turning: Sever, Shear
UPDATE `spell_proc` SET `SpellFamilyName` = 107,
    `SpellFamilyMask0` = 0x00400000, `SpellFamilyMask1` = 0x10000000, `SpellFamilyMask2` = 0x00000000, `SpellFamilyMask3` = 0x00000000
WHERE `SpellId` = 207709 AND `SpellFamilyName` = 0 AND `SpellFamilyMask0` = 0 AND `SpellFamilyMask1` = 0 AND `SpellFamilyMask2` = 0 AND `SpellFamilyMask3` = 0
    AND `SchoolMask` = 0 AND `SpellTypeMask` = 0 AND `HitMask` = 0 AND `AttributesMask` = 0;
