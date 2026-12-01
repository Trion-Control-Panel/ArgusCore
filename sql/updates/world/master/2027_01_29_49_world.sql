-- Rows that hang on creature templates of later expansions.
--
-- Startup errors removed (74 lines):
--   "Creature template (CreatureID: N) does not exist but has a record in `creature_equip_template`" (22 of 25)
--   "Creature template (Entry: N) does not exist but has a record in `creature_template_addon`" (17 of 24)
--   "SmartAIMgr::LoadSmartAIFromDB: Creature entry (N) does not exist, skipped loading." (15)
--   "[Condition SourceType: 13 (Spell Impl. Target) ... ConditionType: 31 (Object Entry or Guid)] has non existing
--    creature template entry (N), skipped." (24 of 25; 22 of the rows condition spells that are not in Spell.db2 7.3.5
--    themselves, the other two are extra targets of spell 71520)
--   "Table `vehicle_template_accessory`: creature template entry 158561 does not exist." (5)
--   "Table `vehicle_template`: Creature (Entry: 170866) does not exist." (1)
--   "Table npc_spellclick_spells references unknown creature_template N. Skipping entry." (4)
--   "Table `creature_summoned_data` references non-existing creature N, skipped" (2)
--
-- Check: the 53 creature ids (134711 ... 230547) have no creature_template row here; the highest creature id in this
-- database is 133934. Two of them (134711, 141707) exist in the AshamaneCore / DestinyCore dumps, but with VerifiedBuild
-- 27404 - Battle for Azeroth 8.0.1 rows those cores carry - and the rest is in neither dump. Creature ids are handed
-- out in order, 7.3.5 was complete at about 133900, so these are 8.x - 11.x creatures (Greatfather Winter's sleigh
-- 158558-158561 of 8.2.5, Shadowlands and Dragonflight NPCs, ...). Nothing spawns them, so the rows are dead.
-- Every DELETE is restricted to ids that still have no creature_template row.
--
-- Not touched (ids inside the 7.3.5 range, could not be decided): creature_template_addon 132600-132607 and
-- condition target 133663.
--
-- Rows deleted: 22 creature_equip_template, 17 creature_template_addon, 15 smart_scripts, 24 conditions,
-- 5 vehicle_template_accessory, 1 vehicle_template, 4 npc_spellclick_spells, 2 creature_summoned_data. Validated with a rolled back dry run on the
--    test database.

DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (
    134711, 141652, 141706, 141707, 141767, 141804, 141826, 141845, 141963, 142154, 148242, 148250, 148263, 148770, 148795, 149270, 149616, 149626, 150131
) AND `CreatureID` NOT IN (SELECT `entry` FROM `creature_template`);

DELETE FROM `creature_template_addon` WHERE `entry` IN (
    141554, 147662, 147695, 151187, 158558, 158559, 158560, 158561, 170715, 170866, 174272, 179158, 182084, 182088, 188374, 198236, 230547
) AND `entry` NOT IN (SELECT `entry` FROM `creature_template`);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (158561, 165730, 170866)
    AND `entryorguid` NOT IN (SELECT `entry` FROM `creature_template`);

DELETE FROM `conditions` WHERE `ConditionTypeOrReference`=31 AND `ConditionValue1`=3 AND `ConditionValue2` IN (
    149760, 161709, 162935, 168459, 186644, 187969, 188011, 189162, 189896, 190051, 190054, 190055, 190059, 190060, 190509, 193563
) AND `ConditionValue2` NOT IN (SELECT `entry` FROM `creature_template`);

DELETE FROM `vehicle_template_accessory` WHERE `entry`=158561 AND `entry` NOT IN (SELECT `entry` FROM `creature_template`);
DELETE FROM `vehicle_template` WHERE `creatureId`=170866 AND `creatureId` NOT IN (SELECT `entry` FROM `creature_template`);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (158558, 158559, 158560, 158561)
    AND `npc_entry` NOT IN (SELECT `entry` FROM `creature_template`);
DELETE FROM `creature_summoned_data` WHERE `CreatureID` IN (182084, 182088) AND `CreatureID` NOT IN (SELECT `entry` FROM `creature_template`);
