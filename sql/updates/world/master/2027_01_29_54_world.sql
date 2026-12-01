-- creature_template_difficulty: two values the loader rejects, corrected from the 7.3.5 references.
--
-- Startup errors removed (3 lines):
--   "Table `creature_template_difficulty` lists creature (ID: 120652) with invalid `HealthScalingExpansion` 7. Ignored
--    and set to 0." (2, DifficultyID 0 and 23)
--   "Table `creature_template_difficulty` lists creature (ID: 25315) with `GoldMin` 5000000 greater than `GoldMax`
--    550000, setting `GoldMax` to 5000000." (1)
--
-- 1. 120652: expansion 7 (Battle for Azeroth) does not exist in 7.3.5 and the loader falls back to 0 (classic health
--    tables). AshamaneCore and DestinyCore have HealthScalingExpansion 6 (Legion). THIS CHANGES the creature's health:
--    it is now computed from the Legion table instead of the classic one.
-- 2. 25315 (Kil'jaeden): both references have mingold = maxgold = 5000000; 550000 is a dropped digit. Same value the
--    loader already substitutes.
--
-- Rows: 2 + 1 updated. Validated with a rolled back dry run on the test database.

UPDATE `creature_template_difficulty` SET `HealthScalingExpansion`=6 WHERE `Entry`=120652 AND `HealthScalingExpansion`=7;
UPDATE `creature_template_difficulty` SET `GoldMax`=5000000 WHERE `Entry`=25315 AND `DifficultyID`=0 AND `GoldMin`=5000000 AND `GoldMax`=550000;
