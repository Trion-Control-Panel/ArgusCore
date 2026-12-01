-- quest_details: 30 quests whose Emote columns hold emote delays (1000, 1500, 2000 ...) instead of emote ids.
--
-- Startup log: "Table `quest_details` has non-existing EmoteN (N) set for quest N. Skipped." (51 lines, 30 quests,
-- all in quest_details; quest_offer_reward and quest_request_items have none). The loader leaves the emote at 0.
-- The column order of the table is the same as in the reference dumps (Emote1-4, EmoteDelay1-4); the damage is in
-- the rows: they read (4, Delay1, Delay2, Delay3, 0, 0, 0, 0), i.e. the first column holds a count, the delays sit
-- in Emote2-4 and the emote ids are lost.
--
-- 1. 22 quests: the TrinityCore 4.3.4 TDB (sniffed, build 15595 and earlier) has the complete row, and its
--    EmoteDelay1-3 are exactly the three numbers that sit in our Emote2-4. That match is the proof that both
--    describe the same data, so the whole row (4 emotes, 4 delays) is restored from it. All emote ids exist in the
--    7.3.5 Emotes.db2. (The 7.3.5 reference dumps only overwrote the bad numbers with 1 and were not used.)
-- 2. 8 quests (264, 857, 862, 1106, 9496, 9534, 10177, 11538): no source has the real emotes (the 4.3.4 row is
--    empty or damaged the same way). Only the values that are not emote ids are set to 0, which is what the loader
--    already does - no behaviour change; the real emotes and delays of these quests stay unknown.
-- Rows: 30 updated.
-- Validation: quest ids from the log; emote ids checked against Emotes.db2 7.3.5.26972; dry run in a rolled-back
-- transaction.

UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 5, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 2000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 833;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 1,
    `EmoteDelay1` = 1000, `EmoteDelay2` = 2000, `EmoteDelay3` = 3000, `EmoteDelay4` = 4000 WHERE `ID` = 6182;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 6,
    `EmoteDelay1` = 1000, `EmoteDelay2` = 2000, `EmoteDelay3` = 3000, `EmoteDelay4` = 4000 WHERE `ID` = 6183;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 1,
    `EmoteDelay1` = 1000, `EmoteDelay2` = 2000, `EmoteDelay3` = 3000, `EmoteDelay4` = 4000 WHERE `ID` = 6184;
UPDATE `quest_details` SET `Emote1` = 33, `Emote2` = 1, `Emote3` = 1, `Emote4` = 25,
    `EmoteDelay1` = 1000, `EmoteDelay2` = 2000, `EmoteDelay3` = 3000, `EmoteDelay4` = 4000 WHERE `ID` = 6186;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 1,
    `EmoteDelay1` = 500, `EmoteDelay2` = 1000, `EmoteDelay3` = 1500, `EmoteDelay4` = 2000 WHERE `ID` = 7441;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 6, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9446;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9474;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 6, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9589;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 6, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9607;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9701;
UPDATE `quest_details` SET `Emote1` = 6, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9702;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 6, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9708;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9709;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9715;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9717;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 6, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9719;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9724;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 0, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 9726;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 0, `EmoteDelay2` = 1000, `EmoteDelay3` = 1000, `EmoteDelay4` = 0 WHERE `ID` = 9738;
UPDATE `quest_details` SET `Emote1` = 273, `Emote2` = 1, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 2000, `EmoteDelay2` = 0, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 12123;
UPDATE `quest_details` SET `Emote1` = 1, `Emote2` = 6, `Emote3` = 1, `Emote4` = 0,
    `EmoteDelay1` = 1000, `EmoteDelay2` = 0, `EmoteDelay3` = 0, `EmoteDelay4` = 0 WHERE `ID` = 12766;

UPDATE `quest_details` SET `Emote1` = 0 WHERE `ID` = 264 AND `Emote1` = 1024;
UPDATE `quest_details` SET `Emote3` = 0, `Emote4` = 0 WHERE `ID` = 857 AND `Emote3` = 2000 AND `Emote4` = 2000;
UPDATE `quest_details` SET `Emote2` = 0, `Emote3` = 0 WHERE `ID` = 862 AND `Emote2` = 3000 AND `Emote3` = 5000;
UPDATE `quest_details` SET `Emote2` = 0 WHERE `ID` = 1106 AND `Emote2` = 2000;
UPDATE `quest_details` SET `Emote1` = 0 WHERE `ID` = 9496 AND `Emote1` = 1024;
UPDATE `quest_details` SET `Emote3` = 0 WHERE `ID` = 9534 AND `Emote3` = 1000;
UPDATE `quest_details` SET `Emote4` = 0 WHERE `ID` = 10177 AND `Emote4` = 1000;
UPDATE `quest_details` SET `Emote3` = 0, `Emote4` = 0 WHERE `ID` = 11538 AND `Emote3` = 3000 AND `Emote4` = 3000;
