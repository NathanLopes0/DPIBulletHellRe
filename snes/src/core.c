/*
 * O codigo compartilhado: o estado da batalha e as ajudas que as telas e os chefes usam. Mora na
 * metade de baixo de todo banco de codigo (tools/bancos.py), entao qualquer banco o chama com um
 * jsr comum. Fica pequeno de proposito: so cabem 16 KB com o runtime e o crt0.
 */
#pragma static-locals(on)

#include <string.h>
#include "game.h"

u8 nplayers, materia, boss_id;
u16 pad[2], pad_old[2], pad_new[2];

u16 nota;
u8 hits_taken, phase, phase_hit, result, target, alt, boss_flash, boss_hidden;
u16 phase_t, boss_t;
s16 boss_px, boss_py;
u8 inv[2], moving[2], focus[2], extra[2], hr[2];
u16 answered, covers, spent, team_hits;
u8 p_slow[2], p_freeze[2];
u16 p_elixir[2];
u16 gain_mult;
u8 boss_pal;
u16 tiros, de_perto;
u8 dificil, orientador, fases_n, tem_exame;
u16 fase_quadros;
u8 evc_t, evc_a, evc_used;
u16 evc_b;
s16 evc_x, evc_y;
u8 fx_type[MAXFX], fx_t[MAXFX];
s16 fx_x[MAXFX], fx_y[MAXFX];
u16 fx_tile[MAXFX];
char nbuf[12];
u8 msg_t, hud_dirty;

static u16 seed = 0xACE1;

u16 rnd(void) {
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed;
}

/* ------------------------------------------------------------------ texto (BG3) */
u8 slen(const char* s) {
    u8 n = 0;
    while (s[n]) ++n;
    return n;
}

void txt(u8 x, u8 y, u8 pal, const char* s) {
    u16* p = &bg3_map[((u16)y << 5) + x];
    u16 attr = ((u16)pal << 10) | 0x2000;
    while (*s && x < 32) {
        *p++ = (u8)(*s++ - 32) | attr;
        ++x;
    }
    bg3_dirty[y] = 1;
}

void txtc(u8 y, u8 pal, const char* s) {
    u8 n = slen(s);
    txt(n >= 32 ? 0 : (u8)((32 - n) >> 1), y, pal, s);
}

void putch(u8 x, u8 y, u8 pal, u8 ch) {
    bg3_map[((u16)y << 5) + x] = (u8)(ch - 32) | ((u16)pal << 10) | 0x2000;
    bg3_dirty[y] = 1;
}

void clear_row(u8 y) {
    memset(&bg3_map[(u16)y << 5], 0, 64);
    bg3_dirty[y] = 1;
}

void clear_cols(u8 x, u8 y, u8 n) {
    memset(&bg3_map[((u16)y << 5) + x], 0, (u16)n << 1);
    bg3_dirty[y] = 1;
}

/* nota em centesimos -> "47.5" (sem dividir) */
void fmt_nota(u16 n) {
    u8 c = 0, d = 0, u = 0, t = 0, i = 0;
    while (n >= 10000) { n -= 10000; ++c; }
    while (n >= 1000) { n -= 1000; ++d; }
    while (n >= 100) { n -= 100; ++u; }
    while (n >= 10) { n -= 10; ++t; }
    if (c) {
        nbuf[i++] = '0' + c;
        nbuf[i++] = '0' + d;
    } else if (d) {
        nbuf[i++] = '0' + d;
    }
    nbuf[i++] = '0' + u;
    nbuf[i++] = '.';
    nbuf[i++] = '0' + t;
    nbuf[i] = 0;
}

void fmt_u(u16 v) {
    char tmp[6];
    u8 n = 0, i = 0;
    do {
        tmp[n++] = '0' + (u8)(v % 10);
        v /= 10;
    } while (v);
    while (n) nbuf[i++] = tmp[--n];
    nbuf[i] = 0;
}

/* ------------------------------------------------------------------ o placar */
char ps[34];
u8 ps_n;

void ps_reset(void) { ps_n = 0; ps[0] = 0; }

