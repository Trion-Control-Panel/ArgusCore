-- quest_template_addon: profession requirement and provided item count taken from the 7.3.5 references.
--
-- Startup errors removed (75 lines):
--   "Quest N has `QuestSortID` = -N but `RequiredSkillId` does not have a corresponding value (N)." (59)
--   "Quest N has `SourceItemId` = 0 but `SourceItemIdCount` = N, useless value." (14)
--   "Quest N has `StartItem` = N but `ProvidedItemCount` = 0, set to 1 but need fix in DB." (2)
--
-- 1. 59 quests sorted under a profession (Fishing 3, Cooking 26, Inscription 10, Archaeology 20) had no RequiredSkillID.
--    AshamaneCore and DestinyCore both have the profession's skill line with RequiredSkillPoints = 1 for every one of
--    them. 33 of the quests had no quest_template_addon row at all; it is created with the column defaults and then
--    only the two skill columns are set. THIS CHANGES GAMEPLAY: these quests are no longer offered to a character that
--    does not have the profession (the client already files them under the profession).
-- 2. / 3. Both references agree on every value.
--
-- Rows: 33 inserted, 59 + 14 + 2 updated. Validated with a rolled back dry run on the test database.

-- 1. RequiredSkillID / RequiredSkillPoints of 59 profession quests (values of both references)
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES
(31281), (31302), (31311), (31332), (31333), (31334), (31335), (31336), (31337), (31467), (31470), (31471),
(31472), (31474), (31475), (31476), (31477), (31478), (31479), (31480), (31521), (31535), (31536), (31540),
(31542), (31690), (31691), (31692), (31820), (31876), (32684), (32685), (44765);

-- Cooking
UPDATE `quest_template_addon` SET `RequiredSkillID`=185, `RequiredSkillPoints`=1 WHERE `RequiredSkillID`=0 AND `ID` IN (
    31279, 31281, 31302, 31311, 31332, 31333, 31334, 31335, 31336, 31337, 31467, 31470, 31471, 31472, 31474, 31475, 31476, 31477, 31478, 31479, 31480,
    31486, 31521, 31535, 31536, 31820
);
-- Fishing
UPDATE `quest_template_addon` SET `RequiredSkillID`=356, `RequiredSkillPoints`=1 WHERE `RequiredSkillID`=0 AND `ID` IN (
    32684, 32685, 44765
);
-- Inscription
UPDATE `quest_template_addon` SET `RequiredSkillID`=773, `RequiredSkillPoints`=1 WHERE `RequiredSkillID`=0 AND `ID` IN (
    31539, 31540, 31541, 31542, 31543, 31544, 31690, 31691, 31692, 31876
);
-- Archaeology
UPDATE `quest_template_addon` SET `RequiredSkillID`=794, `RequiredSkillPoints`=1 WHERE `RequiredSkillID`=0 AND `ID` IN (
    31786, 31787, 31788, 31789, 31790, 31791, 31792, 31793, 31794, 31795, 31796, 31797, 31798, 31799, 31800, 31801, 31802, 31803, 31804, 31805
);

-- 2. ProvidedItemCount without a StartItem (both references have 0 / 0)
UPDATE `quest_template_addon` a JOIN `quest_template` q ON q.`ID`=a.`ID` SET a.`ProvidedItemCount`=0
    WHERE q.`StartItem`=0 AND a.`ProvidedItemCount`<>0 AND a.`ID` IN (
    11122, 11293, 11294, 11318, 11332, 11407, 11408, 11409, 11412, 28602, 29393, 29394, 31939, 48016
);

-- 3. StartItem without a ProvidedItemCount (both references have 1; the loader already forces 1)
UPDATE `quest_template_addon` a JOIN `quest_template` q ON q.`ID`=a.`ID` SET a.`ProvidedItemCount`=1
    WHERE q.`StartItem`<>0 AND a.`ProvidedItemCount`=0 AND a.`ID` IN (36262, 36310);
