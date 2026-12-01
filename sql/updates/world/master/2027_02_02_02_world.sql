-- Third batch of quest givers confirmed by the owner on wowhead.com (2026-12-01, quest pages, NPC ids read from the
-- page). All quests are dated patch 7.0.1 / 7.0.3 there.
--   40623 / 40838 / 40934 / 40986 / 41155 The Dark Riders - 100812 Revil Kost
--   40650 Champion: Zen'tabra - 98013         40661 Protect the Home Front - 101004 Elerion Bladedancer
--   40815 From Within - 101927 Altruis        40876 'Locke, Stock and Barrel - 102196 Fargo Flintlocke
--   40957 A Strong Right Hand - 107317 Emmarel Shadewarden
--   40958 Tactical Matters - 102574 Emmarel Shadewarden and 102940 Altar Keeper Biehn
--   40982 Second Sight - 100873 Allari        40996 Delegation - 101513 Lord Jorach Ravenholdt and 102594 Marin Noggenfogger
--   41110 Waiting for Revenge / 41111 Rain Death Upon Them - the four Moonfall Riding Hippogryphs 102740, 111604-111606
--   41113 The Only Way to Travel - 103092 The Great Akazamzarak      41218 Meet the High Tinker - 103614 Muffinus Chromebrew
--   41541 A Beastly Expedition - 107317 and 107973 Emmarel Shadewarden (102478 was already there)
--   41734 Taran Zhu 104984, 41735 The Monkey King 102902, 41736 Angus Ironfist 105046, 41737 Hiro 105058,
--   41738 Sylara Steelsong 105056, 41748 Ritssyn Flamescowl 104795, 41750 Calydus 101097 (the "Champion:" quests)
--   41739 Champion: Aegira - 105226 Aegira (the reference dumps name the other copy, 102855, which is only a turn-in)
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN
((100812, 40623), (100812, 40838), (100812, 40934), (100812, 40986), (100812, 41155), (98013, 40650), (101004, 40661), (101927, 40815),
 (102196, 40876), (107317, 40957), (102574, 40958), (102940, 40958), (100873, 40982), (101513, 40996), (102594, 40996),
 (102740, 41110), (111604, 41110), (111605, 41110), (111606, 41110), (102740, 41111), (111604, 41111), (111605, 41111), (111606, 41111),
 (103092, 41113), (103614, 41218), (107317, 41541), (107973, 41541), (104984, 41734), (102902, 41735), (105046, 41736), (105058, 41737),
 (105056, 41738), (105226, 41739), (104795, 41748), (101097, 41750));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(100812, 40623), (100812, 40838), (100812, 40934), (100812, 40986), (100812, 41155), (98013, 40650), (101004, 40661), (101927, 40815),
(102196, 40876), (107317, 40957), (102574, 40958), (102940, 40958), (100873, 40982), (101513, 40996), (102594, 40996),
(102740, 41110), (111604, 41110), (111605, 41110), (111606, 41110), (102740, 41111), (111604, 41111), (111605, 41111), (111606, 41111),
(103092, 41113), (103614, 41218), (107317, 41541), (107973, 41541), (104984, 41734), (102902, 41735), (105046, 41736), (105058, 41737),
(105056, 41738), (105226, 41739), (104795, 41748), (101097, 41750);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (102740, 111604, 111605, 111606);

-- 41033 / 41221 Return to Mardum (the two demon hunter versions). Wowhead: started by Matron Mother Malevolence 109295,
-- turned in to Altruis the Sufferer 95237 (41033) / Kayn Sunfury 95240 (41221). The imported class campaign had
-- written 109240 as starter and 108571 / 108572 as turn-ins by hand. The real rows are ADDED; the hand-written ones are
-- kept for now, because 109295 is not spawned anywhere yet and the campaign must stay completable (to be removed once
-- the chain has been played with the real NPCs).
DELETE FROM `creature_queststarter` WHERE `id` = 109295 AND `quest` IN (41033, 41221);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(109295, 41033), (109295, 41221);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((95237, 41033), (95240, 41221));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(95237, 41033), (95240, 41221);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 109295;
