-- Dragon Soul: bind the instance, Morchok, Warlord Zon'ozz, Yor'sahj the Unsleeping, Hagara the Stormbinder,
-- Ultraxion and the raid teleporters. Warmaster Blackhorn, Spine of Deathwing and Madness of Deathwing are not
-- ported yet and stay unbound.

-- Instance script
UPDATE `instance_template` SET `script`='instance_dragon_soul' WHERE `map`=967;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_morchok' WHERE `entry`=55265;
UPDATE `creature_template` SET `ScriptName`='boss_warlord_zonozz' WHERE `entry`=55308;
UPDATE `creature_template` SET `ScriptName`='boss_yorsahj_the_unsleeping' WHERE `entry`=55312;
UPDATE `creature_template` SET `ScriptName`='boss_hagara_the_stormbinder' WHERE `entry`=55689;
UPDATE `creature_template` SET `ScriptName`='boss_ultraxion' WHERE `entry`=55294;

-- Morchok: Kohcrom, Resonating Crystal
UPDATE `creature_template` SET `ScriptName`='npc_morchok_kohcrom' WHERE `entry`=57773;
UPDATE `creature_template` SET `ScriptName`='npc_morchok_resonating_crystal' WHERE `entry`=55346;

-- Warlord Zon'ozz: Void of the Unmaking, Eye/Flail/Claw of Go'rath
UPDATE `creature_template` SET `ScriptName`='npc_warlord_zonozz_void_of_the_unmaking' WHERE `entry`=55334;
UPDATE `creature_template` SET `ScriptName`='npc_warlord_zonozz_tentacle' WHERE `entry` IN (55416, 55417, 55418);

-- Yor'sahj the Unsleeping: globules, Forgotten One, Mana Void
UPDATE `creature_template` SET `ScriptName`='npc_yorsahj_the_unsleeping_globule' WHERE `entry` IN (55862, 55863, 55864, 55865, 55866, 55867);
UPDATE `creature_template` SET `ScriptName`='npc_yorsahj_the_unsleeping_forgotten_one' WHERE `entry`=56265;
UPDATE `creature_template` SET `ScriptName`='npc_yorsahj_the_unsleeping_mana_void' WHERE `entry`=56231;

-- Hagara the Stormbinder: trash waves and encounter npcs
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_stormborn_myrmidon' WHERE `entry`=57817;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_stormbinder_adept' WHERE `entry`=57823;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_tornado_stalker' WHERE `entry`=57921;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_twilight_frost_evoker' WHERE `entry`=57807;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_lieutenant_shara' WHERE `entry`=57821;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_corrupted_fragment' WHERE `entry`=57819;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_icy_tomb' WHERE `entry`=55695;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_ice_lance' WHERE `entry`=56108;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_collapsing_icicle' WHERE `entry`=57867;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_ice_wave' WHERE `entry`=56104;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_frozen_binding_crystal' WHERE `entry`=56136;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_crystal_conductor' WHERE `entry`=56165;
UPDATE `creature_template` SET `ScriptName`='npc_hagara_the_stormbinder_bound_lightning_elemental' WHERE `entry`=56700;
UPDATE `gameobject_template` SET `ScriptName`='go_hagara_the_stormbinder_the_focusing_iris' WHERE `entry`=210132;

