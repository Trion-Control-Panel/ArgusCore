-- Quest texts, priest artifact and Netherlight Temple opening: offer (quest_offer_reward), progress (quest_request_items) and detail emotes
-- (quest_details), by quest id. Written only where the world DB had no row; the offer texts of 40705 and 41019 have no English source yet.

DELETE FROM `quest_details` WHERE `ID` IN (40705, 40710, 40938, 41015, 41017, 41019);
INSERT INTO `quest_details` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `VerifiedBuild`) VALUES
(40705, 1, 0, 0, 0, 0, 0, 0, 0, 21287),
(40710, 1, 0, 0, 0, 0, 0, 0, 0, 21287),
(40938, 1, 0, 0, 0, 0, 0, 0, 0, 21287),
(41015, 1, 0, 0, 0, 0, 0, 0, 0, 21287),
(41017, 1, 0, 0, 0, 0, 0, 0, 0, 21287),
(41019, 1, 0, 0, 0, 0, 0, 0, 0, 21287);
