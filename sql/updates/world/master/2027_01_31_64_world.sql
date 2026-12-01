-- creature_trainer: profession trainers of Dalaran (Broken Isles) and the Legion zones - 42 templates.
--
-- What was wrong: these trainer templates (entries 88000-133934) have no `creature_trainer` row, so they teach nothing.
-- Source and conversion: AshamaneCore / DestinyCore keep these NPCs in the old `npc_trainer` layout (one spell row per
-- creature, or a negative SpellID pointing at a shared list); both dumps hold identical lists for every entry below.
-- Our layout is trainer / trainer_spell / creature_trainer (ObjectMgr::LoadTrainers, LoadCreatureTrainers). No spell row
-- is imported: each creature is bound to the EXISTING trainer id (rows of the base dump, sniffed at 7.x builds) whose
-- holders in our data carry exactly the same reference list - e.g. the list of Alard Schmied 92183 is the list of the
-- 16 older blacksmithing trainers that are bound to trainer 27 here. Inscription 786 and enchanting 125 have no such
-- twin and are bound by spell overlap (0.89 / 0.85) with the TrinityCore master dump naming the same trainer id.
-- Row layout follows the existing rows for a trainer without a gossip menu: (CreatureID, TrainerID, MenuID 0, OptionID 0).
-- Evidence independent of the two cores: the profession is named by 40 templates' own sniffed subname ("Blacksmithing
-- Trainer", "Master Herbalist", ...) and for 2 by the NPC's page on warcraft.wiki.gg; the trainer ids and their spell
-- lists are our own 7.x-sniffed rows.
-- UNIT_NPC_FLAG_TRAINER (16) / UNIT_NPC_FLAG_TRAINER_PROFESSION (64) are OR-ed in where the template lacks them and both
-- references have them.
-- Left out (see the import report): mining (93189, 93691: best match trainer 91 overlaps only 0.64), archaeology 93538,
-- fishing 108825 and first aid 133xxx (reference rows are from a build after 26972 or disagree with each other),
-- portal trainers 88254 / 88255 / 96786, engineering 92194 (no list in the references).
-- Validated: every trainer id exists here with spells; every creature template exists; rolled-back dry run.

UPDATE `creature_template` SET `npcflag`=`npcflag`|16 WHERE `entry` IN (93520,93522,93527,93531,98222,98223,98224,98931,100538);
UPDATE `creature_template` SET `npcflag`=`npcflag`|64 WHERE `entry` IN (92242,92264,92265,92456,92458,92464,92931,93534,95794,95844,98721,98791,98908,98912,98948,98964,99121,99903,99954,104664,107890);
UPDATE `creature_template` SET `npcflag`=`npcflag`|80 WHERE `entry` IN (93536,98017);

DELETE FROM `creature_trainer` WHERE `MenuID`=0 AND `OptionID`=0 AND `CreatureID` IN (92183,92195,92242,92243,92264,92265,92456,92458,92464,92931,93520,93522,93523,93527,93531,93534,93536,93542,94311,95794,95844,96097,97261,98017,98222,98223,98224,98721,98791,98908,98912,98931,98948,98964,99118,99121,99903,99954,100538,104664,106655,107890);
INSERT INTO `creature_trainer` (`CreatureID`,`TrainerID`,`MenuID`,`OptionID`) VALUES
(92183,27,0,0), -- Alard Schmied <Blacksmithing Trainer>
(92195,786,0,0), -- Professor Pallin <Inscription Trainer>
(92242,27,0,0), -- Barm Stonebreaker <Blacksmithing Trainer>
(92243,27,0,0), -- Muirn Ironhorn <Blacksmithing Trainer>
(92264,27,0,0), -- Felsmith Nal'ryssa <Blacksmithing Trainer>
(92265,27,0,0), -- Urael <Nal'ryssa's Minion>
(92456,122,0,0), -- Linzy Blackbolt <Alchemy Trainer>
(92458,122,0,0), -- Deucus Valdera <Alchemy Trainer>
(92464,133,0,0), -- Kuhuine Tenderstride <Herbalism Trainer>
(92931,160,0,0), -- Mishka <SI:7>
(93520,405,0,0), -- Didi the Wrench <Goblin Engineering Trainer>
(93522,56,0,0), -- Diane Cannings <Leather Armor Expert>
(93523,56,0,0), -- Namha Moonwater <Leatherworking Trainer>
(93527,29,0,0), -- Timothy Jones <Jewelcrafting Trainer>
(93531,62,0,0), -- Enchanter Nalthanis <Enchanting Trainer>
(93534,136,0,0), -- Katherine Lee <Cooking Trainer>
(93536,136,0,0), -- Awilo Lon'gomba <Cooking Trainer>
(93542,774,0,0), -- Tanithria <Tailoring Trainer>
(94311,10,0,0), -- Lester Scaleworth <Fishing Trainer>
(95794,163,0,0), -- Kil'hala <Tailoring Trainer>
(95844,10,0,0), -- Marcia Chase <Fishing Trainer & Supplies>
(96097,10,0,0), -- Sverre <Fishing Trainer>
(97261,27,0,0), -- Alard Schmied <Blacksmithing Trainer>
(98017,125,0,0), -- Guron Twaintail <Enchanting Trainer>
(98222,133,0,0), -- Ryno Bloomfield <Master Herbalist>
(98223,133,0,0), -- Dani Earthtouch <Master Herbalist>
(98224,133,0,0), -- Lohor <Master Herbalist>
(98721,196,0,0), -- Seymour <Skinning Trainer>
(98791,196,0,0), -- Glielle <Skinning Trainer>
(98908,163,0,0), -- Ainderu Summerleaf <Tailoring Trainer>
(98912,163,0,0), -- Charles Worth <Tailoring Trainer>
(98931,56,0,0), -- Thanid Glowergold <Mail Armor Expert>
(98948,56,0,0), -- Hrul Sharphoof <Leatherworking Trainer>
(98964,56,0,0), -- Celea <Leatherworking Trainer>
(99118,27,0,0), -- Orland Schaeffer <Blacksmithing Trainer>
(99121,27,0,0), -- Alard Schmied <Blacksmithing Trainer>
(99903,133,0,0), -- Sprig Hashhoof <Herbalism Trainer>
(99954,27,0,0), -- Tognus Flintfire <Blacksmithing Trainer>
(100538,29,0,0), -- Timothy Jones <Jewelcrafting Trainer>
(104664,27,0,0), -- Traugh <Blacksmithing Trainer>
(106655,27,0,0), -- Arcanomancer Vridiel <Blacksmithing Trainer>
(107890,27,0,0); -- Clarise Gnarltree <Blacksmithing Trainer>
