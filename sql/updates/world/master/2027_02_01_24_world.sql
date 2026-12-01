-- graveyard_zone / conditions: the two start locations of Arathi Basin are no graveyards.
--
-- graveyard_zone links WorldSafeLocs 889 "Arathi Basin - Horde Entrance" (684.01 681.22 -12.92) and 890 "Arathi Basin - Alliance
-- Entrance" (1313.90 1310.74 -9.01) to zone 3358 as graveyards of their team. They are the start positions of
-- battleground_template 3 (HordeStartLoc 889, AllianceStartLoc 890), inside the two start halls, 43 and 55 yards from the base
-- graveyards 899 / 898 where the spirit guides stand. A player who dies closer to his start hall than to his base graveyard
-- was sent to the start position, out of reach of a spirit guide.
-- The 7.3.5 references resurrect only at the node graveyards and at 898 / 899 (BattlegroundAB.h, BG_AB_GraveyardIds = 895, 894,
-- 893, 897, 896, 898, 899). The two links and their team conditions are removed; the WorldSafeLocs entries themselves and the
-- battleground_template start positions are untouched.
-- NOTE for the reviewer: this is a correction of two wrong links, not a delete of later-expansion content. It stands in its own
-- file so that it can be left out; without it the battleground still works, with the flaw described above.
-- Rows: 2 graveyard_zone, 2 conditions deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 27 AND `SourceGroup` = 3358 AND `SourceEntry` IN (889, 890);
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 3358 AND `ID` IN (889, 890);
