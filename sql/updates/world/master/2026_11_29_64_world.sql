-- Quest texts, demon hunter start: Mardum and the Vault of the Wardens (QuestLines 90 and 150): offer (quest_offer_reward), progress (quest_request_items) and detail emotes
-- (quest_details), copied by quest id. Written only where the world DB had no row.

DELETE FROM `quest_offer_reward` WHERE `ID` IN (38672, 38729, 39683, 39687, 40222, 40253, 40254, 40255, 40256);
INSERT INTO `quest_offer_reward` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `RewardText`, `VerifiedBuild`) VALUES
(38672, 0, 0, 0, 0, 0, 0, 0, 0, '< Pull the lever. >', 20994),
(38729, 0, 0, 0, 0, 0, 0, 0, 0, '<Since you''re the only one using a sargerite key, the Square portal is filled with supernatural energy.\n\nIt''s time for a triumphant return to the Black Temple, where you will help the Illidan lord throw away the invaders from Azeroth and Shattrat.', 20994),
(39683, 274, 0, 0, 0, 0, 0, 0, 0, 'Yes ... you just look ... how much strength and knowledge is in it. $B$BTake it, $n.', 20994),
(39687, 274, 0, 0, 0, 0, 0, 0, 0, 'Lord Illidan has shown us the way, but everyone must go his own way.', 20994),
(40222, 6, 0, 0, 0, 0, 0, 0, 0, 'Can you feel the power emanating from the book? I cannot wait to learn its secrets.', 20994),
(40253, 0, 0, 0, 0, 0, 0, 0, 0, 'Excellent. You have absorbed the powers of these brutes. Look how strong you have grown!', 0),
(40254, 0, 0, 0, 0, 0, 0, 0, 0, 'Yes... just look you... surging with new power and knowledge!', 0),
(40255, 0, 0, 0, 0, 0, 0, 0, 0, 'We escaped the Vault, but our work is far from over.$B$BThe Legion''s assault on this world is just beginning.$B$BIf Azeroth is to survive, we may have to work with this... Archmage Khadgar.', 0),
(40256, 0, 0, 0, 0, 0, 0, 0, 0, 'We escaped the Vault, but our work is far from over.$B$BThe Legion''s assault on this world is just beginning.$B$BIf Azeroth is to survive, we may have to work with this... Archmage Khadgar.', 0);
DELETE FROM `quest_request_items` WHERE `ID` IN (38672, 38819, 39687);
INSERT INTO `quest_request_items` (`ID`, `EmoteOnComplete`, `EmoteOnIncomplete`, `EmoteOnCompleteDelay`, `EmoteOnIncompleteDelay`, `CompletionText`, `VerifiedBuild`) VALUES
(38672, 0, 0, 0, 0, '<This lever appears to keep the door closed.>', 20994),
(38819, 1, 0, 0, 0, 'How do you rate the current situation, $n?', 21287),
(39687, 0, 0, 0, 0, 'The source of justice may recall our past.', 20994);
DELETE FROM `quest_details` WHERE `ID` IN (38672, 38689, 38690, 38723, 38728, 38729, 38766, 39515, 39516, 39663, 39682, 39683, 39684, 39685, 39686, 39687, 39688, 39689, 39690, 39694, 40051, 40222, 40373);
INSERT INTO `quest_details` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `VerifiedBuild`) VALUES
(38672, 0, 0, 0, 0, 0, 0, 0, 0, 20994),
(38689, 274, 0, 0, 0, 0, 0, 0, 0, 20994),
(38690, 1, 0, 0, 0, 0, 0, 0, 0, 20994),
(38723, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(38728, 396, 0, 0, 0, 0, 0, 0, 0, 20994),
(38729, 5, 0, 0, 0, 0, 0, 0, 0, 20994),
(38766, 1, 0, 0, 0, 0, 0, 0, 0, 20994),
(39515, 273, 0, 0, 0, 0, 0, 0, 0, 21287),
(39516, 273, 0, 0, 0, 0, 0, 0, 0, 20994),
(39663, 1, 0, 0, 0, 0, 0, 0, 0, 20994),
(39682, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39683, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39684, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39685, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39686, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39687, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39688, 6, 0, 0, 0, 0, 0, 0, 0, 21287),
(39689, 6, 0, 0, 0, 0, 0, 0, 0, 21287),
(39690, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(39694, 6, 0, 0, 0, 0, 0, 0, 0, 20994),
(40051, 1, 0, 0, 0, 0, 0, 0, 0, 20994),
(40222, 0, 0, 0, 0, 0, 0, 0, 0, 20994),
(40373, 6, 0, 0, 0, 0, 0, 0, 0, 20994);
