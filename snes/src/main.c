/*
 * DPI Bullet Hell - versao Super Nintendo.
 *
 * Uma prova do original: a INF 321 (Programacao Web) com o professor Lucas, em quatro fases
 * (CSS, JavaScript, Elixir e o exame do Phoenix), com a Nota no lugar das vidas, o foco, o Ponto
 * Extra, os projeteis destrutiveis e o modo dupla. As contas da nota sao as do Regras/Nota.h.
 */
#pragma static-locals(on)

#include <string.h>
#include "snes.h"
#include "gfx.h"
#include "sfx.h"
#include "strings.h"

/* ------------------------------------------------------------------ tiles prontos */
#define TA(t, a) ((t) | ((u16)(a) << 8))
#define K_TAGB    TA(T_TAG, A_TAG)
#define K_REGRA   TA(T_REGRA, A_REGRA)
#define K_REGRAD  TA(T_REGRA_D, A_REGRA_D)
#define K_PROM    TA(T_PROMESSA, A_PROMESSA)
#define K_MSG     TA(T_MENSAGEM, A_MENSAGEM)
#define K_PIPE    TA(T_PIPE, A_PIPE)
#define K_PENA    TA(T_PENA, A_PENA)
#define K_GOTA    TA(T_GOTA, A_GOTA)

#define FASE_QUADROS 1200      /* Fase::kDuracao = 20 s */

/* ------------------------------------------------------------------ controles */
static u16 pad[2], pad_old[2], pad_new[2];

static void read_pads(void) {
    pad_old[0] = pad[0];
    pad_old[1] = pad[1];
    pad[0] = joy1;
    pad[1] = joy2;
    pad_new[0] = pad[0] & ~pad_old[0];
    pad_new[1] = pad[1] & ~pad_old[1];
}

/* ------------------------------------------------------------------ texto (BG3) */
static char nbuf[8];

static u8 slen(const char* s) {
    u8 n = 0;
    while (s[n]) ++n;
    return n;
}

static void txt(u8 x, u8 y, u8 pal, const char* s) {
    u16* p = &bg3_map[((u16)y << 5) + x];
    u16 attr = ((u16)pal << 10) | 0x2000;
    while (*s) {
        *p++ = (u8)(*s++ - 32) | attr;
    }
    bg3_dirty[y] = 1;
}

static void txtc(u8 y, u8 pal, const char* s) {
    txt((u8)((32 - slen(s)) >> 1), y, pal, s);
}

static void putch(u8 x, u8 y, u8 pal, u8 ch) {
    bg3_map[((u16)y << 5) + x] = (u8)(ch - 32) | ((u16)pal << 10) | 0x2000;
    bg3_dirty[y] = 1;
}

static void clear_row(u8 y) {
    memset(&bg3_map[(u16)y << 5], 0, 64);
    bg3_dirty[y] = 1;
}

static void clear_cols(u8 x, u8 y, u8 n) {
    memset(&bg3_map[((u16)y << 5) + x], 0, (u16)n << 1);
    bg3_dirty[y] = 1;
}

static void clear_text(void) {
    memset(bg3_map, 0, sizeof bg3_map);
}

