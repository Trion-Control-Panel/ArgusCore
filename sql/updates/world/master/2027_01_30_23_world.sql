-- Blasted Lands: the present / past choice keyed on the 7.3.5 aura instead of a hidden quest from a later expansion,
-- and the two hidden tracker quests with ids above the client's maximum removed.
--
-- What was wrong: terrain swap 1190, phases 2801 / 3146 and Zidormi's two gossip options (menu 17269) depended on quest
-- 66560 "[Hidden Tracker] Blasted Lands Terrain Swap Condition Quest". That quest is retail data of a later expansion
-- (imported with the TrinityCore master rows; the 7.3.5 client's QuestV2 ends at 50432). Nothing in 7.3.5 data
-- rewards it: the client's 176111 "Time Travelling" has no quest effect here, so the conditions could never change
-- and Zidormi could not show the past. Quest 50804 "Rogue Orderhall: Entered Hall of Shadows for the first time" is the
-- same kind of row; no condition reads it.
--
-- What 7.3.5 used: the aura itself. Client spell 176111 "Time Travelling" (7.3.5.26972 SpellEffect: APPLY_AURA dummy,
-- infinite duration, plus UPDATE_PLAYER_PHASE; aura text "Travelling through time to the Blasted Lands before the Iron
-- Horde invasion. Speak with Zidormi again to travel back to the present."). AshamaneCore's npc_zidormi (7.3.5) casts
-- 176111 for the past and removes the aura for the present; its terrain swap 1190 condition is level 90, which our rows
-- already have as PlayerCondition 20106 (client row: MinLevel 90). Zidormi's SmartAI is unchanged: option 0 casts
-- 176111, option 1 casts the serverside 176113, which removes the aura and updates the phases (its quest-clear effect
-- finds no quest and does nothing).
--
-- Rows: 5 conditions changed, 1 SmartAI action and 2 quest_template rows removed (no other table holds these quests,
-- no character has them). Rolled-back dry run on the test database; not tested in game.

UPDATE `conditions` SET `ConditionTypeOrReference` = 1, `ConditionValue1` = 176111, `ConditionValue2` = 0, `NegativeCondition` = 1,
    `Comment` = 'TerrainSwap to 1190 if the player does not have aura 176111 (Time Travelling)'
    WHERE `SourceTypeOrReferenceId` = 25 AND `SourceGroup` = 0 AND `SourceEntry` = 1190 AND `ConditionTypeOrReference` = 47 AND `ConditionValue1` = 66560;
UPDATE `conditions` SET `ConditionTypeOrReference` = 1, `ConditionValue1` = 176111, `ConditionValue2` = 0, `NegativeCondition` = 1,
    `Comment` = 'Apply Phase 2801 if the player does not have aura 176111 (Time Travelling)'
    WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 2801 AND `SourceEntry` = 4 AND `ConditionTypeOrReference` = 47 AND `ConditionValue1` = 66560;
UPDATE `conditions` SET `ConditionTypeOrReference` = 1, `ConditionValue1` = 176111, `ConditionValue2` = 0, `NegativeCondition` = 1,
    `Comment` = 'Apply Phase 3146 if the player does not have aura 176111 (Time Travelling)'
    WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 3146 AND `SourceEntry` = 4 AND `ConditionTypeOrReference` = 47 AND `ConditionValue1` = 66560;
UPDATE `conditions` SET `ConditionTypeOrReference` = 1, `ConditionValue1` = 176111, `ConditionValue2` = 0, `NegativeCondition` = 1,
    `Comment` = 'Gossip Option 17269 - Show Option 0 if the player does not have aura 176111 (Time Travelling)'
    WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 17269 AND `SourceEntry` = 0 AND `ConditionTypeOrReference` = 47 AND `ConditionValue1` = 66560;
UPDATE `conditions` SET `ConditionTypeOrReference` = 1, `ConditionValue1` = 176111, `ConditionValue2` = 0, `NegativeCondition` = 0,
    `Comment` = 'Gossip Option 17269 - Show Option 1 if the player has aura 176111 (Time Travelling)'
    WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 17269 AND `SourceEntry` = 1 AND `ConditionTypeOrReference` = 47 AND `ConditionValue1` = 66560;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 160 AND `source_type` = 12 AND `id` = 0 AND `link` = 1 AND `action_type` = 152 AND `action_param1` = 50804;
DELETE FROM `quest_template` WHERE `ID` IN (50804, 66560);
