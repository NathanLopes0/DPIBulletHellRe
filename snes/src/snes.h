/* O que o assembly (crt0.s) oferece ao C. */
#ifndef SNES_H
#define SNES_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u16;
typedef int s16;

#define REG(a) (*(volatile u8*)(a))

/* botoes ($4218) */
#define K_B      0x8000
#define K_Y      0x4000
#define K_SELECT 0x2000
#define K_START  0x1000
#define K_UP     0x0800
#define K_DOWN   0x0400
#define K_LEFT   0x0200
#define K_RIGHT  0x0100
#define K_A      0x0080
#define K_X      0x0040
#define K_L      0x0020
#define K_R      0x0010

#define MAXB 72
#define MAXS 12
#define F_ALIVE   0x0001
#define F_DESTR   0x0002
#define F_PROMISE 0x0004
#define F_NEEDAIM 0x0008
#define F_GRAV    0x0010
#define F_BIG     0x0020
#define F_HARMLESS 0x0040
#define F_SOLID   0x0080
#define F_TGT1    0x0100
#define F_TGT2    0x0200

#define EV_BOSSHIT 1
#define EV_PLAYERHIT 2
#define EV_DESTR 3
#define EV_T2HIT 5

/* assets (assets.s) */
#define AS_CORREDOR 0
#define AS_CORREDOR_MAP 1
#define AS_LOGO 2
#define AS_LOGO_MAP 3
#define AS_FONT 4
#define AS_OBJ_LUCAS 5
#define AS_OBJ_ANDRE 6
#define AS_OBJ_GRADE 7
#define AS_CG_TITLE 8
#define AS_CG_LUCAS 9
#define AS_CG_ANDRE 10
#define AS_CG_GRADE 11
#define AS_ED_LUCAS 12
#define AS_ED_LUCAS_MAP 13
#define AS_ED_ANDRE 14
#define AS_ED_ANDRE_MAP 15
#define AS_DIV 16
#define AS_VETOR 17
#define AS_VETOR_MAP 18
#define AS_GRADE_LIN 19
#define AS_GRADE_LIN_MAP 20

extern volatile u16 frame_count, joy1, joy2, nmi_ready, bright;
extern u16 bg1_vofs, bg1_hofs, bg2_vofs, bg2_hofs, flash_r, flash_g, flash_b;
extern u16 bg3_map[32 * 28];
extern u8 bg3_dirty[32];
extern u16 arg0, arg1, arg2;

extern s16 bx[MAXB], by[MAXB], bvx[MAXB], bvy[MAXB];
extern u16 bk[MAXB], bf[MAXB], bt[MAXB];
extern s16 sx[MAXS], sy[MAXS];
extern u16 sk[MAXS], sa[MAXS];
extern s16 px[2], py[2];
extern u16 pcol[2], pshield[2];
extern s16 bossx, bossy;
extern u16 boss_on;
extern s16 wave_x, wave_y;
extern u16 wave_r, wave_cleared, shield_kills, need_aim, bullet_count;
extern u16 ev_n;
extern u16 ev_t[16], ev_a[16], ev_b[16];
extern s16 ev_x[16], ev_y[16];

extern s16 sp_x, sp_y;
extern u16 sp_ang, sp_spd, sp_kind, sp_flags, sp_ret;
extern s16 aim_x0, aim_y0, aim_x1, aim_y1;
extern u16 aim_ret;
extern s16 ox, oy;
extern u16 ot, osz;
extern u16 sfx_id, sfx_ch;
extern u8 save_buf[80];
extern u16 t2_on;
extern s16 t2x, t2y;
extern u16 t2hw, t2hh;
extern u16 bg2_patch[16 * 10];
extern u16 bg2_dirty;
extern u16 cg_buf[16];
extern u16 cg_index, cg_len, cg_dirty;
extern volatile u16 lag_frames;
extern const u16 pal_editor[27];

extern const s8 costab[256];
extern const u8 curvatab[51];

void wait_frame(void);
void vram_load(void);
void cgram_load(void);
void vram_fill(void);
void bg3_upload(void);
void oam_begin(void);
void oam_put(void);
void oam_finish(void);
void spawn(void);
void aim_angle(void);
void engine_update(void);
void sfx(void);
void sram_read(void);
void sram_write(void);

/* as entradas dos chefes, em outros bancos (far.s) */
void far_lucas_begin(void);
void far_lucas_phase(void);
void far_lucas_update(void);
void far_lucas_draw(void);
void far_lucas_event(void);
void far_lucas_end(void);
void far_andre_begin(void);
void far_andre_phase(void);
void far_andre_update(void);
void far_andre_draw(void);
void far_andre_event(void);
void far_andre_end(void);

#endif