-- Teleporters and Thrall on Wyrmrest Summit
UPDATE `creature_template` SET `ScriptName`='npc_dragon_soul_teleport' WHERE `entry` IN (57287, 57288, 57289, 57377, 57378, 57379, 57443, 57882);
UPDATE `creature_template` SET `ScriptName`='npc_dragon_soul_thrall' WHERE `entry`=56667;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `ScriptName` IN (
'spell_dragon_soul_lieutenant_shara_frozen_grasp',
'spell_hagara_the_stormbinder_frostflake',
'spell_hagara_the_stormbinder_frozen_grasp',
'spell_hagara_the_stormbinder_ice_lance_target',
'spell_hagara_the_stormbinder_icicle_dmg',
'spell_hagara_the_stormbinder_icy_tomb',
'spell_hagara_the_stormbinder_icy_tomb_aoe',
'spell_hagara_the_stormbinder_icy_tomb_dummy',
'spell_hagara_the_stormbinder_lightning_conduit',
'spell_hagara_the_stormbinder_storm_pillars',
'spell_morchok_black_blood_of_the_earth',
'spell_morchok_black_blood_of_the_earth_dmg',
'spell_morchok_resonating_crystal_dmg',
'spell_morchok_stomp',
'spell_morchok_target_selected',
'spell_ultraxion_cosmetic_intro',
'spell_ultraxion_cosmetic_lightning',
'spell_ultraxion_escense_of_dreams',
'spell_ultraxion_essence_of_dreams',
'spell_ultraxion_fading_light',
'spell_ultraxion_hour_of_twilight_dmg',
'spell_ultraxion_last_defender_of_azeroth',
'spell_ultraxion_last_defender_of_azeroth_dummy',
'spell_ultraxion_time_loop',
'spell_ultraxion_twilight_burst',
'spell_ultraxion_twilight_instability',
'spell_warlord_zonozz_disrupting_shadows',
'spell_warlord_zonozz_disrupting_shadows_aura',
'spell_warlord_zonozz_void_diffusion_dmg',
'spell_yorsahj_the_unsleeping_deep_corruption',
'spell_yorsahj_the_unsleeping_deep_corruption_aoe',
'spell_yorsahj_the_unsleeping_digestive_acid_aoe',
'spell_yorsahj_the_unsleeping_digestive_acid_dmg',
'spell_yorsahj_the_unsleeping_mana_void');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(103528, 'spell_morchok_target_selected'),
(103545, 'spell_morchok_resonating_crystal_dmg'),
(103851, 'spell_morchok_black_blood_of_the_earth'),
(103785, 'spell_morchok_black_blood_of_the_earth_dmg'),
(103414, 'spell_morchok_stomp'),
(103434, 'spell_warlord_zonozz_disrupting_shadows'),
(103527, 'spell_warlord_zonozz_void_diffusion_dmg'),
(103628, 'spell_yorsahj_the_unsleeping_deep_corruption'),
(105171, 'spell_yorsahj_the_unsleeping_deep_corruption_aoe'),
(105571, 'spell_yorsahj_the_unsleeping_digestive_acid_aoe'),
(105530, 'spell_yorsahj_the_unsleeping_mana_void'),
(109317, 'spell_hagara_the_stormbinder_frozen_grasp'),
(104448, 'spell_hagara_the_stormbinder_icy_tomb_aoe'),
(104449, 'spell_hagara_the_stormbinder_icy_tomb_dummy'),
(104451, 'spell_hagara_the_stormbinder_icy_tomb'),
(105287, 'spell_hagara_the_stormbinder_ice_lance_target'),
(109557, 'spell_hagara_the_stormbinder_storm_pillars'),
(109325, 'spell_hagara_the_stormbinder_frostflake'),
(109176, 'spell_ultraxion_twilight_instability'),
(106415, 'spell_ultraxion_twilight_burst'),
(103327, 'spell_ultraxion_hour_of_twilight_dmg'),
(105925, 'spell_ultraxion_fading_light'),
(109075, 'spell_ultraxion_fading_light'),
(110327, 'spell_ultraxion_last_defender_of_azeroth_dummy'),
(109397, 'spell_ultraxion_cosmetic_lightning'),
(105592, 'spell_ultraxion_cosmetic_intro'),
(109405, 'spell_ultraxion_cosmetic_intro'),
(109406, 'spell_ultraxion_cosmetic_intro'),
(105984, 'spell_ultraxion_time_loop'),
(105900, 'spell_ultraxion_essence_of_dreams');

