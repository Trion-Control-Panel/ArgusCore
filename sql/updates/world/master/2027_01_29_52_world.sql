-- conditions / phase_area: object type ids of a later core, phases and requirements that are not in 7.3.5.
--
-- Startup errors removed (21 lines):
--   "[Condition SourceType: 32 (Object Visibility (by ID)), SourceGroup: 5, SourceEntry: N] SourceEntry in `condition`
--    table, does not exist in `gameobject_template`, ignoring." (5)
--   "[... SourceGroup: 8, SourceEntry: N] SourceGroup in `condition` table, uses unchecked type id, ignoring." (7)
--   "[Condition SourceType: 26 (Phase), SourceGroup: 13306, SourceEntry: 4411] Area 4411 does not have phase 13306." (2)
--   "Phase N defined in `phase_area` does not exist, skipped." (3)
--   "[Condition SourceType: 19 (Quest Available) ... (Player Condition)] has non existing PlayerConditionId in value1
--    (85466), skipped." (3)
--   "[Condition SourceType: 19 (Quest Available), SourceEntry: 29515, ConditionType: 7 (Skill)] specifies non-existing
--    skill (2514), skipped." (1)
--
-- 1. Object visibility conditions store the object type in SourceGroup. Twelve rows use the numbering of a later core
--    (5 = unit, 8 = gameobject); in 7.3.5 the values are TYPEID_UNIT = 3 and TYPEID_GAMEOBJECT = 5 (ObjectGuid.h).
--    59626, 79241, 79243, 79470, 79567 are creature templates (Flame Spout, Prophet Velen, Baros Alexston, Vindicator
--    Maraad, Yrel - the row comments name them) and are no gameobject entries; 229057, 230280, 230335 are gameobject
--    templates. The rows are moved to the right type. The two rows for gameobject 245045 exist a second time with the
--    correct type, so the mistyped copies are removed.
--    THIS CHANGES GAMEPLAY: the conditions start to work - 30 creature spawns and 22 gameobject spawns of the garrison
--    introduction (quests 34364, 34582, 34583, 34584) and of quest 29420 are hidden until the quest state the comment
--    names. Needs an in-game test.
-- 2. Phases 13306, 16013 and 21673 are not in Phase.db2 7.3.5.26972 (highest id 10454). Their phase_area rows and the
--    two conditions of phase 13306 can never apply. (The 31 Stormwind Keep spawns that were in phase 16013 are made
--    unphased by 2027_01_29_48.)
-- 3. PlayerCondition 85466 is not in PlayerCondition.db2 7.3.5; the three quests stay available without it, as now.
-- 4. Skill line 2514 is the "classic Inscription" tier of a later expansion. Quest 29515 (Writing the Future, Darkmoon
--    Faire) is an Inscription quest: the row's own comment says "requires at least 75 skill points in
--    Inscription"; in 7.3.5 that is skill line 773. THIS CHANGES GAMEPLAY: the quest again requires Inscription 75.
--
-- Not touched: the loot conditions on skill lines 2483 / 2512 (12 lines, items 46110 / 46108: the 7.3.5 skill could not
-- be sourced), phase conditions 5533 / 5534, graveyard conditions 7052 / 7053 and the three race mask conditions.
--
-- Rows: 5 + 5 updated, 2 deleted (type ids); 3 + 2 deleted (phases); 3 deleted; 1 updated.
-- Validated with a rolled back dry run on the test database.

-- 1. object type ids
UPDATE `conditions` SET `SourceGroup`=3 WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (59626, 79241, 79243, 79470, 79567)
    AND `SourceEntry` IN (SELECT `entry` FROM `creature_template`) AND `SourceEntry` NOT IN (SELECT `entry` FROM `gameobject_template`);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=245045;
UPDATE `conditions` SET `SourceGroup`=5 WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (229057, 230280, 230335)
    AND `SourceEntry` IN (SELECT `entry` FROM `gameobject_template`);

-- 2. phases that are not in 7.3.5
DELETE FROM `phase_area` WHERE (`AreaId`=1519 AND `PhaseId`=16013) OR (`AreaId`=4411 AND `PhaseId`=13306) OR (`AreaId`=9359 AND `PhaseId`=21673);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13306 AND `SourceEntry`=4411;

-- 3. player condition that is not in 7.3.5
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (29547, 29611, 29612) AND `ConditionTypeOrReference`=56
    AND `ConditionValue1`=85466;

-- 4. Writing the Future: Inscription 75
UPDATE `conditions` SET `ConditionValue1`=773 WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=29515 AND `ConditionTypeOrReference`=7
    AND `ConditionValue1`=2514 AND `ConditionValue2`=75;
