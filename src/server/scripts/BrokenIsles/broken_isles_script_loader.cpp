/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// This is where scripts' loading functions should be declared:

void AddSC_zone_dalaran_broken_isle();
void AddSC_zone_mardum();
void AddSC_zone_vault_of_the_wardens();
void AddSC_zone_azsuna();

// Maw of Souls
void AddSC_boss_ymiron_the_fallen_king();
void AddSC_instance_maw_of_souls();

// Trial of Valor
void AddSC_boss_guarm();
void AddSC_boss_odyn_tov();
void AddSC_boss_helya_tov();
void AddSC_trial_of_valor();
void AddSC_instance_trial_of_valor();

// Black Rook Hold
void AddSC_boss_amalgam_of_souls();
void AddSC_instance_black_rook_hold();

// Eye of Azshara
void AddSC_instance_eye_of_azshara();
void AddSC_boss_warlord_parjesh();
void AddSC_boss_lady_hatecoil();
void AddSC_boss_king_deepbeard();
void AddSC_boss_serpentrix();
void AddSC_boss_wrath_of_azshara();
void AddSC_eye_of_azshara_trash();

// Emerald Nightmare
void AddSC_instance_emerald_nightmare();
void AddSC_boss_nythendra();
void AddSC_boss_ilgynoth();
void AddSC_boss_ursoc();
void AddSC_boss_dragons_of_nightmare();
void AddSC_areatrigger_emerald_nightmare();
void AddSC_boss_elerethe_renferal();

// Broken Shore scenario
void AddSC_broken_shore_alliance_forces();
void AddSC_broken_shore_dread_commander();
void AddSC_broken_shore_krosus();
void AddSC_scenario_broken_shore();

// Orderhalls
void AddSC_orderhall_warrior();
void AddSC_orderhall_rogue();
void AddSC_orderhall_priest();
void AddSC_orderhall_demon_hunter();
void AddSC_orderhall_death_knight();
void AddSC_orderhall_warlock();
void AddSC_instance_dreadscar_rift_scenario();
void AddSC_instance_felsoul_hold();

// The name of this function should match:
// void Add${NameOfDirectory}Scripts()
void AddBrokenIslesScripts()
{
    AddSC_zone_dalaran_broken_isle();
    AddSC_zone_mardum();
    AddSC_zone_vault_of_the_wardens();
    AddSC_zone_azsuna();

    // Maw of Souls
    AddSC_boss_ymiron_the_fallen_king();
    AddSC_instance_maw_of_souls();

    // Trial of Valor
    AddSC_boss_guarm();
    AddSC_boss_odyn_tov();
    AddSC_boss_helya_tov();
    AddSC_trial_of_valor();
    AddSC_instance_trial_of_valor();

    // Black Rook Hold
    AddSC_boss_amalgam_of_souls();
    AddSC_instance_black_rook_hold();

    // Eye of Azshara
    AddSC_instance_eye_of_azshara();
    AddSC_boss_warlord_parjesh();
    AddSC_boss_lady_hatecoil();
    AddSC_boss_king_deepbeard();
    AddSC_boss_serpentrix();
    AddSC_boss_wrath_of_azshara();
    AddSC_eye_of_azshara_trash();

    // Emerald Nightmare
    AddSC_instance_emerald_nightmare();
    AddSC_boss_nythendra();
    AddSC_boss_ilgynoth();
    AddSC_boss_ursoc();
    AddSC_boss_dragons_of_nightmare();
    AddSC_areatrigger_emerald_nightmare();
    AddSC_boss_elerethe_renferal();

    // Broken Shore scenario
    AddSC_broken_shore_alliance_forces();
    AddSC_broken_shore_dread_commander();
    AddSC_broken_shore_krosus();
    AddSC_scenario_broken_shore();

    // Orderhalls
    AddSC_orderhall_warrior();
    AddSC_orderhall_rogue();
    AddSC_orderhall_priest();
    AddSC_orderhall_demon_hunter();
    AddSC_orderhall_death_knight();
    AddSC_orderhall_warlock();
    AddSC_instance_dreadscar_rift_scenario();
    AddSC_instance_felsoul_hold();
}
