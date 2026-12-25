/*
 * O estado da batalha e as ajudas que todo banco usa. As variaveis e as funcoes daqui moram no
 * codigo compartilhado (core.c), copiado em todo banco de codigo: um chefe as chama direto.
 */
#ifndef GAME_H
#define GAME_H

#include "snes.h"
#include "gfx.h"
#include "sfx.h"
#include "strings.h"

#define TA(t, a) ((t) | ((u16)(a) << 8))
#define FASE_QUADROS 1200          /* Fase::kDuracao = 20 s */
#define NOTA_INICIAL 4000          /* toda prova comeca em 40 */
#define TGT(p) ((u16)((p) + 1) << 8)
#define MUSICA_LIGA 0xF0
#define MUSICA_PARA 0xF1

/* ---- quem joga e o que */
extern u8 nplayers, materia, boss_id;
extern u16 pad[2], pad_old[2], pad_new[2];

/* ---- a batalha */
extern u16 nota;                   /* centesimos */
extern u8 hits_taken, phase, phase_hit, result, target, alt, boss_flash, boss_hidden;
extern u8 boss_fala;               /* quadros que ele ainda fica com o braco erguido */
extern u16 phase_t, boss_t;
extern s16 boss_px, boss_py;       /* o centro do professor, em pixels */
extern u8 inv[2], moving[2], focus[2], extra[2], hr[2];
extern u16 answered, covers, spent, team_hits;
extern u16 tiros, de_perto;        /* as Duvidas lancadas e os acertos com "!!" (as mencoes) */
extern u8 dificil;                 /* 1 no Dificil: os tiros do professor correm 1/4 mais */
extern u8 orientador;              /* o boss_id do orientador do TCC; 255 = nenhum */

/* o roteiro da prova, que o begin do chefe pode mudar (o padrao: 3 fases de 20 s e o exame) */
extern u8 fases_n, tem_exame;
extern u16 fase_quadros;

/* o que os chefes mudam nos alunos */
extern u8 p_slow[2];               /* quadros andando devagar (a regra de CSS pesa) */
extern u8 p_freeze[2];             /* quadros travado (o alert() do JavaScript) */
extern u16 p_elixir[2];            /* quadros com o Elixir */
extern u8 rigor;                  /* no semestre: cada grau tira 15% mais nota por acerto sofrido */
extern u16 gain_mult;              /* o ganho dos acertos no professor, em 1/256 */
extern u8 boss_pal;                /* a paleta do professor (2; 7 = lampejo) */

/* o evento que o chefe esta vendo (boss_event) */
extern u8 evc_t, evc_a, evc_used;
extern u16 evc_b;
extern s16 evc_x, evc_y;

/* ---- efeitos */
#define MAXFX 12
#define FX_RISE 1
#define FX_VALEU 2
#define FX_SPARK 3
#define FX_SINAL 4
extern u8 fx_type[MAXFX], fx_t[MAXFX];
extern s16 fx_x[MAXFX], fx_y[MAXFX];
extern u16 fx_tile[MAXFX];

extern char nbuf[12];
extern u8 msg_t, hud_dirty;

/* ---- ajudas (core.c) */
u16 rnd(void);
s16 cosm(u8 a, s16 r);             /* cos(a) * r */
s16 sinm(u8 a, s16 r);
u8 slen(const char* s);
void txt(u8 x, u8 y, u8 pal, const char* s);
void txtc(u8 y, u8 pal, const char* s);
void putch(u8 x, u8 y, u8 pal, u8 ch);
void clear_row(u8 y);
void clear_cols(u8 x, u8 y, u8 n);
void fmt_nota(u16 n);
void fmt_u(u16 v);
void spr(s16 x, s16 y, u16 ta, u8 big);
/* n pontos (sprites 8x8) de (x0, y0) a (x1, y1), que andam */
void pontilha(s16 x0, s16 y0, s16 x1, s16 y1, u8 n, u16 ta);
void play(u8 id, u8 ch);
void message(const char* s, u8 pal);
void fire1(s16 x, s16 y, u8 ang, u8 spd, u16 kind, u16 flags);
u8 aim_at(s16 x, s16 y, u8 p);
void fan(s16 x, s16 y, u8 center, u8 n, u8 step, u8 spd, u16 kind, u16 flags);
void ring(s16 x, s16 y, u8 n, u8 start, u8 spd, u16 kind, u16 flags);
u8 pick_target(void);
void add_nota(u16 raw);
void sub_nota(u16 loss);
void take_hit(u8 p);
void fx_add(u8 type, s16 x, s16 y, u16 tile, u8 life);
void set_cg(const u16* cols, u8 index, u8 n);
s16 ppx(u8 p);                     /* o centro do aluno, em pixels */
s16 ppy(u8 p);
u8 nearest_player(s16 x, s16 y);
void boss_sound(void);
void kill_bullets(void);
u8 solta(s16 x, s16 y, s16 vx, s16 vy, u16 kind, u16 flags);  /* velocidade em 12.4; 255 = cheio */
void dirige(u8 slot, u8 ang, u8 spd);          /* muda o rumo de um projetil */
void golpe(s16 x0, s16 y0, s16 x1, s16 y1);    /* machuca o aluno dentro do retangulo */

/* o professor: seis pecas de 16x16 seguidas, na segunda tabela de sprites (atributo | 1) */
#define T_PROF 0xC0

/* ---- o placar: uma linha montada aos pedacos */
extern char ps[34];
extern u8 ps_n;
void ps_reset(void);
void ps_add(const char* s);
void ps_ch(u8 c);
void ps_num(s16 v);
void placar(u8 row, u8 pal);

/* ---- o BG2 em tiles de 8 px, com o kit (BG_*) nas paletas 3 azul, 4 amarela, 5 vermelha,
 * 6 verde e 7 cinza. As escritas entram numa fila que o vblank esvazia. */
#define PAL_AZUL 3
#define PAL_AVISO 4
#define PAL_PERIGO 5
#define PAL_VERDE 6
#define PAL_CINZA 7
void bg2n(u8 x, u8 y, u8 n, u8 vertical, u8 tile, u8 pal);
void bg2_ret(u8 x, u8 y, u8 w, u8 h, u8 tile, u8 pal);
void bg2_caixa(u8 x, u8 y, u8 w, u8 h, u8 pal);
void bg2_limpa(void);

/* as faixas de perigo (prof.h): moram aqui para o bot dos testes as ver pelo nome */
#define MAXFA 10
extern u8 fa_x[MAXFA], fa_y[MAXFA], fa_w[MAXFA], fa_h[MAXFA], fa_av[MAXFA], fa_on[MAXFA], fa_volta[MAXFA];

#endif
