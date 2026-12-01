-- Maw of Souls (1492), Assault on Violet Hold (1544), Court of Stars (1571), Seat of the Triumvirate (1753):
-- the missing boss of three instances and the static furniture of one. The Nighthold (1530): nothing to import.
--
-- What was measured: the 7.3.5 references hold clearly more spawns on these maps than we do (182 / 111, 145 / 81,
--   472 / 372, 686 / 559, 1,375 / 696). What it turned out to be: our rows on these maps are the curated spawns of a
--   later retail sniff (they equal the TrinityCore master set), while the references are raw 7.x sniffs. After removing
--   duplicates inside the reference and rows we already have (same entry within 5 yd), the surplus is almost entirely
--   creatures that only exist during an encounter or an event (boss adds, wave portals and their demons, images,
--   post-fight role-play actors, the randomly chosen Court of Stars guests and clues) plus patrols caught at another
--   point of their route. Spawning those permanently would be wrong, so they are NOT imported.
-- Imported creatures - rule: the creature's name is the name of a JournalEncounter of that instance in the 7.3.5 client
--   (JournalEncounter.db2 + JournalInstance.db2), we have no creature of that name on the map, and the reference has
--   exactly one spawn of it, sniffed in a 7.x build: Helya 96759 (Maw of Souls, build 26124), Sael'orn 102387 (Assault
--   on Violet Hold, build 22908), Saprish 122316 (Seat of the Triumvirate, build 26654).
-- Imported gameobjects: Court of Stars only - 19 static objects of type 5 / 7 (chairs, harps, goods, fel fire) sniffed
--   in build 25996 whose templates exist here. Chests (type 3 / 50) are loot containers the encounters spawn: left out.
-- Evidence independent of the two cores: sniffed 7.x VerifiedBuild on every row; for the three bosses also the client
--   journal. Left out for lack of evidence: none (everything left out is left out as encounter-time content).
-- Saprish keeps the sniffed PhaseId 8683 (all 686 reference rows of the map have it; it exists in Phase.db2). Our 559
--   existing rows of that map use phase 0 and nothing grants 8683, so he stays invisible until either the instance
--   script sets the phase or his row is moved to phase 0 - this is reported, not decided here.
-- Column mapping (reference `creature` -> ours): guid -> new guid; id, map, zoneId, areaId, spawnDifficulties,
--   phaseUseFlags, PhaseId, PhaseGroup, terrainSwapMap, modelid, equipment_id, position_*, orientation, spawntimesecs,
--   MovementType, VerifiedBuild as they are; spawndist -> wander_distance; curhealth / curmana -> dropped (curHealthPct
--   keeps its default 100); npcflag / unit_flags / unit_flags2 / unit_flags3 0 -> NULL (use the template); dynamicflags
--   -> dropped; ScriptName '' ; StringId NULL (the reference has no such column).
--   `gameobject`: the same, plus rotation0..3, animprogress, state as they are; isActive -> dropped.
--   `creature_addon`: path_id -> PathId (0 on every row), MountCreatureID 0 (new column), bytes and auras as they are;
--   an aura that is not a 7.3.5 spell is dropped; rows that hold only default values are not written.
--   `gameobject_addon`: AIAnimKitID 0, Flags 0 (new columns); rows that hold only default values are not written.
-- Validation of every row: creature / gameobject template exists here; every spawn difficulty is in MapDifficulty.db2
--   for the map; zone / area in AreaTable.db2; PhaseId in Phase.db2; modelid 0 or a model of the template; equipment id
--   0 or an existing creature_equip_template row; aura spells in Spell.db2; the guid block was empty in `creature`,
--   `gameobject`, both addon tables, creature_formations, spawn_group, pool_members, linked_respawn and game_event_*.

-- ---------------------------------------------------------------------------------------------------------
-- Maw of Souls (map 1492)
-- Creatures: 182 reference rows (AshamaneCore) -> 1 imported. Not imported: 17 entry is summoned by the reference boss scripts: encounter-time spawn;
--   5 duplicate inside the reference (same entry within 0.5 yd); 2 entry is the target of a summon spell effect (SpellEffect.db2): encounter-time
--   spawn; 66 already present here (same entry within 5 yd); 26 over the per-entry count the reference has more than we do; 65 rows of 19 entries
--   that are not the missing boss of a client JournalEncounter (see the header).
-- Gameobjects: 38 reference rows -> 0 imported. Not imported: 4 chest / treasure object (loot container, spawned by the encounter); 1 no template
--   here; 33 already present here.
-- Dependent rows: creature_addon 1, gameobject_addon 0. The reference has no waypoint path, formation, pool, linked respawn or game event row for
--   these spawns.
-- Guids: creature 43030000..43030000, gameobject 43530000..43530000.

