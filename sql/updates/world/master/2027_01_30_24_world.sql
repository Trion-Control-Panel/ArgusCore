-- Player choice responses of Fel Secrets renumbered to the sniffed response ids.
--
-- What was wrong: the responses of choice 231 (Fel Secrets: Havoc / Vengeance) carried ids invented by this project
-- (2311, 2312). Player choices are not client data (no PlayerChoice table exists in 7.3.5.26972; wago.tools has none
-- for this build), so ids and texts can only come from sniffs.
--
-- Source and Legion evidence: 231 -> 478 (Havoc, art 1274664), 479 (Vengeance, art 1274665): AshamaneCore world dump
-- rows with VerifiedBuild 25549 (a 7.3.2 sniff); the DestinyCore dump has the same ids.
-- The texts stay as written by this project: the dumps hold them only in Russian (DestinyCore) or as a translation back
-- from it (AshamaneCore), no enUS sniff exists.
--
-- Not renumbered (the stand-in ids stay):
--  234 / 2341, 2342 (A New Direction: Kayn / Altruis): DestinyCore has 486 / 487 with matching art ids, but with
--      VerifiedBuild 0 and no second source; nothing outside the cores dates these ids.
--  245 / 2451 (Destruction) and 253 / 2531 (Frost): DestinyCore's ids (422, 401) belong to round-numbered blocks that
--      are contradicted where a sniff exists (choice 240 is 504..506 and 248 is 532..534 in the TrinityCore master dump).
--
-- Rows: 2 responses re-keyed (the reward / locale tables hold no rows for them; they are covered for safety).
-- Rolled-back dry run on the test database; not tested in game. The script constants change with this file
-- (zone_mardum.cpp).

UPDATE `playerchoice_response` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response_locale` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response_reward` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response_reward_currency` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response_reward_faction` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response_reward_item` SET `ResponseId` = 478 WHERE `ChoiceId` = 231 AND `ResponseId` = 2311;
UPDATE `playerchoice_response` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
UPDATE `playerchoice_response_locale` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
UPDATE `playerchoice_response_reward` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
UPDATE `playerchoice_response_reward_currency` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
UPDATE `playerchoice_response_reward_faction` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
UPDATE `playerchoice_response_reward_item` SET `ResponseId` = 479 WHERE `ChoiceId` = 231 AND `ResponseId` = 2312;
