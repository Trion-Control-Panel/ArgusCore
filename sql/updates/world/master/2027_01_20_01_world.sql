-- Shaman spell pass, round 2: proc data.
-- ProcTypeMask and SpellClassMask values are those of SpellAuraOptions / SpellClassOptions / SpellEffect of build 7.3.5.26972.
-- A ProcFlags of 0 keeps the flags of the client data. SpellTypeMask 0x1 = damage; SpellPhaseMask 0x1 = cast, 0x2 = hit.
-- Family flags used: Lava Burst [1] 0x1000, Rockbiter [2] 0x40000, Stormstrike [1] 0x10, Windstrike [3] 0x10000,
-- Stormkeeper [3] 0x8000, Astral Shift / Ethereal Form [1] 0x800, Healing Stream Totem [0] 0x88040, Earthquake damage
-- [2] 0x80000, Healing Surge [0] 0x80, Chain Heal [0] 0x100, Healing Wave [2] 0x10000.
DELETE FROM `spell_proc` WHERE `SpellId` IN (16164, 16246, 73685, 191602, 191634, 191861, 191877, 197992, 198248, 201845, 204357, 204365,
    205495, 207288, 207354, 215785, 236746, 238141);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
-- Elemental Focus: "Your direct damage spell critical strikes ..." - critical hits only (HitMask 0x2); every damaging
-- spell hit gave the buff. The 0.5 sec cooldown comes from client data.
(16164,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x2,0x0,0x0,0,0,0,0),
-- Buffs that are spell mods with charges ("your next ..."). The rows of 2026_08_12_05 made every cast that matched the proc
-- flags take a charge, whether or not the buff applied to it. With PROC_ATTR_REQ_SPELLMOD (0x8) only a spell that used the
-- mod does.
-- Elemental Focus (buff)
(16246,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x15150,0x0,0x0,0x1,0x0,0x8,0x0,0,0,0,0),
-- Unleash Life: had no row; its dummy effect for Riptide made the generated entry react to Riptide only, so Healing Wave,
-- Healing Surge and Chain Heal kept the 45% for the whole 10 sec
(73685,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x4000,0x0,0x0,0x1,0x0,0x8,0x0,0,0,0,0),
-- Stormkeeper (The Fist of Ra-den): Lightning Bolt and Chain Lightning only
(205495,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x10000,0x0,0x0,0x1,0x0,0x8,0x0,0,0,0,0),
-- Hot Hand (buff): Lava Lash only
(215785,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x10,0x0,0x0,0x1,0x0,0x8,0x0,0,0,0,0),
-- Static Overload (The Fist of Ra-den): "After using Stormkeeper"; it procced from every helpful spell
(191602,0x00,11,0x00000000,0x00000000,0x00000000,0x00008000,0x0,0x0,0x0,0x2,0x0,0x0,0x0,0,0,0,0),
-- Static Overload (buff): a dummy aura with one charge and "harmful spell" proc flags, so any damaging spell used it up.
-- Its only effect is switched off for the proc system; spell_sha_mastery_elemental_overload takes the charge.
(191634,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x0,0x2,0x0,0x0,0x1,0,0,0,0),
-- Power of the Maelstrom (The Fist of Ra-den): "When you cast Lava Burst, you have a chance ..." (15% from client data)
(191861,0x00,11,0x00000000,0x00001000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
-- Power of the Maelstrom (buff, three charges): same as the Static Overload buff
(191877,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x0,0x2,0x0,0x0,0x1,0,0,0,0),
-- Landslide: "Rockbiter enhances your weapon ..."; it procced from every harmful spell
(197992,0x00,11,0x00000000,0x00000000,0x00040000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
-- Elemental Healing (Doomhammer): "Activating Ethereal Form / Astral Shift"
(198248,0x00,11,0x00000000,0x00000800,0x00000000,0x00000000,0x0,0x0,0x0,0x2,0x0,0x0,0x0,0,0,0,0),
-- Stormbringer: "Your weapon attacks have a $h% chance ...". The row of a later expansion limited it to the finish of
-- Stormstrike, Lava Lash, Crash Lightning and Windfury casts. Client proc flags 0x10014 (melee swings, melee abilities,
-- harmful spells such as Rockbiter), 5% from client data, every damaging hit.
(201845,0x00,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
-- Ride the Lightning (honor talent): "When you use Stormstrike you also cast a Chain Lightning on the target"
(204357,0x00,11,0x00000000,0x00000010,0x00000000,0x00010000,0x0,0x0,0x0,0x2,0x0,0x0,0x0,0,0,0,0),
-- Leader of the Clan (honor talent): "When you use Stormstrike, you enchant up to $m1 allies or yourself ... with Stormlash"
(204365,0x00,11,0x00000000,0x00000010,0x00000000,0x00010000,0x0,0x0,0x0,0x2,0x0,0x0,0x0,0,0,0,0),
-- Queen Ascendant (buff, one charge): spent by the Healing Surge, Chain Heal or Healing Wave whose cast time it reduced
-- (REQ_SPELLMOD); the row of 2026_08_12_05 let any helpful cast take it
(207288,0x00,11,0x00000180,0x00000000,0x00010000,0x00000000,0x4400,0x0,0x0,0x1,0x0,0x8,0x0,0,0,0,0),
-- Caress of the Tidemother (Sharas'dal): "Casting Healing Stream Totem ..." - a summon hits no unit, so on cast
(207354,0x00,11,0x00088040,0x00000000,0x00000000,0x00000000,0x0,0x0,0x0,0x1,0x0,0x0,0x0,0,0,0,0),
-- Control of Lava (buff): "increase its damage by $236746s1%" for the next Lava Burst, which uses up all stacks. The row
-- of 2026_08_12_05 had no charge, so the buff stayed for its whole duration.
(236746,0x00,11,0x00000000,0x00001000,0x00000000,0x00000000,0x10000,0x0,0x0,0x1,0x0,0x0,0x0,0,0,0,1),
-- Seismic Storm (The Fist of Ra-den): "Earthquake damage has a $h% chance ..." (5% from client data)
(238141,0x00,11,0x00000000,0x00000000,0x00080000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0);