/* nota em centesimos -> "47.5" (sem dividir) */
static void fmt_nota(u16 n) {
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

static void fmt_u(u16 v) {
    char tmp[6];
    u8 n = 0, i = 0;
    do {
        tmp[n++] = '0' + (u8)(v % 10);
        v /= 10;
    } while (v);
    while (n) nbuf[i++] = tmp[--n];
    nbuf[i] = 0;
}

/* ------------------------------------------------------------------ video */
static void screen_off(void) {
    bright = 0x80;
    wait_frame();
}

static void fade_in(void) {
    u8 b;
    for (b = 1; b <= 15; ++b) {
        bright = b;
        wait_frame();
        wait_frame();
    }
}

static void fade_out(void) {
    u8 b = 15;
    while (b) {
        --b;
        bright = b;
        wait_frame();
        wait_frame();
    }
    bright = 0x80;
    wait_frame();
}

static void video_common(void) {
    REG(0x2105) = 0x09;     /* modo 1, BG3 por cima de tudo */
    REG(0x2101) = 0x03;     /* sprites 8x8 e 16x16, tiles em $6000 */
    REG(0x2107) = 0x58;     /* BG1 mapa $5800 */
    REG(0x2108) = 0x5C;     /* BG2 mapa $5C00 */
    REG(0x2109) = 0x70;     /* BG3 mapa $7000 */
    REG(0x210B) = 0x40;     /* BG1 tiles $0000, BG2 $4000 */
    REG(0x210C) = 0x05;     /* BG3 tiles $5000 */
    REG(0x2130) = 0x00;
    REG(0x2131) = 0x3F;     /* soma a cor fixa (os lampejos) em tudo */
    arg0 = AS_FONT; arg1 = 0x5000; vram_load();
    arg0 = AS_OBJ; arg1 = 0x6000; vram_load();
    flash_r = flash_g = flash_b = 0;
    bg1_hofs = bg2_hofs = 0;
    bg1_vofs = bg2_vofs = 0xFFFF;
}

static void spr(s16 x, s16 y, u16 ta, u8 big) {
    ox = x;
    oy = y;
    ot = ta;
    osz = big;
    oam_put();
}

static void clear_engine(void) {
    memset(bf, 0, sizeof bf);
    memset(sa, 0, sizeof sa);
    pcol[0] = pcol[1] = 0;
    pshield[0] = pshield[1] = 0;
    wave_r = 0;
    boss_on = 0;
    need_aim = 0;
}

#define MUSICA_LIGA 0xF0
#define MUSICA_PARA 0xF1

static void play(u8 id, u8 ch) {
    sfx_id = id;
    sfx_ch = ch;
    sfx();
}

/* ------------------------------------------------------------------ recorde (SRAM) */
static u16 best[2];

static void load_save(void) {
    sram_read();
    if (save_buf[0] == 'D' && save_buf[1] == 'P' && save_buf[2] == 'I' && save_buf[3] == 'B') {
        best[0] = save_buf[4] | ((u16)save_buf[5] << 8);
        best[1] = save_buf[6] | ((u16)save_buf[7] << 8);
        if (best[0] > 10000) best[0] = 0;
        if (best[1] > 10000) best[1] = 0;
    } else {
        best[0] = best[1] = 0;
    }
}

static void store_save(void) {
    save_buf[0] = 'D'; save_buf[1] = 'P'; save_buf[2] = 'I'; save_buf[3] = 'B';
    save_buf[4] = (u8)best[0]; save_buf[5] = (u8)(best[0] >> 8);
    save_buf[6] = (u8)best[1]; save_buf[7] = (u8)(best[1] >> 8);
    sram_write();
}

/* ------------------------------------------------------------------ desenho comum */
static u8 anim;

static void draw_player(u8 p, s16 x, s16 y, u8 frame) {
    u8 attr = 0x30 | (p << 1);
    u8 t = (u8)(T_PLAYER0 + (frame << 1));
    spr(x - 8, y - 22, TA(t, attr), 1);
    spr(x - 8, y - 6, TA(t + 32, attr), 1);
}

static void draw_boss(s16 x, s16 y, u8 pal) {
    u8 attr = 0x30 | (pal << 1);
    s16 l = x - 16, t = y - 24;
    spr(l, t, TA(T_BOSS, attr), 1);
    spr(l + 16, t, TA(T_BOSS + 2, attr), 1);
    spr(l, t + 16, TA(T_BOSS + 32, attr), 1);
    spr(l + 16, t + 16, TA(T_BOSS + 34, attr), 1);
    spr(l, t + 32, TA(T_BOSS + 64, attr), 1);
    spr(l + 16, t + 32, TA(T_BOSS + 66, attr), 1);
}

/* ================================================================== titulo */
static u8 menu_sel;

static void draw_record_line(void) {
    clear_row(24);
    clear_row(25);
    txtc(24, 6, S_RECORDE);
    txt(6, 25, 2, S_SOLO_C);
    fmt_nota(best[0]);
    txt(11, 25, 0, nbuf);
    txt(18, 25, 3, S_DUPLA_C);
    fmt_nota(best[1]);
    txt(24, 25, 0, nbuf);
}

static void draw_menu(void) {
    u8 i;
    static const char* const items[3] = { S_SOLO, S_DUPLA, S_COMO };
    for (i = 0; i < 3; ++i) {
        clear_row(15 + i * 2);
        txt(11, 15 + i * 2, menu_sel == i ? 1 : 0, items[i]);
        if (menu_sel == i) putch(9, 15 + i * 2, 1, CH_TRI_R);
    }
}

static void como_jogar(void) {
    u8 i;
    for (i = 12; i < 27; ++i) clear_row(i);
    txtc(12, 1, S_COMO);
    txt(3, 14, 0, S_CJ_D);
    txt(3, 15, 0, S_CJ_B);
    txt(3, 16, 0, S_CJ_L);
    txt(3, 17, 0, S_CJ_A);
    txt(3, 18, 0, S_CJ_Y);
    txt(3, 19, 0, S_CJ_S);
    txtc(21, 7, S_CJ_1);
    txtc(22, 7, S_CJ_2);
    txtc(23, 7, S_CJ_3);
    txtc(24, 7, S_CJ_4);
    txtc(25, 7, S_CJ_5);
    txtc(26, 6, S_CJ_V);
    for (;;) {
        oam_begin();
        oam_finish();
        wait_frame();
        read_pads();
        if ((pad_new[0] | pad_new[1]) & (K_B | K_START | K_A)) break;
    }
    play(SFX_TOQUE, 3);
    for (i = 12; i < 27; ++i) clear_row(i);
}

static void title_text(void) {
    txtc(12, 7, S_SUBTITULO);
    draw_menu();
    txtc(22, 6, S_MATERIA);
    draw_record_line();
}

static u8 title(void) {
    u16 t = 0;
    screen_off();
    clear_engine();
    video_common();
    arg0 = AS_CGRAM_TITLE; cgram_load();
    arg0 = AS_CORREDOR; arg1 = 0x0000; vram_load();
    arg0 = AS_CORREDOR_MAP; arg1 = 0x5800; vram_load();
    arg0 = AS_LOGO; arg1 = 0x4000; vram_load();
    arg0 = AS_LOGO_MAP; arg1 = 0x5C00; vram_load();
    REG(0x212C) = 0x17;
    clear_text();
    title_text();
    bg3_upload();
    oam_begin();
    oam_finish();
    play(MUSICA_LIGA, 0);
    fade_in();
    for (;;) {
        ++t;
        oam_begin();
        /* o aluno e o professor, pequenos, na beira do corredor */
        draw_player(0, 40, 160, (u8)((t >> 4) & 3));
        draw_boss(216, 150, 2);
        oam_finish();
        /* o logo respira */
        bg2_vofs = 0xFFFF - ((costab[(u8)(t << 1)] + 64) >> 6);
        wait_frame();
        read_pads();
        if (pad_new[0] & K_UP) {
            menu_sel = menu_sel ? menu_sel - 1 : 2;
            draw_menu();
            play(SFX_TOQUE, 3);
        }
        if (pad_new[0] & (K_DOWN | K_SELECT)) {
            menu_sel = menu_sel == 2 ? 0 : menu_sel + 1;
            draw_menu();
            play(SFX_TOQUE, 3);
        }
        if (pad_new[0] & (K_B | K_START | K_A)) {
            if (menu_sel == 2) {
                play(SFX_TOQUE, 3);
                como_jogar();
                title_text();
            } else {
                play(SFX_PONTO_EXTRA, 3);
                break;
            }
        }
    }
    fade_out();
    return menu_sel + 1;
}

/* ================================================================== batalha */
u8 nplayers;
u16 nota;                 /* centesimos */
u8 hits_taken;            /* acertos sofridos (a dupla toda) */
u8 phase, phase_hit;
u16 phase_t, boss_t;
u8 extra[2], inv[2], fire_cd[2], nofire[2];
static u16 last_extra[2];
u16 team_hits, answered, covers, spent;
static u8 hr[2], alt, target;
static u8 boss_flash;
static s16 boss_px, boss_py;
static u8 star_on, star_cnt;
static s16 star_x, star_y;
static u8 msg_t, announce_t;
static u8 hud_dirty;
static u8 sec_left, sec_frames;
static u8 moving[2];
static u8 focus[2];
u8 result;                /* 0 jogando, 1 aprovado, 2 reprovado, 3 desistiu */

/* ---- efeitos */
#define MAXFX 12
#define FX_RISE 1
#define FX_HEART 2
#define FX_SPARK 3
#define FX_SINAL 4
static u8 fx_type[MAXFX], fx_t[MAXFX];
static s16 fx_x[MAXFX], fx_y[MAXFX];
static u16 fx_tile[MAXFX];

static void fx_add(u8 type, s16 x, s16 y, u16 tile, u8 life) {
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

static void fx_draw(void) {
    u8 i, k;
    s16 r;
    for (i = 0; i < MAXFX; ++i) {
        if (!fx_t[i]) continue;
        --fx_t[i];
        switch (fx_type[i]) {
        case FX_RISE:
            if (fx_t[i] & 1) --fx_y[i];
            spr(fx_x[i] - 4, fx_y[i] - 4, fx_tile[i], 0);
            break;
        case FX_HEART:
            if (!(fx_t[i] & 3)) --fx_y[i];
            spr(fx_x[i] - 4, fx_y[i] - 4, fx_tile[i], 0);
            break;
        case FX_SPARK:
            spr(fx_x[i] - 4, fx_y[i] - 4, fx_tile[i], 0);
            break;
        case FX_SINAL:
            r = 30 - fx_t[i];
            for (k = 0; k < 8; ++k) {
                u8 a = (u8)(k << 5);
                spr(fx_x[i] - 4 + ((costab[a] * r) >> 7),
                    fx_y[i] - 4 + ((costab[(u8)(a - 64)] * r) >> 7), fx_tile[i], 0);
            }
            break;
        }
    }
}

/* posicoes prontas dos aneis (sem multiplicar a cada quadro) */
static s8 shield_dx[16], shield_dy[16];
static s16 wave_ix[12], wave_iy[12];      /* incremento por quadro, 8.8 */
static s16 wave_ox[12], wave_oy[12];

static void make_tables(void) {
    u8 k;
    for (k = 0; k < 16; ++k) {
        shield_dx[k] = (s8)((costab[(u8)(k << 4)] * 13) >> 7);
        shield_dy[k] = (s8)((costab[(u8)((k << 4) - 64)] * 13) >> 7);
    }
    for (k = 0; k < 12; ++k) {
        wave_ix[k] = costab[(u8)(k * 21)] * 12;
        wave_iy[k] = costab[(u8)(k * 21 - 64)] * 12;
    }
}

/* ---- a nota (Regras/Nota.cpp) */
static void add_nota(u16 raw) {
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

static void sub_nota(u16 loss) {
    nota = nota > loss ? nota - loss : 0;
    hud_dirty = 1;
}

/* o ganho de quem pergunta de perto (Nota::FatorDePerto): 1,5 ate 45 px, 1 a partir de 125 */
static u16 near_factor(u8 p) {
    s16 dx = (px[p] - bossx) >> 4, dy = (py[p] - bossy) >> 4;
    u16 d;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    d = dx > dy ? dx + (dy >> 1) : dy + (dx >> 1);
    if (d <= 45) return 384;
    if (d >= 125) return 256;
    return 384 - (((d - 45) * 51) >> 5);
}

/* ---- HUD */
static void hud_nota(void) {
    u8 pal = nota >= 10000 ? 1 : nota >= 6000 ? 5 : nota >= 4000 ? 1 : 4;
    txt(1, 1, 0, S_NOTA);
    clear_cols(6, 1, 5);
    fmt_nota(nota);
    txt(6, 1, pal, nbuf);
}

static const char* const fase_nome[4] = { S_F1, S_F2, S_F3, S_F4 };
static const char* const fase_sub[4] = { S_F1B, S_F2B, S_F3B, S_F4B };

static void hud_phase(void) {
    clear_cols(12, 1, 12);
    txt(12, 1, 7, fase_nome[phase]);
}

static void hud_time(void) {
    u8 s;
    if (sec_frames && --sec_frames) return;
    sec_frames = 60;
    s = sec_left;
    if (sec_left) --sec_left;
    nbuf[0] = '0' + s / 10;
    nbuf[1] = '0' + s % 10;
    nbuf[2] = 0;
    txt(29, 1, s <= 5 ? 4 : 0, nbuf);
}

static void hud_extras(void) {
    u8 i;
    clear_row(26);
    for (i = 0; i < extra[0]; ++i) putch(1 + i, 26, 2, CH_STAR);
    if (nplayers == 2)
        for (i = 0; i < extra[1]; ++i) putch(30 - i, 26, 3, CH_STAR);
}

static void announce(void) {
    clear_row(12);
    clear_row(13);
    txtc(12, 1, fase_nome[phase]);
    txtc(13, 0, fase_sub[phase]);
    announce_t = 120;
}

static void message(const char* s, u8 pal) {
    clear_row(15);
    txtc(15, pal, s);
    msg_t = 100;
}

/* ---- disparos */
static void fire1(s16 x, s16 y, u8 ang, u8 spd, u16 kind, u16 flags) {
    sp_x = x << 4;
    sp_y = y << 4;
    sp_ang = ang;
    sp_spd = spd;
    sp_kind = kind;
    sp_flags = flags;
    spawn();
}

static u8 aim_at(s16 x, s16 y, u8 p) {
    aim_x0 = x;
    aim_y0 = y;
    aim_x1 = px[p] >> 4;
    aim_y1 = py[p] >> 4;
    aim_angle();
    return (u8)aim_ret;
}

static void fan(s16 x, s16 y, u8 center, u8 n, u8 step, u8 spd, u16 kind, u16 flags) {
    u8 i, a = (u8)(center - (u8)((step * (n - 1)) >> 1));
    for (i = 0; i < n; ++i) {
        fire1(x, y, a, spd, kind, flags);
        a += step;
    }
}

static void ring(s16 x, s16 y, u8 n, u8 start, u8 spd, u16 kind, u16 flags) {
    u8 i;
    for (i = 0; i < n; ++i)
        fire1(x, y, (u8)(start + (u8)(((u16)i << 8) / n)), spd, kind, flags);
}

/* quem o professor mira: quem mais acerta; parecidos, um disparo para cada */
static u8 pick_target(void) {
    if (nplayers == 1) return 0;
    if (hr[0] > hr[1] + 4) target = 0;
    else if (hr[1] > hr[0] + 4) target = 1;
    else target = (alt ^= 1);
    return target;
}

#define TGT(p) ((u16)((p) + 1) << 8)

static void boss_sound(void) {
    play((boss_t & 64) ? SFX_DISPARO_A : SFX_DISPARO_B, 1);
}

/* as promessas que pararam: then() - partem no aluno */
static void resolve_promises(void) {
    u8 i, p, a;
    s16 c, s;
    for (i = 0; i < MAXB; ++i) {
        if (!(bf[i] & F_NEEDAIM)) continue;
        p = (u8)(bf[i] >> 8) & 3;
        p = p ? p - 1 : 0;
        aim_x0 = bx[i] >> 4;
        aim_y0 = by[i] >> 4;
        aim_x1 = px[p] >> 4;
        aim_y1 = py[p] >> 4;
        aim_angle();
        a = (u8)aim_ret;
        c = costab[a];
        s = costab[(u8)(a - 64)];
        bvx[i] = (c * 22) >> 7;
        bvy[i] = (s * 22) >> 7;
        bf[i] &= ~F_NEEDAIM;
    }
    need_aim = 0;
}

/* ---- o professor: cada fase. Cronometros que descem (o 65816 nao divide de graca). */
static u8 tm[4];

static u8 tick(u8 i, u8 period) {
    if (tm[i]) {
        --tm[i];
        return 0;
    }
    tm[i] = period - 1;
    return 1;
}

static void phase_css(void) {
    u8 p;
    u16 t = phase_t;
    /* o leque de tags, mirado */
    if (tick(0, 72)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 5, 7, 15, K_TAGB, TGT(p));
        boss_sound();
    }
    /* as regras de CSS que ele joga no campo: destrutiveis */
    if (tick(1, 34)) {
        p = pick_target();
        fire1(boss_px + ((t & 32) ? 10 : -10), boss_py,
              aim_at(boss_px, boss_py, p) + (u8)((frame_count & 15) - 8), 11, K_REGRAD, F_DESTR | TGT(p));
    }
    /* o overflow: as gotas que transbordam */
    if (tick(2, 13)) {
        fire1(boss_px - 14 + (s16)(frame_count & 31) - 2, boss_py + 10, 64 - 12 + (u8)(frame_count & 7) * 3,
              5, K_GOTA, F_GRAV);
    }
}

static void phase_js(void) {
    u8 p;
    u16 t = phase_t;
    /* tiros.forEach(mirar) */
    if (tick(0, 80)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 4, 6, 16, K_REGRA, TGT(p));
        boss_sound();
    }
    /* setInterval(atirar): o anel de promessas que para e depois parte */
    if (tick(1, 110)) {
        p = pick_target();
        ring(boss_px, boss_py, 8, (u8)(t >> 2), 20, K_PROM, F_PROMISE | TGT(p));
        boss_sound();
    }
    /* div.onmouseover: com o aluno embaixo, despeja uma coluna */
    if ((t & 7) == 0) {
        s16 d0 = (px[0] >> 4) - boss_px, d1 = (px[1] >> 4) - boss_px;
        if (d0 < 0) d0 = -d0;
        if (d1 < 0) d1 = -d1;
        if (d0 < 14 || (nplayers == 2 && d1 < 14))
            fire1(boss_px, boss_py + 12, 64, 22, K_GOTA, 0);
    }
    /* o leque de tags, de vez em quando */
    if (tick(2, 150)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 5, 7, 14, K_TAGB, TGT(p));
    }
    /* setTimeout(explodir) */
    if (t == 640) {
        ring(boss_px, boss_py, 14, 0, 13, K_TAGB, 0);
        boss_sound();
    }
}

