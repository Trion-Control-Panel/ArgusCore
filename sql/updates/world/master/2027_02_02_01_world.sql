-- Second batch of quest givers confirmed by the owner on wowhead.com (2026-12-01, quest pages; this time with the NPC
-- id read from the page link). All quests are dated patch 7.0.1 / 7.0.3 there; What Horrible Presents! 6.2.2.
--   39696 Rise, Champions         - 90259 Lord Maxwell Tyrosus      40247 Asking a Favor           - 99247 + 108572 Kayn Sunfury
--   39788 The Runewood's Revenge  - 93231 Vydhar                    40249 Vengeance Will Be Ours   - 99247 Kayn Sunfury
--   40056 Our New Allies          - 92195 Professor Pallin          40403 Clandestine Operation    - 100190 Vereesa Windrunner
--   40057 The Price of Power      - 89398 Allari the Souleater      40594 Justice Rains from Above - 97407 Lasan Skyhorn
--   40059 Opposites Repel         - 97736 Baric Stormrunner         38060 Signal Boost             - second copy 92556 Tinkmaster Overspark
--   40063 Control is Key          - 97734 Zaria Shadowheart         39489 Invading Spelunkers      - also 96520 Jale Rivermane
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN
((90259, 39696), (93231, 39788), (92195, 40056), (89398, 40057), (97736, 40059), (97734, 40063), (99247, 40247), (108572, 40247),
 (99247, 40249), (100190, 40403), (97407, 40594), (92556, 38060), (96520, 39489));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(90259, 39696), (93231, 39788), (92195, 40056), (89398, 40057), (97736, 40059), (97734, 40063), (99247, 40247), (108572, 40247),
(99247, 40249), (100190, 40403), (97407, 40594), (92556, 38060), (96520, 39489);

-- 38643 A Village in Peril is also turned in to the second Mayor Heathrow (118752)
DELETE FROM `creature_questender` WHERE `id` = 118752 AND `quest` = 38643;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(118752, 38643);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (92195, 92556, 118752);

-- 38443 Journey to the Repose: Wowhead lists Archmage Khadgar 93326 as the starter. The row for the other Khadgar
-- (93337) was written by hand for the imported Azsuna content; no script refers to either entry.
DELETE FROM `creature_queststarter` WHERE `quest` = 38443 AND `id` IN (93326, 93337);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(93326, 38443);

-- 39405 Stories of Battle starts from the object Ashilvara, Verse 1 (251571, a quest giver object)
DELETE FROM `gameobject_queststarter` WHERE `id` = 251571 AND `quest` = 39405;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(251571, 39405);

-- Winter Veil daily What Horrible Presents! (39668): Almie and Pizzle, only during Winter Veil (game event 2)
DELETE FROM `game_event_creature_quest` WHERE `id` IN (96451, 96735) AND `quest` = 39668;
INSERT INTO `game_event_creature_quest` (`eventEntry`, `id`, `quest`) VALUES
(2, 96451, 39668), (2, 96735, 39668);

-- The imported Azsuna content had placed its own Khadgar 93337 at Illidari Stand as that quest's giver (guid 12202001,
-- hand-placed, VerifiedBuild 0). The real giver 93326 now stands there from the Broken Isles import (guid 40501963,
-- sniffed on 7.1, three yards away), so the stand-in is a second Khadgar on the same spot. Nothing references its guid.
DELETE FROM `creature` WHERE `guid` = 12202001 AND `id` = 93337 AND `VerifiedBuild` = 0;
