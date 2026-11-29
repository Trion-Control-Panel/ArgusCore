-- Warlock/Demonology: Wild Imp (55659 from Hand of Gul'dan 104317 and Impending Doom 196271, 99737 from
-- Improved Dreadstalkers 196273 / 196274) had no AI and never cast Fel Firebolt (104318).
-- npc_pet_warlock_wild_imp (pet_warlock.cpp) casts it at the owner's target.
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_warlock_wild_imp' WHERE `entry` IN (55659, 99737);
