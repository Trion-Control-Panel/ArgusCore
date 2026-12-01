-- Remove rows keyed by client area trigger ids that do not exist in AreaTrigger.db2 7.3.5.26972.
--
-- What was wrong: three tables are keyed by the id of a client-side area trigger; the loaders look the id up in
--   AreaTrigger.db2 and skip the row when it is missing:
--   * areatrigger_teleport 4917, 4919, 4921-4925, 4927-4936, 4941, 4944 (19 rows, old "Arena - ... - Teleport Target -
--     Game On" triggers): "Area Trigger (ID: N) does not exist in AreaTrigger.dbc." (19 lines)
--   * areatrigger_tavern 4961 (Valiance Keep Inn): "Area trigger (ID:4961) does not exist in `AreaTrigger.dbc`." (1 line)
--   * areatrigger_scripts 10500-10505 (at_battleground_buffs): "AreaTrigger (ID: N) does not exist in `AreaTrigger.dbc`."
--     (6 lines). The highest id in the 7.3.5 client is 10392, so these six belong to a later build.
-- Source: logs/db2csv/AreaTrigger.csv (client AreaTrigger.db2, 3717 rows): none of the 26 ids is present, while their
--   neighbours (4916, 4960, ...) are. The AshamaneCore and DestinyCore dumps do not carry the 19 arena rows either.
-- The client cannot fire a trigger it does not have, so the rows can never be used; no row whose trigger exists is touched.
-- Rows: 19 + 1 + 6 = 26 deleted. Idempotent (plain keyed DELETEs).
-- Not replaced: no 7.3.5 trigger id could be identified for the Valiance Keep inn (the local AreaTrigger export has no
--   positions), so resting there depends on the area's own flags.

DELETE FROM `areatrigger_teleport` WHERE `ID` IN
(4917, 4919, 4921, 4922, 4923, 4924, 4925, 4927, 4928, 4929, 4930, 4931, 4932, 4933, 4934, 4935, 4936, 4941, 4944);

DELETE FROM `areatrigger_tavern` WHERE `id` = 4961;

DELETE FROM `areatrigger_scripts` WHERE `entry` IN (10500, 10501, 10502, 10503, 10504, 10505);