static u8 spiral_a;

static void phase_elixir(void) {
    u8 p;
    u16 t = phase_t;
    /* a furia: a espiral de pipes */
    if (tick(0, 11)) {
        fire1(boss_px, boss_py, spiral_a, 12, K_PIPE, 0);
        fire1(boss_px, boss_py, spiral_a + 128, 12, K_PIPE, 0);
        spiral_a += 13;
    }
    /* o anel de mensagens */
    if (tick(1, 160)) {
        ring(boss_px, boss_py, 12, spiral_a, 11, K_MSG, 0);
        boss_sound();
    }
    /* o leque com que ele atrapalha */
    if (tick(2, 95)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 9, 15, K_TAGB, TGT(p));
    }
}

static void phase_phoenix(void) {
    u8 p;
    u16 t = phase_t;
    /* as penas de fogo, num leque para baixo */
    if (tick(0, 44))
        fan(boss_px, boss_py + 10, 64, 4, 12, 13, K_PENA, 0);
    /* o broadcast do PubSub */
    if (tick(1, 96)) {
        ring(boss_px, boss_py, 8, (u8)(t >> 1), 10, K_MSG, 0);
        boss_sound();
    }
    /* o renascimento */
    if (tick(2, 250)) {
        ring(boss_px, boss_py, 16, (u8)t, 12, K_PENA, 0);
        boss_sound();
    }
    if (tick(3, 115)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 9, 15, K_TAGB, TGT(p));
    }
}

