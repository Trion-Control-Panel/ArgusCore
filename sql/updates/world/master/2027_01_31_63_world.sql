-- creature_template.npcflag: service flags of Legion NPCs (entries 88000-133934) - vendor, repair, flight master,
-- innkeeper, banker, auctioneer, stable master.
--
-- What was wrong: 499 Legion templates have no service flag here (npcflag is 0 on most Legion templates of the base
-- dump), so the client shows no vendor / repair / taxi / bind / bank / auction / stable interaction for them.
-- Source: creature_template.npcflag of AshamaneCore ADB_world_735.02 and DestinyCore DB_world_735.02; a bit is only taken
-- where BOTH carry it. Bits are OR-ed in; nothing is cleared.
-- Evidence independent of the two cores, per (template, bit) - 649 bits:
--   * 453: has confirmed vendor stock
--   * 96: own sniffed subname
--   * 83: NPC wiki page names the service
--   * 17: TrinityCore master sniffed template has the flag
--   ("vendor stock" = the template has npc_vendor rows here or gets wiki- / sniff-confirmed rows in 2027_01_31_62;
--   "subname" = the sniffed creature_template.subname, e.g. Innkeeper, Flight Master, Stable Master, Banker; the
--   TrinityCore master dump is a later-build sniff and is used only for templates that are 7.3.5 templates here.)
-- Left out for lack of such evidence: 68 (template, bit) pairs (listed in the import report).
-- A vendor bit is only set on a template that has stock (a vendor flag with an empty list is a loader error).
-- Not handled here: trainer flags (set with the trainer data), gossip, spellclick, mailbox, transmogrifier.
-- Flight masters need no row keyed by entry: the taxi node is found by position from TaxiNodes.db2; innkeepers bind at
-- the player's position. Both only work once the NPC is spawned (spawn import is separate).
-- Validated by a rolled-back dry run on the test database.

