-- gameobject / game_event_gameobject: the two flag spawns of Twin Peaks (map 726) that have no template.
--
-- Spawn 3000042 (entry 227741) and 3000043 (entry 227740) are the flags of the later form of the battleground script
-- (GAMEOBJECT_TYPE_NEW_FLAG). Neither entry has a gameobject_template here or in the AshamaneCore / DestinyCore dumps, so both rows
-- are rejected at startup and Twin Peaks had no flag. No template row from a build up to 7.3.5 was found for either entry.
-- battleground_twin_peaks.cpp now uses the flag stands 179830 / 179831 (7.3.5 templates, the objects BattlegroundTP.h of both
-- 7.3.5 references spawns) and creates them itself at the positions of these two rows, which are the positions of the capture
-- area triggers 65 / 66 of the map: 2117.64 191.682 44.052 and 1578.34 344.045 2.41841.
-- Both guids also had a game_event_gameobject row for event 8 (Love is in the Air), left over from other objects that once had
-- these guids; they made the two flags holiday objects and would point at nothing after this delete, so they go as well.
-- Rows: 2 gameobject, 2 game_event_gameobject deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `game_event_gameobject` WHERE `guid` IN (3000042, 3000043) AND `eventEntry` = 8;
DELETE FROM `gameobject_addon` WHERE `guid` IN (3000042, 3000043);
DELETE FROM `gameobject` WHERE `guid` IN (3000042, 3000043) AND `id` IN (227740, 227741) AND `map` = 726;
