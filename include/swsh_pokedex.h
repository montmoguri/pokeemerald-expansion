#ifndef GUARD_SWSH_POKEDEX_H
#define GUARD_SWSH_POKEDEX_H

#define SWSH_POKEDEX                            TRUE                        // use the SwSh pokedex

#define SWSH_DEX_HABITAT_ACCESS_FROM_LIST   (SWSH_POKEDEX && TRUE)          // opens habitat page from dex list with Start
#define SWSH_DEX_HABITAT_GLOWS              (SWSH_POKEDEX && TRUE)          // shows habitat locations as glows and dots, like vanilla Emerald
                                                                            // shows gen 1 inspired markers if FALSE

#define SWSH_DEX_ENCOUNTER_INFO_ALWAYS_ON   (SWSH_POKEDEX && TRUE)          // keeps the encounter pop-up on screen instead of frequent sliding in/out
                                                                            // no effect with ENCOUNTER_TYPE_ACTIVE_ONLY
#define SWSH_DEX_ENCOUNTER_TYPE_ACTIVE_ONLY (SWSH_POKEDEX && FALSE)         // hides the icons of unavailable encounter types
                                                                            // dimmed if FALSE
#define SWSH_DEX_ENCOUNTER_TIME             (OW_TIME_OF_DAY_ENCOUNTERS && FALSE)    // switches between encounter types and times of day with L

#define SWSH_DEX_FORMS                      (SWSH_POKEDEX && TRUE)          // shows alternate forms (gender, mega, gmax, regionals, etc.)
#define SWSH_DEX_FORMS_GENDER               (SWSH_DEX_FORMS && TRUE)        // shows male/female forms (defaults to male if FALSE)
#define SWSH_DEX_FORMS_REGIONAL             (SWSH_DEX_FORMS && TRUE)        // shows regional variants
#define SWSH_DEX_FORMS_FUSION               (SWSH_DEX_FORMS && TRUE)        // shows fusions (Kyurem, Necrozma, and Calyrex) and Necrozma ultra burst
#define SWSH_DEX_FORMS_MEGA                 (SWSH_DEX_FORMS && TRUE)        // shows mega and primal forms
#define SWSH_DEX_FORMS_GMAX                 (SWSH_DEX_FORMS && TRUE)        // shows gigantamax forms
#define SWSH_DEX_FORMS_TERA                 (SWSH_DEX_FORMS && TRUE)        // shows tera forms (Ogerpon and Terapagos)
#define SWSH_DEX_FORMS_PIKACHU              (SWSH_DEX_FORMS && FALSE)       // shows cosplay and cap Pikachu
#define SWSH_DEX_FORMS_OTHER                (SWSH_DEX_FORMS && TRUE)        // shows all other forms (Rotom, Deoxys, Castform, etc.), except those of sBaseOnlyDexSpecies

#define SWSH_DEX_MON_SHADOW                 (SWSH_POKEDEX && TRUE)          // shows a shadow behind the mon sprite
#define SWSH_DEX_MON_IDLE_ANIMS             (SWSH_POKEDEX && TRUE)          // replays the mon animation while idle
#define SWSH_DEX_MON_IDLE_ANIMS_FRAMES      300                             // frames between idle animations

void CB2_OpenPokedex_SwSh(void);

#endif // GUARD_SWSH_POKEDEX_H