-- vendor
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (88045,88093,88136,88161,88223,88228,88253,88533,88599,88607,88610,88629,88633,88635,88779,89702,89830,90518,90638,90894);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (90972,90974,90990,91020,91024,91025,91029,91030,91031,91033,91034,91077,91190,91322,91404,91405,92069,92185,92265,92457);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (92460,92503,92749,92761,92836,93178,93521,93524,93527,93528,93532,93537,93538,93544,93551,93727,93812,93905,93908,93909);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (93911,93912,93916,93917,93971,93973,93974,93975,93976,93979,94512,94516,94801,95424,95470,95471,96098,96130,96362,96479);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (96483,96484,96812,96987,97003,97140,97332,97912,98137,98367,98723,98724,98725,98844,98864,98868,99154,99420,99670,99822);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (99863,99952,99976,100012,100500,100538,100633,100746,100842,101097,102196,102283,103169,103792,104663,104665,104666,104667,104801,104802);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (105982,106054,106056,106887,106930,107109,107139,107326,107467,107963,108468,108785,109562,109563,110034,110035,110333,110518,110530,110589);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (111746,111838,112059,112064,112312,112323,112338,112434,112440,112580,112625,112626,112868,113151,113425,113427,113514,113516,113540,113615);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (113616,113843,114527,114677,114815,115287,115373,115382,115546,115923,116443,116621,116727,116728,117433,117435,117575,117576,117618,117720);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (117722,117723,117799,117945,118217,118337,118542,118746,118750,118881,119253,119255,119256,119272,119393,119484,119485,119486,119487,119523);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (119667,120076,120266,120315,120456,120457,120458,120459,120460,120632,120906,121282,122396,123107,123108,123122,123392,123777,123778,123779);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry` IN (123780,123781,123782,123783,123785,125346,128134,128198,128199,128756,128759,129674,130911,133127,133239,133261,133411);
-- vendor (food)
UPDATE `creature_template` SET `npcflag`=`npcflag`|512 WHERE `entry` IN (90086,92936,93225,96791,96792,96793,96794,96795,96990,97857,97866,99206,99912,100437,108534,108555,108556);
-- vendor + vendor (food)
UPDATE `creature_template` SET `npcflag`=`npcflag`|640 WHERE `entry` IN (95844,96782,96784,96785,96802,96803,96804,96805,96808,96969,97077,98944,98980,99660,99672,102284,102297,102591,103131,103403);
UPDATE `creature_template` SET `npcflag`=`npcflag`|640 WHERE `entry` IN (105976,105977,107675,111770,111771,111903,111918,112007,112058,112063,112310,112630,112632,112633,112720,112865,113483,113484,113485,113486);
UPDATE `creature_template` SET `npcflag`=`npcflag`|640 WHERE `entry` IN (113487,113488,114528,114529,114530,120316);
-- vendor + vendor (reagents)
UPDATE `creature_template` SET `npcflag`=`npcflag`|2176 WHERE `entry` IN (93530,97105,103834,103839);
-- repair
UPDATE `creature_template` SET `npcflag`=`npcflag`|4096 WHERE `entry` IN (89257,89938,90866,92000,92184,92245,92932,93539,93945,94100,95791,96975,96980,97359,97360,97361,97364,97366,97858,97876);
UPDATE `creature_template` SET `npcflag`=`npcflag`|4096 WHERE `entry` IN (98109,98969,99205,99905,102193,103797,107760,108537,108560,109383,112629,112634,112881);
-- vendor + repair
UPDATE `creature_template` SET `npcflag`=`npcflag`|4224 WHERE `entry` IN (88135,88483,88569,89281,90977,90994,92839,93464,93550,93914,93915,96778,96779,96801,96976,96977,96978,96979,97007,97009);
UPDATE `creature_template` SET `npcflag`=`npcflag`|4224 WHERE `entry` IN (97011,97012,97331,97339,97362,97363,97806,97865,98548,101913,102660,103325,103693,105986,106655,107764,108506,109306,109368,110521);
UPDATE `creature_template` SET `npcflag`=`npcflag`|4224 WHERE `entry` IN (110534,111324,111627,112318,112401,112407,112631,114104,114887,115710,118123,120117,120898,123061,125246,125525,126051,127751,127920,133114);
UPDATE `creature_template` SET `npcflag`=`npcflag`|4224 WHERE `entry` IN (133332);
-- vendor + vendor (ammo) + repair
UPDATE `creature_template` SET `npcflag`=`npcflag`|4480 WHERE `entry` IN (103322);
-- vendor (food) + repair
UPDATE `creature_template` SET `npcflag`=`npcflag`|4608 WHERE `entry` IN (97869);
-- flight master
UPDATE `creature_template` SET `npcflag`=`npcflag`|8192 WHERE `entry` IN (88653,88668,88757,89831,90550,90552,90556,90560,90562,90960,91940,92560,92808,92809,93447,93465,93940,94973,95688,96565);
UPDATE `creature_template` SET `npcflag`=`npcflag`|8192 WHERE `entry` IN (97860,97868,97870,98066,98105,98108,98113,98114,98124,98161,98966,98968,98972,100459,100468,100550,100559,107457,108888,111323);
UPDATE `creature_template` SET `npcflag`=`npcflag`|8192 WHERE `entry` IN (111327,111624,111675,112866,112926,114666,114718,114837,118830,120118,120272,122509,123139,123260,124569,125407,125461,126951);
-- innkeeper
UPDATE `creature_template` SET `npcflag`=`npcflag`|65536 WHERE `entry` IN (92001,92684,93460,95889,109304,129679);
-- vendor + innkeeper
UPDATE `creature_template` SET `npcflag`=`npcflag`|65664 WHERE `entry` IN (90971,90989,115736);
-- vendor (food) + innkeeper
UPDATE `creature_template` SET `npcflag`=`npcflag`|66048 WHERE `entry` IN (89939,91457,94099,95118,97786,97852,98112,99207,103796,108554,108559,109372,109377);
-- vendor + vendor (food) + innkeeper
UPDATE `creature_template` SET `npcflag`=`npcflag`|66176 WHERE `entry` IN (98106,108504,108557,112226,112864,113515,115349,133695);
-- vendor + vendor (food) + repair + innkeeper
UPDATE `creature_template` SET `npcflag`=`npcflag`|70272 WHERE `entry` IN (91535);
-- banker
UPDATE `creature_template` SET `npcflag`=`npcflag`|131072 WHERE `entry` IN (88143,88451,88453);
-- auctioneer
UPDATE `creature_template` SET `npcflag`=`npcflag`|2097152 WHERE `entry` IN (88128,88130);
-- stable master
UPDATE `creature_template` SET `npcflag`=`npcflag`|4194304 WHERE `entry` IN (97862,97874,126160,127752);
-- vendor + stable master
UPDATE `creature_template` SET `npcflag`=`npcflag`|4194432 WHERE `entry` IN (100661);
