-- game_event: two events name a holiday that is not in Holidays.db2 7.3.5.
--
-- Startup errors removed (2 lines):
--   "`game_event`: game event id (23) contains nonexisting holiday id 374." (Darkmoon Faire Building)
--   "`game_event`: game event id (62) contains nonexisting holiday id 376." (Stranglethorn Fishing Extravaganza Turn-ins)
--
-- Holidays 374 and 376 are not in Holidays.db2 7.3.5.26972. The loader resets the holiday to none and keeps the event
-- with its own start time and length, so the events run exactly as before; the column now says what is loaded.
--
-- Rows: 2 updated. Validated with a rolled back dry run on the test database.

UPDATE `game_event` SET `holiday`=0 WHERE (`eventEntry`=23 AND `holiday`=374) OR (`eventEntry`=62 AND `holiday`=376);