DELETE FROM `creature_addon` WHERE `guid` BETWEEN 43030000 AND 43039999;
DELETE FROM `creature` WHERE `guid` BETWEEN 43030000 AND 43039999;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 43530000 AND 43539999;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 43530000 AND 43539999;

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(43030000, 96759, 1492, 7812, 7811, '1,2,8,23', 0, 0, 0, -1, 0, 0, 2933.5, 1055.94, 510.518, 4.79965, 86400, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 26124);

INSERT INTO `creature_addon` (`guid`, `PathId`, `mount`, `MountCreatureID`, `StandState`, `AnimTier`, `VisFlags`, `SheathState`, `PvPFlags`, `emote`, `aiAnimKit`, `movementAnimKit`, `meleeAnimKit`, `visibilityDistanceType`, `auras`) VALUES
(43030000, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, '194603');

-- ---------------------------------------------------------------------------------------------------------
-- Assault on Violet Hold (map 1544)
-- Creatures: 145 reference rows (AshamaneCore) -> 1 imported. Not imported: 28 duplicate inside the reference (same entry within 0.5 yd); 4 entry is
--   summoned by the reference boss scripts: encounter-time spawn; 56 already present here (same entry within 5 yd); 7 over the per-entry count the
--   reference has more than we do; 49 rows of 20 entries that are not the missing boss of a client JournalEncounter (see the header).
-- Gameobjects: 22 reference rows -> 0 imported. Not imported: 2 chest / treasure object (loot container, spawned by the encounter); 20 already
--   present here.
-- Dependent rows: creature_addon 0, gameobject_addon 0. The reference has no waypoint path, formation, pool, linked respawn or game event row for
--   these spawns.
-- Guids: creature 43040000..43040000, gameobject 43540000..43540000.

DELETE FROM `creature_addon` WHERE `guid` BETWEEN 43040000 AND 43049999;
DELETE FROM `creature` WHERE `guid` BETWEEN 43040000 AND 43049999;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 43540000 AND 43549999;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 43540000 AND 43549999;

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(43040000, 102387, 1544, 7996, 7996, '1,2,23', 0, 0, 0, -1, 0, 0, 4691.85, 4014.94, 115.763, 3.2024, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22908);

-- ---------------------------------------------------------------------------------------------------------
-- Court of Stars (map 1571)
-- Creatures: 472 reference rows (AshamaneCore) -> 0 imported. Not imported: 28 duplicate inside the reference (same entry within 0.5 yd); 267 already
--   present here (same entry within 5 yd); 83 over the per-entry count the reference has more than we do; 94 rows of 28 entries that are not the
--   missing boss of a client JournalEncounter (see the header).
-- Gameobjects: 35 reference rows -> 19 imported. Not imported: ; 16 already present here.
-- Dependent rows: creature_addon 0, gameobject_addon 13. The reference has no waypoint path, formation, pool, linked respawn or game event row for
--   these spawns.
-- Guids: creature 43050000..43050000, gameobject 43550000..43550018.

DELETE FROM `creature_addon` WHERE `guid` BETWEEN 43050000 AND 43059999;
DELETE FROM `creature` WHERE `guid` BETWEEN 43050000 AND 43059999;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 43550000 AND 43559999;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 43550000 AND 43559999;

INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(43550000, 246805, 1571, 8079, 8181, '2,8,23', 0, 0, 0, -1, 962.946, 3319.8, 41.6095, 0.413095, 0, 0, 0.205082, 0.978745, 86400, 255, 1, '', NULL, 25996),
(43550001, 246805, 1571, 8079, 8181, '2,8,23', 0, 0, 0, -1, 966.891, 3326.99, 41.6095, 0.413095, 0, 0, 0.205082, 0.978745, 86400, 255, 1, '', NULL, 25996),
(43550002, 246805, 1571, 8079, 8181, '2,8,23', 0, 0, 0, -1, 971.352, 3310.5, 41.6095, 0.413095, 0, 0, 0.205082, 0.978745, 86400, 255, 1, '', NULL, 25996),
(43550003, 246805, 1571, 8079, 8181, '2,8,23', 0, 0, 0, -1, 958.613, 3303.88, 41.6095, 0.413095, 0, 0, 0.205082, 0.978745, 86400, 255, 1, '', NULL, 25996),
(43550004, 246805, 1571, 8079, 8181, '2,8,23', 0, 0, 0, -1, 968.222, 3293.71, 41.7769, 0.413095, 0, 0, 0.205082, 0.978745, 86400, 255, 1, '', NULL, 25996),
(43550005, 253046, 1571, 8079, 8183, '2,8,23', 0, 0, 0, -1, 1113.03, 3447.31, 20.9353, 2.67704, 0, 0, 0.973144, 0.230195, 86400, 255, 1, '', NULL, 25996),
(43550006, 250625, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 960.993, 3212.96, 22.5729, 5.40219, 0, 0, -0.426391, 0.904539, 86400, 255, 1, '', NULL, 25996),
(43550007, 250624, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 988.65, 3185.31, 22.5729, 5.40219, 0, 0, -0.426391, 0.904539, 86400, 255, 1, '', NULL, 25996),
(43550008, 250613, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 951.766, 3212.4, 22.5765, 4.61846, 0, 0, -0.739524, 0.67313, 86400, 255, 1, '', NULL, 25996),
(43550009, 250619, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 988.678, 3176.34, 22.5765, 2.92458, 0, 0, 0.994119, 0.108296, 86400, 255, 1, '', NULL, 25996),
(43550010, 250618, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 985.536, 3175.5, 22.5765, 4.97616, 0, 0, -0.607979, 0.793953, 86400, 255, 1, '', NULL, 25996),
(43550011, 250615, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 947.818, 3207.09, 22.5765, 1.67926, 0, 0, 0.744396, 0.667738, 86400, 255, 1, '', NULL, 25996),
(43550012, 250614, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 944.592, 3206.77, 22.5765, 6.01718, 0, 0, -0.13261, 0.991168, 86400, 255, 1, '', NULL, 25996),
(43550013, 250620, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 982.729, 3169.05, 22.5765, 1.63217, 0, 0, 0.72847, 0.685078, 86400, 255, 1, '', NULL, 25996),
(43550014, 250617, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 941.447, 3194.43, 22.5765, 3.94062, 0, 0, -0.921249, 0.388972, 86400, 255, 1, '', NULL, 25996),
(43550015, 250616, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 940.247, 3196.97, 22.5765, 5.54186, 0, 0, -0.362235, 0.932087, 86400, 255, 1, '', NULL, 25996),
(43550016, 250622, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 969.82, 3165.97, 22.5765, 3.87572, 0, 0, -0.933386, 0.358874, 86400, 255, 1, '', NULL, 25996),
(43550017, 250621, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 972.487, 3164.46, 22.5765, 2.01129, 0, 0, 0.844507, 0.535544, 86400, 255, 1, '', NULL, 25996),
(43550018, 250623, 1571, 8079, 8184, '2,8,23', 0, 0, 0, -1, 963.911, 3163.79, 22.5765, 1.08433, 0, 0, 0.515994, 0.856592, 86400, 255, 1, '', NULL, 25996);

INSERT INTO `gameobject_addon` (`guid`, `parent_rotation0`, `parent_rotation1`, `parent_rotation2`, `parent_rotation3`, `invisibilityType`, `invisibilityValue`, `WorldEffectID`, `AIAnimKitID`, `Flags`) VALUES
(43550006, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550007, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550008, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550009, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550010, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550011, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550012, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550013, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550014, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550015, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550016, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550017, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0),
(43550018, 0, 0, 0.92388, -0.382683, 0, 0, 0, 0, 0);

-- ---------------------------------------------------------------------------------------------------------
-- Seat of the Triumvirate (map 1753)
-- Creatures: 686 reference rows (AshamaneCore) -> 1 imported. Not imported: 22 duplicate inside the reference (same entry within 0.5 yd); 7 entry is
--   the target of a summon spell effect (SpellEffect.db2): encounter-time spawn; 442 already present here (same entry within 5 yd); 104 over the per-
--   entry count the reference has more than we do; 110 rows of 27 entries that are not the missing boss of a client JournalEncounter (see the
--   header).
-- Gameobjects: 8 reference rows -> 0 imported. Not imported: 1 no template here; 1 chest / treasure object (loot container, spawned by the
--   encounter); 6 already present here.
-- Phases kept from the sniff: PhaseId 8683 on 1 rows. All exist in Phase.db2; no phase_area / condition row gives them to a player, so these rows
--   stay invisible until the instance script sets the phase.
-- Dependent rows: creature_addon 1, gameobject_addon 0. The reference has no waypoint path, formation, pool, linked respawn or game event row for
--   these spawns.
-- Guids: creature 43060000..43060000, gameobject 43560000..43560000.

DELETE FROM `creature_addon` WHERE `guid` BETWEEN 43060000 AND 43069999;
DELETE FROM `creature` WHERE `guid` BETWEEN 43060000 AND 43069999;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 43560000 AND 43569999;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 43560000 AND 43569999;

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(43060000, 122316, 1753, 8910, 8907, '2,8,23', 0, 8683, 0, -1, 0, 0, 5914.43, 10696.1, 13.7471, 3.98588, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 26654);

INSERT INTO `creature_addon` (`guid`, `PathId`, `mount`, `MountCreatureID`, `StandState`, `AnimTier`, `VisFlags`, `SheathState`, `PvPFlags`, `emote`, `aiAnimKit`, `movementAnimKit`, `meleeAnimKit`, `visibilityDistanceType`, `auras`) VALUES
(43060000, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, '247145');
