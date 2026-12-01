-- world_state 21322 / 21427: the Solo Shuffle round counters of the arenas.
--
-- Rated Solo Shuffle was added in patch 9.2; a 7.3.5 arena has no round display and the 7.3.5 client no frame for
-- these two states. The rows only attach the states (default 0) to the arena maps; nothing in the source sets or
-- reads them (the two constants in Arena.h are unused). The other eight arena world states (3600, 3601, 3610, 8524,
-- 8529, 13401, 15480, 15481) stay.
-- Rows: 2 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `world_state` WHERE `ID` IN (21322, 21427);
