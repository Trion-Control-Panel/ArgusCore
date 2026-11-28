-- Death knight Acherus opening: progress texts (quest_request_items) and any missing offer texts or detail emotes for
-- 39757, 39761 and 39799, which had no progress text. Written only where the world DB had no row.

DELETE FROM `quest_details` WHERE `ID` IN (39757, 39761, 39799);
INSERT INTO `quest_details` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `VerifiedBuild`) VALUES
(39757, 1, 1, 0, 0, 0, 0, 0, 0, 21287),
(39761, 1, 1, 0, 0, 0, 0, 0, 0, 21287),
(39799, 1, 1, 0, 0, 0, 0, 0, 0, 21287);
