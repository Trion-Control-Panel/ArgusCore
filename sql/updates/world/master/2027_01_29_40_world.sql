-- spawn_tracking_quest_objective: 106 rows link a spawn tracking to a quest objective that is not in 7.3.5.
--
-- Startup errors removed (108 lines):
--   "Table `spawn_tracking_quest_objective` has quest objective N assigned to spawn tracking N, but spawn tracking
--    does not exist!" (93) and "... but quest objective does not exist!" (15).
--
-- Check: every one of the 75 objective ids is above the highest objective id of the 7.3.5 quest data
-- (quest_objectives max ID = 334767, the ids here start at 406058), none is in `quest_objectives` and none is in the
-- AshamaneCore / DestinyCore 7.3.5 dumps. They were imported with the build 60822 spawn tracking data. 93 of the
-- rows also lost their spawn_tracking_template when 2026_08_01_02 removed the templates on maps that are not in 7.3.5.
-- No row of a quest objective that exists is touched.
--
-- Rows: 106 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `spawn_tracking_quest_objective` WHERE `QuestObjectiveId` IN (
    406058, 422987, 422988, 422989, 436502, 436508, 436681, 437504, 445159, 445189, 445192, 445354, 445359, 445541, 445542, 445597, 445946, 447444,
    448108, 448401, 448544, 448752, 448776, 449419, 449747, 449749, 449752, 449753, 449930, 449942, 450068, 450069, 450074, 450075, 450141, 450216,
    450240, 450329, 450330, 450331, 450332, 450653, 450654, 450656, 450846, 451317, 451491, 451884, 452337, 452338, 452495, 452633, 452634, 452690,
    452700, 452930, 452931, 452933, 453010, 453071, 453072, 453081, 453433, 454397, 455124, 456254, 456336, 457308, 457488, 457731, 458128, 458129,
    458186, 458187, 461360
) AND `QuestObjectiveId` NOT IN (SELECT `ID` FROM `quest_objectives`);