static void boss_update(void) {
    u8 a;
    ++boss_t;
    switch (phase) {
    case 2:  a = (u8)(boss_t >> 1); boss_px = 128 + ((costab[a] * 56) >> 7); break;
    case 3:  a = (u8)boss_t; boss_px = 128 + ((costab[a] * 48) >> 7); break;
    default: a = (u8)boss_t; boss_px = 128 + ((costab[a] * 76) >> 7); break;
    }
    boss_py = 46 + (costab[(u8)(boss_t << 1)] >> 5);
    bossx = boss_px << 4;
    bossy = (boss_py + 2) << 4;
    if (phase_t < 70) return;          /* o anuncio da fase: ninguem atira ainda */
    switch (phase) {
    case 0: phase_css(); break;
    case 1: phase_js(); break;
    case 2: phase_elixir(); break;
    default: phase_phoenix(); break;
    }
}

/* ---- os alunos */
static void spawn_shot(u8 p) {
    u8 i = p ? 6 : 0, end = i + 6;
    for (; i < end; ++i) {
        if (!sa[i]) {
            sx[i] = px[p];
            sy[i] = py[p] - (10 << 4);
            sk[i] = p ? TA(T_DUVIDA2, A_DUVIDA2) : TA(T_DUVIDA1, A_DUVIDA1);
            sa[i] = p + 1;
            return;
        }
    }
}

