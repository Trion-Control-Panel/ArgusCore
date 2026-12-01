-- gameobject: 19 spawns in Court of Stars (map 1571) of 5 objects that are not part of 7.3.5: Magical Door 280905,
-- Ramp 280937 and Fence 280938 / 280939 / 280940. They came from an upstream sniff of build 61122 (11.x) and were skipped
-- with "non existing gameobject entry".
-- Evidence that they are later additions: their models (GameObjectDisplayInfo 47303, 47318, 47324, 47321, 47325) do not
-- exist in the 7.3.5.26972 client, so the objects cannot have been shown by a 7.3.5 server; no 7.3.5 reference database
-- knows the entries; the templates exist only in the TrinityCore master TDB with VerifiedBuild 64877.
-- The spawns of 280936 (Collision) and 280941 (Fence) from the same sniff are NOT touched: their models exist in 7.3.5.
DELETE FROM `gameobject_addon` WHERE `guid` IN
(SELECT `guid` FROM `gameobject` WHERE `id` IN (280905, 280937, 280938, 280939, 280940) AND `map` = 1571);
DELETE FROM `gameobject` WHERE `id` IN (280905, 280937, 280938, 280939, 280940) AND `map` = 1571;
