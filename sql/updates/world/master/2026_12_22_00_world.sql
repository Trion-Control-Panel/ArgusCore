-- Hunter spell pass: script bindings (spell_hunter.cpp)

-- Beast Cleave: the Multi-Shot tie-in was bound to the passive itself (115939), whose AfterCast never runs when Multi-Shot
-- is cast, so the pet never got the cleave proc. It belongs on Multi-Shot (2643).
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((115939, 'spell_hun_beast_cleave'), (2643, 'spell_hun_beast_cleave'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(2643, 'spell_hun_beast_cleave');

-- Removed scripts: Steady Shot (56641) does not exist in 7.3.5 and "Cobra Shot / Steady Shot extend Concussive Shot" is a
-- later expansion's mechanic, so both classes were dead code.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((193455, 'spell_hun_concussive_shot'), (56641, 'spell_hun_concussive_shot'), (56641, 'spell_hun_steady_shot'));

-- A Murder of Crows: the Survival version (206505) is the same periodic dummy as 131894
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((206505, 'spell_hun_a_murder_of_crows'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(206505, 'spell_hun_a_murder_of_crows');

-- Newly ported scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((90355, 'spell_hun_ancient_hysteria'),
(186387, 'spell_hun_bursting_shot'),
(883, 'spell_hun_call_pet'), (83242, 'spell_hun_call_pet'), (83243, 'spell_hun_call_pet'), (83244, 'spell_hun_call_pet'), (83245, 'spell_hun_call_pet'),
(120679, 'spell_hun_dire_beast'),
(217200, 'spell_hun_dire_frenzy'),
(16827, 'spell_hun_pet_basic_attack'), (17253, 'spell_hun_pet_basic_attack'), (49966, 'spell_hun_pet_basic_attack'),
(194386, 'spell_hun_volley'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(90355, 'spell_hun_ancient_hysteria'),   -- Ancient Hysteria (Core Hound): Sated-family lockout
(186387, 'spell_hun_bursting_shot'),     -- Bursting Shot: disorient 224729
(883, 'spell_hun_call_pet'),             -- Call Pet 1-5: not usable with Lone Wolf
(83242, 'spell_hun_call_pet'),
(83243, 'spell_hun_call_pet'),
(83244, 'spell_hun_call_pet'),
(83245, 'spell_hun_call_pet'),
(120679, 'spell_hun_dire_beast'),        -- Dire Beast: summon, Focus, Bestial Wrath cooldown
(217200, 'spell_hun_dire_frenzy'),       -- Dire Frenzy: pet attacks, Focus, Bestial Wrath cooldown
(16827, 'spell_hun_pet_basic_attack'),   -- Claw
(17253, 'spell_hun_pet_basic_attack'),   -- Bite
(49966, 'spell_hun_pet_basic_attack'),   -- Smack
(194386, 'spell_hun_volley');            -- Volley: Focus cost per volley
