-- Racial abilities: bindings for the racial scripts added to spell_generic.cpp

-- Undead: Touch of the Grave (127802, triggered by 5227) - damage from attack power / spell power
-- Lightforged Draenei: Light's Judgment (256893, triggered by 255647) - damage from attack power / spell power
-- Nightborne: Arcane Pulse (260364) - damage from attack power / spell power
-- Goblin: Rocket Jump (69070) - applies No Feather Fall (79636)
-- Blood Elf: Arcane Torrent of Monk / Paladin / Demon Hunter / Priest - only the resource of the current specialization
-- Night Elf: Touch of Elune (154748) - Day (154796) / Night (154797) bonus
-- Highmountain Tauren: Rugged Tenacity (255659) - reduction from stamina
-- Void Elf: Entropic Embrace (256374) - bonus Shadowfrost damage (259756) / healing (259760)
-- Lightforged Draenei: Light's Reckoning (255652) - erupts (256896) when the owner dies
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(127802, 'spell_gen_touch_of_the_grave'),
(256893, 'spell_gen_lights_judgment'),
(260364, 'spell_gen_arcane_pulse'),
(69070, 'spell_gen_rocket_jump'),
(129597, 'spell_gen_arcane_torrent_resource'),
(155145, 'spell_gen_arcane_torrent_resource'),
(202719, 'spell_gen_arcane_torrent_resource'),
(232633, 'spell_gen_arcane_torrent_resource'),
(154748, 'spell_gen_touch_of_elune'),
(255659, 'spell_gen_rugged_tenacity'),
(256374, 'spell_gen_entropic_embrace'),
(255652, 'spell_gen_lights_reckoning'),
(256896, 'spell_gen_lights_reckoning_eruption'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(127802, 'spell_gen_touch_of_the_grave'),
(256893, 'spell_gen_lights_judgment'),
(260364, 'spell_gen_arcane_pulse'),
(69070, 'spell_gen_rocket_jump'),
(129597, 'spell_gen_arcane_torrent_resource'),
(155145, 'spell_gen_arcane_torrent_resource'),
(202719, 'spell_gen_arcane_torrent_resource'),
(232633, 'spell_gen_arcane_torrent_resource'),
(154748, 'spell_gen_touch_of_elune'),
(255659, 'spell_gen_rugged_tenacity'),
(256374, 'spell_gen_entropic_embrace'),
(255652, 'spell_gen_lights_reckoning'),
(256896, 'spell_gen_lights_reckoning_eruption');

-- Light's Reckoning (255652) has no proc data of its own in the client data: proc when the owner dies (PROC_FLAG_DEATH)
DELETE FROM `spell_proc` WHERE `SpellId` = 255652;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(255652, 0, 0, 0, 0, 0, 0, 0x01000000, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0);