static void start_wave(s16 x, s16 y) {
    wave_x = x;
    wave_y = y;
    wave_r = 4;
    memset(wave_ox, 0, sizeof wave_ox);
    memset(wave_oy, 0, sizeof wave_oy);
    flash_r = 9;
    flash_g = 7;
    flash_b = 0;
}

static void player_update(u8 p) {
    u16 k = pad[p];
    s16 dx = 0, dy = 0, sp;
    focus[p] = (k & (K_L | K_R)) ? 1 : 0;
    sp = focus[p] ? 12 : 24;           /* 1,5 px por quadro; metade no foco */
    if (k & K_LEFT) dx = -sp;
    if (k & K_RIGHT) dx = sp;
    if (k & K_UP) dy = -sp;
    if (k & K_DOWN) dy = sp;
    if (dx && dy) {
        dx = dx > 0 ? (sp * 3) >> 2 : -((sp * 3) >> 2);
        dy = dy > 0 ? (sp * 3) >> 2 : -((sp * 3) >> 2);
    }
    moving[p] = (dx | dy) ? 1 : 0;
    px[p] += dx;
    py[p] += dy;
    if (px[p] < (8 << 4)) px[p] = 8 << 4;
    if (px[p] > (248 << 4)) px[p] = 248 << 4;
    if (py[p] < (40 << 4)) py[p] = 40 << 4;
    if (py[p] > (212 << 4)) py[p] = 212 << 4;

    if (fire_cd[p]) --fire_cd[p];
    if (nofire[p]) --nofire[p];
    if ((k & K_B) && !fire_cd[p] && !nofire[p]) {
        spawn_shot(p);
        fire_cd[p] = 7;                /* PontoExtra::kEntreTiros = 0,12 s */
        if (p == 0 || !(frame_count & 1)) play(SFX_TIRO, (u8)p * 4);
    }

    /* o Ponto Extra */
    if ((pad_new[p] & K_A) && extra[p]) {
        --extra[p];
        ++spent;
        hud_extras();
        play(SFX_PONTO_EXTRA, 3);
        if (nplayers == 1) {
            /* sozinho: a onda dourada, e 1,5 s sem perguntar em troca da nota desses tiros */
            start_wave(px[p] >> 4, py[p] >> 4);
            nofire[p] = 90;
            add_nota(12 * 48);
        } else {
            /* em dupla: o escudo vai para o parceiro */
            pshield[p ^ 1] = 180;
            fx_add(FX_SPARK, px[p ^ 1] >> 4, (py[p ^ 1] >> 4) - 14, TA(T_ESCUDO, A_ESCUDO), 20);
            if ((u16)(frame_count - last_extra[p ^ 1]) <= 30) {
                start_wave(((px[0] + px[1]) >> 5), ((py[0] + py[1]) >> 5));
                message(S_SINCRONIA, 1);
            }
            last_extra[p] = frame_count;
        }
    }
    /* o sinal */
    if (nplayers == 2 && (pad_new[p] & (K_Y | K_X))) {
        fx_add(FX_SINAL, px[p] >> 4, (py[p] >> 4) - 4, TA(T_ANEL, A_ANEL), 30);
        play(SFX_SINAL, 3);
    }

    if (inv[p]) --inv[p];
    pcol[p] = inv[p] ? 0 : 1;
    if (pshield[p]) --pshield[p];
}

