-- Siege of Orgrimmar, Gates of Retribution, the Underhold and Downfall: Galakras to Garrosh Hellscream and the trash of parts 2-4
-- (the wings' spawns are in 2026_12_18_01 to 2026_12_18_03)

-- ============================================================
-- Siege of Orgrimmar: Gates of Retribution NPCs (siege_of_orgrimmar_part_2.cpp)

-- Galakras faction leaders at the docks (driven by the instance script)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_jaina_proudmoore_2' WHERE `entry`=72302;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_king_varian_wrynn_2' WHERE `entry`=72311;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_lorthemar_theron_2' WHERE `entry`=72560;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_sylvanas_windrunner_2' WHERE `entry`=72561;
-- Archmage Aethas Sunreaver: the C++ script replaces its SmartAI (Fireball / Flamestrike; he stays passive as in the reference)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_aethas_sunreaver' WHERE `entry`=73909;
DELETE FROM `smart_scripts` WHERE `entryorguid`=73909 AND `source_type`=0;

-- Beach trash before Galakras: the C++ scripts replace the SmartAI of the Bonecrusher, Tidal Shaman and Elite Grunt
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_dragonmaw_bonecrusher' WHERE `entry`=72354;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_dragonmaw_tidal_shaman' WHERE `entry`=72367;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_healing_tide_totem' WHERE `entry`=73086;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_dragonmaw_elite_grunt' WHERE `entry`=72350;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_dragonmaw_flagbearer' WHERE `entry`=72351;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (72354, 72367, 72350) AND `source_type`=0;

-- Kor'kron Cannon (7 to destroy before the second Galakras intro) and the Minor Portal to the docks
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_cannon' WHERE `entry`=72358;
UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_siege_of_orgrimmar_minor_portal' WHERE `entry`=221522;

-- Vol'jin and Baine Bloodhoof before the Iron Juggernaut
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_voljin_1' WHERE `entry`=73942;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_baine_bloodhoof_1' WHERE `entry`=73941;

-- Aysa Cloudsinger's rescue of Ji Firepaw: Blind Blademaster and Overseer Komak replace their SmartAI (Komak keeps its
-- Mortal Strike, Threatening Shout and Charge in C++)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_blind_blademaster' WHERE `entry`=72131;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_aysa_cloudsinger' WHERE `entry`=72438;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_ji_firepaw' WHERE `entry`=72454;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_overseer_komak' WHERE `entry`=72455;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (72131, 72455) AND `source_type`=0;

