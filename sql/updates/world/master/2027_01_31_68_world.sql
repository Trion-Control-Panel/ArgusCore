-- creature_onkill_reputation: The Saberstalkers (faction 1850) reputation for killing the Blackfang saberon of Fang'rila,
-- Tanaan Jungle (patch 6.2 content that is still live in 7.3.5; creature entries 89695-92517) - 9 rows.
--
-- What was wrong: no creature above entry 88000 awards reputation on kill here; these nine are the only such rows in
-- the two 7.3.5 reference databases (AshamaneCore ADB_world_735.02 and DestinyCore DB_world_735.02, identical rows).
-- The references have NO kill-reputation rows for Broken Isles / Argus creatures, and none is added: Legion reputations
-- come from quests, world quests and tokens, not from kills.
-- Column mapping: 1:1 (same ten columns).
-- Evidence independent of the two cores: faction 1850 "The Saberstalkers" is in Faction.db2 7.3.5.26972; the faction's
-- page on warcraft.wiki.gg lists exactly these mobs - Blackfang Hunter / Prowler / Savage / Shaman at 25 reputation each
-- and the rare elites Soulslicer, Gloomtalon, Krell the Serene and The Blackfang at 500 each; all nine templates are
-- in our sniffed creature_template (build 25549). MaxStanding1 7 (exalted) is the references' value.
-- Validated by a rolled-back dry run on the test database.

DELETE FROM `creature_onkill_reputation` WHERE `creature_id` IN (92465,92495,92517,92508,89747,89695,92481,92466,89746);
INSERT INTO `creature_onkill_reputation` (`creature_id`,`RewOnKillRepFaction1`,`RewOnKillRepFaction2`,`MaxStanding1`,`IsTeamAward1`,`RewOnKillRepValue1`,
 `MaxStanding2`,`IsTeamAward2`,`RewOnKillRepValue2`,`TeamDependent`) VALUES
(92465,1850,0,7,0,500,0,0,0,0), -- The Blackfang
(92495,1850,0,7,0,500,0,0,0,0), -- Soulslicer
(92517,1850,0,7,0,500,0,0,0,0), -- Krell the Serene
(92508,1850,0,7,0,500,0,0,0,0), -- Gloomtalon
(89747,1850,0,7,0,25,0,0,0,0), -- Blackfang Hunter
(89695,1850,0,7,0,25,0,0,0,0), -- Blackfang Savage
(92481,1850,0,7,0,25,0,0,0,0), -- Blackfang Shaman
(92466,1850,0,7,0,25,0,0,0,0), -- Blackfang Prowler
(89746,1850,0,7,0,25,0,0,0,0); -- Blackfang Prowler
