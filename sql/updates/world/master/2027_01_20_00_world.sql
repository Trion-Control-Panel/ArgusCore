-- Shaman spell pass, round 2: bindings for the scripts added to spell_shaman.cpp.
DELETE FROM `spell_script_names` WHERE `spell_id`=370 AND `ScriptName`='spell_sha_purge';
DELETE FROM `spell_script_names` WHERE `spell_id`=2645 AND `ScriptName`='spell_sha_ghost_wolf';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (17364, 115356) AND `ScriptName`='spell_sha_forked_lightning';
DELETE FROM `spell_script_names` WHERE `spell_id`=53390 AND `ScriptName`='spell_sha_tidal_waves_echo_of_the_elements';
DELETE FROM `spell_script_names` WHERE `spell_id`=60103 AND `ScriptName`='spell_sha_lashing_flames';
DELETE FROM `spell_script_names` WHERE `spell_id`=61295 AND `ScriptName`='spell_sha_riptide_rippling_waters';
DELETE FROM `spell_script_names` WHERE `spell_id`=157331 AND `ScriptName`='spell_sha_wind_gust';
DELETE FROM `spell_script_names` WHERE `spell_id`=191512 AND `ScriptName`='spell_sha_elementalist';
DELETE FROM `spell_script_names` WHERE `spell_id`=191582 AND `ScriptName`='spell_sha_shamanistic_healing';
DELETE FROM `spell_script_names` WHERE `spell_id`=198240 AND `ScriptName`='spell_sha_spirit_of_the_maelstrom';
DELETE FROM `spell_script_names` WHERE `spell_id`=198248 AND `ScriptName`='spell_sha_elemental_healing';
DELETE FROM `spell_script_names` WHERE `spell_id`=201764 AND `ScriptName`='spell_sha_recall_cloudburst_totem';
DELETE FROM `spell_script_names` WHERE `spell_id`=204264 AND `ScriptName`='spell_sha_swelling_waves';
DELETE FROM `spell_script_names` WHERE `spell_id`=204350 AND `ScriptName`='spell_sha_forked_lightning_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=204393 AND `ScriptName`='spell_sha_control_of_lava';
DELETE FROM `spell_script_names` WHERE `spell_id`=207354 AND `ScriptName`='spell_sha_caress_of_the_tidemother';
DELETE FROM `spell_script_names` WHERE `spell_id`=207498 AND `ScriptName`='spell_sha_ancestral_protection';
DELETE FROM `spell_script_names` WHERE `spell_id`=207553 AND `ScriptName`='spell_sha_totemic_revival';
DELETE FROM `spell_script_names` WHERE `spell_id`=210643 AND `ScriptName`='spell_sha_totem_mastery';
DELETE FROM `spell_script_names` WHERE `spell_id`=210689 AND `ScriptName`='spell_sha_lightning_rod';
DELETE FROM `spell_script_names` WHERE `spell_id`=255234 AND `ScriptName`='spell_sha_totemic_revival_available';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(370, 'spell_sha_purge'),                                 -- Purge: Electrocute and Purifying Waters (honor talents)
(2645, 'spell_sha_ghost_wolf'),                           -- Ghost Wolf: Spectral Recovery (honor talent), Spirit of the Maelstrom (Doomhammer)
(17364, 'spell_sha_forked_lightning'),                    -- Stormstrike: Forked Lightning (honor talent)
(115356, 'spell_sha_forked_lightning'),                   -- Windstrike: Forked Lightning (honor talent)
(53390, 'spell_sha_tidal_waves_echo_of_the_elements'),    -- Tidal Waves: Echo of the Elements gives a Riptide charge
(60103, 'spell_sha_lashing_flames'),                      -- Lava Lash: uses up Lashing Flames (Doomhammer)
(61295, 'spell_sha_riptide_rippling_waters'),             -- Riptide: Rippling Waters (honor talent)
(157331, 'spell_sha_wind_gust'),                          -- Wind Gust (Storm Elemental): Maelstrom for the shaman
(191512, 'spell_sha_elementalist'),                       -- Elementalist (The Fist of Ra-den)
(191582, 'spell_sha_shamanistic_healing'),                -- Shamanistic Healing (The Fist of Ra-den)
(198240, 'spell_sha_spirit_of_the_maelstrom'),            -- Spirit of the Maelstrom (Doomhammer): periodic Maelstrom in combat
(198248, 'spell_sha_elemental_healing'),                  -- Elemental Healing (Doomhammer)
(201764, 'spell_sha_recall_cloudburst_totem'),            -- Recall Cloudburst Totem
(204264, 'spell_sha_swelling_waves'),                     -- Swelling Waves (honor talent)
(204350, 'spell_sha_forked_lightning_damage'),            -- Forked Lightning: the two furthest enemies
(204393, 'spell_sha_control_of_lava'),                    -- Control of Lava (honor talent): Lava Burst charge
(207354, 'spell_sha_caress_of_the_tidemother'),           -- Caress of the Tidemother (Sharas'dal)
(207498, 'spell_sha_ancestral_protection'),               -- Ancestral Protection: the marker absorb absorbs nothing
(207553, 'spell_sha_totemic_revival'),                    -- Totemic Revival: removes the offer once used
(210643, 'spell_sha_totem_mastery'),                      -- Totem Mastery: replaces the totems that are still up
(210689, 'spell_sha_lightning_rod'),                      -- Lightning Rod
(255234, 'spell_sha_totemic_revival_available');          -- Totemic Revival (aura): offers the resurrection to the dead ally

-- spell_sha_healing_stream_totem_heal (52042, one injured ally per pulse) is in the core and bound in both reference dumps,
-- but no update of ours binds it.
DELETE FROM `spell_script_names` WHERE `spell_id`=52042 AND `ScriptName`='spell_sha_healing_stream_totem_heal';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(52042, 'spell_sha_healing_stream_totem_heal');
