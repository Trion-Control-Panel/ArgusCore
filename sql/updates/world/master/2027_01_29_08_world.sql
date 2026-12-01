-- Profession tables: rows keyed by spells that are not in 7.3.5.26972.
--
-- Startup errors:
--   "Spell (ID: N) has a non-existing spell (ID: N) in `reqSpell` field in the `skill_discovery_template` table"
--     reqSpell 61177 (Northrend Inscription Research), 61288 (Minor Inscription Research), 61756 (its QA version):
--     248 rows, reported once per reqSpell.
--   "Skill perfection data for spell N has a non-existing spell id in the `skill_perfect_item_template`" (25 rows, the
--     Wrath of the Lich King "perfect" gem cuts).
--   "Skill specialization N has a non-existing spell id in the `skill_extra_item_template`" (6 rows).
-- Checked for every spell id: not in Spell.db2, SpellMisc.db2 or SpellEffect.db2 of build 26972 (removed with the
-- glyph and jewelcrafting reworks before Legion). The rows are already skipped at load.

DELETE FROM `skill_discovery_template` WHERE `reqSpell` IN (61177,61288,61756);
DELETE FROM `skill_perfect_item_template` WHERE `spellId` IN (
    53834,53835,53853,53855,53862,53863,53864,53866,53867,53868,53878,53881,53886,53887,53888,53889,53890,53916,53926,53927,53928,53929,53930,53931,53940);
DELETE FROM `skill_extra_item_template` WHERE `spellId` IN (3172,11453,17638,42736,62213,67025);