-- Kor'kron trash in Orgrimmar: the C++ scripts replace their SmartAI
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_overlord_runthak' WHERE `entry`=72191;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_hellscream_demolisher' WHERE `entry`=72194;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_shadowmage' WHERE `entry`=72150;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_arcweaver' WHERE `entry`=71771;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_assassin' WHERE `entry`=71772;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (72191, 72194, 72150, 71771, 71772) AND `source_type`=0;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(147201, 'spell_siege_of_orgrimmar_fracture_aoe'),
(149187, 'spell_siege_of_orgrimmar_tidal_wave_aoe'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(147201, 'spell_siege_of_orgrimmar_fracture_aoe'),
(149187, 'spell_siege_of_orgrimmar_tidal_wave_aoe');

-- Aysa Cloudsinger's areatrigger near Overseer Komak (AreaTrigger 9280, map 1136)
DELETE FROM `areatrigger_scripts` WHERE `entry`=9280;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(9280, 'at_soo_aysa_cloudsinger');

-- Texts: no 7.3.5 or 5.4.8 dump has creature_text for these NPCs. The BroadcastTextIds were matched to the script's text
-- groups by dialogue order and consecutive SoundKit ids (Varian 38951-38956, Lor'themar 38163-38170, Komak 39051-39053),
-- the speaker of each line answers the previous one at the reference's timings. Vol'jin groups 2-3 and Baine groups 1-3
-- are the least certain of these. Not added (no candidate): Sylvanas group 6 (75262 is the only unused line of her block),
-- Vol'jin groups 0-1 and Baine group 0 (Iron Juggernaut start / death). Chat types (yell for the leaders) are unconfirmed.
DELETE FROM `creature_text` WHERE `CreatureID` IN (72302, 72311, 72560, 72561, 73942, 73941, 72438, 72455);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(72302, 0, 0, 'High King! I''ve brought reinforcements.', 14, 0, 100, 0, 0, 0, 75203, 0, 'Lady Jaina Proudmoore'),
(72302, 1, 0, 'I can open a portal to the docks... large enough to get a strike team through.', 14, 0, 100, 0, 0, 0, 75204, 0, 'Lady Jaina Proudmoore'),
(72302, 2, 0, 'The Dragonmaw are supporting the Warchief.', 14, 0, 100, 0, 0, 0, 75205, 0, 'Lady Jaina Proudmoore'),
(72302, 3, 0, 'We''re going to need some serious firepower.', 14, 0, 100, 0, 0, 0, 75206, 0, 'Lady Jaina Proudmoore'),
(72311, 0, 0, 'You heroes are a sight for sore eyes. Vol''jin''s rebellion wasn''t able to secure the bay. We''re taking a pounding.', 14, 0, 100, 0, 0, 0, 75221, 0, 'King Varian Wrynn'),
(72311, 1, 0, 'Do it! Once the area is clear we will make landfall. Champions, I''m counting on you.', 14, 0, 100, 0, 0, 0, 75222, 0, 'King Varian Wrynn'),
(72311, 2, 0, 'Well done! Landing parties, form up! Footmen to the front!', 14, 0, 100, 0, 0, 0, 75223, 0, 'King Varian Wrynn'),
(72311, 3, 0, 'Yes. My scouts learned all about this one."Warlord Zaela." Bring her proto-drake down and the rest of the Dragonmaw will crumble.', 14, 0, 100, 0, 0, 0, 75224, 0, 'King Varian Wrynn'),
(72311, 4, 0, 'Commandeer those towers! Turn the anti-air batteries around and blast her from the sky!', 14, 0, 100, 0, 0, 0, 75225, 0, 'King Varian Wrynn'),
(72311, 5, 0, 'Some of you should stay behind to hold the landing zone.', 14, 0, 100, 0, 0, 0, 75226, 0, 'King Varian Wrynn'),
(72560, 0, 0, 'Bladefist Bay is fortified -- by the Sunwell, we''re getting slaughtered!', 14, 0, 100, 0, 0, 0, 75241, 0, 'Lor''themar Theron'),
(72560, 1, 0, 'Heroes. Port over to the docks and take out their shore defenses. Put a stop to this bloodshed.', 14, 0, 100, 0, 0, 0, 75242, 0, 'Lor''themar Theron'),
(72560, 2, 0, 'Sylvanas! You will leave our corpses alone or I will deal with you here and now.', 14, 0, 100, 0, 0, 0, 75243, 0, 'Lor''themar Theron'),
(72560, 3, 0, '... well, I suppose that''s between you and the Alliance, isn''t it?', 14, 0, 100, 0, 0, 0, 75244, 0, 'Lor''themar Theron'),
(72560, 4, 0, 'Well done. The first brigade has made landfall.', 14, 0, 100, 0, 0, 0, 75245, 0, 'Lor''themar Theron'),
(72560, 5, 0, 'Strategy, Dark Lady. We should repurpose the shore defenses.', 14, 0, 100, 0, 0, 0, 75246, 0, 'Lor''themar Theron'),
(72560, 6, 0, 'Heroes, take the towers, turn the guns onto that proto-drake, and blast it from the sky!', 14, 0, 100, 0, 0, 0, 75247, 0, 'Lor''themar Theron'),
(72560, 7, 0, 'Some of you will need to stay behind to hold the beachhead.', 14, 0, 100, 0, 0, 0, 75248, 0, 'Lor''themar Theron'),
(72561, 0, 0, 'I can raise your dead, Regent Lord. Your rangers can fight again.', 14, 0, 100, 0, 0, 0, 75259, 0, 'Lady Sylvanas Windrunner'),
(72561, 1, 0, 'I''m sorry to see your lack of commitment... What of the human corpses?', 14, 0, 100, 0, 0, 0, 75260, 0, 'Lady Sylvanas Windrunner'),
(72561, 2, 0, 'Rise, my angels! Let your screams fill the streets of Orgrimmar with TERROR!', 14, 0, 100, 0, 0, 0, 75261, 0, 'Lady Sylvanas Windrunner'),
(72561, 3, 0, 'I see the Dragonmaw have thrown in their lot with Garrosh.', 14, 0, 100, 0, 0, 0, 75263, 0, 'Lady Sylvanas Windrunner'),
(72561, 4, 0, 'My arrows alone cannot bring that monstrosity down.', 14, 0, 100, 0, 0, 0, 75264, 0, 'Lady Sylvanas Windrunner'),
(73942, 2, 0, 'Ain''t no other way, mon. We gotta stop Garrosh here an'' now, else we be runnin'' the rest of our lives.', 14, 0, 100, 0, 0, 0, 76610, 0, 'Vol''jin'),
(73942, 3, 0, 'Dey must have taken da docks!  Ha ha!  Welcome to da'' fields of slaughter.', 14, 0, 100, 0, 0, 0, 76611, 0, 'Vol''jin'),
(73941, 1, 0, 'Our casualties are too heavy!', 14, 0, 100, 0, 0, 0, 76623, 0, 'Baine Bloodhoof'),
(73941, 2, 0, 'Perhaps our newfound reinforcements will aid us.', 14, 0, 100, 0, 0, 0, 76624, 0, 'Baine Bloodhoof'),
(73941, 3, 0, 'Perhaps there is hope after all.', 14, 0, 100, 0, 0, 0, 76625, 0, 'Baine Bloodhoof'),
(72438, 0, 0, 'Ji must be in here somewhere, I have to find him!', 12, 0, 100, 0, 0, 0, 74924, 0, 'Aysa Cloudsinger'),
(72438, 1, 0, 'Oh no, Ji! They are going to execute him!', 12, 0, 100, 0, 0, 0, 74925, 0, 'Aysa Cloudsinger'),
(72438, 2, 0, 'They have practically beaten him unconscious! I have to do something!', 12, 0, 100, 0, 0, 0, 74926, 0, 'Aysa Cloudsinger'),
(72438, 3, 0, 'Ji! No! I will kill you!', 12, 0, 100, 0, 0, 0, 74927, 0, 'Aysa Cloudsinger'),
(72438, 4, 0, 'Ji... I am sorry...', 12, 0, 100, 0, 0, 0, 74928, 0, 'Aysa Cloudsinger'),
(72438, 5, 0, 'Ji, I am so sorry, we can be together now, please, let us just go back to the turtle, please do not die.', 12, 0, 100, 0, 0, 0, 74929, 0, 'Aysa Cloudsinger'),
(72438, 6, 0, 'I am getting him out of here.', 12, 0, 100, 0, 0, 0, 74930, 0, 'Aysa Cloudsinger'),
(72455, 0, 0, 'Have anything to say for yourself, Pandaren?', 12, 0, 100, 0, 0, 0, 74921, 0, 'Overseer Komak'),
(72455, 1, 0, 'Do you see this burning candle? You have until it burns out to tell us about the Pandaren artifacts! Now start talking!', 12, 0, 100, 0, 0, 0, 74922, 0, 'Overseer Komak'),
(72455, 2, 0, 'Very well, if you won''t talk, you won''t need your head anymore.', 12, 0, 100, 0, 0, 0, 74923, 0, 'Overseer Komak');

-- ============================================================
-- Siege of Orgrimmar: Galakras (boss_galakras.cpp)

-- Galakras and Warlord Zaela (Zaela is summoned by Galakras and rides him)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_galakras' WHERE `entry`=72249;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_warlord_zaela' WHERE `entry`=72248;

-- Kor'kron Elite Snipers (static spawns), the anti-air turrets and the towers (summoned by Galakras)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_korkron_elite_sniper' WHERE `entry`=72261;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_anti_air_turret' WHERE `entry`=72408;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_tower' WHERE `entry` IN (73565, 73628);

-- Tower defenders
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_master_cannoneer_dagryn' WHERE `entry`=72356;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_lieutenant_krugruk' WHERE `entry`=72357;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_flameslinger' WHERE `entry`=72353;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_grunt_tower' WHERE `entry`=73530;

-- Adds Galakras calls in waves, their banner and totem, and the demolishers
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_high_enforcer_thranok' WHERE `entry`=72355;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_korgra_the_snake' WHERE `entry`=72456;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_bonecrusher' WHERE `entry`=72945;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_ebon_stalker' WHERE `entry`=72352;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_flagbearer' WHERE `entry`=72942;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_war_banner' WHERE `entry`=73088;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_grunt' WHERE `entry`=72941;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_proto_drake' WHERE `entry`=72943;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_dragonmaw_tidal_shaman' WHERE `entry`=72958;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_healing_tide_totem' WHERE `entry`=73094;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_galakras_korkron_demolisher' WHERE `entry`=72947;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(147068, 'spell_galakras_flames_of_galakrond'),
(147514, 'spell_galakras_anti_air_cannon'),
(148120, 'spell_galakras_tower_strength'),
(146769, 'spell_galakras_crushers_call'),
(148522, 'spell_galakras_tidal_wave'),
(147204, 'spell_galakras_shattering_roar'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(147068, 'spell_galakras_flames_of_galakrond'),
(147514, 'spell_galakras_anti_air_cannon'),
(148120, 'spell_galakras_tower_strength'),
(146769, 'spell_galakras_crushers_call'),
(148522, 'spell_galakras_tidal_wave'),
(147204, 'spell_galakras_shattering_roar');

-- Implicit targets of TARGET_UNIT_*_AREA_ENTRY / CONE_ENTRY effects (without a condition they hit every unit in range):
-- Anti-Air Cannon (147514) only stuns Galakras; Bombard (148311, both effects) and Shadow Assault (146868 / 146872) only hit players
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (147514, 148311, 146868, 146872) AND `ConditionTypeOrReference` IN (31, 32);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 147514, 0, 0, 31, 0, 3, 72249, 0, 0, 0, 0, '', 'Anti-Air Turret - Anti-Air Cannon - Galakras'),
(13, 3, 148311, 0, 0, 32, 0, 16, 0, 0, 0, 0, 0, '', 'Kor''kron Demolisher - Bombard - only players'),
(13, 1, 146868, 0, 0, 32, 0, 16, 0, 0, 0, 0, 0, '', 'Dragonmaw Ebon Stalker - Shadow Assault - only players'),
(13, 1, 146872, 0, 0, 32, 0, 16, 0, 0, 0, 0, 0, '', 'Dragonmaw Ebon Stalker - Shadow Assault - only players');

-- Warlord Zaela (female broadcast texts 75190-75202; 75192, 75199 and 75201 are not used by the script)
DELETE FROM `creature_text` WHERE `CreatureID`=72248;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(72248, 0, 0, 'Dragonmaw clan, retake the docks and push them into the sea!  In the name of Hellscream and the True Horde!', 14, 0, 100, 0, 0, 38391, 75193, 0, 'Warlord Zaela - aggro'),
(72248, 1, 0, 'Next squad, push forward!', 14, 0, 100, 0, 0, 38393, 75194, 0, 'Warlord Zaela - adds wave'),
(72248, 1, 1, 'Dragonmaw, advance!', 14, 0, 100, 0, 0, 38394, 75195, 0, 'Warlord Zaela - adds wave'),
(72248, 1, 2, 'For Hellscream!', 14, 0, 100, 0, 0, 38395, 75196, 0, 'Warlord Zaela - adds wave'),
(72248, 1, 3, 'For the True Horde!', 14, 0, 100, 0, 0, 38396, 75197, 0, 'Warlord Zaela - adds wave'),
(72248, 2, 0, 'They''ve breached the tower, bring it down!', 14, 0, 100, 0, 0, 38397, 75198, 0, 'Warlord Zaela - tower defenders dead'),
(72248, 3, 0, 'Turn the siege weapons to attack that tower, and bury them alive!', 14, 0, 100, 0, 0, 38399, 75200, 0, 'Warlord Zaela - demolisher'),
(72248, 4, 0, 'Fools! These docks are under Dragonmaw control! Your ships will burn, and you with them!', 14, 0, 100, 0, 0, 38400, 75190, 0, 'Warlord Zaela - first intro'),
(72248, 5, 0, 'Reinforcements to the docks!  Lok''tar Ogar!', 14, 0, 100, 0, 0, 38401, 75191, 0, 'Warlord Zaela - second intro'),
(72248, 6, 0, 'Ahhhhhhh!', 14, 0, 100, 0, 0, 38392, 75202, 0, 'Warlord Zaela - Galakras shot down');

-- No areatrigger_create_properties for 1259 (Flame Arrows, 146764) or 1265 (Flames of Galakrond, 146991): no source has their
-- shape/size, so at_galakras_flame_arrows and at_galakras_flames_of_galakrond stay unbound. Without 1265 the Flames of
-- Galakrond mark explodes on the marked player at full damage instead of sending a fireball.
-- No npc_spellclick_spells / creature_template_spell for the Anti-Air Turret (72408): it is fired by a click (gossip).

-- ============================================================
-- Siege of Orgrimmar: Iron Juggernaut (boss_iron_juggernaut.cpp)

-- Boss, its seated parts (vehicle 2893, filled by the script) and the summoned ground effects
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_iron_juggernaut' WHERE `entry`=71466;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_cannon' WHERE `entry` IN (71468, 71469, 71484, 71913, 71914);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_borer_drill' WHERE `entry`=71906;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_sawblade_ricochet' WHERE `entry`=71945;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_explosive_tar' WHERE `entry`=71950;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_cutter_laser' WHERE `entry`=72026;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_crawler_mine' WHERE `entry`=72050;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_iron_juggernaut_crawler_mine_dummy' WHERE `entry`=72060;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(144209, 'spell_iron_juggernaut_borer_drill'),
(144315, 'spell_iron_juggernaut_mortar_blast'),
(144554, 'spell_iron_juggernaut_mortar_barrage'),
(144458, 'spell_iron_juggernaut_scatter_laser'),
(144673, 'spell_iron_juggernaut_crawler_mine'),
(144718, 'spell_iron_juggernaut_detonation_sequence'),
(144198, 'spell_iron_juggernaut_demolisher_cannons'),
(144492, 'spell_iron_juggernaut_explosive_tar'),
(144918, 'spell_iron_juggernaut_cutter_laser_damage'),
(144498, 'spell_iron_juggernaut_explosive_tar_damage'),
(144356, 'spell_iron_juggernaut_ricochet'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(144209, 'spell_iron_juggernaut_borer_drill'),
(144315, 'spell_iron_juggernaut_mortar_blast'),
(144554, 'spell_iron_juggernaut_mortar_barrage'),
(144458, 'spell_iron_juggernaut_scatter_laser'),
(144673, 'spell_iron_juggernaut_crawler_mine'),
(144718, 'spell_iron_juggernaut_detonation_sequence'),
(144198, 'spell_iron_juggernaut_demolisher_cannons'),
(144492, 'spell_iron_juggernaut_explosive_tar'),
(144918, 'spell_iron_juggernaut_cutter_laser_damage'),
(144498, 'spell_iron_juggernaut_explosive_tar_damage'),
(144356, 'spell_iron_juggernaut_ricochet');

-- Mode shift emotes and the Crawler Mine warning (no dump has creature_text for 71466; texts from broadcast_text)
DELETE FROM `creature_text` WHERE `CreatureID`=71466;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(71466, 0, 0, '%s shifts into Siege Mode!', 41, 0, 100, 0, 0, 0, 74585, 0, 'Iron Juggernaut - Siege Mode'),
(71466, 1, 0, '%s shifts back into Assault Mode!', 41, 0, 100, 0, 0, 0, 74584, 0, 'Iron Juggernaut - Assault Mode'),
(71466, 2, 0, '|TInterface\\Icons\\Ability_Siege_Engineer_Detonate.blp:20|tA Crawler Mine has targeted you!', 42, 0, 100, 0, 0, 0, 74801, 0, 'Iron Juggernaut - Crawler Mine target');

-- Implicit targets of the TARGET_UNIT_SRC_AREA_ENTRY effects: the boss' force casts go to the right seated part
-- Mortar Blast (145407) and Mortar Barrage (144555) -> Top Cannon, Scatter Laser (144460) -> Tail Gun,
-- Ricochet (144356) effect 1 Disappear and Disappear (149502) -> the seated Sawblade
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (145407, 144555, 144460, 149502) AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=144356 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 145407, 0, 0, 31, 0, 3, 71484, 0, 0, 0, 0, '', 'Iron Juggernaut - Mortar Blast - Top Cannon'),
(13, 1, 144555, 0, 0, 31, 0, 3, 71484, 0, 0, 0, 0, '', 'Iron Juggernaut - Mortar Barrage - Top Cannon'),
(13, 1, 144460, 0, 0, 31, 0, 3, 71914, 0, 0, 0, 0, '', 'Iron Juggernaut - Scatter Laser - Tail Gun'),
(13, 2, 144356, 0, 0, 31, 0, 3, 71469, 0, 0, 0, 0, '', 'Iron Juggernaut - Ricochet - Sawblade'),
(13, 1, 149502, 0, 0, 31, 0, 3, 71469, 0, 0, 0, 0, '', 'Iron Juggernaut - Disappear - Sawblade');

-- No areatrigger_create_properties for 1110 (Borer Drill), 1065 (Ricochet) or 1097 (Cutter Laser): no dump has them, so the
-- script skips those areatrigger auras, at_iron_juggernaut_borer_drill stays unbound and the Borer Drills deal no damage.
-- No npc_spellclick_spells for the Crawler Mine (72050): the script handles the click itself (Ground Pound / Engulfed Explosion).

-- ============================================================
-- Siege of Orgrimmar: Kor'kron Dark Shamans (Earthbreaker Haromm and Wavebinder Kardris)

-- Bosses
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_earthbreaker_haromm' WHERE `entry`=71859;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_wavebinder_kardris' WHERE `entry`=71858;

-- Darkfang and Bloodclaw (summoned by the bosses): the C++ script replaces their SmartAI (Rend and Swipe)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_wolf' WHERE `entry` IN (71921, 71923);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (71921, 71923) AND `source_type`=0;

-- Foul Slime: the C++ script replaces its SmartAI (Foulness)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_foul_slime' WHERE `entry`=71825;
DELETE FROM `smart_scripts` WHERE `entryorguid`=71825 AND `source_type`=0;

-- Summoned ability npcs
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_ash_elemental' WHERE `entry`=71827;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_toxic_storm' WHERE `entry`=71801;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_toxic_tornado' WHERE `entry`=71817;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_falling_ash' WHERE `entry`=71789;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_korkron_dark_shaman_iron_tomb' WHERE `entry`=71941;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(144089, 'spell_korkron_dark_shaman_toxic_mist'),
(144070, 'spell_korkron_dark_shaman_ashen_wall'),
(143973, 'spell_korkron_dark_shaman_falling_ash'),
(143990, 'spell_korkron_dark_shaman_foul_geyser'),
(144328, 'spell_korkron_dark_shaman_iron_tomb'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(144089, 'spell_korkron_dark_shaman_toxic_mist'),
(144070, 'spell_korkron_dark_shaman_ashen_wall'),
(143973, 'spell_korkron_dark_shaman_falling_ash'),
(143990, 'spell_korkron_dark_shaman_foul_geyser'),
(144328, 'spell_korkron_dark_shaman_iron_tomb');

-- Implicit targets (TARGET_UNIT_SRC_AREA_ENTRY): Bloodlust (all three effects) buffs the shamans and their wolves only,
-- the Iron Tomb damage and knockback (effects 1 and 2) hit players only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=7 AND `SourceEntry`=144302 AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=6 AND `SourceEntry`=144334 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 7, 144302, 0, 0, 31, 0, 3, 71859, 0, 0, 0, 0, '', 'Kor''kron Dark Shamans - Bloodlust - Earthbreaker Haromm'),
(13, 7, 144302, 0, 1, 31, 0, 3, 71858, 0, 0, 0, 0, '', 'Kor''kron Dark Shamans - Bloodlust - Wavebinder Kardris'),
(13, 7, 144302, 0, 2, 31, 0, 3, 71921, 0, 0, 0, 0, '', 'Kor''kron Dark Shamans - Bloodlust - Darkfang'),
(13, 7, 144302, 0, 3, 31, 0, 3, 71923, 0, 0, 0, 0, '', 'Kor''kron Dark Shamans - Bloodlust - Bloodclaw'),
(13, 6, 144334, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Kor''kron Dark Shamans - Iron Tomb damage and knockback - players');

-- No creature_text: no 7.3.5 dump (DestinyCore, AshamaneCore) nor the SkyFire 5.4.8 data has rows for 71858/71859, so the
-- reference's intro, aggro, totem, Bloodlust, kill and death lines are not scripted.

-- ============================================================
-- Siege of Orgrimmar: General Nazgrim (boss_general_nazgrim.cpp)

-- Boss, Kor'kron waves, the Orgrimmar Faithful and the ability helpers
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_general_nazgrim' WHERE `entry`=71515;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_ironblade' WHERE `entry`=71516;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_arcweaver' WHERE `entry`=71517;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_assassin' WHERE `entry`=71518;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_warshaman' WHERE `entry`=71519;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_sniper' WHERE `entry`=71656;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_healing_tide_totem' WHERE `entry`=71610;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_aftershock' WHERE `entry`=71697;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_ravager' WHERE `entry`=71762;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_korkron_banner' WHERE `entry`=71626;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_general_nazgrim_orgrimmar_faithful' WHERE `entry`=71715;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(143494, 'spell_general_nazgrim_sundering_blow'),
(143713, 'spell_general_nazgrim_heroic_shockwave_force'),
(143593, 'spell_general_nazgrim_defensive_stance'),
(143501, 'spell_general_nazgrim_korkron_banner'),
(143433, 'spell_general_nazgrim_unstable_blink'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(143494, 'spell_general_nazgrim_sundering_blow'),
(143713, 'spell_general_nazgrim_heroic_shockwave_force'),
(143593, 'spell_general_nazgrim_defensive_stance'),
(143501, 'spell_general_nazgrim_korkron_banner'),
(143433, 'spell_general_nazgrim_unstable_blink');

-- Rage generation: the four Energize Nazgrim / Generate Rage spells target a nearby entry (TARGET_UNIT_NEARBY_ENTRY);
-- Aftershock (TARGET_UNIT_RECT_CASTER) has no faction check of its own and must hit only players
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (143590, 143597, 143876, 143877) AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=3 AND `SourceEntry`=143712 AND `ConditionTypeOrReference`=32;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 143590, 0, 0, 31, 0, 3, 71515, 0, '', 0, 'Kor''kron Banner - Energize Nazgrim - target General Nazgrim'),
(13, 1, 143597, 0, 0, 31, 0, 3, 71515, 0, '', 0, 'Defensive Stance - Generate Rage - target General Nazgrim'),
(13, 1, 143876, 0, 0, 31, 0, 3, 71515, 0, '', 0, 'Aftershock - Energize Nazgrim - target General Nazgrim'),
(13, 1, 143877, 0, 0, 31, 0, 3, 71515, 0, '', 0, 'Ravager - Energize Nazgrim - target General Nazgrim'),
(13, 3, 143712, 0, 0, 32, 0, 16, 0, 0, '', 0, 'General Nazgrim - Aftershock - only players');

-- General Nazgrim's lines (BroadcastText 74348-74350, 74505-74510, 75921-75932)
DELETE FROM `creature_text` WHERE `CreatureID`=71515;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(71515, 0, 0, 'No alliance hand has ever struck me down. Do you think you are seasoned enough?', 14, 0, 100, 0, 0, 38204, 75923, 0, 'General Nazgrim - aggro (Alliance)'),
(71515, 1, 0, 'It is an honor to finally face you in combat. Lok''tar Ogar, for Honor, and for the Horde!', 14, 0, 100, 0, 0, 38192, 75932, 0, 'General Nazgrim - aggro (Horde)'),
(71515, 2, 0, 'I die... with honor... Lok''tar Ogar...', 14, 0, 100, 0, 0, 38193, 75926, 0, 'General Nazgrim - death (Alliance)'),
(71515, 5, 0, 'Ah... you have learned much... and learned well... an honorable battle.', 14, 0, 100, 0, 0, 38196, 75928, 0, 'General Nazgrim - death (Horde)'),
(71515, 7, 0, 'Kor''kron, at my side!', 14, 0, 100, 0, 0, 38198, 74505, 0, 'General Nazgrim - Kor''kron wave'),
(71515, 7, 1, 'Warriors, on the double!', 14, 0, 100, 0, 0, 38199, 74506, 0, 'General Nazgrim - Kor''kron wave'),
(71515, 7, 2, 'Next squad, to the front!', 14, 0, 100, 0, 0, 38200, 74507, 0, 'General Nazgrim - Kor''kron wave'),
(71515, 7, 3, 'Defend the gate!', 14, 0, 100, 0, 0, 38201, 74508, 0, 'General Nazgrim - Kor''kron wave'),
(71515, 7, 4, 'Rally the forces!', 14, 0, 100, 0, 0, 38202, 74509, 0, 'General Nazgrim - Kor''kron wave'),
(71515, 8, 0, 'All Kor''kron... under my command... kill them... NOW!', 14, 0, 100, 0, 0, 38203, 74510, 0, 'General Nazgrim - all Kor''kron at 10%'),
(71515, 9, 0, 'I am Nazgrim, fist of the Warchief and General of the Horde Army. If I must die today, I will die with honor, in battle, for the horde!', 14, 0, 100, 0, 0, 38191, 75924, 0, 'General Nazgrim - intro (Alliance)'),
(71515, 11, 0, 'You may have defeated my war machine, but the gate still stands. You will not take Orgrimmar today.', 14, 0, 100, 0, 0, 38206, 75921, 3, 'General Nazgrim - Iron Juggernaut died (said from his room: map range)'),
(71515, 13, 0, 'So, it has come to this. Together, we have learned and grown over the years, and now we find ourselves face to face on the battlefield. Do not think I will go easy on you, nor do I expect any quarter. What we do now, we do for the horde, both of us.', 14, 0, 100, 0, 0, 38208, 75931, 0, 'General Nazgrim - intro (Horde)'),
(71515, 15, 0, '|TInterface\\Icons\\ability_warrior_offensivestance.blp:20|t General Nazgrim assumes a |cFFFF0000|Hspell:143589|h[Battle Stance]|h|r!', 41, 0, 100, 0, 0, 0, 74348, 0, 'General Nazgrim - Battle Stance'),
(71515, 16, 0, '|TInterface\\Icons\\ability_warrior_defensivestance.blp:20|t General Nazgrim assumes a |cFFFF0000|Hspell:143593|h[Defensive Stance]|h|r!', 41, 0, 100, 0, 0, 0, 74349, 0, 'General Nazgrim - Defensive Stance'),
(71515, 17, 0, '|TInterface\\Icons\\ability_racial_avatar.blp:20|t General Nazgrim assumes a |cFFFF0000|Hspell:143594|h[Berserker Stance]|h|r!', 41, 0, 100, 0, 0, 0, 74350, 0, 'General Nazgrim - Berserker Stance');

-- ============================================================
-- Siege of Orgrimmar: Underhold trash before Thok the Bloodthirsty (siege_of_orgrimmar_part_3.cpp)

-- Enraged Mushan Beast and Starved Yeti: their deaths start Thok's intro
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_enraged_mushan_beast' WHERE `entry`=73185;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_starved_yeti' WHERE `entry`=73184;
-- Pterrordax and Kor'kron Jailer
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_pterrordax' WHERE `entry`=73223;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_jailer' WHERE `entry`=73195;

-- The C++ scripts replace their SmartAI (same spells and timers)
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (73185, 73223, 73195) AND `source_type`=0;

-- ============================================================
-- Siege of Orgrimmar: Malkorok (boss_malkorok.cpp)

-- Boss and adds (71455 Arcing Smash and 71513 Ancient Miasma are summoned by the boss, not spawned)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_malkorok' WHERE `entry`=71454;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_malkorok_arcing_smash' WHERE `entry`=71455;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_malkorok_implosion' WHERE `entry`=71470;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_malkorok_ancient_miasma' WHERE `entry`=71513;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_malkorok_living_corruption' WHERE `entry`=71644;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(142851, 'spell_malkorok_seismic_slam'),
(142842, 'spell_malkorok_breath_of_yshaarj'),
(142986, 'spell_malkorok_imploding_energy'),
(144069, 'spell_malkorok_imploding_energy_aura'),
(149443, 'spell_malkorok_ancient_miasma_expel'),
(142861, 'spell_malkorok_ancient_miasma'),
(142862, 'spell_malkorok_ancient_barrier'),
(142913, 'spell_malkorok_displaced_energy'),
(143846, 'spell_malkorok_essence_of_yshaarj'),
(143848, 'spell_malkorok_essence_of_yshaarj_missile'),
(143857, 'spell_malkorok_essence_of_yshaarj_damage'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(142851, 'spell_malkorok_seismic_slam'),
(142842, 'spell_malkorok_breath_of_yshaarj'),
(142986, 'spell_malkorok_imploding_energy'),
(144069, 'spell_malkorok_imploding_energy_aura'),
(149443, 'spell_malkorok_ancient_miasma_expel'),
(142861, 'spell_malkorok_ancient_miasma'),
(142862, 'spell_malkorok_ancient_barrier'),
(142913, 'spell_malkorok_displaced_energy'),
(143846, 'spell_malkorok_essence_of_yshaarj'),
(143848, 'spell_malkorok_essence_of_yshaarj_missile'),
(143857, 'spell_malkorok_essence_of_yshaarj_damage');

-- Implicit targets of the entry-targeted spells (targets as used by the reference scripts)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (142842, 149443, 143983) AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 142842, 0, 0, 31, 0, 3, 71455, 0, 0, 0, 0, '', 'Malkorok - Breath of Y''Shaarj - target Arcing Smash'),
(13, 1, 149443, 0, 0, 31, 0, 3, 71513, 0, 0, 0, 0, '', 'Malkorok - Ancient Miasma - target Ancient Miasma'),
(13, 1, 143983, 0, 0, 31, 0, 3, 71454, 0, 0, 0, 0, '', 'Ancient Miasma - Ancient Miasma - target Malkorok');

-- Arcing Smash jump (TARGET_DEST_DB) to the centre of the room: the reference script's centre, which matches Malkorok's
-- 5.4.8 spawn point (1914.18, -4951.17, -198.894); not confirmed by any 7.3.5 source
DELETE FROM `spell_target_position` WHERE `ID`=142898 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(142898, 0, 0, 1136, 1914.38, -4950.57, -198.96, 3.77, 0);

-- Area triggers 1048 (Essence of Y'Shaarj, 143850) and 1051 (Languish, 142989) need areatrigger_create_properties rows that
-- no 7.3.5 dump provides; the script skips both spells until they exist. Once they do, bind at_malkorok_essence_of_yshaarj
-- to area trigger 1048 in its ScriptName.

-- ============================================================
-- Siege of Orgrimmar: Spoils of Pandaria

-- Encounter controller, Lift Hook and Unstable Spark
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_secured_stockpile_of_pandaren_spoils' WHERE `entry`=71889;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_lift_hook' WHERE `entry`=72972;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_unstable_spark' WHERE `entry`=73104;

-- Mogu crates
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_animated_stone_mogu' WHERE `entry`=71380;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_burial_urn' WHERE `entry`=71382;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_spark_of_life' WHERE `entry`=71433;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_quilen_guardian' WHERE `entry`=71378;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_quilen_guardians' WHERE `entry`=72223;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_mogu_shadow_ritualist' WHERE `entry`=71393;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_modified_anima_golem' WHERE `entry`=71395;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_massive_mogu' WHERE `entry` IN (73723, 73724, 73725, 71408);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_stone_statue' WHERE `entry`=72535;

-- Mantid crates
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_srithik_bombardier' WHERE `entry`=71385;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_amber_encased_kunchong' WHERE `entry`=71388;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_korthik_warcaller' WHERE `entry`=71383;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_zarthik_amber_priest' WHERE `entry`=71397;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_setthik_wind_wielder' WHERE `entry`=71405;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_mantid_commander' WHERE `entry` IN (73948, 73949, 73951, 71409);

-- Pandaren relics
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_ancient_brewmaster_spirit' WHERE `entry`=71427;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_wise_mistweaver_spirit' WHERE `entry`=71428;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_spoils_of_pandaria_nameless_windwalker_spirit' WHERE `entry`=71430;

-- Stockpile console and the four Defense System Override levers
UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_spoils_of_pandaria_stockpile' WHERE `entry`=220823;
UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_spoils_of_pandaria_lever' WHERE `entry` IN (221771, 221772, 221773, 221774);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(144229, 'spell_spoils_of_pandaria_breaking'),
(145685, 'spell_spoils_of_pandaria_unstable_defense_systems'),
(146824, 'spell_spoils_of_pandaria_unstable_spark'),
(144922, 'spell_spoils_of_pandaria_harden_flesh'),
(142934, 'spell_spoils_of_pandaria_torment'),
(145489, 'spell_spoils_of_pandaria_return_to_stone'),
(142694, 'spell_spoils_of_pandaria_spark_of_life_periodic'),
(142695, 'spell_spoils_of_pandaria_spark_of_life_missile'),
(142942, 'spell_spoils_of_pandaria_torment_dummy'),
(142983, 'spell_spoils_of_pandaria_torment_damage'),
(145461, 'spell_spoils_of_pandaria_mogu_rune_of_power'),
(142947, 'spell_spoils_of_pandaria_crimson_reconstitution'),
(145288, 'spell_spoils_of_pandaria_matter_scramble'),
(145369, 'spell_spoils_of_pandaria_matter_scramble_location'),
(148515, 'spell_spoils_of_pandaria_shadow_volley'),
(148518, 'spell_spoils_of_pandaria_molten_fist'),
(148582, 'spell_spoils_of_pandaria_jade_tempest'),
(148513, 'spell_spoils_of_pandaria_fracture'),
(145514, 'spell_spoils_of_pandaria_return_to_stone_damage'),
(145998, 'spell_spoils_of_pandaria_strength_of_the_stone'),
(142539, 'spell_spoils_of_pandaria_mantid_swarm'),
(145786, 'spell_spoils_of_pandaria_residue'),
(145812, 'spell_spoils_of_pandaria_rage_of_the_empress'),
(145996, 'spell_spoils_of_pandaria_set_to_blow'),
(145987, 'spell_spoils_of_pandaria_set_to_blow_override'),
(146364, 'spell_spoils_of_pandaria_throw_bomb'),
(145712, 'spell_spoils_of_pandaria_gusting_bomb'),
(145715, 'spell_spoils_of_pandaria_gusting_bomb_periodic'),
(148762, 'spell_spoils_of_pandaria_pheromone_cloud'),
(146222, 'spell_spoils_of_pandaria_breath_of_fire'),
(146189, 'spell_spoils_of_pandaria_eminence'),
(146068, 'spell_spoils_of_pandaria_blade_of_the_hundred_steps'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(144229, 'spell_spoils_of_pandaria_breaking'),
(145685, 'spell_spoils_of_pandaria_unstable_defense_systems'),
(146824, 'spell_spoils_of_pandaria_unstable_spark'),
(144922, 'spell_spoils_of_pandaria_harden_flesh'),
(142934, 'spell_spoils_of_pandaria_torment'),
(145489, 'spell_spoils_of_pandaria_return_to_stone'),
(142694, 'spell_spoils_of_pandaria_spark_of_life_periodic'),
(142695, 'spell_spoils_of_pandaria_spark_of_life_missile'),
(142942, 'spell_spoils_of_pandaria_torment_dummy'),
(142983, 'spell_spoils_of_pandaria_torment_damage'),
(145461, 'spell_spoils_of_pandaria_mogu_rune_of_power'),
(142947, 'spell_spoils_of_pandaria_crimson_reconstitution'),
(145288, 'spell_spoils_of_pandaria_matter_scramble'),
(145369, 'spell_spoils_of_pandaria_matter_scramble_location'),
(148515, 'spell_spoils_of_pandaria_shadow_volley'),
(148518, 'spell_spoils_of_pandaria_molten_fist'),
(148582, 'spell_spoils_of_pandaria_jade_tempest'),
(148513, 'spell_spoils_of_pandaria_fracture'),
(145514, 'spell_spoils_of_pandaria_return_to_stone_damage'),
(145998, 'spell_spoils_of_pandaria_strength_of_the_stone'),
(142539, 'spell_spoils_of_pandaria_mantid_swarm'),
(145786, 'spell_spoils_of_pandaria_residue'),
(145812, 'spell_spoils_of_pandaria_rage_of_the_empress'),
(145996, 'spell_spoils_of_pandaria_set_to_blow'),
(145987, 'spell_spoils_of_pandaria_set_to_blow_override'),
(146364, 'spell_spoils_of_pandaria_throw_bomb'),
(145712, 'spell_spoils_of_pandaria_gusting_bomb'),
(145715, 'spell_spoils_of_pandaria_gusting_bomb_periodic'),
(148762, 'spell_spoils_of_pandaria_pheromone_cloud'),
(146222, 'spell_spoils_of_pandaria_breath_of_fire'),
(146189, 'spell_spoils_of_pandaria_eminence'),
(146068, 'spell_spoils_of_pandaria_blade_of_the_hundred_steps');

-- Implicit targets: these area spells select by entry (TARGET_UNIT_*_AREA_ENTRY / CONE_ENTRY) and would otherwise also hit
-- the crate mobs and the stockpile itself
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (145864, 145993, 145706, 145523) AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 145864, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Spoils of Pandaria - GB-11010 - players'),
(13, 1, 145993, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Spoils of Pandaria - Set to Blow damage - players'),
(13, 1, 145706, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Sri''thik Bombardier - Throw Explosives damage - players'),
(13, 3, 145523, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Stone Statue - Animated Strike - players');

-- Secured Stockpile of Pandaren Spoils (announcer). The group order follows the script; which line is said when
-- (intro, lever and completion sequences) is inferred from the text, no sniff confirms it.
DELETE FROM `creature_text` WHERE `CreatureID`=71889;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(71889, 0, 0, 'Hey, we recording?  Yeah?  Okay.  Goblin-Titan control module starting up, please stand back.', 14, 0, 100, 0, 0, 38479, 75750, 0, 'Spoils of Pandaria - intro 1'),
(71889, 1, 0, 'Checking out the datas, hold on a second will ya.', 14, 0, 100, 0, 0, 38480, 75751, 0, 'Spoils of Pandaria - intro 2'),
(71889, 2, 0, 'Oh, now you did it, that was really really really not the correct input code.', 14, 0, 100, 0, 0, 38481, 75752, 0, 'Spoils of Pandaria - intro 3'),
(71889, 3, 0, 'Activating GB-11010 "Armageddon"-class defense systems. Hey, does anybody know if we''re zoned for this?', 14, 0, 100, 0, 0, 38482, 75754, 0, 'Spoils of Pandaria - aggro'),
(71889, 4, 0, 'Initiating system reset. Module 1 at 50%. Hey, system reset requires two modules to complete.', 14, 0, 100, 0, 0, 38473, 75756, 0, 'Spoils of Pandaria - first lever of phase 1'),
(71889, 5, 0, 'Module 1''s all prepared for system reset.', 14, 0, 100, 0, 0, 38474, 75757, 0, 'Spoils of Pandaria - phase 1 done'),
(71889, 6, 0, 'Initiating system reset. Module 2 at 50%. Hey, system reset requires two modules to complete.', 14, 0, 100, 0, 0, 38475, 75758, 0, 'Spoils of Pandaria - first lever of phase 2'),
(71889, 7, 0, 'Module 2''s all prepared for system reset.', 14, 0, 100, 0, 0, 38476, 75759, 0, 'Spoils of Pandaria - phase 2 done'),
(71889, 8, 0, 'System resetting. Don''t turn the power off, or the whole thing will probably explode.', 14, 0, 100, 0, 0, 38477, 75760, 0, 'Spoils of Pandaria - complete 1'),
(71889, 9, 0, 'Security system deactivated.  Welcome back Siegecrafter Blackfuse.', 14, 0, 100, 0, 0, 38478, 75761, 0, 'Spoils of Pandaria - complete 2'),
(71889, 10, 0, 'Goblin-like typing detected, unlocking cache of riches and treasures.', 14, 0, 100, 0, 0, 38483, 75755, 0, 'Spoils of Pandaria - complete 3'),
(71889, 11, 0, 'Have a great day and don''t let the door hit you on the way out.', 14, 0, 100, 0, 0, 38472, 75763, 0, 'Spoils of Pandaria - complete 4'),
(71889, 12, 0, '"Armageddon"-class defense systems fully on-line. Here comes the explosions!', 14, 0, 100, 0, 0, 38484, 75766, 0, 'Spoils of Pandaria - out of time'),
(71889, 13, 0, 'System''s shutting down.  HEY DOES ANYONE KNOW IF ITS SUPPOSED TO BE DOING THIS?', 14, 0, 100, 0, 0, 38485, 75765, 0, 'Spoils of Pandaria - wipe');

-- No smart_scripts rows exist for any of these entries in the 7.3.5 dumps.
-- Gossip menu 15814 (the stockpile console, gameobject 220823 Data19) is in no dump: the script starts the event when the
-- console is used and shows the menu instead once rows for it exist.
-- Area triggers 1295 (145687), 1225 (146255), 1222 (146180), 1228 (146365), 1204 (145286), 1314 (145285), 1201 (145714),
-- 1158 (145460) and 1163 (145270) need areatrigger_create_properties rows (AreaTriggerId and shape) that no 7.3.5 dump
-- provides. Once they exist, bind at_spoils_of_pandaria_unstable_defense_systems, _path_of_blossoms, _gusting_crane_kick,
-- _set_to_blow, _windstorm, _encapsulated_pheromones, _gusting_bomb, _mogu_rune_of_power and _crimson_reconstitution.

-- ============================================================
-- Siege of Orgrimmar: Thok the Bloodthirsty (boss_thok_the_bloodthirsty.cpp)

-- Thok carries his Shock Collar and two foot collars as vehicle passengers, and the prisoner he eats rides seat 6.
-- No 7.3.5 dump gives him a VehicleId; 2896 is the 5.4.8 value and exists in the 7.3.5 Vehicle.db2.
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_thok_the_bloodthirsty', `VehicleId`=2896 WHERE `entry`=71529;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_tesla_coil' WHERE `entry`=73198;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_collar' WHERE `entry` IN (71645, 73200);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_captive' WHERE `entry` IN (71744, 71753, 71764);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_captive_cave_bat' WHERE `entry`=73522;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_starved_yeti' WHERE `entry`=73526;
-- Prisoners: the C++ script replaces Akolik's SmartAI (Akolik's Incantation on a 12-15 s timer)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_thok_the_bloodthirsty_prisoner' WHERE `entry` IN (71742, 71749, 71763);
DELETE FROM `smart_scripts` WHERE `entryorguid`=71742 AND `source_type`=0;

-- Prisons (opened by the Skeleton Key during the encounter)
UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_thok_the_bloodthirsty_prison' WHERE `entry` IN (222046, 222047, 223005, 223006, 222010, 222011);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(143343, 'spell_thok_the_bloodthirsty_deafening_screech'),
(143452, 'spell_thok_the_bloodthirsty_bloodied'),
(143451, 'spell_thok_the_bloodthirsty_bloodied_wounds'),
(147996, 'spell_thok_the_bloodthirsty_chomp_prisoner'),
(143782, 'spell_thok_the_bloodthirsty_burning_blood'),
(143917, 'spell_thok_the_bloodthirsty_unlocking'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(143343, 'spell_thok_the_bloodthirsty_deafening_screech'),
(143452, 'spell_thok_the_bloodthirsty_bloodied'),
(143451, 'spell_thok_the_bloodthirsty_bloodied_wounds'),
(147996, 'spell_thok_the_bloodthirsty_chomp_prisoner'),
(143782, 'spell_thok_the_bloodthirsty_burning_blood'),
(143917, 'spell_thok_the_bloodthirsty_unlocking');

-- Implicit targets (all *_ENTRY targets): the forced collar spells hit the Shock Collar, Kill Jailers the chained
-- Kor'kron Jailers, the prisoners' spells and their Chomp Thok, the Chomp Checker cone players only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (143706, 143795, 143801, 143781, 147994, 144016, 144013, 144014, 147996, 126101);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 143706, 0, 0, 31, 0, 3, 71645, 0, 0, 0, 0, '', 'Shock Blast - target Shock Collar'),
(13, 1, 143795, 0, 0, 31, 0, 3, 71645, 0, 0, 0, 0, '', 'Corrosive Blood - target Shock Collar'),
(13, 1, 143801, 0, 0, 31, 0, 3, 71645, 0, 0, 0, 0, '', 'Icy Blood - target Shock Collar'),
(13, 1, 143781, 0, 0, 31, 0, 3, 71645, 0, 0, 0, 0, '', 'Burning Blood - target Shock Collar'),
(13, 1, 147994, 0, 0, 31, 0, 3, 73195, 0, 0, 0, 0, '', 'Kill Jailers - target Kor''kron Jailer'),
(13, 1, 144016, 0, 0, 31, 0, 3, 71529, 0, 0, 0, 0, '', 'Akolik''s Incantation - target Thok the Bloodthirsty'),
(13, 1, 144013, 0, 0, 31, 0, 3, 71529, 0, 0, 0, 0, '', 'Water of Purity - target Thok the Bloodthirsty'),
(13, 1, 144014, 0, 0, 31, 0, 3, 71529, 0, 0, 0, 0, '', 'Fire of the Spirits - target Thok the Bloodthirsty'),
(13, 1, 147996, 0, 0, 31, 0, 3, 71529, 0, 0, 0, 0, '', 'Chomp (prisoner) - target Thok the Bloodthirsty'),
(13, 1, 126101, 0, 0, 32, 0, 16, 0, 0, 0, 0, 0, '', 'Chomp Checker - target players');

-- Raid emotes (broadcast texts 75370, 74269 and 75373; the chat type is not in any source, 41 = raid boss emote)
DELETE FROM `creature_text` WHERE `CreatureID` IN (71529, 71742, 71749, 71763);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(71529, 0, 0, '%s prepares a |cFFFF0404|Hspell:143343|h[Deafening Screech]|h|r!', 41, 0, 100, 0, 0, 0, 0, 75370, 0, 'Thok the Bloodthirsty - Deafening Screech'),
(71529, 1, 0, '%s detects a cluster of injured enemies and goes into a  |cFFFF0404|Hspell:143440|h[Blood Frenzy]|h|r!', 41, 0, 100, 0, 0, 0, 0, 74269, 0, 'Thok the Bloodthirsty - Blood Frenzy'),
(71742, 0, 0, '%s is devoured by Thok the Bloodthirsty!', 41, 0, 100, 0, 0, 0, 0, 75373, 0, 'Akolik - devoured'),
(71749, 0, 0, '%s is devoured by Thok the Bloodthirsty!', 41, 0, 100, 0, 0, 0, 0, 75373, 0, 'Waterspeaker Gorai - devoured'),
(71763, 0, 0, '%s is devoured by Thok the Bloodthirsty!', 41, 0, 100, 0, 0, 0, 0, 75373, 0, 'Montak - devoured');

-- Not bound: the prisoners' own lines (no source has them), area trigger 1045 (Burning Blood, 143783 effect 1) and the
-- Skeleton Key (item 100948) loot: no dump gives the Kor'kron Jailer (71658) a loot row for it.

-- ============================================================
-- Siege of Orgrimmar: Downfall trash (siege_of_orgrimmar_part_4.cpp)

-- Siegeworks gate and the Klaxxi before the Paragons: the C++ scripts replace the SmartAI of Sav'ah, Ki'xen, the Honor
-- Guard and the Amber-Master (Windreaver Tar'rath 73667 and the Klaxxi Skirmisher 73012 keep their default AI)
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_gatecrusher_savah' WHERE `entry`=73670;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_grandmaster_alchemist_kixen' WHERE `entry`=73696;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korthik_honor_guard' WHERE `entry`=72954;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_srathik_amber_master' WHERE `entry`=72929;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_resonating_amber' WHERE `entry`=72966;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_kovok' WHERE `entry`=72927;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (73670, 73696, 72954, 72929) AND `source_type`=0;

-- Kor'kron and Y'Shaarj trash before Garrosh Hellscream
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_korkron_reaper' WHERE `entry`=73414;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_ichor_of_yshaarj' WHERE `entry`=73415;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_harbinger_of_yshaarj' WHERE `entry`=73452;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siege_of_orgrimmar_manifestation' WHERE `entry`=73454;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (73414, 73415, 73452) AND `source_type`=0;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(146531, 'spell_siege_of_orgrimmar_frenzied_assault_aoe'),
(146499, 'spell_siege_of_orgrimmar_resonating_amber_aoe'),
(147564, 'spell_siege_of_orgrimmar_empowering_corruption'),
(147647, 'spell_siege_of_orgrimmar_grasp_of_yshaarj'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(146531, 'spell_siege_of_orgrimmar_frenzied_assault_aoe'),
(146499, 'spell_siege_of_orgrimmar_resonating_amber_aoe'),
(147564, 'spell_siege_of_orgrimmar_empowering_corruption'),
(147647, 'spell_siege_of_orgrimmar_grasp_of_yshaarj');

-- Siegecrafter Blackfuse intro areatrigger (AreaTrigger 9638, map 1136)
DELETE FROM `areatrigger_scripts` WHERE `entry`=9638;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(9638, 'at_soo_siegecrafter_blackfuse_intro');

-- No areatrigger_create_properties for 1230 (Resonating Amber, aura 146454) or 1256 (Fly-by, aura 146694): no source
-- has their shape/size. The amber's periodic damage (146452) is presumably applied through 1230, so the pool is
-- probably inert until that row exists.

-- ============================================================
-- Siege of Orgrimmar - Siegecrafter Blackfuse (boss_siegecrafter_blackfuse.cpp)
-- No creature_text exists for 71504 in any 7.3.5 source: its Talk() groups stay unbound.
-- The pipe teleports 143758/143797/143798 (DEST_NEARBY_ENTRY) and 145223/145237 (DEST_NEARBY_DB) have no conditions or
-- spell_target_position rows in any source: the pipe areatriggers stay inert until those rows are added.
-- AreaTrigger create properties 1021, 1038, 1046, 1057, 1059, 1126, 1286 and 1338 are in no 7.3.5 dump: the script
-- emulates or skips them.

-- Creatures
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_siegecrafter_blackfuse' WHERE `entry`=71504;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_goblin' WHERE `entry`=72694;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_sawblade' WHERE `entry`=71532;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_automated_shredder' WHERE `entry`=71591;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_conveyor_carrier' WHERE `entry` IN (71614, 71637);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_deactivated_weapon' WHERE `entry` IN (71606, 71790, 71751, 71694);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_activated_weapon_base' WHERE `entry` IN (71639, 72027, 72015);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_laser_turret' WHERE `entry` IN (71752, 72773);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_laser_target' WHERE `entry`=71740;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_crawler_mine' WHERE `entry` IN (71788, 72668);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_electromagnet' WHERE `entry` IN (71696, 73387);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_shockwave_missile_turret' WHERE `entry` IN (71638, 72831);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_shockwave_missile' WHERE `entry` IN (72052, 72832);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_laser_array' WHERE `entry`=71910;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siegecrafter_blackfuse_steam_vent' WHERE `entry`=72345;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(145154, 'spell_siegecrafter_blackfuse_electromagnetic_barrier'),
(143833, 'spell_siegecrafter_blackfuse_laser_turret_targetting'),
(143829, 'spell_siegecrafter_blackfuse_laser_ground_effect'),
(144008, 'spell_siegecrafter_blackfuse_crawler_mine_jump'),
(144009, 'spell_siegecrafter_blackfuse_crawler_mine_targetting'),
(143357, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(147458, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(147380, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(144658, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144660, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144661, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144662, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144663, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144664, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(143291, 'spell_siegecrafter_blackfuse_launch_sawblade_aoe'),
(143265, 'spell_siegecrafter_blackfuse_launch_sawblade'),
(144208, 'spell_siegecrafter_blackfuse_death_from_above'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(145154, 'spell_siegecrafter_blackfuse_electromagnetic_barrier'),
(143833, 'spell_siegecrafter_blackfuse_laser_turret_targetting'),
(143829, 'spell_siegecrafter_blackfuse_laser_ground_effect'),
(144008, 'spell_siegecrafter_blackfuse_crawler_mine_jump'),
(144009, 'spell_siegecrafter_blackfuse_crawler_mine_targetting'),
(143357, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(147458, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(147380, 'spell_siegecrafter_blackfuse_magnetic_pulse'),
(144658, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144660, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144661, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144662, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144663, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(144664, 'spell_siegecrafter_blackfuse_shockwave_missile_dmg'),
(143291, 'spell_siegecrafter_blackfuse_launch_sawblade_aoe'),
(143265, 'spell_siegecrafter_blackfuse_launch_sawblade'),
(144208, 'spell_siegecrafter_blackfuse_death_from_above');

-- Magnetic Pulse (all three) only moves the Sawblades
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (143357, 147458, 147380) AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 143357, 0, 0, 31, 0, 3, 71532, 0, 0, 0, 0, '', 'Magnetic Pulse - target Sawblade'),
(13, 1, 147458, 0, 0, 31, 0, 3, 71532, 0, 0, 0, 0, '', 'Magnetic Pulse (pull) - target Sawblade'),
(13, 1, 147380, 0, 0, 31, 0, 3, 71532, 0, 0, 0, 0, '', 'Magnetic Pulse (push) - target Sawblade');

-- Pipes, platform and conveyor (client AreaTriggers on map 1136)
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (9250, 9251, 9252, 9253, 9254, 9255, 9256, 9257, 9371, 9189, 9190, 9236, 9240, 9241, 9194, 9216, 9238,
9239, 9264, 9179);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(9250, 'at_siegecrafter_blackfuse_pipe_entrance'),
(9251, 'at_siegecrafter_blackfuse_pipe_entrance'),
(9252, 'at_siegecrafter_blackfuse_pipe_entrance'),
(9253, 'at_siegecrafter_blackfuse_pipe_exit'),
(9254, 'at_siegecrafter_blackfuse_pipe_exit'),
(9255, 'at_siegecrafter_blackfuse_pipe_exit'),
(9256, 'at_siegecrafter_blackfuse_pipe_exit'),
(9257, 'at_siegecrafter_blackfuse_pipe_exit'),
(9371, 'at_siegecrafter_blackfuse_pipe_exit'),
(9189, 'at_siegecrafter_blackfuse_pipe_transition'),
(9190, 'at_siegecrafter_blackfuse_pipe_transition'),
(9236, 'at_siegecrafter_blackfuse_pipe_transition'),
(9240, 'at_siegecrafter_blackfuse_pipe_transition'),
(9241, 'at_siegecrafter_blackfuse_pipe_transition'),
(9194, 'at_siegecrafter_blackfuse_pipe_ejection'),
(9216, 'at_siegecrafter_blackfuse_pipe_ejection'),
(9238, 'at_siegecrafter_blackfuse_pipe_ejection'),
(9239, 'at_siegecrafter_blackfuse_pipe_ejection'),
(9264, 'at_siegecrafter_blackfuse_platform'),
(9179, 'at_siegecrafter_blackfuse_conveyor');

-- Eligibility world states of the "Lasers and Magnets and Drills! Oh My!" criteria 23772-23775 (set by the boss script)
DELETE FROM `world_state` WHERE `ID` IN (8434, 8435, 8437, 8438);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(8434, 0, '1136', 'Siege of Orgrimmar - Siegecrafter Blackfuse - Crawler Mines destroyed'),
(8435, 0, '1136', 'Siege of Orgrimmar - Siegecrafter Blackfuse - Electromagnet destroyed'),
(8437, 0, '1136', 'Siege of Orgrimmar - Siegecrafter Blackfuse - Laser Turret destroyed'),
(8438, 0, '1136', 'Siege of Orgrimmar - Siegecrafter Blackfuse - Missile Turret destroyed');

-- ============================================================
-- Siege of Orgrimmar: Paragons of the Klaxxi (boss_paragons_of_the_klaxxi.cpp)

-- The controller (71592, static spawn) summons the nine paragons and the Mantid Amber fight starter itself;
-- the Hungry Kunchongs, Amber, Blood and Amber Parasites are summoned during the fight
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_paragons' WHERE `entry`=71592;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_kilruk_the_wind_reaver' WHERE `entry`=71161;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_xaril_the_poisoned_mind' WHERE `entry`=71157;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_kaztik_the_manipulator' WHERE `entry`=71156;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_korven_the_prime' WHERE `entry`=71155;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_iyyokuk_the_lucid' WHERE `entry`=71160;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_karoz_the_locust' WHERE `entry`=71154;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_skeer_the_bloodseeker' WHERE `entry`=71152;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_rikkal_the_dissector' WHERE `entry`=71158;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_soo_hisek_the_swarmkeeper' WHERE `entry`=71153;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_mantid_amber' WHERE `entry`=71628;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_hungry_kunchong' WHERE `entry`=71420;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_amber' WHERE `entry`=71407;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_blood' WHERE `entry`=71542;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_soo_klaxxi_amber_parasite' WHERE `entry`=71578;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(142232, 'spell_soo_klaxxi_death_from_above'),
(143941, 'spell_soo_klaxxi_mutilate'),
(148677, 'spell_soo_klaxxi_reave'),
(142929, 'spell_soo_klaxxi_tenderizing_strikes'),
(142528, 'spell_soo_klaxxi_toxic_injection'),
(142725, 'spell_soo_klaxxi_catalyst_blue'),
(142726, 'spell_soo_klaxxi_catalyst_red'),
(142727, 'spell_soo_klaxxi_catalyst_yellow'),
(142668, 'spell_soo_klaxxi_mesmerize'),
(142638, 'spell_soo_klaxxi_devour_kill'),
(142564, 'spell_soo_klaxxi_encase_in_amber'),
(143977, 'spell_soo_klaxxi_vicious_assault_periodic'),
(143981, 'spell_soo_klaxxi_vicious_assault'),
(143666, 'spell_soo_klaxxi_diminish'),
(142416, 'spell_soo_klaxxi_insane_calculation'),
(142811, 'spell_soo_klaxxi_fiery_edge_prepare'),
(142808, 'spell_soo_klaxxi_fiery_edge_beam'),
(142809, 'spell_soo_klaxxi_fiery_edge_damage'),
(143709, 'spell_soo_klaxxi_store_kinetic_energy'),
(143701, 'spell_soo_klaxxi_whirling'),
(143761, 'spell_soo_klaxxi_hurl_amber'),
(143282, 'spell_soo_klaxxi_bloodletting'),
(143278, 'spell_soo_klaxxi_genetic_alteration'),
(143339, 'spell_soo_klaxxi_injection'),
(143358, 'spell_soo_klaxxi_hunger'),
(143362, 'spell_soo_klaxxi_feed'),
(143336, 'spell_soo_klaxxi_mutate'),
(148589, 'spell_soo_klaxxi_faulty_mutation'),
(144286, 'spell_soo_klaxxi_prey'),
(142948, 'spell_soo_klaxxi_aim'),
(142950, 'spell_soo_klaxxi_fire'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(142232, 'spell_soo_klaxxi_death_from_above'),
(143941, 'spell_soo_klaxxi_mutilate'),
(148677, 'spell_soo_klaxxi_reave'),
(142929, 'spell_soo_klaxxi_tenderizing_strikes'),
(142528, 'spell_soo_klaxxi_toxic_injection'),
(142725, 'spell_soo_klaxxi_catalyst_blue'),
(142726, 'spell_soo_klaxxi_catalyst_red'),
(142727, 'spell_soo_klaxxi_catalyst_yellow'),
(142668, 'spell_soo_klaxxi_mesmerize'),
(142638, 'spell_soo_klaxxi_devour_kill'),
(142564, 'spell_soo_klaxxi_encase_in_amber'),
(143977, 'spell_soo_klaxxi_vicious_assault_periodic'),
(143981, 'spell_soo_klaxxi_vicious_assault'),
(143666, 'spell_soo_klaxxi_diminish'),
(142416, 'spell_soo_klaxxi_insane_calculation'),
(142811, 'spell_soo_klaxxi_fiery_edge_prepare'),
(142808, 'spell_soo_klaxxi_fiery_edge_beam'),
(142809, 'spell_soo_klaxxi_fiery_edge_damage'),
(143709, 'spell_soo_klaxxi_store_kinetic_energy'),
(143701, 'spell_soo_klaxxi_whirling'),
(143761, 'spell_soo_klaxxi_hurl_amber'),
(143282, 'spell_soo_klaxxi_bloodletting'),
(143278, 'spell_soo_klaxxi_genetic_alteration'),
(143339, 'spell_soo_klaxxi_injection'),
(143358, 'spell_soo_klaxxi_hunger'),
(143362, 'spell_soo_klaxxi_feed'),
(143336, 'spell_soo_klaxxi_mutate'),
(148589, 'spell_soo_klaxxi_faulty_mutation'),
(144286, 'spell_soo_klaxxi_prey'),
(142948, 'spell_soo_klaxxi_aim'),
(142950, 'spell_soo_klaxxi_fire');

-- Devour (142638) is an instant kill on TARGET_UNIT_SRC_AREA_ENTRY that Hungry (142630) triggers every second:
-- only the victim the kunchong marked with Devour (142636) may be hit
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=142638;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 142638, 0, 0, 1, 0, 142636, 0, 0, 0, 0, 0, '', 'Hungry Kunchong - Devour - target has Devour mark');

-- Fire "inflicts $s2 Physical damage divided evenly among all targets" (tooltip): SPELL_ATTR0_CU_SHARE_DAMAGE = 0x8
DELETE FROM `spell_custom_attr` WHERE `entry`=142950;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(142950, 8);

-- Texts: group 0 aggro, 1 death, 2 wipe, 3 kill, 4 ability; Xaril 5-7 catalyst emotes; controller 0 berserk emote.
-- The INTRO lines (75072, 75079, 75090, 75099, 75107, 75116, 75123, 75130, 75136) are not used: no source says when they play.
DELETE FROM `creature_text` WHERE `CreatureID` IN (71152, 71153, 71154, 71155, 71156, 71157, 71158, 71160, 71161, 71592);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(71152, 0, 0, 'I will drink your blood!', 14, 0, 100, 0, 0, 38674, 75073, 0, 'Skeer the Bloodseeker - Aggro'),
(71152, 1, 0, 'Avenge me, brothers!', 14, 0, 100, 0, 0, 38675, 75077, 0, 'Skeer the Bloodseeker - Death'),
(71152, 2, 0, 'Look how they fall, like so many blades of grass in the wind.', 14, 0, 100, 0, 0, 38676, 75087, 0, 'Skeer the Bloodseeker - Wipe'),
(71152, 3, 0, 'Another notch for my blade.', 14, 0, 100, 0, 0, 38678, 75076, 0, 'Skeer the Bloodseeker - Kill'),
(71152, 4, 0, 'Feast on the blood of our enemies!', 14, 0, 100, 0, 0, 38679, 75075, 0, 'Skeer the Bloodseeker - Bloodletting'),
(71158, 0, 0, 'Yes... new test subjects!', 14, 0, 100, 0, 0, 38913, 75137, 0, 'Rik\'kal the Dissector - Aggro'),
(71158, 1, 0, 'Perhaps I could have used... some enhancements... of my own...', 14, 0, 100, 0, 0, 38914, 75142, 0, 'Rik\'kal the Dissector - Death'),
(71158, 2, 0, 'Hmmm, dead already?  I wonder if a session of micro-sonic deep-gene probing can reanimate them...', 14, 0, 100, 0, 0, 38915, 75141, 0, 'Rik\'kal the Dissector - Wipe'),
(71158, 3, 0, 'Curses!  More data lost to an untimely death.', 14, 0, 100, 0, 0, 38917, 75140, 0, 'Rik\'kal the Dissector - Kill'),
(71158, 4, 0, 'Natural evolution takes far too long. Here, let me help you along...', 14, 0, 100, 0, 0, 38919, 75139, 0, 'Rik\'kal the Dissector - Mutate'),
(71153, 0, 0, 'Time for a little target practice.', 14, 0, 100, 0, 0, 38606, 75117, 0, 'Hisek the Swarmkeeper - Aggro'),
(71153, 1, 0, 'The hunter... becomes... the hunted....', 14, 0, 100, 0, 0, 38607, 75122, 0, 'Hisek the Swarmkeeper - Death'),
(71153, 2, 0, 'Target practice has ended.', 14, 0, 100, 0, 0, 38608, 75121, 0, 'Hisek the Swarmkeeper - Wipe'),
(71153, 3, 0, 'Another kill, another trophy!', 14, 0, 100, 0, 0, 38610, 75120, 0, 'Hisek the Swarmkeeper - Kill'),
(71153, 4, 0, 'Yes... a target of great importance.', 14, 0, 100, 0, 0, 38611, 75118, 0, 'Hisek the Swarmkeeper - Aim'),
(71154, 0, 0, 'You move too slowly, how does your kind catch any prey?', 14, 0, 100, 0, 0, 38634, 75080, 0, 'Ka\'roz the Locust - Aggro'),
(71154, 1, 0, 'Curse this chitinous shell, I was not fast enough!', 14, 0, 100, 0, 0, 38635, 75088, 0, 'Ka\'roz the Locust - Death'),
(71154, 2, 0, 'Much too slow.', 14, 0, 100, 0, 0, 38636, 75086, 0, 'Ka\'roz the Locust - Wipe'),
(71154, 3, 0, 'See Kil\'ruk? Speed is king!', 14, 0, 100, 0, 0, 38638, 75084, 0, 'Ka\'roz the Locust - Kill'),
(71154, 4, 0, 'I ache with power!', 14, 0, 100, 0, 0, 38639, 75081, 0, 'Ka\'roz the Locust - Flash'),
(71155, 0, 0, 'You now face the Prime. Bow down to your superior!', 14, 0, 100, 0, 0, 38667, 75100, 0, 'Korven the Prime - Aggro'),
(71155, 1, 0, 'Return me to the amber...', 14, 0, 100, 0, 0, 38668, 75106, 0, 'Korven the Prime - Death'),
(71155, 2, 0, 'We remain unscathed.', 14, 0, 100, 0, 0, 38669, 75104, 0, 'Korven the Prime - Wipe'),
(71155, 3, 0, 'The Usurpers abandoned you.', 14, 0, 100, 0, 0, 38671, 75103, 0, 'Korven the Prime - Kill'),
(71155, 4, 0, 'The amber protects us.', 14, 0, 100, 0, 0, 38672, 75101, 0, 'Korven the Prime - Encase in Amber'),
(71160, 0, 0, 'Chaos is order unrecognized by a lesser mind!', 14, 0, 100, 0, 0, 38618, 75091, 0, 'Iyyokuk the Lucid - Aggro'),
(71160, 1, 0, 'My calculations, incorrect? Perhaps another 800 years...', 14, 0, 100, 0, 0, 38619, 75098, 0, 'Iyyokuk the Lucid - Death'),
(71160, 2, 0, 'So easily solved, you are not so complicated after all!', 14, 0, 100, 0, 0, 38620, 75097, 0, 'Iyyokuk the Lucid - Wipe'),
(71160, 3, 0, 'I predicted that to be a likely outcome.', 14, 0, 100, 0, 0, 38622, 75096, 0, 'Iyyokuk the Lucid - Kill'),
(71160, 4, 0, 'How about a game?', 14, 0, 100, 0, 0, 38623, 75092, 0, 'Iyyokuk the Lucid - Insane Calculation'),
(71157, 0, 0, 'Have you come to try my new concoctions, Wakener?  I assure you these are nothing like you\'ve tasted before.', 14, 0, 100, 0, 0, 38704, 75124, 0, 'Xaril the Poisoned Mind - Aggro'),
(71157, 1, 0, 'I never discovered... how to put a stopper... in death...', 14, 0, 100, 0, 0, 38705, 75129, 0, 'Xaril the Poisoned Mind - Death'),
(71157, 2, 0, 'There is nothing the proper mixture can\'t handle.', 14, 0, 100, 0, 0, 38706, 75128, 0, 'Xaril the Poisoned Mind - Wipe'),
(71157, 3, 0, 'My alchemy is supreme!', 14, 0, 100, 0, 0, 38708, 75127, 0, 'Xaril the Poisoned Mind - Kill'),
(71157, 4, 0, 'All reactions begin with the proper catalyst.', 14, 0, 100, 0, 0, 38710, 75126, 0, 'Xaril the Poisoned Mind - Catalyst'),
(71157, 5, 0, 'Xaril hurls blue catalyst around the room!', 41, 0, 100, 0, 0, 0, 74355, 0, 'Xaril the Poisoned Mind - Catalyst: Blue emote'),
(71157, 6, 0, 'Xaril hurls red catalyst around the room!', 41, 0, 100, 0, 0, 0, 74356, 0, 'Xaril the Poisoned Mind - Catalyst: Red emote'),
(71157, 7, 0, 'Xaril hurls yellow catalyst around the room!', 41, 0, 100, 0, 0, 0, 74357, 0, 'Xaril the Poisoned Mind - Catalyst: Yellow emote'),
(71156, 0, 0, 'Come little Kunchongs, it\'s feeding time!', 14, 0, 100, 0, 0, 38790, 75108, 0, 'Kaz\'tik the Manipulator - Aggro'),
(71156, 1, 0, 'Kovok... come to me... I need...', 14, 0, 100, 0, 0, 38643, 75114, 0, 'Kaz\'tik the Manipulator - Death'),
(71156, 2, 0, 'Let the feast begin!', 14, 0, 100, 0, 0, 38645, 75113, 0, 'Kaz\'tik the Manipulator - Wipe'),
(71156, 3, 0, 'A fitting meal for my children.', 14, 0, 100, 0, 0, 38647, 75112, 0, 'Kaz\'tik the Manipulator - Kill'),
(71156, 4, 0, 'Your mind has grown weak since we last met.', 14, 0, 100, 0, 0, 38648, 75109, 0, 'Kaz\'tik the Manipulator - Mesmerize'),
(71161, 0, 0, 'I will carry you one last time Wakener... to your doom!', 14, 0, 100, 0, 0, 38654, 75131, 0, 'Kil\'ruk the Wind-Reaver - Aggro'),
(71161, 1, 0, 'Well fought Wakener.  We will meet again...', 14, 0, 100, 0, 0, 38655, 75135, 0, 'Kil\'ruk the Wind-Reaver - Death'),
(71161, 2, 0, 'I did warn you, Wakener.', 14, 0, 100, 0, 0, 38656, 75134, 0, 'Kil\'ruk the Wind-Reaver - Wipe'),
(71161, 3, 0, 'Watch how I soar!', 14, 0, 100, 0, 0, 38658, 75133, 0, 'Kil\'ruk the Wind-Reaver - Kill'),
(71161, 4, 0, 'I am a leaf on the wind!', 14, 0, 100, 0, 0, 38659, 75132, 0, 'Kil\'ruk the Wind-Reaver - Death from Above'),
(71592, 0, 0, 'The Klaxxi Paragons go berserk!', 41, 0, 100, 0, 0, 0, 76748, 0, 'The Klaxxi Paragons - Berserk emote');

-- The spell area triggers of this fight (996 Hungry, 998 Noxious Cloud from Reaction: Yellow, 1036/1037 Flash and Whirling,
-- 1335 Reave, plus Sonic Projection, Caustic Amber and the Sonic Pulses of Rapid Fire) have no spell_areatrigger /
-- areatrigger_template rows in any 7.3.5 dump; nothing is bound to them.

-- ============================================================
-- Siege of Orgrimmar: Garrosh Hellscream (boss_garrosh_hellscream.cpp)

-- Garrosh, Thrall's intro, the Hearts of Y'Shaarj and the adds
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_garrosh_hellscream' WHERE `entry`=71865;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_thrall' WHERE `entry`=73483;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_heart_of_yshaarj' WHERE `entry` IN (72215, 72228);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_desecrated_weapon' WHERE `entry` IN (72154, 72198);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_korkron_warbringer' WHERE `entry`=71979;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_farseer_wolf_rider' WHERE `entry`=71983;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_siege_engineer' WHERE `entry`=71984;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_korkron_iron_star' WHERE `entry`=71985;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_embodied' WHERE `entry` IN (72236, 72237, 72238);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_minion_of_yshaarj' WHERE `entry`=72272;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_gunship_cannon' WHERE `entry` IN (73262, 73258);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_garrosh_hellscream_unstable_iron_star' WHERE `entry`=73059;
-- Embodied Despair and Embodied Doubt: the C++ script replaces their SmartAI (the same casts, same timers)
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (72236, 72238) AND `source_type`=0;

-- Intro areatrigger in front of Garrosh's room (AreaTrigger 9374, map 1136): starts Thrall's intro
DELETE FROM `areatrigger_scripts` WHERE `entry`=9374;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(9374, 'at_garrosh_hellscream_intro');

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `spell_id`=147831 AND `ScriptName`='spell_garrosh_hellscream_attack_thrall';
DELETE FROM `spell_script_names` WHERE `spell_id`=144745 AND `ScriptName`='spell_garrosh_hellscream_desecrate';
DELETE FROM `spell_script_names` WHERE `spell_id`=144585 AND `ScriptName`='spell_garrosh_hellscream_ancestral_fury';
DELETE FROM `spell_script_names` WHERE `spell_id`=144616 AND `ScriptName`='spell_garrosh_hellscream_power_iron_star';
DELETE FROM `spell_script_names` WHERE `spell_id`=144798 AND `ScriptName`='spell_garrosh_hellscream_exploding_iron_star';
DELETE FROM `spell_script_names` WHERE `spell_id`=144880 AND `ScriptName`='spell_garrosh_hellscream_teleport_red_crane_aoe';
DELETE FROM `spell_script_names` WHERE `spell_id`=144883 AND `ScriptName`='spell_garrosh_hellscream_teleport_jade_serpent_aoe';
DELETE FROM `spell_script_names` WHERE `spell_id`=144885 AND `ScriptName`='spell_garrosh_hellscream_teleport_terrace_aoe';
DELETE FROM `spell_script_names` WHERE `spell_id`=144969 AND `ScriptName`='spell_garrosh_hellscream_annihilation';
DELETE FROM `spell_script_names` WHERE `spell_id`=149032 AND `ScriptName`='spell_garrosh_hellscream_consumed_hope';
DELETE FROM `spell_script_names` WHERE `spell_id`=144989 AND `ScriptName`='spell_garrosh_hellscream_whirling_corruption_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=145037 AND `ScriptName`='spell_garrosh_hellscream_empowered_whirling_corruption';
DELETE FROM `spell_script_names` WHERE `spell_id`=145065 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj';
DELETE FROM `spell_script_names` WHERE `spell_id`=145171 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj';
DELETE FROM `spell_script_names` WHERE `spell_id`=145065 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj_aura';
DELETE FROM `spell_script_names` WHERE `spell_id`=145071 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj_aura';
DELETE FROM `spell_script_names` WHERE `spell_id`=145171 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj_aura';
DELETE FROM `spell_script_names` WHERE `spell_id`=145175 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj_aura';
DELETE FROM `spell_script_names` WHERE `spell_id`=145599 AND `ScriptName`='spell_garrosh_hellscream_touch_of_yshaarj_player';
DELETE FROM `spell_script_names` WHERE `spell_id`=145195 AND `ScriptName`='spell_garrosh_hellscream_empowered_gripping_despair';
DELETE FROM `spell_script_names` WHERE `spell_id`=147325 AND `ScriptName`='spell_garrosh_hellscream_crushing_fear';
DELETE FROM `spell_script_names` WHERE `spell_id`=147011 AND `ScriptName`='spell_garrosh_hellscream_manifest_rage';
DELETE FROM `spell_script_names` WHERE `spell_id`=147209 AND `ScriptName`='spell_garrosh_hellscream_malice';
DELETE FROM `spell_script_names` WHERE `spell_id`=147229 AND `ScriptName`='spell_garrosh_hellscream_malice_aoe';
DELETE FROM `spell_script_names` WHERE `spell_id`=147120 AND `ScriptName`='spell_garrosh_hellscream_call_bombardment';
DELETE FROM `spell_script_names` WHERE `spell_id`=147132 AND `ScriptName`='spell_garrosh_hellscream_bombardment';
DELETE FROM `spell_script_names` WHERE `spell_id`=147053 AND `ScriptName`='spell_garrosh_hellscream_fire_iron_star';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(147831, 'spell_garrosh_hellscream_attack_thrall'),
(144745, 'spell_garrosh_hellscream_desecrate'),
(144585, 'spell_garrosh_hellscream_ancestral_fury'),
(144616, 'spell_garrosh_hellscream_power_iron_star'),
(144798, 'spell_garrosh_hellscream_exploding_iron_star'),
(144880, 'spell_garrosh_hellscream_teleport_red_crane_aoe'),
(144883, 'spell_garrosh_hellscream_teleport_jade_serpent_aoe'),
(144885, 'spell_garrosh_hellscream_teleport_terrace_aoe'),
(144969, 'spell_garrosh_hellscream_annihilation'),
(149032, 'spell_garrosh_hellscream_consumed_hope'),
(144989, 'spell_garrosh_hellscream_whirling_corruption_damage'),
(145037, 'spell_garrosh_hellscream_empowered_whirling_corruption'),
(145065, 'spell_garrosh_hellscream_touch_of_yshaarj'),
(145171, 'spell_garrosh_hellscream_touch_of_yshaarj'),
(145065, 'spell_garrosh_hellscream_touch_of_yshaarj_aura'),
(145071, 'spell_garrosh_hellscream_touch_of_yshaarj_aura'),
(145171, 'spell_garrosh_hellscream_touch_of_yshaarj_aura'),
(145175, 'spell_garrosh_hellscream_touch_of_yshaarj_aura'),
(145599, 'spell_garrosh_hellscream_touch_of_yshaarj_player'),
(145195, 'spell_garrosh_hellscream_empowered_gripping_despair'),
(147325, 'spell_garrosh_hellscream_crushing_fear'),
(147011, 'spell_garrosh_hellscream_manifest_rage'),
(147209, 'spell_garrosh_hellscream_malice'),
(147229, 'spell_garrosh_hellscream_malice_aoe'),
(147120, 'spell_garrosh_hellscream_call_bombardment'),
(147132, 'spell_garrosh_hellscream_bombardment'),
(147053, 'spell_garrosh_hellscream_fire_iron_star');

-- Texts (BroadcastTextId from the 7.3.5 broadcast_text; Thrall's are the intro lines of 73483)
DELETE FROM `creature_text` WHERE `CreatureID` IN (71865, 73483);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`,
`BroadcastTextId`, `TextRange`, `comment`) VALUES
(71865, 1, 0, 'No... It cannot end...like this...What I... What I have seen...', 14, 0, 100, 0, 0, 38046, 75369, 0, 'Garrosh Hellscream - Death'),
(71865, 2, 0, 'No... NO... This world... Is my destiny... My destiny...', 14, 0, 100, 0, 0, 38047, 75824, 0, 'Garrosh Hellscream - Death (mythic)'),
(71865, 7, 0, 'The Old One calls to you!', 14, 0, 100, 0, 0, 38052, 74720, 0, 'Garrosh Hellscream - Realm of Y''Shaarj'),
(71865, 7, 1, 'The Heart will be your end!', 14, 0, 100, 0, 0, 38053, 74721, 0, 'Garrosh Hellscream - Realm of Y''Shaarj'),
(71865, 7, 2, 'See the visions of fear, despair, and doubt, as I have!', 14, 0, 100, 0, 0, 38054, 74722, 0, 'Garrosh Hellscream - Realm of Y''Shaarj'),
(71865, 7, 3, 'You will be trapped for eternity!', 14, 0, 100, 0, 0, 38055, 74723, 0, 'Garrosh Hellscream - Realm of Y''Shaarj'),
(71865, 8, 0, 'The True Horde WILL come to pass.  I have SEEN it.  IT HAS SHOWN ME. I HAVE SEEN MOUNTAINS OF SKULLS AND RIVERS OF BLOOD.  AND I WILL...HAVE...MY...WORLD!', 14, 0, 100, 0, 0, 38056, 74724, 0, 'Garrosh Hellscream - Stage Three'),
(71865, 9, 0, 'You think you have WON?  You are BLIND.  I WILL FORCE YOUR EYES OPEN.', 14, 0, 100, 0, 0, 38057, 75820, 0, 'Garrosh Hellscream - Stage Four 1'),
(71865, 10, 0, 'BEHOLD, MY GLORIOUS DESTINY!', 14, 0, 100, 0, 0, 38058, 75821, 0, 'Garrosh Hellscream - Stage Four 2'),
(71865, 11, 0, 'Ha! Do you remember nothing of Honor? Of glory on the battlefield?  You who would parlay with the humans, who allowed warlocks to practice their dark magics right under our feet.  You are weak.', 14, 0, 100, 0, 0, 38059, 74701, 0, 'Garrosh Hellscream - Intro 1'),
(71865, 12, 0, 'We are the Orcish Horde, the True Horde.  We die, bloody and thrashing on the field of battle, like true orcs SHOULD.', 14, 0, 100, 0, 0, 38060, 74702, 0, 'Garrosh Hellscream - Intro 2'),
(71865, 13, 0, 'You are an Orc no longer, and speak for none but yourself. You betrayed our people to forge your fragile alliances, and I will take great pleasure in tearing them apart.', 14, 0, 100, 0, 0, 38061, 74703, 0, 'Garrosh Hellscream - Intro 3'),
(71865, 14, 0, 'Fool. My Dark Shaman have twisted and tortured the elements for miles around. They cannot hear you now. Once again you prove too weak and powerless to do anything.', 14, 0, 100, 0, 0, 38062, 74704, 0, 'Garrosh Hellscream - Intro 4'),
(71865, 15, 0, 'So, you wish to face off against a real Orc Warchief.  So be it.', 14, 0, 100, 0, 0, 38063, 74705, 0, 'Garrosh Hellscream - Intro 5'),
(71865, 16, 0, 'I, Garrosh, son of Grom, will show you what it means to be called Hellscream!', 14, 0, 100, 0, 0, 38064, 75825, 0, 'Garrosh Hellscream - Aggro'),
(71865, 17, 0, 'Weak.', 14, 0, 100, 0, 0, 38065, 74717, 0, 'Garrosh Hellscream - Killed a player'),
(71865, 17, 1, 'Pitiful.', 14, 0, 100, 0, 0, 38066, 74718, 0, 'Garrosh Hellscream - Killed a player'),
(71865, 17, 2, 'Now you know your place in my new world.', 14, 0, 100, 0, 0, 38067, 74719, 0, 'Garrosh Hellscream - Killed a player'),
(71865, 19, 0, 'Witness the power of the True Horde''s arsenal!', 14, 0, 100, 0, 0, 38068, 74707, 0, 'Garrosh Hellscream - Kor''kron Iron Star'),
(71865, 21, 0, 'Warbringers, bloody your blades!  Lok''tar Ogar!', 14, 0, 100, 0, 0, 38071, 74709, 0, 'Garrosh Hellscream - Kor''kron Warbringers'),
(71865, 22, 0, 'Farseers, mend our wounds!', 14, 0, 100, 0, 0, 38072, 74710, 0, 'Garrosh Hellscream - Farseer Wolf Rider'),
(73483, 0, 0, 'It is not too late, Garrosh. Lay down the mantle of Warchief. We can end this here, now, with no more bloodshed.', 14, 0, 100, 0, 0, 38934, 74698, 0, 'Thrall - Intro 1'),
(73483, 1, 0, 'Then you have forced my hand.  I will correct the mistake I made long ago.  Spirits of the wind, the earth, the water, hear my call!  Come to my aid!', 14, 0, 100, 0, 0, 38935, 74699, 0, 'Thrall - Intro 2'),
(73483, 2, 0, 'Never powerless Garrosh. And never alone.', 14, 0, 100, 0, 0, 38936, 74700, 0, 'Thrall - Intro 3');

-- Enter the Realm of Y'Shaarj (cast by Garrosh): effect 1 throws only Garrosh, effect 0 the players
-- Call Bombardment's periodic Bombardment (147131) is cast by Garrosh on himself
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=144867 AND `ConditionTypeOrReference`=31;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=147131 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 2, 144867, 0, 0, 31, 0, 3, 71865, 0, '', 0, 'Garrosh Hellscream - Enter the Realm of Y''Shaarj - target Garrosh Hellscream'),
(13, 1, 147131, 0, 0, 31, 0, 3, 71865, 0, '', 0, 'Garrosh Hellscream - Bombardment - target Garrosh Hellscream');

-- Teleports into the three realms of Y'Shaarj (SPELL_EFFECT_TELEPORT_UNITS on TARGET_DEST_DB). No 7.3.5 source has these rows:
-- the positions are the ones the reference script teleported the players to.
DELETE FROM `spell_target_position` WHERE `ID` IN (144881, 144884, 144886) AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(144881, 0, 0, 1136, 1055.22, -5844.20, -318.85, 4.61, 0),
(144884, 0, 0, 1136, 1092.57, -5453.62, -354.89, 1.44, 0),
(144886, 0, 0, 1136, 1084.50, -5631.19, -423.44, 3.00, 0);

-- "Strike!" (achievement 8537, criteria 35060): eligibility world state 8473, set by the script when one Iron Star kills
-- 18 Kor'kron Warbringers. Bound to map 1136 so that it is per instance, not realm-wide.
DELETE FROM `world_state` WHERE `ID`=8473;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(8473, 0, '1136', 'Siege of Orgrimmar - Garrosh Hellscream - Strike! achievement eligible');

-- No areatrigger_create_properties: the server-side area triggers 1091 (144760), 1093 (144818), 1275 (147135),
-- 1347 (148982), 1349 (148992), 1350 (149003), 1089 (144645), 1369 (149468), 1278/1300 (147148) are in no dump, so
-- at_garrosh_hellscream_desecrated, at_garrosh_hellscream_bombardment and at_garrosh_hellscream_embodied_orb stay unbound
-- (the C++ skips the auras whose areatrigger data is missing).
