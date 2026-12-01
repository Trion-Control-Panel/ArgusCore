-- conversation_template 13254: the allied race death knight introduction of patch 8.3.
--
-- The conversation's lines 32915 - 32919 and 32926 are not in ConversationLine.db2 7.3.5.26972 (highest id 15674), so
-- a 7.3.5 client has no text for any of them; its script credited creatures 161709 / 163027, which are not 7.3.5
-- creatures either. All rows have VerifiedBuild 0. No spell, smart script or source file starts conversation 13254.
-- The C++ class conversation_allied_race_dk_defender_of_azeroth is removed from
-- src/server/scripts/World/conversation_scripts.cpp in the same change.
-- Rows: 2 conversation_actors, 6 conversation_line_template, 1 conversation_template deleted.
-- Validated with a rolled back dry run on the test database.

DELETE FROM `conversation_actors` WHERE `ConversationId` = 13254;
DELETE FROM `conversation_line_template` WHERE `Id` IN (32915, 32916, 32917, 32918, 32919, 32926);
DELETE FROM `conversation_template` WHERE `Id` = 13254;
