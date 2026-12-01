-- Spawns of creatures and gameobjects from later expansions: the template does not exist and the entry is far above
-- anything in 7.3.5 (highest creature template 133934, gameobject entries end below 290000 apart from custom ones).
-- The loader skipped every one of them at startup. Their dependent rows go first.
DELETE a FROM `creature_addon` a JOIN `creature` c ON c.`guid` = a.`guid` LEFT JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE t.`entry` IS NULL AND c.`id` >= 142000;
DELETE e FROM `game_event_creature` e JOIN `creature` c ON c.`guid` = e.`guid` LEFT JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE t.`entry` IS NULL AND c.`id` >= 142000;
DELETE p FROM `pool_members` p JOIN `creature` c ON c.`guid` = p.`spawnId` LEFT JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE p.`type` = 0 AND t.`entry` IS NULL AND c.`id` >= 142000;
DELETE s FROM `spawn_group` s JOIN `creature` c ON c.`guid` = s.`spawnId` LEFT JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE s.`spawnType` = 0 AND t.`entry` IS NULL AND c.`id` >= 142000;
DELETE c FROM `creature` c LEFT JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE t.`entry` IS NULL AND c.`id` >= 142000;

DELETE a FROM `gameobject_addon` a JOIN `gameobject` g ON g.`guid` = a.`guid` LEFT JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE t.`entry` IS NULL AND g.`id` BETWEEN 290000 AND 999999;
DELETE e FROM `game_event_gameobject` e JOIN `gameobject` g ON g.`guid` = e.`guid` LEFT JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE t.`entry` IS NULL AND g.`id` BETWEEN 290000 AND 999999;
DELETE p FROM `pool_members` p JOIN `gameobject` g ON g.`guid` = p.`spawnId` LEFT JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE p.`type` = 1 AND t.`entry` IS NULL AND g.`id` BETWEEN 290000 AND 999999;
DELETE s FROM `spawn_group` s JOIN `gameobject` g ON g.`guid` = s.`spawnId` LEFT JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE s.`spawnType` = 1 AND t.`entry` IS NULL AND g.`id` BETWEEN 290000 AND 999999;
DELETE g FROM `gameobject` g LEFT JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE t.`entry` IS NULL AND g.`id` BETWEEN 290000 AND 999999;