-- Achievements: Ping Pong Champion, Taste the Rainbow!
DELETE FROM `criteria_data` WHERE `criteria_id` IN (18494, 18495, 18496, 18497, 18498) AND `type`=11;
INSERT INTO `criteria_data` (`criteria_id`, `type`, `value1`, `value2`, `ScriptName`) VALUES
(18494, 11, 0, 0, 'achievement_ping_pong_champion'),
(18495, 11, 0, 0, 'achievement_taste_the_rainbow_BY'),
(18496, 11, 0, 0, 'achievement_taste_the_rainbow_RG'),
(18497, 11, 0, 0, 'achievement_taste_the_rainbow_BB'),
(18498, 11, 0, 0, 'achievement_taste_the_rainbow_PY');

-- Texts: Morchok
DELETE FROM `creature_text` WHERE `CreatureID` IN (55265);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55265, 0, 0, 'No mortal shall turn me from my task.', 14, 0, 100, 0, 0, 26282, 56455, 0, 'Morchok - Aggro'),
(55265, 1, 0, 'Impossible. This cannot be. The tower... must... fall...', 14, 0, 100, 0, 0, 26269, 56458, 0, 'Morchok - Death'),
(55265, 2, 0, 'The stone calls...', 14, 0, 100, 0, 0, 26274, 56462, 0, 'Morchok - Earthen Vortex'),
(55265, 2, 1, 'The ground shakes...', 14, 0, 100, 0, 0, 26275, 56463, 0, 'Morchok - Earthen Vortex'),
(55265, 2, 2, 'The rocks tremble...', 14, 0, 100, 0, 0, 26276, 56465, 0, 'Morchok - Earthen Vortex'),
(55265, 2, 3, 'The surface quakes...', 14, 0, 100, 0, 0, 26277, 56466, 0, 'Morchok - Earthen Vortex'),
(55265, 3, 0, '...and the black blood of the earth consumes you.', 14, 0, 100, 0, 0, 26278, 56467, 0, 'Morchok - Black Blood of the Earth'),
(55265, 3, 1, '...and there is no escape from the Old Gods.', 14, 0, 100, 0, 0, 26279, 56468, 0, 'Morchok - Black Blood of the Earth'),
(55265, 3, 2, '...and the rage of the true gods follows.', 14, 0, 100, 0, 0, 26280, 56469, 0, 'Morchok - Black Blood of the Earth'),
(55265, 3, 3, '...and you drown in the hate of The Master.', 14, 0, 100, 0, 0, 26281, 56470, 0, 'Morchok - Black Blood of the Earth'),
(55265, 4, 0, 'Flee, and die.', 14, 0, 100, 0, 0, 26283, 56471, 0, 'Morchok - Resonating Crystal'),
(55265, 4, 1, 'Run, and perish.', 14, 0, 100, 0, 0, 26284, 56472, 0, 'Morchok - Resonating Crystal'),
(55265, 5, 0, 'I am unstoppable.', 14, 0, 100, 0, 0, 26285, 56459, 0, 'Morchok - Slay'),
(55265, 5, 1, 'It was inevitable.', 14, 0, 100, 0, 0, 26286, 56460, 0, 'Morchok - Slay'),
(55265, 5, 2, 'Ground to dust.', 14, 0, 100, 0, 0, 26287, 56461, 0, 'Morchok - Slay'),
(55265, 6, 0, 'You thought to fight me alone? The earth splits to swallow and crush you.', 14, 0, 100, 0, 0, 26288, 56457, 0, 'Morchok - Kohcrom');

