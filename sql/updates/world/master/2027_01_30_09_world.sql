-- bfa_map_conversion: 936 rows of a Battle for Azeroth helper table.
--
-- The table maps the UiMap ids of 8.0 to the WorldMapArea / dungeon map ids of earlier clients. UiMap.db2 does not
-- exist in 7.3.5, and nothing reads the table: no query, prepared statement or loader in src/ or modules/ names it
-- (the only mentions in the repository are two archived 8.x updates under sql/old/). The rows are removed; the empty
-- table itself has to be dropped by hand (DROP TABLE `bfa_map_conversion`) because update files carry no DDL.
-- Rows: 936 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `bfa_map_conversion`;
