-- spell_script_names: 30 bindings to spells that are not in 7.3.5.
--
-- Every spell id below is above the highest id of Spell.db2 7.3.5.26972 (263166) and is not a `serverside_spell`
-- either, so the loader can never attach the script: these are Battle for Azeroth, Shadowlands, Dragonflight and The
-- War Within spells (264178 Demonbolt ... 471195 Lay on Hands).
-- Only the binding to the later spell goes. Where the same script is also bound to a 7.3.5 spell, that row stays:
--   spell_dru_new_moon / half_moon / full_moon (202767 / 202768 / 202771), spell_mage_alter_time_aura / _active
--   (110909 / 127140), spell_pal_judgment (20271), spell_pal_lay_on_hands (633), spell_rog_roll_the_bones (193316),
--   spell_sha_aftershock (210707), spell_sha_lava_crit_chance (51505, 77451), spell_sha_mastery_elemental_overload_proc
--   (45284, 45297, 77451, 120588, 219271), spell_sha_restorative_mists (114083), spell_sha_thorims_invocation_primer
--   (188196, 188443), spell_warl_deaths_embrace_dots (980, 146739, 233490, 233496 - 233499), spell_warl_demonbolt (157695).
-- Scripts that lose their only binding: spell_gen_ancestral_call (the one with a C++ class - Mag'har orc racial of
-- 8.0), and spell_hun_scrappy, spell_mage_tempest_barrier, spell_pal_a_just_reward, spell_pal_art_of_war,
-- spell_pal_divine_auxiliary, spell_pal_final_verdict, spell_pal_steed_of_liberty, spell_rog_premeditation_proc,
-- spell_sha_ice_strike, spell_sha_ice_strike_proc, spell_sha_thorims_invocation (no C++ class in this core).
-- Rows: 30 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `spell_script_names` WHERE `spell_id` IN
    (264178, 267344, 273221, 274281, 274282, 274283, 274738, 275773, 275779, 285452, 285466, 294020, 315508, 316099, 342240,
     342246, 342247, 343173, 343527, 343721, 382289, 383328, 384444, 452201, 459533, 466467, 469304, 469411, 471195);
