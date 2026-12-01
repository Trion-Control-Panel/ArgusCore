-- spell_target_position: destinations of seven spells that are not in 7.3.5.
--
-- Startup errors removed (13 lines):
--   "Spell (Id: N, EffectIndex: 0) is using a non-existant MapID (ID: N)." for 267877, 274343 (7 rows), 281403, 281404
--   "Spell (Id: N) listed in `spell_target_position` does not exist." for 279114, 311643, 347277
--
-- Check: all seven spell ids are above the highest id of Spell.db2 7.3.5.26972 (263166) and absent from it; their rows
-- were verified on builds 27377 - 61609 and most of them point at maps 1642 / 1643 / 1864, which are not in Map.db2
-- 7.3.5 either.
--
-- Not touched: 118953 (a 7.3.5 spell whose row points at map 370, which is not in 7.3.5 - the right destination could
-- not be sourced) and 103120 ("target coordinates not provided").
--
-- Rows: 13 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `spell_target_position` WHERE `ID` IN (267877, 274343, 279114, 281403, 281404, 311643, 347277);
