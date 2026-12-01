-- npc_spellclick_spells: click spells of ten creatures, from the reference cores.
--
-- Startup errors removed (24 lines):
--   "npc_spellclick_spells: Creature template N has UNIT_NPC_FLAG_SPELLCLICK but no data in spellclick table! Removing
--    flag" for 43499, 97142, 97382, 100545, 100549, 101947 (6 of 19; six more go with 2027_01_29_50)
--   "Table `vehicle_template_accessory`: creature template entry N has no data in npc_spellclick_spells" for 35231 and
--    37676 (2 lines) and for 47034 / 48852 (16 lines) - 18 of 24
--
-- Source: AshamaneCore and DestinyCore npc_spellclick_spells have the same row for each of the first six creatures.
-- For the two accessory vehicles (35231 Crowley's Horse, 37676 Hot Rod) the row is AshamaneCore's: 46598 "Ride Vehicle
-- Hardcoded" with cast_flags 1, the spell 182 other accessory vehicles in this table already use (DestinyCore has
-- 63151 for 35231 and nothing for 37676). The table layout is the same in the references and here.
-- 47034 / 48852 (Squall Line Vehicle SW / SE, Throne of the Four Winds; eight accessories each) are in neither 7.3.5
-- dump; their row (46598, cast_flags 1, user_type 1) is the one of the TrinityCore 4.3.4 reference, where the encounter
-- is scripted.
-- Validated: the ten creature templates exist, none had a row, and all six spells are in Spell.db2 7.3.5.26972.
--
-- Still without data (listed in the report): 88797, 89289, 89290, 100543, 100548, 101696, 106689 (spell click flag, no
-- row in either reference) and the accessory vehicles 36514, 101638, 101640, 114323 (6 lines).
--
-- In game: the six creatures keep their click flag and become clickable; Crowley's Horse and the Hot Rod get their
-- passenger installed at spawn, the two squall line vehicles their eight squall lines. Needs an in-game test.
--
-- Rows: 10 inserted. Validated with a rolled back dry run on the test database.

DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`=35231 AND `spell_id`=46598) OR (`npc_entry`=37676 AND `spell_id`=46598)
    OR (`npc_entry`=43499 AND `spell_id`=38422) OR (`npc_entry`=97142 AND `spell_id`=191827) OR (`npc_entry`=97382 AND `spell_id`=192252)
    OR (`npc_entry` IN (47034, 48852) AND `spell_id`=46598)
    OR (`npc_entry`=100545 AND `spell_id`=192262) OR (`npc_entry`=100549 AND `spell_id`=192262) OR (`npc_entry`=101947 AND `spell_id`=201112);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(35231, 46598, 1, 0),  -- Crowley's Horse - Ride Vehicle Hardcoded
(37676, 46598, 1, 0),  -- Hot Rod - Ride Vehicle Hardcoded
(43499, 38422, 1, 0),  -- Consecration
(47034, 46598, 1, 1),  -- Squall Line Vehicle - SW - Ride Vehicle Hardcoded
(48852, 46598, 1, 1),  -- Squall Line Vehicle - SE - Ride Vehicle Hardcoded
(97142, 191827, 0, 0), -- Fel Spreader
(97382, 192252, 1, 0), -- Soul Harvester
(100545, 192262, 1, 0), -- Demon Hunter
(100549, 192262, 0, 0), -- Demon Hunter
(101947, 201112, 0, 0); -- Doom Fortress Stabilizer
