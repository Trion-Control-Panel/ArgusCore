-- npc_text: texts that gossip menus use but that do not exist (or exist with no BroadcastText at all).
--
-- Startup log: "Table gossip_menu: ID N is using non-existing TextID N" and, for 11128,
-- "NPCText (ID: N) has a probability sum 0, no text can be selected from it, skipped." The gossip_menu row is
-- dropped, so the NPC falls back to the default greeting and loses the options of that menu.
--
-- Source: data sniffed on 7.3.5 or earlier builds only.
--   * TrinityCore 4.3.4 TDB (TDB_full_world_434.22011): its npc_text still stores the text itself next to the
--     BroadcastTextID. A row is taken only when every text slot of it is found, by BroadcastTextID and by exact text
--     comparison, in our 7.3.5 hotfixes.broadcast_text (the text is therefore unchanged in 7.3.5).
--   * AshamaneCore / DestinyCore 7.3.5 dumps and DestinyCore sql/test (VerifiedBuild 25996 - 26365): 16330, 23141,
--     28414, 28419, 30445.
--   * 2368 (menu 1964, Jangdor Swiftstrider 7854): the 4.3.4 text is "Welcome to Camp Mojache, brave $C. How may I
--     assist you this day?"; 7.3.5 has the same sentence only as BroadcastText 4957 "Welcome to Stonemaul Hold, brave
--     $c. ..." and the NPC stands in Stonemaul Hold since 4.0.3, so 4957 is used.
--   The reference cores' own rows for most of these ids are a placeholder (Probability0 = 1, BroadcastTextID0 = 4957,
--   VerifiedBuild -15211, "2018_05_01_02_world_More fixes.sql") and were NOT used.
-- Rows: 27 inserted, 1 updated (11128 exists with all slots empty).
-- Validation: every BroadcastTextID exists in hotfixes.broadcast_text of the test database; dry run in a rolled-back
-- transaction.

DELETE FROM `npc_text` WHERE `ID` IN (2368, 5935, 10278, 11907, 13578, 14638, 14932, 15442,
    15608, 15609, 15856, 16157, 16330, 16528, 16558, 16622, 16623, 16665, 16952, 16954, 16973, 18024, 18293, 23141, 28414, 28419, 30445);
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`,
    `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`,
    `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(2368, 1, 0, 0, 0, 0, 0, 0, 0, 4957, 0, 0, 0, 0, 0, 0, 0, 0), -- Welcome to Stonemaul Hold, brave $c.  How may I assist you this day?