void ps_ch(u8 c) {
    if (ps_n < 32) ps[ps_n++] = c;
    ps[ps_n] = 0;
}

void ps_add(const char* s) {
    while (*s) ps_ch(*s++);
}

void ps_num(s16 v) {
    if (v < 0) {
        ps_ch('-');
        v = -v;
    }
    fmt_u(v);
    ps_add(nbuf);
}

void placar(u8 row, u8 pal) {
    clear_row(row);
    txtc(row, pal, ps);
}

/* ------------------------------------------------------------------ o BG2 */
u8 fa_x[MAXFA], fa_y[MAXFA], fa_w[MAXFA], fa_h[MAXFA], fa_av[MAXFA], fa_on[MAXFA], fa_volta[MAXFA];

void bg2n(u8 x, u8 y, u8 n, u8 vertical, u8 tile, u8 pal) {
    u8 i = (u8)bg2q_fim >> 1, prox;
    if (!n || x > 31 || y > 27) return;
    prox = i + 1;
    if (prox == QBG2) prox = 0;
    while ((u8)(prox << 1) == (u8)bg2q_ini) wait_frame();   /* cheia: o vblank abre lugar */
    bg2q_a[i] = (0x5C00 + ((u16)y << 5) + x) | (vertical ? 0x8000 : 0);
    bg2q_v[i] = tile ? tile | ((u16)pal << 10) | 0x2000 : 0;
    bg2q_n[i] = n;
    bg2q_fim = (u16)prox << 1;
}

void bg2_ret(u8 x, u8 y, u8 w, u8 h, u8 tile, u8 pal) {
    u8 i;
    if (h > w) for (i = 0; i < w; ++i) bg2n(x + i, y, h, 1, tile, pal);
    else for (i = 0; i < h; ++i) bg2n(x, y + i, w, 0, tile, pal);
}

void bg2_caixa(u8 x, u8 y, u8 w, u8 h, u8 pal) {
    u8 r = x + w - 1, b = y + h - 1;
    bg2n(x + 1, y, w - 2, 0, BG_T, pal);
    bg2n(x + 1, b, w - 2, 0, BG_B, pal);
    bg2n(x, y + 1, h - 2, 1, BG_L, pal);
    bg2n(r, y + 1, h - 2, 1, BG_R, pal);
    bg2n(x, y, 1, 0, BG_TL, pal);
    bg2n(r, y, 1, 0, BG_TR, pal);
    bg2n(x, b, 1, 0, BG_BL, pal);
    bg2n(r, b, 1, 0, BG_BR, pal);
}

void bg2_limpa(void) {
    bg2_ret(0, 0, 32, 28, 0, 0);
}

/* ------------------------------------------------------------------ sprites, som, mensagens */
void play(u8 id, u8 ch) {
    sfx_id = id;
    sfx_ch = ch;
    sfx();
}

void message(const char* s, u8 pal) {
    clear_row(15);
    txtc(15, pal, s);
    msg_t = 100;
}

void set_cg(const u16* cols, u8 index, u8 n) {
    memcpy(cg_buf, cols, (u16)n << 1);
    cg_index = index;
    cg_len = (u16)n << 1;
    cg_dirty = 1;
}

void draw_boss(s16 x, s16 y, u8 pal) {
    u8 attr = 0x30 | (pal << 1);
    s16 l = x - 16, t = y - 24;
    spr(l, t, TA(T_BOSS, attr), 1);
    spr(l + 16, t, TA(T_BOSS + 2, attr), 1);
    spr(l, t + 16, TA(T_BOSS + 32, attr), 1);
    spr(l + 16, t + 16, TA(T_BOSS + 34, attr), 1);
    spr(l, t + 32, TA(T_BOSS + 64, attr), 1);
    spr(l + 16, t + 32, TA(T_BOSS + 66, attr), 1);
}

