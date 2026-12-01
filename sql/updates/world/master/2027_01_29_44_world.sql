-- Rows that belong to quests which are not in 7.3.5.
--
-- Startup errors removed (28 lines):
--   "Table `quest_template_addon` has data for quest N but such quest does not exist" (10)
--   "Table `creature_queststarter`: Quest N listed for entry N does not exist." (7)
--   "Table `creature_questender`: Quest N listed for entry N does not exist." (4)
--   "Table `quest_mail_sender` has data for quest N but such quest does not exist" (2)
--   "Table `quest_reward_display_spell` has data for quest 66444 but such quest does not exist" (1)
--   "[Condition ... ConditionType: 47 (Quest state mask)] points to non-existing quest (60125 / 60126), skipped." (3)
--   "SmartAIMgr: Entry 133362 SourceType 0 Event 0 Action 143 uses non-existent Quest entry 51486, skipped." (1)
--
-- Check: quests 51486-66444 are above the highest quest id of QuestV2.db2 7.3.5.26972 (50432) - Battle for Azeroth and
-- later (allied race unlocks of 8.x on Aysa Cloudsinger / Ambassador Moorgard, a 9.x quest on Brother Paxton).
-- Quests 22817 / 22818 are absent from QuestV2.db2 7.3.5 as well and have no quest_template row here or in either
-- reference. No quest_template row exists for any of the 15 ids, so only dangling rows are removed; the creatures and
-- their 7.3.5 quests are not touched. The three condition rows are OR alternatives of reference conditions
-- -40004 / -40003 / -40002, whose 7.3.5 alternatives stay.
--
-- Not touched: `gameobject_queststarter` / `gameobject_questender` for quests 66507 / 66508 (gameobject family) and
-- `quest_objectives` 257476 (quest 30238 is in QuestV2.db2 7.3.5; its quest_template row is what is missing).
--
-- Rows: 10 + 7 + 4 + 2 + 1 + 3 + 1 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `quest_template_addon` WHERE `ID` IN (51486, 51813, 53500, 54706, 55142, 55146, 58146, 58147, 58214, 60125)
    AND `ID` NOT IN (SELECT `ID` FROM `quest_template`);

DELETE FROM `creature_queststarter` WHERE (`id`=951 AND `quest`=63447) OR (`id`=126332 AND `quest` IN (51813, 54706, 58214))
    OR (`id`=133362 AND `quest` IN (53500, 55146, 58147));

DELETE FROM `creature_questender` WHERE (`id`=951 AND `quest`=63447) OR (`id`=133362 AND `quest` IN (51486, 55142, 58146));

DELETE FROM `quest_mail_sender` WHERE `QuestId` IN (22817, 22818) AND `QuestId` NOT IN (SELECT `ID` FROM `quest_template`);

DELETE FROM `quest_reward_display_spell` WHERE `QuestID`=66444;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (-40004, -40003, -40002) AND `ConditionTypeOrReference`=47
    AND `ConditionValue1` IN (60125, 60126);

-- Ambassador Moorgard - On quest reward 51486 (Dark Iron Dwarf) - Start Conversation 6793 (ids 1 and 2 stay)
DELETE FROM `smart_scripts` WHERE `entryorguid`=133362 AND `source_type`=0 AND `id`=0 AND `event_type`=20 AND `event_param1`=51486;
