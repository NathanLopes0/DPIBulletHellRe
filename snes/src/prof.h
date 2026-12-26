/*
 * O que os professores novos tem em comum. E um cabecalho de funcoes estaticas de proposito: cada
 * chefe mora no banco dele e leva a propria copia, e o cc65 joga fora as que ele nao usa.
 *
 * O arquivo do chefe inclui game.h e este, depois dos #pragma dos segmentos.
 */
#ifndef PROF_H
#define PROF_H

#include <string.h>

#define NUM(d) TA(T_NUM0 + (d), A_NUM0)

/* ------------------------------------------------------------------ o professor anda */
static s16 alvo_x, alvo_y;

static void anda(u8 v) {
    if (boss_px < alvo_x - v) boss_px += v; else if (boss_px > alvo_x + v) boss_px -= v; else boss_px = alvo_x;
    if (boss_py < alvo_y) ++boss_py; else if (boss_py > alvo_y) --boss_py;
}

static void vai(s16 x, s16 y) {
    alvo_x = x;
    alvo_y = y;
}

/* um lugar novo entre x = 56 e 200, a cada 'cada' quadros */
static void passeia(u8 cada, s16 y) {
    if (!alvo_x) vai(128, y);
    if (!(boss_t % cada)) vai(56 + (rnd() & 127) + (rnd() & 15), y);
    anda(1);
}

/* balanca de um lado para o outro */
static void balanca(u8 amp, s16 y) {
    boss_px = 128 + cosm((u8)(boss_t >> 1), amp);
    boss_py = y + (costab[(u8)(boss_t << 1)] >> 5);
}

/* um leque mirado, a pergunta de sempre */
static void pergunta(u8 n, u8 passo, u8 v, u16 kind) {
    u8 p = pick_target();
    fan(boss_px, boss_py + 8, aim_at(boss_px, boss_py + 8, p), n, passo, v, kind, TGT(p));
    boss_sound();
}

static u16 sorteia(u16 n) {
    return (rnd() >> 3) % n;
}

/* ------------------------------------------------------------------ as faixas: um pedaco do campo
 * que acende em amarelo, avisa, e entao machuca quem esta dentro (em tiles de 8 px) */
static u8 faixa(u8 x, u8 y, u8 w, u8 h, u8 aviso, u8 dura, u8 volta, u8 pal_volta) {
    u8 i;
    for (i = 0; i < MAXFA; ++i) {
        if (fa_on[i]) continue;
        fa_x[i] = x; fa_y[i] = y; fa_w[i] = w; fa_h[i] = h;
        fa_av[i] = aviso;
        fa_on[i] = dura;
        fa_volta[i] = volta | (pal_volta << 5);
        bg2_ret(x, y, w, h, BG_DENSO, PAL_AVISO);
        return i;
    }
    return 255;
}

static void faixas(void) {
    u8 i;
    s16 x, y;
    for (i = 0; i < MAXFA; ++i) {
        if (!fa_on[i]) continue;
        if (fa_av[i]) {
            if (!--fa_av[i]) {
                bg2_ret(fa_x[i], fa_y[i], fa_w[i], fa_h[i], BG_CHEIO, PAL_PERIGO);
                play(SFX_DISPARO_B, 1);
            }
            continue;
        }
        x = (s16)fa_x[i] << 3;
        y = (s16)fa_y[i] << 3;
        golpe(x, y, x + ((s16)fa_w[i] << 3), y + ((s16)fa_h[i] << 3));
        if (!--fa_on[i]) bg2_ret(fa_x[i], fa_y[i], fa_w[i], fa_h[i], fa_volta[i] & 31, fa_volta[i] >> 5);
    }
}

static u8 faixas_livres(void) {
    u8 i;
    for (i = 0; i < MAXFA; ++i) if (fa_on[i]) return 0;
    return 1;
}

static void faixas_zera(void) {
    memset(fa_on, 0, sizeof fa_on);
    memset(fa_av, 0, sizeof fa_av);
}

/* ------------------------------------------------------------------ Duvidas contra uma caixa: some
 * com as que entram nela; devolve quantas (0 a 12) */
static u8 come_tiros(s16 x0, s16 y0, s16 x1, s16 y1) {
    u8 i, n = 0;
    s16 x, y;
    x0 <<= 4; y0 <<= 4; x1 <<= 4; y1 <<= 4;
    for (i = 0; i < MAXS; ++i) {
        if (!sa[i]) continue;
        x = sx[i];
        y = sy[i];
        if (x >= x0 && x < x1 && y >= y0 && y < y1) {
            sa[i] = 0;
            ++n;
        }
    }
    return n;
}

/* some com os projeteis dentro da caixa (metade dos lugares por quadro) */
static u8 come_projeteis(s16 x0, s16 y0, s16 x1, s16 y1) {
    u8 i = (u8)(frame_count & 1), n = 0;
    s16 x, y;
    x0 <<= 4; y0 <<= 4; x1 <<= 4; y1 <<= 4;
    for (; i < MAXB; i += 2) {
        if (!(bf[i] & F_ALIVE) || (bf[i] & F_SOLID)) continue;
        x = bx[i];
        if (x < x0 || x >= x1) continue;
        y = by[i];
        if (y < y0 || y >= y1) continue;
        bf[i] = 0;
        ++n;
    }
    return n;
}

/* o aluno mais perto de (x, y) esta a menos de d pixels? devolve 1 + o numero dele */
static u8 encosta(s16 x, s16 y, s16 d) {
    u8 p;
    s16 e;
    for (p = 0; p < nplayers; ++p) {
        e = ppx(p) - x; if (e < 0) e = -e;
        if (e >= d) continue;
        e = ppy(p) - y; if (e < 0) e = -e;
        if (e < d) return p + 1;
    }
    return 0;
}

/* um projetil que persegue: vira no maximo 'giro' por chamada. O angulo fica em bt[slot]. */
static void persegue(u8 slot, u8 giro, u8 v) {
    u8 a = (u8)bt[slot], b, p;
    s8 d;
    s16 x = bx[slot] >> 4, y = by[slot] >> 4;
    p = nearest_player(x, y);
    b = aim_at(x, y, p);
    d = (s8)(b - a);
    if (d > (s8)giro) a += giro; else if (d < -(s8)giro) a -= giro; else a = b;
    bt[slot] = a;
    dirige(slot, a, v);
}

/* as promessas que pararam (F_PROMISE) partem no aluno: chamar no EV 0 do event */
static void parte_promessas(u8 v) {
    u8 i, p;
    for (i = 0; i < MAXB; ++i) {
        if (!(bf[i] & F_NEEDAIM)) continue;
        p = (u8)(bf[i] >> 8) & 3;
        p = p ? p - 1 : 0;
        bf[i] &= ~F_NEEDAIM;
        dirige(i, aim_at(bx[i] >> 4, by[i] >> 4, p), v);
    }
    need_aim = 0;
}

/* um sprite de 32x16 e um de 32x32, feitos de 16x16 */
static void spr32x16(s16 x, s16 y, u16 ta) {
    spr(x, y, ta, 1);
    spr(x + 16, y, ta + 2, 1);
}

static void spr32(s16 x, s16 y, u16 ta) {
    spr32x16(x, y, ta);
    spr32x16(x, y + 16, ta + 32);
}

/* limpa as linhas do placar e o BG2: o comeco de cada fase */
static void quadro_limpo(void) {
    clear_row(3);
    clear_row(4);
    faixas_zera();
    bg2_limpa();
    REG(0x212C) = 0x17;
}

#endif