(5935, 1, 1, 1, 0, 0, 0, 0, 0, 8484, 8485, 8486, 0, 0, 0, 0, 0, 0), -- You have truly grown more cunning, $n.
(10278, 1, 0, 0, 0, 0, 0, 0, 0, 18827, 0, 0, 0, 0, 0, 0, 0, 0), -- Our Alliance allies are assisting the Leage of Arathor in their defens
(11907, 1, 0, 0, 0, 0, 0, 0, 0, 23153, 0, 0, 0, 0, 0, 0, 0, 0), -- Oh hooray - you killed the bad troll just in time to save me from bein
(13578, 1, 0, 0, 0, 0, 0, 0, 0, 30333, 0, 0, 0, 0, 0, 0, 0, 0), -- You are not yet strong enough to do battle in the Eye of the Storm. Re
(14638, 1, 0, 0, 0, 0, 0, 0, 0, 35094, 0, 0, 0, 0, 0, 0, 0, 0), -- The logistics involved in the optimal celebration of Pilgrim's Bounty
(14932, 1, 0, 0, 0, 0, 0, 0, 0, 36298, 0, 0, 0, 0, 0, 0, 0, 0), -- Make it quick, $r.
(15442, 1, 0, 0, 0, 0, 0, 0, 0, 38798, 0, 0, 0, 0, 0, 0, 0, 0), -- The Battle for Gilneas City is underway!  You can head to the frontlin
(15608, 1, 0, 0, 0, 0, 0, 0, 0, 39418, 0, 0, 0, 0, 0, 0, 0, 0), -- You turn away the might of the Warsong Offensive? Has the chaos of bat
(15609, 1, 0, 0, 0, 0, 0, 0, 0, 39419, 0, 0, 0, 0, 0, 0, 0, 0), -- Glory to the Horde!
(15856, 1, 0, 0, 0, 0, 0, 0, 0, 40426, 0, 0, 0, 0, 0, 0, 0, 0), -- Please... help...  The Headless Horseman... must be stopped...  He has
(16157, 1, 0, 0, 0, 0, 0, 0, 0, 66076, 0, 0, 0, 0, 0, 0, 0, 0), -- What you want?
(16330, 1, 0, 0, 0, 0, 0, 0, 0, 42896, 0, 0, 0, 0, 0, 0, 0, 0), -- Is there something you need?
(16528, 1, 0, 0, 0, 0, 0, 0, 0, 44358, 0, 0, 0, 0, 0, 0, 0, 0), -- This is MY WAGON!  MINE!
(16558, 1, 1, 1, 0, 0, 0, 0, 0, 44460, 44461, 44462, 0, 0, 0, 0, 0, 0), -- Zub zub!
(16622, 1, 0, 0, 0, 0, 0, 0, 0, 44642, 0, 0, 0, 0, 0, 0, 0, 0), -- I'm sorry, I cannot train you.
(16623, 1, 0, 0, 0, 0, 0, 0, 0, 45564, 0, 0, 0, 0, 0, 0, 0, 0), -- How can I help you, $c?
(16665, 1, 0, 0, 0, 0, 0, 0, 0, 44821, 0, 0, 0, 0, 0, 0, 0, 0), -- If one such as I can be captured by that lumbering oaf, then you must
(16952, 1, 0, 0, 0, 0, 0, 0, 0, 46113, 0, 0, 0, 0, 0, 0, 0, 0), -- We must avenge our mother!  Distract the monster who slew her, free us
(16954, 1, 0, 0, 0, 0, 0, 0, 0, 46115, 0, 0, 0, 0, 0, 0, 0, 0), -- If one such as I can be captured by that lumbering oaf, then you must
(16973, 1, 0, 0, 0, 0, 0, 0, 0, 46175, 0, 0, 0, 0, 0, 0, 0, 14333), -- The trees here in the Highlands are made of stout wood. And some of th
(18024, 1, 1, 0, 0, 0, 0, 0, 0, 51724, 51725, 0, 0, 0, 0, 0, 0, 0), -- I'm here to make sure the job gets done on time.$b$bBooty Bay is still
(18293, 1, 0, 0, 0, 0, 0, 0, 0, 53066, 0, 0, 0, 0, 0, 0, 0, 0), -- Whew that was close! Deathwing just blew us out of the sky!  We're alm
(23141, 1, 0, 0, 0, 0, 0, 0, 0, 77385, 0, 0, 0, 0, 0, 0, 0, 26365), -- You be lookin' lost, mon.
(28414, 1, 0, 0, 0, 0, 0, 0, 0, 105861, 0, 0, 0, 0, 0, 0, 0, 26124), -- <Naralex sits quietly with his eyes shut.>
(28419, 1, 0, 0, 0, 0, 0, 0, 0, 105867, 0, 0, 0, 0, 0, 0, 0, 26124), -- Ya be needin' something?
(30445, 1, 0, 0, 0, 0, 0, 0, 0, 122263, 0, 0, 0, 0, 0, 0, 0, 25996); -- Welcome to The Gnarled Branch, $n.

-- What are you doing here? Do you wish to defile the ashes of this slain
UPDATE `npc_text` SET `Probability0` = 1, `BroadcastTextID0` = 22040 WHERE `ID` = 11128;
