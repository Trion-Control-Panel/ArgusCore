-- 2026_08_01_02_world.sql removed the gameobject spawns of maps 1642, 1643, 2241, 2444 and 2454 (later expansions,
-- not in 7.3.5.26972 Map.db2) but left their game event rows behind: 622 "contains gameobject (GUID) not found" lines
-- at every startup. Only rows whose spawn no longer exists are removed; both guid ranges held nothing but those maps.
DELETE g FROM `game_event_gameobject` g LEFT JOIN `gameobject` o ON o.`guid` = g.`guid`
WHERE o.`guid` IS NULL AND (g.`guid` BETWEEN 7800000 AND 7800127 OR g.`guid` BETWEEN 9802991 AND 9803484);