static void take_hit(u8 p) {
    sub_nota(nplayers == 1 ? 600 : 240);   /* kPerdaPorAcerto, repartido e aliviado em dupla */
    if (hits_taken < 255) ++hits_taken;
    phase_hit = 1;
    inv[p] = 120;
    pcol[p] = 0;
    flash_r = 10;
    flash_g = 0;
    flash_b = 0;
    play(SFX_DANO, 2);
}

static void process_events(void) {
    u8 i, p, tgt;
    u16 f, raw;
    for (i = 0; i < (u8)(ev_n >> 1); ++i) {
        p = (u8)ev_a[i];
        switch ((u8)ev_t[i]) {
        case EV_BOSSHIT:
            raw = nplayers == 1 ? 48 : 24;          /* kGanhoPorAcerto, repartido */
            f = near_factor(p);
            add_nota((raw * f) >> 8);
            ++answered;
            ++team_hits;
            if (hr[p] < 250) ++hr[p];
            boss_flash = 3;
            fx_add(FX_RISE, ev_x[i] >> 4, ev_y[i] >> 4,
                   f >= 346 ? (p ? TA(T_RESP22, A_RESP22) : TA(T_RESP21, A_RESP21))
                            : (p ? TA(T_RESP2, A_RESP2) : TA(T_RESP1, A_RESP1)), 20);
            if (++star_cnt >= 80 && !star_on) {      /* PontoExtra::kAcertosParaCair */
                star_cnt = 0;
                star_on = 1;
                star_x = boss_px;
                star_y = boss_py + 20;
            }
            break;
        case EV_PLAYERHIT:
            take_hit(p);
            break;
        case EV_DESTR:
            tgt = (u8)ev_b[i];
            fx_add(FX_SPARK, ev_x[i] >> 4, ev_y[i] >> 4, TA(T_BRILHO, A_BRILHO), 10);
            if (nplayers == 2 && tgt && tgt != p + 1) {
                /* a cobertura: o projetil ia no parceiro - vale inteira */
                add_nota(48);
                ++covers;
                fx_add(FX_HEART, px[tgt - 1] >> 4, (py[tgt - 1] >> 4) - 18,
                       p ? TA(T_CORACAO2, A_CORACAO2) : TA(T_CORACAO1, A_CORACAO1), 40);
            } else {
                add_nota(nplayers == 1 ? 48 : 24);
            }
            play(SFX_PECA, 2);
            break;
        }
    }
}

