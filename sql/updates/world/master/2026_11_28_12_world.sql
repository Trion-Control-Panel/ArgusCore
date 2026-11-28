-- Eye of Azshara intro: Warlord Parjesh's two intro lines (spec "Intermissions and RP").
-- 101992 "Hmph. Intruders. They will not get far." when the first player lands (instance script).
-- 101991 "Guardians of the ritual, prepare yourselves! She will not be disappointed!" when a player comes near.
-- Yells heard across the zone (TextRange 2): he stands inland, away from the zone-in.
DELETE FROM `creature_text` WHERE `CreatureID` = 91784 AND `GroupID` IN (10, 11);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(91784, 10, 0, 'Hmph. Intruders. They will not get far.', 14, 0, 100, 0, 0, 0, 0, 101992, 2, 'Warlord Parjesh - intro, the first player lands'),
(91784, 11, 0, 'Guardians of the ritual, prepare yourselves! She will not be disappointed!', 14, 0, 100, 0, 0, 0, 0, 101991, 2, 'Warlord Parjesh - intro, a player comes near');
