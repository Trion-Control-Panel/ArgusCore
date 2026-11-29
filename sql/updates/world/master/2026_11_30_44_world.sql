-- English quest texts for rows the reference 7.3.5 dumps hold in Russian: only the ones whose English text is in a
-- reference core's world update (DestinyCore 2019_01_20_04 / 2019_01_21_06). The rest stay without a text rather than get one
-- that cannot be confirmed.
DELETE FROM `quest_offer_reward` WHERE `ID` IN (42670, 42671, 42679, 42697);
INSERT INTO `quest_offer_reward` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `RewardText`, `VerifiedBuild`) VALUES
(42670, 1, 0, 0, 0, 0, 0, 0, 0, 'You have selected your first two champions. There are great things ahead of us, $n.', 23222),
(42671, 1, 0, 0, 0, 0, 0, 0, 0, 'You have selected your first two champions. There are great things ahead of us, $n.', 23222),
(42679, 273, 0, 0, 0, 0, 0, 0, 0, 'Outstanding. These new Ashtongue will give you the flexibility you need to position troops wherever you see fit.', 23222),
(42697, 6, 1, 0, 0, 0, 1000, 0, 0, 'You want me to be one of your champions?$B$B<Asha thoughtfully ponders your request a moment.>$B$BI accept, but on one condition. I want you to put me into field duty. While I am of use here on the Fel Hammer, my talents will be put to better use back on Azeroth.$B$BBeyond that, I trust that the plan is still to bring the Burning Legion to its knees?', 23222);
DELETE FROM `quest_request_items` WHERE `ID` IN (37257);
INSERT INTO `quest_request_items` (`ID`, `EmoteOnComplete`, `EmoteOnIncomplete`, `EmoteOnCompleteDelay`, `EmoteOnIncompleteDelay`, `CompletionText`, `VerifiedBuild`) VALUES
(37257, 0, 0, 0, 0, 'My people may not care much for me, but that will not stop me from caring for them.', 21384);

-- Quest 39687 has no quest_template row, so its offer, progress and detail rows only log "such quest does not exist"
-- at startup. Drop them.
DELETE FROM `quest_offer_reward` WHERE `ID` = 39687;
DELETE FROM `quest_request_items` WHERE `ID` = 39687;
DELETE FROM `quest_details` WHERE `ID` = 39687;