-- Texts: Warlord Zon'ozz: Shath'Yar yells and whispered translations
DELETE FROM `creature_text` WHERE `CreatureID` IN (55308);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55308, 0, 0, 'Iilth qi''uothk shn''ma yeh''glu Shath''Yar! H''IWN IILTH!', 14, 0, 100, 0, 0, 26326, 56804, 0, 'Warlord Zon''ozz - Aggro'),
(55308, 1, 0, 'Ez, Shuul''wah! Sk''woth''gl yu''gaz yoh''ghyl iilth!', 14, 0, 100, 0, 0, 26327, 56806, 0, 'Warlord Zon''ozz - Death'),
(55308, 2, 0, 'Ak''agthshi ma uhnish, ak''uq shg''cul vwahuhn! H''iwn iggksh Phquathi gag OOU KAAXTH SHUUL!', 14, 0, 100, 0, 0, 26328, 56802, 0, 'Warlord Zon''ozz - Intro'),
(55308, 3, 0, 'Sk''yahf qi''plahf PH''MAGG!', 14, 0, 100, 0, 0, 26329, 56809, 0, 'Warlord Zon''ozz - Slay'),
(55308, 4, 0, 'Awtgsshu LWHUK iilth!', 14, 0, 100, 0, 0, 26334, 56820, 0, 'Warlord Zon''ozz - Disrupting Shadows'),
(55308, 5, 0, 'Shkul an''zig qvsakf KSSH''GA, ag''THYZAK agthu!', 14, 0, 100, 0, 0, 26331, 56814, 0, 'Warlord Zon''ozz - Tantrum'),
(55308, 6, 0, 'UULL lwhuk H''IWN!', 14, 0, 100, 0, 0, 26333, 56818, 0, 'Warlord Zon''ozz - Void of the Unmaking'),
(55308, 7, 0, 'You will drown in the blood of the Old Gods! ALL OF YOU!', 42, 0, 100, 0, 0, 0, 56805, 0, 'Warlord Zon''ozz - Aggro (translation)'),
(55308, 8, 0, 'O, Deathwing! Your faithful servant has failed you!', 42, 0, 100, 0, 0, 0, 56808, 0, 'Warlord Zon''ozz - Death (translation)'),
(55308, 9, 0, 'Our numbers are endless, our power beyond reckoning! All who oppose the Destroyer will DIE A THOUSAND DEATHS!', 42, 0, 100, 0, 0, 0, 56803, 0, 'Warlord Zon''ozz - Intro (translation)'),
(55308, 10, 0, 'Your soul will know ENDLESS TORMENT!', 42, 0, 100, 0, 0, 0, 56810, 0, 'Warlord Zon''ozz - Slay (translation)'),
(55308, 11, 0, 'Corruption CONSUMES you!', 42, 0, 100, 0, 0, 0, 56821, 0, 'Warlord Zon''ozz - Disrupting Shadows (translation)'),
(55308, 12, 0, 'From its BLEAKEST DEPTHS, we RECLAIM this world!', 42, 0, 100, 0, 0, 0, 56815, 0, 'Warlord Zon''ozz - Tantrum (translation)'),
(55308, 13, 0, 'The DARKNESS devours ALL!', 42, 0, 100, 0, 0, 0, 56819, 0, 'Warlord Zon''ozz - Void of the Unmaking (translation)');

