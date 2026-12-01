-- Quest givers confirmed by the owner on wowhead.com (looked up by hand on 2026-12-01, quest pages, "Start" / "End"
-- and "Added in patch" lines). These rows were left out of 2027_01_31_60 / _61 because the wiki did not confirm them.
-- Wowhead names the NPC; which creature entry of that name carries the row comes from the 7.3.5 reference dumps
-- (for 44140 the entry itself was read on the page). All quests: added in patch 7.0.1 / 7.0.3.
--   41217 The Future of Gnomeregan  - Nevin Twistwrench            38576 We Meet at Light's Hope - Lord Maxwell Tyrosus (two copies)
--   44140 From Within               - Kayn Sunfury (89362)         38060 Signal Boost            - Tinkmaster Overspark
--   38015 On the Brink              - Stellagosa                   39487 / 39489 / 39498         - Rivermane Shaman
--   38410 Impalement Insurance      - Commander Lorna Crowley      39381 Rock Troll in a Hard Place - Stonedark Drogbar
--   38643 A Village in Peril        - Darcy Heathrow               39578 Titanic Showdown        - Highmountain Spiritwalker
--   39149 A Village in Peril        - Theo the Huntsman            39405 Stories of Battle, turn-in - Lady Sylvanas Windrunner
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN
((42396, 41217), (89362, 44140), (90738, 38015), (91519, 38410), (92688, 38643), (94594, 39149), (106209, 38576), (106834, 38576),
 (90866, 38060), (96038, 39487), (96038, 39489), (96038, 39498), (96286, 39381), (108069, 39578));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(42396, 41217), (89362, 44140), (90738, 38015), (91519, 38410), (92688, 38643), (94594, 39149), (106209, 38576), (106834, 38576),
(90866, 38060), (96038, 39487), (96038, 39489), (96038, 39498), (96286, 39381), (108069, 39578);

DELETE FROM `creature_questender` WHERE `id` = 94228 AND `quest` = 39405;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(94228, 39405);

-- quest giver flag for the two that lack it
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (92688, 94594);

-- Winter Veil dailies of the garrison (added in patch 6.2.2): Where Are the Children? 39648, Menacing Grumplings 39649,
-- Grumpus 39651 - started by Almie (96451) and Pizzle (96735), only while Winter Veil (game event 2) is active.
DELETE FROM `game_event_creature_quest` WHERE `id` IN (96451, 96735) AND `quest` IN (39648, 39649, 39651);
INSERT INTO `game_event_creature_quest` (`eventEntry`, `id`, `quest`) VALUES
(2, 96451, 39648), (2, 96451, 39649), (2, 96451, 39651),
(2, 96735, 39648), (2, 96735, 39649), (2, 96735, 39651);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 96451;
