-- instance_encounters: 53 Legion dungeon and raid encounters that had no row.
--
-- What was wrong: DungeonEncounter.db2 7.3.5.26972 has 103 encounters on the 18 Legion instance maps; the table had 21
--   of them. ObjectMgr::LoadInstanceEncounters uses a row to mark the credit creature as a dungeon boss
--   (CREATURE_FLAG_EXTRA_DUNGEON_BOSS: no respawn inside an instance, boss immunities to charm / some effects).
-- The references do not help: AshamaneCore and DestinyCore have rows only for encounters we already have (and three
--   Nighthold rows we also have). The missing ones are derived from 7.3.5 client data instead:
--   `entry`       DungeonEncounter.db2 ID (all on the right map).
--   `creditType`  0 (kill creature) - the only type the existing Legion rows use.
--   `creditEntry` the creature_template entry whose name is the DungeonEncounter name, chosen by
--                 name + display id + spawned on the map: 25;
--                 name + the only creature of that name spawned on the map: 22;
--                 name + display id (not spawned on the map: the encounter creates it): 6.
--                 The display id is DungeonEncounter.db2 CreatureDisplayID compared with creature_template_model.
--   `lastEncounterDungeon` the lowest LFGDungeons.db2 id (type dungeon / raid, difficulty valid for the map) whose
--                 FinalEncounterID is the JournalEncounter of the same name and instance; 0 otherwise. Same convention as
--                 the existing rows (1814 -> 1174, 1839 -> 1201). No id is used twice.
-- Evidence summary: 53 encounters confirmed by client data (encounter id, name and map; 31 also by display id) and written; 29 left
--   out because no single creature can be named from data alone (council and event encounters, bosses with several
--   same-named templates): 1791 Ularogg Cragshaper, 1793 Dargrul the Underking, 1815 Tirathon Saltheril, 1854 Dragons of Nightmare, 1873 Il'gynoth, The Heart
--   of Corruption, 1876 Elerethe Renferal, 1842 Krosus, 1872 Grand Magistrix Elisande, 1848 Festerface, 1856 Fel Lord Betrug, 1957 Opera Hall, 1959 Mana
--   Devourer, 1960 Attumen the Huntsman, 1964 The Curator, 2048 Demonic Inquisition, 2050 Sisters of the Moon, 2051 Kil'jaeden, 2039 Mephistroth, 2053
--   Domatrax, 2057 Thrashbite the Scornful, 2064 Portal Keeper Hasabel, 2069 Varimathras, 2070 Antoran High Command, 2073 The Coven of Shivarra, 2074
--   Felhounds of Sargeras, 2075 The Defense of Eonar, 2082 Imonar the Soulhunter, 2088 Kin'garoth, 2092 Argus the Unmaker.
--   Those need the boss script port to say which creature (or spell) gives the credit.

DELETE FROM `instance_encounters` WHERE `entry` IN (
  1790, 1792, 1822, 1823, 1824, 1816, 1817, 1818, 1850, 1825, 1826, 1827, 1828, 1829, 1841, 1853, 1864, 1877, 1862, 1863,
  1866, 1867, 1886, 1845, 1846, 1847, 1851, 1852, 1855, 1868, 1869, 1870, 1958, 1962, 2008, 1954, 1961, 1965, 2017, 2031,
  2032, 2036, 2037, 2038, 2052, 2054, 2055, 2063, 2076, 2065, 2066, 2067, 2068);
