-- Two Stormwind conversations of The Fallen Lion renumbered to their real ids, with the sniffed timing.
--
-- What was wrong: the leaders' council (first line 1876) and Genn's send-off (first line 1853) were conversation
-- templates with invented ids 1519001 / 1519002 and estimated line times.
--
-- Source: conversation_template 787 (FirstLineId 1876, LastLineEndTime 93750) and 782 (FirstLineId 1853,
-- LastLineEndTime 14600) and conversation_line_template 1876..1885, all sniffed in build 26822 (7.3.5), identical in the
-- AshamaneCore and DestinyCore world dumps. 782 is also the MiscValue of the client spell 197678 "Genn Greymane
-- Follow-Up Conversation" (SpellEffect, CREATE_CONVERSATION). The actor rows (our spawn guids) and the script name
-- are carried over unchanged: the dumps have no actors for them.
--
-- Not renumbered, no proof found (no template with these first lines in the three dumps): 1519003 / 1519004 (lines 2643,
-- 2650), 12207100 (5236), 14680001 (2803), 14800001..14800013 (1761..1795), 15220001..15220003 (2238..2241). Candidates
-- from the client's CREATE_CONVERSATION spells are listed in the report; they are inferences from id order only.
--
-- Rows: 2 templates and 5 actor rows re-keyed, 9 line rows retimed. Rolled-back dry run on the test database; not tested
-- in game. The script constants CONVERSATION_LEADERS_COUNCIL / CONVERSATION_GENN_SEND_OFF change with this file
-- (zone_stormwind_city.cpp).

DELETE FROM `conversation_template` WHERE `Id` IN (782, 787, 1519001, 1519002);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `LastLineEndTime`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(782, 1853, 14600, 0, '', 26822),
(787, 1876, 93750, 0, 'conversation_the_fallen_lion_council', 26822);

UPDATE `conversation_actors` SET `ConversationId` = 787 WHERE `ConversationId` = 1519001;
UPDATE `conversation_actors` SET `ConversationId` = 782 WHERE `ConversationId` = 1519002;

UPDATE `conversation_line_template` SET `VerifiedBuild` = 26822 WHERE `Id` IN (1853, 1876);
UPDATE `conversation_line_template` SET `StartTime` = 8350, `VerifiedBuild` = 26822 WHERE `Id` = 1877;
UPDATE `conversation_line_template` SET `StartTime` = 13150, `VerifiedBuild` = 26822 WHERE `Id` = 1883;
UPDATE `conversation_line_template` SET `StartTime` = 21800, `VerifiedBuild` = 26822 WHERE `Id` = 1878;
UPDATE `conversation_line_template` SET `StartTime` = 28650, `VerifiedBuild` = 26822 WHERE `Id` = 1879;
UPDATE `conversation_line_template` SET `StartTime` = 43200, `VerifiedBuild` = 26822 WHERE `Id` = 1881;
UPDATE `conversation_line_template` SET `StartTime` = 51350, `VerifiedBuild` = 26822 WHERE `Id` = 1884;
UPDATE `conversation_line_template` SET `StartTime` = 59250, `VerifiedBuild` = 26822 WHERE `Id` = 1885;
UPDATE `conversation_line_template` SET `VerifiedBuild` = 26822 WHERE `Id` = 1880;