u8 nearest_player(s16 x, s16 y) {
    s16 d0, d1, e;
    if (nplayers == 1) return 0;
    d0 = ppx(0) - x; if (d0 < 0) d0 = -d0;
    e = ppy(0) - y; if (e < 0) e = -e;
    d0 += e;
    d1 = ppx(1) - x; if (d1 < 0) d1 = -d1;
    e = ppy(1) - y; if (e < 0) e = -e;
    d1 += e;
    return d1 < d0 ? 1 : 0;
}

void kill_bullets(void) {
    memset(bf, 0, sizeof bf);
}

/* ------------------------------------------------------------------ disparos */
u8 solta(s16 x, s16 y, s16 vx, s16 vy, u16 kind, u16 flags) {
    fire1(x, y, 0, 0, kind, flags);
    if (sp_ret == 0xFFFF) return 255;
    bvx[sp_ret] = vx;
    bvy[sp_ret] = vy;
    return (u8)sp_ret;
}

void dirige(u8 slot, u8 ang, u8 spd) {
    if (dificil) spd += spd >> 2;
    bvx[slot] = (costab[ang] * (s16)spd) >> 7;
    bvy[slot] = (costab[(u8)(ang - 64)] * (s16)spd) >> 7;
}

u8 aim_at(s16 x, s16 y, u8 p) {
    aim_x0 = x;
    aim_y0 = y;
    aim_x1 = px[p] >> 4;
    aim_y1 = py[p] >> 4;
    aim_angle();
    return (u8)aim_ret;
}

void fan(s16 x, s16 y, u8 center, u8 n, u8 step, u8 spd, u16 kind, u16 flags) {
    u8 i, a = (u8)(center - (u8)((step * (n - 1)) >> 1));
    for (i = 0; i < n; ++i) {
        fire1(x, y, a, spd, kind, flags);
        a += step;
    }
}

void ring(s16 x, s16 y, u8 n, u8 start, u8 spd, u16 kind, u16 flags) {
    u8 i;
    for (i = 0; i < n; ++i)
        fire1(x, y, (u8)(start + (u8)(((u16)i << 8) / n)), spd, kind, flags);
}

/* quem o professor mira: quem mais acerta; parecidos, um disparo para cada */
u8 pick_target(void) {
    if (nplayers == 1) return 0;
    if (hr[0] > hr[1] + 4) target = 0;
    else if (hr[1] > hr[0] + 4) target = 1;
    else target = (alt ^= 1);
    return target;
}

void boss_sound(void) {
    play((boss_t & 64) ? SFX_DISPARO_A : SFX_DISPARO_B, 1);
}

/* ------------------------------------------------------------------ a nota (Regras/Nota.cpp) */
void add_nota(u16 raw) {
    u16 g = raw, cap;
    u8 idx, f;
    if (nota >= 6000) {
        idx = (u8)((((nota - 6000) >> 2) * 41) >> 10);
        if (idx > 50) idx = 50;
        f = curvatab[idx];
        if (raw > 255) g = (u16)(((unsigned long)raw * f) >> 8);
        else g = (raw * f) >> 8;
    }
    nota += g;
    cap = hits_taken >= 3 ? 9999 : 10000;     /* a nota cheia fica para quem quase nao apanhou */
    if (nota > cap) nota = cap;
    hud_dirty = 1;
}

void sub_nota(u16 loss) {
    nota = nota > loss ? nota - loss : 0;
    hud_dirty = 1;
}

void take_hit(u8 p) {
    if (inv[p] || p_elixir[p]) return;
    sub_nota(nplayers == 1 ? 600 : 240);   /* kPerdaPorAcerto, repartido e aliviado em dupla */
    if (hits_taken < 255) ++hits_taken;
    phase_hit = 1;
    inv[p] = dificil ? 45 : 120;
    pcol[p] = 0;
    flash_r = 10;
    flash_g = 0;
    play(SFX_DANO, 2);
}

void fx_add(u8 type, s16 x, s16 y, u16 tile, u8 life) {
    u8 i;
    for (i = 0; i < MAXFX; ++i) {
        if (!fx_t[i]) {
            fx_type[i] = type;
            fx_x[i] = x;
            fx_y[i] = y;
            fx_tile[i] = tile;
            fx_t[i] = life;
            return;
        }
    }
}
