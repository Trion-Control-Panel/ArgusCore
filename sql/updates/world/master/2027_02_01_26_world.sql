-- conditions (graveyards of Warsong Gulch, zone 3277): flag room before the battle, main graveyard during it.
--
-- The four graveyards of map 489 only had a team condition, so a player was sent to the nearest of his two: whoever died in
-- or near his own flag room went to 769 / 770 (the start positions inside the flag rooms), where no spirit guide stands.
-- The 7.3.5 references use the main graveyards 771 / 772 (with the spirit guides) while the battle is in progress and the flag
-- room positions 769 / 770 otherwise (BattlegroundWS::GetClosestGraveYard, identical in AshamaneCore and DestinyCore).
-- The same rule as conditions on world state 4247, which battleground_warsong_gulch.cpp sets to 1 when the doors open and back
-- to 0 when the battle ends. 4247 is the StateVariable of the "Time Remaining" row of map 489 in WorldStateUI.db2 26972.
-- Rows: 4 conditions replaced by 8. Validated with a rolled back dry run on the test database.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 27 AND `SourceGroup` = 3277 AND `SourceEntry` IN (769, 770, 771, 772);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
    `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(27, 3277, 769, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Alliance Enter Loc - Team Alliance'),
(27, 3277, 769, 0, 0, 11, 0, 4247, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Alliance Enter Loc - Battle not in progress'),
(27, 3277, 770, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Horde Enter Loc - Team Horde'),
(27, 3277, 770, 0, 0, 11, 0, 4247, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Horde Enter Loc - Battle not in progress'),
(27, 3277, 771, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Alliance Rez Loc - Team Alliance'),
(27, 3277, 771, 0, 0, 11, 0, 4247, 1, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Alliance Rez Loc - Battle in progress'),
(27, 3277, 772, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Horde Rez Loc - Team Horde'),
(27, 3277, 772, 0, 0, 11, 0, 4247, 1, 0, '', 0, 0, 0, '', 'Graveyard - Warsong Gulch - Horde Rez Loc - Battle in progress');