INSERT INTO `instance_encounters` (`entry`, `creditType`, `creditEntry`, `lastEncounterDungeon`, `comment`) VALUES
(1790, 0, 91003, 0, 'Neltharion''s Lair - Rokmora'),
(1792, 0, 91005, 0, 'Neltharion''s Lair - Naraxas'),
(1822, 0, 96756, 0, 'Maw of Souls - Ymiron, the Fallen King'),
(1823, 0, 96754, 0, 'Maw of Souls - Harbaron'),
(1824, 0, 96759, 1191, 'Maw of Souls - Helya'),
(1816, 0, 95886, 0, 'Vault of the Wardens - Ash''Golm'),
(1817, 0, 95887, 0, 'Vault of the Wardens - Glazer'),
(1818, 0, 95888, 1043, 'Vault of the Wardens - Cordana Felsong'),
(1850, 0, 96015, 0, 'Vault of the Wardens - Inquisitor Tormentorum'),
(1825, 0, 98205, 0, 'The Arcway - Corstilax'),
(1826, 0, 98207, 0, 'The Arcway - Nal''tira'),
(1827, 0, 98203, 0, 'The Arcway - Ivanyr'),
(1828, 0, 98206, 0, 'The Arcway - General Xakal'),
(1829, 0, 98208, 1190, 'The Arcway - Advisor Vandros'),
(1841, 0, 100497, 0, 'The Emerald Nightmare - Ursoc'),
(1853, 0, 102672, 0, 'The Emerald Nightmare - Nythendra'),
(1864, 0, 103769, 1289, 'The Emerald Nightmare - Xavius'),
(1877, 0, 113534, 1288, 'The Emerald Nightmare - Cenarius'),
(1862, 0, 103685, 0, 'The Nighthold - Tichondrius'),
(1863, 0, 103758, 0, 'The Nighthold - Star Augur Etraeus'),
(1866, 0, 104154, 1293, 'The Nighthold - Gul''dan'),
(1867, 0, 104288, 1290, 'The Nighthold - Trilliax'),
(1886, 0, 104528, 1291, 'The Nighthold - High Botanist Tel''arn'),
(1845, 0, 101951, 0, 'Assault on Violet Hold - Shivermaw'),
(1846, 0, 101950, 0, 'Assault on Violet Hold - Mindflayer Kaahrj'),
(1847, 0, 101976, 0, 'Assault on Violet Hold - Millificent Manastorm'),
(1851, 0, 102387, 1208, 'Assault on Violet Hold - Sael''orn'),
(1852, 0, 102246, 0, 'Assault on Violet Hold - Anub''esset'),
(1855, 0, 102614, 0, 'Assault on Violet Hold - Blood-Princess Thal''ena'),
(1868, 0, 104215, 0, 'Court of Stars - Patrol Captain Gerdo'),
(1869, 0, 104217, 0, 'Court of Stars - Talixae Flamewreath'),
(1870, 0, 104218, 1318, 'Court of Stars - Advisor Melandrus'),
(1958, 0, 114263, 0, 'Trial of Valor - Odyn'),
(1962, 0, 114323, 0, 'Trial of Valor - Guarm'),
(2008, 0, 114537, 1411, 'Trial of Valor - Helya'),
(1954, 0, 113971, 0, 'Return to Karazhan - Maiden of Virtue'),
(1961, 0, 114312, 0, 'Return to Karazhan - Moroes'),
(1965, 0, 114350, 0, 'Return to Karazhan - Shade of Medivh'),
(2017, 0, 114790, 0, 'Return to Karazhan - Viz''aduum the Watcher'),
(2031, 0, 114895, 0, 'Return to Karazhan - Nightbane'),
(2032, 0, 115844, 0, 'Tomb of Sargeras - Goroth'),
(2036, 0, 116407, 0, 'Tomb of Sargeras - Harjatan'),
(2037, 0, 115767, 1494, 'Tomb of Sargeras - Mistress Sassz''ine'),
(2038, 0, 116939, 1496, 'Tomb of Sargeras - Fallen Avatar'),
(2052, 0, 118289, 0, 'Tomb of Sargeras - Maiden of Vigilance'),
(2054, 0, 120368, 1495, 'Tomb of Sargeras - The Desolate Host'),
(2055, 0, 117193, 0, 'Cathedral of Eternal Night - Agronox'),
(2063, 0, 121594, 0, 'Antorus, the Burning Throne - Aggramar'),
(2076, 0, 122450, 0, 'Antorus, the Burning Throne - Garothi Worldbreaker'),
(2065, 0, 122313, 0, 'Seat of the Triumvirate - Zuraal the Ascended'),
(2066, 0, 122316, 0, 'Seat of the Triumvirate - Saprish'),
(2067, 0, 122056, 0, 'Seat of the Triumvirate - Viceroy Nezhar'),
(2068, 0, 124729, 1535, 'Seat of the Triumvirate - L''ura');
