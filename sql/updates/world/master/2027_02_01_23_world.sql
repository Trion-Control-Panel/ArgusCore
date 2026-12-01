-- conditions (graveyards of Arathi Basin, zone 3358): the five node graveyards follow node control.
--
-- graveyard_zone links the node graveyards 893 (Farm), 894 (Blacksmith), 895 (Stables), 896 (Gold Mine) and 897 (Lumber Mill)
-- to the zone, but their conditions were static: 893 Horde only, 895 Alliance only, 894 / 896 / 897 open to everybody. A dead
-- player was sent to the nearest of them whoever held the node, where no spirit guide of his side stands.
-- In the 7.3.5 references a team resurrects at the nodes it controls and at its base graveyard (BattlegroundAB::
-- GetClosestGraveYard, BG_AB_GraveyardIds = 895, 894, 893, 897, 896, 898, 899). The same rule as conditions, in the form the
-- Battle for Gilneas graveyards 1735 / 1736 / 1738 already use: Alliance while the world state of the node is 5 (Alliance
-- controlled), or Horde while it is 4 (Horde controlled). The world state is the one the capture point of the node writes
-- (2027_02_01_20, Data10). The base graveyards 898 / 899 keep their team conditions.
-- Rows: 2 conditions replaced, 20 inserted. Validated with a rolled back dry run on the test database.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 27 AND `SourceGroup` = 3358 AND `SourceEntry` IN (893, 894, 895, 896, 897);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
    `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(27, 3358, 893, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Farm - Team Alliance'),
(27, 3358, 893, 0, 0, 11, 0, 8808, 5, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Farm - Alliance Controlled'),
(27, 3358, 893, 0, 1, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Farm - Team Horde'),
(27, 3358, 893, 0, 1, 11, 0, 8808, 4, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Farm - Horde Controlled'),
(27, 3358, 894, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Blacksmith - Team Alliance'),
(27, 3358, 894, 0, 0, 11, 0, 8799, 5, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Blacksmith - Alliance Controlled'),
(27, 3358, 894, 0, 1, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Blacksmith - Team Horde'),
(27, 3358, 894, 0, 1, 11, 0, 8799, 4, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Blacksmith - Horde Controlled'),
(27, 3358, 895, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Stables - Team Alliance'),
(27, 3358, 895, 0, 0, 11, 0, 5834, 5, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Stables - Alliance Controlled'),
(27, 3358, 895, 0, 1, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Stables - Team Horde'),
(27, 3358, 895, 0, 1, 11, 0, 5834, 4, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Stables - Horde Controlled'),
(27, 3358, 896, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Gold Mine - Team Alliance'),
(27, 3358, 896, 0, 0, 11, 0, 8809, 5, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Gold Mine - Alliance Controlled'),
(27, 3358, 896, 0, 1, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Gold Mine - Team Horde'),
(27, 3358, 896, 0, 1, 11, 0, 8809, 4, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Gold Mine - Horde Controlled'),
(27, 3358, 897, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Lumber Mill - Team Alliance'),
(27, 3358, 897, 0, 0, 11, 0, 8805, 5, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Lumber Mill - Alliance Controlled'),
(27, 3358, 897, 0, 1, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Lumber Mill - Team Horde'),
(27, 3358, 897, 0, 1, 11, 0, 8805, 4, 0, '', 0, 0, 0, '', 'Graveyard - Arathi Basin - Lumber Mill - Horde Controlled');
