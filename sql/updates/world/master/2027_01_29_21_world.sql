-- npc_text: texts that gossip menus use but that do not exist - second part, from later-build sniffs.
--
-- Startup log: "Table gossip_menu: ID N is using non-existing TextID N" (and 12181: "probability sum 0").
--
-- Source: TrinityCore master TDB (TDB_full_world_1210.26091). These rows were sniffed on builds AFTER 7.3.5
-- (VerifiedBuild 27843 - 44325), no 7.3.5-or-earlier source has them. They are imported because the text id is
-- referenced by a gossip menu that our 7.3.5 data already binds, and because every BroadcastText they point to
-- exists in the 7.3.5 hotfixes.broadcast_text (so the sentence itself is 7.3.5 client data). VerifiedBuild is
-- written as 0: the id -> BroadcastText link is not verified on 26972. Drop this file if only 7.3.5-verified
-- links are wanted; the gossip_menu rows that depend on it then keep logging the missing TextID.
--   * 19940 (menu 13816, Commander Bagran 61724): needed by the TextID correction in the gossip_menu file
--     (DestinyCore sql/test binds 13816 -> 19940; our row points at 61284, which is a BroadcastText id).
-- Rows: 16 inserted, 1 updated.
-- Validation: every BroadcastTextID exists in hotfixes.broadcast_text of the test database; the text was read
-- against the NPC that uses the menu; dry run in a rolled-back transaction.

DELETE FROM `npc_text` WHERE `ID` IN (7868, 14957, 15265, 17551, 18183, 18190, 19940, 22591, 23148, 23159, 23165, 23530, 23663, 24454, 24693, 33157);
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`,
    `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`,
    `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(7868, 1, 0, 0, 0, 0, 0, 0, 0, 10999, 0, 0, 0, 0, 0, 0, 0, 0), -- If you have not spoken to Magistrix Erona at the Sunspire, I recommend
(14957, 1, 0, 0, 0, 0, 0, 0, 0, 36372, 0, 0, 0, 0, 0, 0, 0, 0), -- Move along, bub.
(15265, 1, 0, 0, 0, 0, 0, 0, 0, 37940, 0, 0, 0, 0, 0, 0, 0, 0), -- We can't help ya 'ere, mon.
(17551, 1, 0, 0, 0, 0, 0, 0, 0, 49190, 0, 0, 0, 0, 0, 0, 0, 0), -- I got a very bad feeling about this, $n. I think the smart play now is
(18183, 1, 0, 0, 0, 0, 0, 0, 0, 52394, 0, 0, 0, 0, 0, 0, 0, 0), -- Nothing says "Hallow's End is here" more than a ride on a broomstick.
(18190, 1, 0, 0, 0, 0, 0, 0, 0, 52462, 0, 0, 0, 0, 0, 0, 0, 0), -- Powerful magic fills the air this season, $c.
(19940, 1, 1, 1, 0, 0, 0, 0, 0, 61283, 61284, 61262, 0, 0, 0, 0, 0, 0), -- We need to stop the Dark Shaman before they become a real threat to Or
(22591, 1, 0, 0, 0, 0, 0, 0, 0, 74283, 0, 0, 0, 0, 0, 0, 0, 0), -- You want Nedric Sallow, in the inn.  He's just to the right of the sta
(23148, 1, 0, 0, 0, 0, 0, 0, 0, 77392, 0, 0, 0, 0, 0, 0, 0, 0), -- De barber? Her shop be in de cliffs above the Valley of Strength.
(23159, 1, 0, 0, 0, 0, 0, 0, 0, 77418, 0, 0, 0, 0, 0, 0, 0, 0), -- Let me mark de location on your map.
(23165, 20, 80, 0, 0, 0, 0, 0, 0, 77429, 77430, 0, 0, 0, 0, 0, 0, 0), -- Find Red Canyon Mining northeast of the lake in de Valley of Honor.  S
(23530, 1, 0, 0, 0, 0, 0, 0, 0, 79703, 0, 0, 0, 0, 0, 0, 0, 0), -- Without you, I would still be in that jungle, or worse.
(23663, 1, 0, 0, 0, 0, 0, 0, 0, 80848, 0, 0, 0, 0, 0, 0, 0, 0), -- The threat on Draenor is one that impacts us all. I am glad that at le
(24454, 1, 0, 0, 0, 0, 0, 0, 0, 85544, 0, 0, 0, 0, 0, 0, 0, 0), -- <Nisha bobs her head at you, affection showing in her glowing blue eye
(24693, 1, 0, 0, 0, 0, 0, 0, 0, 86944, 0, 0, 0, 0, 0, 0, 0, 0), -- Look at my horse, isn't it magnificent? My partner over there doesn't
(33157, 1, 0, 0, 0, 0, 0, 0, 0, 138726, 0, 0, 0, 0, 0, 0, 0, 0); -- I fear this may be the end of me...

-- You ever tried on Synthebrew Goggles? They're surprisingly uncomfortab
UPDATE `npc_text` SET `Probability0` = 1, `BroadcastTextID0` = 23836 WHERE `ID` = 12181;