-- Texts: Yor'sahj the Unsleeping: Shath'Yar yells and whispered translations
DELETE FROM `creature_text` WHERE `CreatureID` IN (55312);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55312, 0, 0, 'Zzof Shuul''wah. Thoq fssh N''Zoth!', 14, 0, 100, 0, 0, 26335, 56756, 0, 'Yor''sahj the Unsleeping - Aggro'),
(55312, 1, 0, 'Uovssh thyzz... qwaz...', 14, 0, 100, 0, 0, 26336, 56764, 0, 'Yor''sahj the Unsleeping - Death'),
(55312, 2, 0, 'Vwyq agth sshoq''meg N''Zoth vra zz shfk qwor ga''halahs agthu. Uulg''ma, ag qam.', 14, 0, 100, 0, 0, 26337, 56754, 0, 'Yor''sahj the Unsleeping - Intro'),
(55312, 3, 0, 'Sk''tek agth nuq N''Zoth yyqzz.', 14, 0, 100, 0, 0, 26338, 56778, 0, 'Yor''sahj the Unsleeping - Slay'),
(55312, 4, 0, 'Gul''kafh an''qov N''Zoth.', 14, 0, 100, 0, 0, 26345, 56785, 0, 'Yor''sahj the Unsleeping - Call Blood of Shu''ma'),
(55312, 5, 0, 'Victory for Deathwing. For the glory of N''Zoth!', 42, 0, 100, 0, 0, 0, 56757, 0, 'Yor''sahj the Unsleeping - Aggro (translation)'),
(55312, 6, 0, 'To have waited so long... for this...', 42, 0, 100, 0, 0, 0, 56765, 0, 'Yor''sahj the Unsleeping - Death (translation)'),
(55312, 7, 0, 'Once more shall the twisted flesh-banners of N''Zoth chitter and howl above the fly-blown corpse of this world. After millennia, we have returned.', 42, 0, 100, 0, 0, 0, 56755, 0, 'Yor''sahj the Unsleeping - Intro (translation)'),
(55312, 8, 0, 'Your skulls shall adorn N''Zoth''s writhing throne.', 42, 0, 100, 0, 0, 0, 56779, 0, 'Yor''sahj the Unsleeping - Slay (translation)'),
(55312, 9, 0, 'Gaze into the heart of N''Zoth.', 42, 0, 100, 0, 0, 0, 56786, 0, 'Yor''sahj the Unsleeping - Call Blood of Shu''ma (translation)');

-- Texts: Ultraxion
DELETE FROM `creature_text` WHERE `CreatureID` IN (55294);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55294, 0, 0, 'I am the beginning of the end...the shadow which blots out the sun...the bell which tolls your doom...', 14, 0, 100, 0, 0, 26317, 55320, 0, 'Ultraxion - Intro 1'),
(55294, 1, 0, 'For this moment ALONE was I made. Look upon your death, mortals, and despair!', 14, 0, 100, 0, 0, 26318, 55323, 0, 'Ultraxion - Intro 2'),
(55294, 2, 0, 'But...but...I am...Ul...trax...ionnnnnn...', 14, 0, 100, 0, 0, 26316, 55330, 0, 'Ultraxion - Death'),
(55294, 3, 0, 'Fall before Ultraxion!', 14, 0, 100, 0, 0, 26319, 55331, 0, 'Ultraxion - Slay'),
(55294, 3, 1, 'You have no hope!', 14, 0, 100, 0, 0, 26320, 55332, 0, 'Ultraxion - Slay'),
(55294, 3, 2, 'Hahahahaha!', 14, 0, 100, 0, 0, 26321, 55333, 0, 'Ultraxion - Slay'),
(55294, 4, 0, 'Now is the hour of twilight!', 14, 0, 100, 0, 0, 26314, 55329, 0, 'Ultraxion - Hour of Twilight'),
(55294, 4, 1, 'The final shred of light fades, and with it, your pitiful mortal existence!', 14, 0, 100, 0, 0, 26323, 55334, 0, 'Ultraxion - Hour of Twilight'),
(55294, 5, 0, 'Lord Deathwing, your gift...it is too much! I am...rrrraaaaagghhh!!', 14, 0, 100, 0, 0, 26324, 55335, 0, 'Ultraxion - Unstable Monstrosity'),
(55294, 5, 1, 'Through the pain and fire my hatred burns!', 14, 0, 100, 0, 0, 26325, 55336, 0, 'Ultraxion - Unstable Monstrosity'),
(55294, 6, 0, 'I WILL DRAG YOU WITH ME INTO FLAME AND DARKNESS!', 14, 0, 100, 0, 0, 26315, 55337, 0, 'Ultraxion - Twilight Eruption');