static void star_update(void) {
    u8 p;
    s16 dx, dy;
    if (!star_on) return;
    if (frame_count & 1) ++star_y;
    if (star_y > 230) {
        star_on = 0;
        return;
    }
    for (p = 0; p < nplayers; ++p) {
        dx = (px[p] >> 4) - star_x;
        dy = (py[p] >> 4) - star_y;
        if (dx > -11 && dx < 11 && dy > -14 && dy < 14) {
            if (extra[p] < 3) ++extra[p];     /* kMaximoDePontosExtras */
            star_on = 0;
            hud_extras();
            play(SFX_PONTO_EXTRA, 3);
            fx_add(FX_SPARK, star_x, star_y, TA(T_BRILHO, A_BRILHO), 16);
            return;
        }
    }
}

static void draw_battle(void) {
    u8 p, k;
    oam_begin();
    for (p = 0; p < nplayers; ++p)
        if (focus[p]) spr((px[p] >> 4) - 4, (py[p] >> 4) - 4, TA(T_HITBOX, A_HITBOX), 0);
    if (nplayers == 2 && boss_on)
        spr((px[target] >> 4) - 4, (py[target] >> 4) - 32, TA(T_MIRA, A_MIRA), 0);
    fx_draw();
    for (p = 0; p < nplayers; ++p) {
        if (inv[p] && (inv[p] & 4)) continue;          /* pisca depois de apanhar */
        draw_player(p, px[p] >> 4, py[p] >> 4, moving[p] ? (u8)((anim >> 3) & 3) : 0);
        if (pshield[p] && (pshield[p] > 40 || (pshield[p] & 4))) {
            for (k = 0; k < 6; ++k) {
                u8 a = (u8)((k * 3 + (frame_count >> 2)) & 15);
                spr((px[p] >> 4) - 4 + shield_dx[a], (py[p] >> 4) - 4 + shield_dy[a], TA(T_ESCUDO, A_ESCUDO), 0);
            }
        }
    }
    if (star_on) spr(star_x - 4, star_y - 4, TA(T_ESTRELA, A_ESTRELA), 0);
    if (wave_r) {
        for (k = 0; k < 12; ++k) {
            s16 x = wave_x - 4 + (wave_ox[k] >> 8);
            s16 y = wave_y - 4 + (wave_oy[k] >> 8);
            wave_ox[k] += wave_ix[k];
            wave_oy[k] += wave_iy[k];
            if (x > -8 && x < 256 && y > -8 && y < 224) spr(x, y, TA(T_BRILHO, A_BRILHO), 0);
        }
    }
    if (boss_on) draw_boss(boss_px, boss_py, boss_flash ? 7 : 2);
    oam_finish();
}

static void start_phase(u8 ph) {
    u8 i;
    phase = ph;
    phase_t = 0;
    phase_hit = 0;
    for (i = 0; i < MAXB; ++i) bf[i] = 0;
    sec_left = 20;
    sec_frames = 0;
    tm[0] = 30; tm[1] = 50; tm[2] = 10; tm[3] = 60;
    hud_phase();
    announce();
}

static u8 pause_menu(void) {
    clear_row(12);
    clear_row(13);
    clear_row(15);
    msg_t = 0;
    txtc(11, 1, S_PAUSA);
    txtc(13, 0, S_PAUSA1);
    txtc(14, 6, S_PAUSA2);
    for (;;) {
        wait_frame();
        read_pads();
        if ((pad_new[0] | pad_new[1]) & K_START) break;
        if ((pad_new[0] | pad_new[1]) & K_SELECT) return 1;
    }
    clear_row(11);
    clear_row(13);
    clear_row(14);
    if (announce_t) announce();
    return 0;
}

static void battle_setup(void) {
    screen_off();
    clear_engine();
    video_common();
    arg0 = AS_CGRAM_BATTLE; cgram_load();
    arg0 = AS_EDITOR; arg1 = 0x0000; vram_load();
    arg0 = AS_EDITOR_MAP; arg1 = 0x5800; vram_load();
    REG(0x212C) = 0x15;     /* BG1, BG3 e sprites */
    clear_text();
    memset(fx_t, 0, sizeof fx_t);
    nota = 0;
    hits_taken = 0;
    team_hits = answered = covers = spent = 0;
    hr[0] = hr[1] = 0;
    target = 0;
    star_on = 0;
    star_cnt = 0;
    boss_t = 0;
    msg_t = 0;
    result = 0;
    extra[0] = extra[1] = 1;
    last_extra[0] = last_extra[1] = 0x8000;
    for (anim = 0; anim < 2; ++anim) {
        inv[anim] = 0;
        fire_cd[anim] = 0;
        nofire[anim] = 0;
        focus[anim] = 0;
        moving[anim] = 0;
    }
    anim = 0;
    if (nplayers == 1) {
        px[0] = 128 << 4;
    } else {
        px[0] = 96 << 4;
        px[1] = 160 << 4;
    }
    py[0] = py[1] = 190 << 4;
    pcol[1] = 0;
    boss_on = 1;
    boss_px = 128;
    boss_py = 46;
    start_phase(0);
    hud_nota();
    hud_extras();
    bg3_upload();
    draw_battle();
    play(MUSICA_LIGA, 0);
    fade_in();
}

