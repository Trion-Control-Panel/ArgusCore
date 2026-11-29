-- Hunter spell pass, round 2: script bindings (spell_hunter.cpp)

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((19434, 'spell_hun_aimed_shot'),
(75, 'spell_hun_big_game_hunter'), (193455, 'spell_hun_big_game_hunter'),
(19434, 'spell_hun_careful_aim'), (185358, 'spell_hun_careful_aim'), (212621, 'spell_hun_careful_aim'), (2643, 'spell_hun_careful_aim'),
(202589, 'spell_hun_dragonscale_armor'),
(194859, 'spell_hun_dragonsfire_conflagration'),
(194858, 'spell_hun_dragonsfire_grenade'),
(212679, 'spell_hun_explosive_shot_detonate'),
(3355, 'spell_hun_freezing_trap'), (203337, 'spell_hun_freezing_trap'),
(232047, 'spell_hun_hardiness'),
(187708, 'spell_hun_hellcarver'), (212436, 'spell_hun_hellcarver'),
(34477, 'spell_hun_hunters_advantage'),
(191336, 'spell_hun_hunting_companion'),
(191335, 'spell_hun_hunting_companion_charge'),
(198670, 'spell_hun_piercing_shot'),
(232045, 'spell_hun_sparring'),
(193533, 'spell_hun_steady_focus'),
(201754, 'spell_hun_stomp'),
(207081, 'spell_hun_titans_thunder'),
(207097, 'spell_hun_titans_thunder_damage'),
(218635, 'spell_hun_titans_thunder_dire_frenzy'),
(207094, 'spell_hun_titans_thunder_periodic'),
(199921, 'spell_hun_trailblazer'),
(187131, 'spell_hun_vulnerable'),
(193455, 'spell_hun_way_of_the_cobra'),
(204147, 'spell_hun_windburst'),
(203755, 'spell_hun_aspect_of_the_skylord'),
(203757, 'spell_hun_eagles_bite'),
(238125, 'spell_hun_echoes_of_ohnara'),
(238088, 'spell_hun_feet_of_wind'),
(191339, 'spell_hun_rapid_killing'),
(202746, 'spell_hun_survival_tactics'),
(203129, 'spell_hun_trueshot_mastery'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(19434, 'spell_hun_aimed_shot'),                  -- Aimed Shot: +50% on a target not yet damaged, Ranger's Finesse
(75, 'spell_hun_big_game_hunter'),                -- Auto Shot: Big Game Hunter critical strike chance
(193455, 'spell_hun_big_game_hunter'),            -- Cobra Shot: Big Game Hunter critical strike chance
(19434, 'spell_hun_careful_aim'),                 -- Careful Aim: critical strike chance above 80% health and the bleed 63468
(185358, 'spell_hun_careful_aim'),
(212621, 'spell_hun_careful_aim'),
(2643, 'spell_hun_careful_aim'),
(202589, 'spell_hun_dragonscale_armor'),          -- Dragonscale Armor (honor talent): magical periodic damage reduced
(194859, 'spell_hun_dragonsfire_conflagration'),  -- Dragonsfire Grenade: the flames scorching the enemies near the victim
(194858, 'spell_hun_dragonsfire_grenade'),
(212679, 'spell_hun_explosive_shot_detonate'),    -- Explosive Shot: Detonate!
(3355, 'spell_hun_freezing_trap'),                -- Freezing Trap: Frozen Wake (Expert Trapper) when it ends
(203337, 'spell_hun_freezing_trap'),
(232047, 'spell_hun_hardiness'),                  -- Hardiness (honor talent)
(187708, 'spell_hun_hellcarver'),                 -- Carve: Hellcarver (artifact)
(212436, 'spell_hun_hellcarver'),                 -- Butchery: Hellcarver (artifact)
(34477, 'spell_hun_hunters_advantage'),           -- Misdirection: Hunter's Advantage (artifact)
(191336, 'spell_hun_hunting_companion'),          -- Hunting Companion on the pet: chance from the mastery and Aspect of the Eagle
(191335, 'spell_hun_hunting_companion_charge'),   -- Hunting Companion: the Mongoose Bite charge
(198670, 'spell_hun_piercing_shot'),              -- Piercing Shot: damage follows the Focus spent
(232045, 'spell_hun_sparring'),                   -- Sparring (honor talent)
(193533, 'spell_hun_steady_focus'),               -- Steady Focus: state of the "two times in a row" count
(201754, 'spell_hun_stomp'),                      -- Stomp (Dire Beast): scales with the hunter's attack power
(207081, 'spell_hun_titans_thunder'),             -- Titan's Thunder: pets and Dire Beasts
(207097, 'spell_hun_titans_thunder_damage'),
(218635, 'spell_hun_titans_thunder_dire_frenzy'),
(207094, 'spell_hun_titans_thunder_periodic'),
(199921, 'spell_hun_trailblazer'),                -- Trailblazer
(187131, 'spell_hun_vulnerable'),                 -- Vulnerable: Marked for Death (artifact) critical strike chance
(193455, 'spell_hun_way_of_the_cobra'),           -- Cobra Shot: Way of the Cobra
(204147, 'spell_hun_windburst'),                  -- Windburst: Mark of the Windrunner (artifact)
(203755, 'spell_hun_aspect_of_the_skylord'),      -- procs gated to the one spell their tooltip names
(203757, 'spell_hun_eagles_bite'),
(238125, 'spell_hun_echoes_of_ohnara'),
(238088, 'spell_hun_feet_of_wind'),
(191339, 'spell_hun_rapid_killing'),
(202746, 'spell_hun_survival_tactics'),
(203129, 'spell_hun_trueshot_mastery');

-- Mastery: Hunting Companion (191334): the hunter's passive puts Hunting Companion (191336) on the pet
DELETE FROM `spell_pet_auras` WHERE `spell` = 191334 AND `effectId` = 0 AND `pet` = 0;
INSERT INTO `spell_pet_auras` (`spell`, `effectId`, `pet`, `aura`) VALUES
(191334, 0, 0, 191336);
