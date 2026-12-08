#ifndef GFX_H
#define GFX_H
#include <gb/gb.h>
#include <stdint.h>
typedef struct { int8_t dx, dy; uint8_t tile, prop; } Part;
extern const uint8_t bg_tiles0[2016];
#define BG_N0 126
#define BG_N1 0
extern const uint8_t font_tiles[2032];
#define FONT_N 127
extern const uint8_t sp_tiles[3008];
#define SP_CELLS 94
extern const uint8_t room_map[360];
extern const uint8_t room_attr[360];
extern const uint8_t title_map[360];
extern const uint8_t title_attr[360];
extern const uint8_t croq_vt[16];
extern const uint8_t croq_va[16];
extern const uint8_t eau_vt[16];
extern const uint8_t eau_va[16];
extern const uint8_t lit_vt[16];
extern const uint8_t lit_va[16];
extern const uint8_t puddle_t[2];
extern const uint8_t puddle_a[2];
extern const uint16_t bg_pal[32];
extern const uint16_t sp_pal[32];
extern const uint16_t sky_t[16];
extern const int8_t sin_t[144];
extern const uint8_t clock_face[576];
extern const Part parts[144];
#define C_IDLE_S 0
#define C_IDLE_N 8
#define C_WALK0_S 8
#define C_WALK0_N 8
#define C_WALK1_S 16
#define C_WALK1_N 8
#define C_EAT0_S 24
#define C_EAT0_N 7
#define C_EAT1_S 31
#define C_EAT1_N 7
#define C_ANGRY0_S 38
#define C_ANGRY0_N 8
#define C_ANGRY1_S 46
#define C_ANGRY1_N 8
#define C_HAPPY_S 54
#define C_HAPPY_N 8
#define C_PURR_S 62
#define C_PURR_N 8
#define C_SQUINT_S 70
#define C_SQUINT_N 8
#define C_MEOW_S 78
#define C_MEOW_N 8
#define C_SLEEP_S 86
#define C_SLEEP_N 7
#define G_STAND_S 93
#define G_STAND_N 6
#define G_WALK0_S 99
#define G_WALK0_N 6
#define G_WALK1_S 105
#define G_WALK1_N 6
#define G_UP_S 111
#define G_UP_N 6
#define G_PET_S 117
#define G_PET_N 6
#define G_OUCH_S 123
#define G_OUCH_N 6
#define X_HEART_S 129
#define X_HEART_N 1
#define X_Z_S 130
#define X_Z_N 1
#define X_SPARK_S 131
#define X_SPARK_N 1
#define X_SLASH_S 132
#define X_SLASH_N 1
#define X_CURSOR_S 133
#define X_CURSOR_N 1
#define X_ICROQ_S 134
#define X_ICROQ_N 1
#define X_IEAU_S 135
#define X_IEAU_N 1
#define X_ILIT_S 136
#define X_ILIT_N 1
#define X_IDODO_S 137
#define X_IDODO_N 1
#define X_BUBBLE_S 138
#define X_BUBBLE_N 2
#define X_BCROQ_S 140
#define X_BCROQ_N 2
#define X_BEAU_S 142
#define X_BEAU_N 2
extern const uint8_t cat_fs[12];
extern const uint8_t cat_fn[12];
extern const uint8_t girl_fs[6];
extern const uint8_t girl_fn[6];
#define FC_IDLE 0
#define FC_WALK0 1
#define FC_WALK1 2
#define FC_EAT0 3
#define FC_EAT1 4
#define FC_ANGRY0 5
#define FC_ANGRY1 6
#define FC_HAPPY 7
#define FC_PURR 8
#define FC_SQUINT 9
#define FC_MEOW 10
#define FC_SLEEP 11
#define FG_STAND 0
#define FG_WALK0 1
#define FG_WALK1 2
#define FG_UP 3
#define FG_PET 4
#define FG_OUCH 5
extern const uint8_t T_HINT_A[3];
extern const uint8_t T_HINT_B[3];
extern const uint8_t L_SAUTER[7];
extern const uint8_t L_MANGER[7];
extern const uint8_t L_BOIRE[6];
extern const uint8_t L_LITIERE[8];
extern const uint8_t L_SIESTE[7];
extern const uint8_t L_CALIN[6];
extern const uint8_t L_REMPLIR[8];
extern const uint8_t L_NETTOYER[9];
extern const uint8_t L_ESSUYER[8];
extern const uint8_t L_MIAOU[6];
extern const uint8_t L_APPELER[8];
extern const uint8_t T_JOUR[5];
extern const uint8_t T_OBSERVE[21];
extern const uint8_t S_CHAT[18];
extern const uint8_t S_FILLE[19];
extern const uint8_t S_MIAOU[8];
extern const uint8_t S_VIENS[15];
extern const uint8_t S_DORT[17];
extern const uint8_t S_FLAQUE[21];
extern const uint8_t S_VOILA[11];
extern const uint8_t S_PASASSEZ[13];
extern const uint8_t S_PROPRE[14];
extern const uint8_t S_RESTE[15];
extern const uint8_t S_QCROQ[21];
extern const uint8_t S_QEAU[13];
extern const uint8_t S_QLIT[21];
extern const uint8_t S_OUI[12];
extern const uint8_t S_MANGE[11];
extern const uint8_t S_BOIT[10];
extern const uint8_t S_DEDANS[16];
extern const uint8_t S_VITE[13];
extern const uint8_t S_OCCUPE[10];
extern const uint8_t S_RONRON[10];
extern const uint8_t S_NOUVJOUR[18];
extern const uint8_t H_LIT1[21];
extern const uint8_t H_LIT2[20];
extern const uint8_t H_SALE1[20];
extern const uint8_t H_SALE2[21];
extern const uint8_t H_CROQ1[21];
extern const uint8_t H_REMP2[21];
extern const uint8_t H_EAU1[13];
extern const uint8_t H_FAIM1[21];
extern const uint8_t H_FAIM2[20];
extern const uint8_t H_PREV1[21];
extern const uint8_t H_PREV2[21];
extern const uint8_t H_JAUGE1[17];
extern const uint8_t H_JAUGE2[18];
extern const uint8_t D_CROQ[16];
extern const uint8_t D_EAU[9];
extern const uint8_t D_HEURE[13];
extern const uint8_t D_VETO[17];
extern const uint8_t D_BRAVO[8];
extern const uint8_t D_RATE[19];
extern const uint8_t Q_CROQ[73];
extern const uint8_t Q_SAC[69];
extern const uint8_t Q_BOL[79];
extern const uint8_t Q_JOURS[63];
extern const uint8_t Q_HEURE[15];
extern const uint8_t E_MUL[10];
extern const uint8_t E_SUB[10];
extern const uint8_t E_HEURE[34];
extern const uint8_t E_PILE[35];
extern const uint8_t F_VALIDER[11];
extern const uint8_t F_CONT[14];
extern const uint8_t U_G[3];
extern const uint8_t U_ML[4];
extern const uint8_t C_VRAI[5];
extern const uint8_t C_FAUX[5];
extern const uint8_t B_FIN[12];
extern const uint8_t B_REPAS[6];
extern const uint8_t B_BOIRE[9];
extern const uint8_t B_CALIN[7];
extern const uint8_t B_GRIFFE[10];
extern const uint8_t B_ACC[10];
extern const uint8_t B_DEFI[6];
extern const uint8_t B_VETO[18];
extern const uint8_t B_T1[34];
extern const uint8_t B_T2[36];
extern const uint8_t B_T3[35];
extern const uint8_t B_T4[29];
extern const uint8_t B_DEMAIN[35];
extern const uint8_t P_PAUSE[6];
extern const uint8_t P_1[18];
extern const uint8_t P_2[16];
extern const uint8_t P_3[31];
extern const uint8_t I_SUB[18];
extern const uint8_t I_START[21];
extern const uint8_t I_REC[9];
extern const uint8_t I_BLANK[21];
extern const uint8_t VQ0[57];
extern const uint8_t VE0[44];
extern const uint8_t VQ1[57];
extern const uint8_t VE1[43];
extern const uint8_t VQ2[72];
extern const uint8_t VE2[42];
extern const uint8_t VQ3[76];
extern const uint8_t VE3[45];
extern const uint8_t VQ4[75];
extern const uint8_t VE4[44];
extern const uint8_t VQ5[61];
extern const uint8_t VE5[40];
extern const uint8_t VQ6[71];
extern const uint8_t VE6[40];
extern const uint8_t VQ7[59];
extern const uint8_t VE7[49];
extern const uint8_t VQ8[54];
extern const uint8_t VE8[43];
extern const uint8_t VQ9[64];
extern const uint8_t VE9[42];
extern const uint8_t VQ10[72];
extern const uint8_t VE10[47];
extern const uint8_t VQ11[53];
extern const uint8_t VE11[42];
extern const uint8_t VQ12[41];
extern const uint8_t VE12[44];
extern const uint8_t VQ13[62];
extern const uint8_t VE13[47];
extern const uint8_t VQ14[62];
extern const uint8_t VE14[47];
extern const uint8_t VQ15[77];
extern const uint8_t VE15[35];
extern const uint8_t* const veto_q[16];
extern const uint8_t* const veto_e[16];
#define VETO_N 16
extern const uint8_t veto_a[16];
#define T_SP 128
#define T_BACK 238
#define T_LINE 239
#define T_HEART 235
#define T_STAR 236
#define T_STAR0 237
#define T_ICON0 240
#define T_BANG 245
#define T_BAR0 246
#endif