static void battle(void) {
    u8 p, end_t = 0;
    battle_setup();
    for (;;) {
        wait_frame();
        read_pads();
        ++anim;
        if ((pad_new[0] | pad_new[1]) & K_START) {
            if (pause_menu()) {
                play(MUSICA_PARA, 0);
                result = 3;
                break;
            }
        }
        /* o editor rola devagar por tras */
        if (!(anim & 3)) --bg1_vofs;

        for (p = 0; p < nplayers; ++p) player_update(p);
        if (!result) {
            boss_update();
            ++phase_t;
        }
        engine_update();
        if (need_aim) resolve_promises();
        process_events();
        star_update();

        if (wave_r) {
            wave_r += 6;
            if (wave_r > 300) wave_r = 0;
        }
        if (flash_r) --flash_r;
        if (flash_g) --flash_g;
        if (boss_flash) --boss_flash;
        if (!(anim & 63)) {
            hr[0] >>= 1;
            hr[1] >>= 1;
        }

        if (hud_dirty) {
            hud_dirty = 0;
            hud_nota();
        }
        if (!result) hud_time();
        if (announce_t && !--announce_t) {
            clear_row(12);
            clear_row(13);
        }
        if (msg_t && !--msg_t) clear_row(15);

        draw_battle();

        if (result) {
            if (++end_t >= 120) break;
            continue;
        }
        if (phase_t >= FASE_QUADROS) {
            if (!phase_hit) {
                add_nota(1200);                 /* kBonusDeFaseLimpa */
                message(S_LIMPA, 1);
                play(SFX_EXPLICOU, 3);
            }
            if (phase < 2) {
                start_phase(phase + 1);
            } else if (phase == 2) {
                /* Nota::AposTerceiraFase */
                if (nota >= 10000) {
                    message(S_CHEIA, 1);
                    start_phase(3);
                } else if (nota >= 6000) {
                    result = 1;
                } else if (nota >= 4000) {
                    message(S_EXAME, 1);
                    start_phase(3);
                } else {
                    result = 2;
                }
            } else {
                result = nota >= 6000 ? 1 : 2;
            }
            if (result) {
                play(MUSICA_PARA, 0);
                memset(bf, 0, sizeof bf);
                clear_cols(29, 1, 2);
                boss_on = 0;
                play(result == 1 ? SFX_APROVADO : SFX_REPROVADO, 2);
            }
        }
    }
    fade_out();
    clear_engine();
}

/* ================================================================== resultado */
static void stat_line(u8 y, const char* label, u16 v) {
    txt(4, y, 6, label);
    fmt_u(v);
    txt(27 - slen(nbuf), y, 0, nbuf);
}

static void result_screen(void) {
    u8 rec = 0;
    u16 t = 0;
    if (nota > best[nplayers - 1]) {
        best[nplayers - 1] = nota;
        store_save();
        rec = 1;
    }
    screen_off();
    video_common();
    arg0 = AS_CGRAM_TITLE; cgram_load();
    arg0 = AS_CORREDOR; arg1 = 0x0000; vram_load();
    arg0 = AS_CORREDOR_MAP; arg1 = 0x5800; vram_load();
    REG(0x212C) = 0x15;
    clear_text();
    txtc(3, 6, S_MATERIA);
    txtc(4, 6, S_PROF);
    if (result == 1) txtc(7, 5, nplayers == 2 ? S_APROVADA : S_APROVADO);
    else txtc(7, 4, nplayers == 2 ? S_REPROVADA : S_REPROVADO);
    txtc(10, 0, S_NOTA_FINAL);
    fmt_nota(nota);
    txtc(11, nota >= 10000 ? 1 : nota >= 6000 ? 5 : 4, nbuf);
    if (nota >= 10000) txtc(12, 1, S_CHEIA);
    stat_line(14, S_RESPONDIDAS, answered);
    stat_line(16, S_SOFRIDOS, hits_taken);
    stat_line(18, S_PONTOS, spent);
    if (nplayers == 2) stat_line(20, S_COBERTURAS, covers);
    if (rec) txtc(22, 1, S_NOVO);
    txtc(25, 6, S_VOLTA);
    bg3_upload();
    oam_begin();
    oam_finish();
    fade_in();
    for (;;) {
        ++t;
        oam_begin();
        draw_player(0, 36, 200, (u8)((t >> 4) & 3));
        if (nplayers == 2) draw_player(1, 220, 200, (u8)(((t >> 4) + 2) & 3));
        oam_finish();
        wait_frame();
        read_pads();
        if (t > 30 && ((pad_new[0] | pad_new[1]) & (K_START | K_B))) break;
    }
    play(SFX_TOQUE, 3);
    fade_out();
}

/* ================================================================== */
void main(void) {
    make_tables();
    load_save();
    for (;;) {
        nplayers = title();
        battle();
        if (result != 3) result_screen();
    }
}
