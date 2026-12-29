/*
 * O professor Lucas, INF 321 - Programacao Web (banco 1).
 *
 * Fases 1 e 2 (Attacks/Dom.h): a <div> no campo, desenhada no BG2. O professor joga regras nela;
 * a regra que acerta a <div> a muda, e as mudancas se somam. Na fase 1 as regras sao de CSS (a
 * forma), na 2 a MESMA <div> recebe as de JavaScript (o comportamento). O tiro do aluno derruba a
 * regra; a regra que acerta o aluno machuca e ainda pesa (CSS) ou trava (JavaScript).
 * Fase 3 (Attacks/Masmorra.h): a sala de masmorra do Elixir - gosmas, a chave, o bau, as tochas
 * que o professor acende, e a fadinha que mostra o alvo.
 * Final (Attacks/Fenix.h): a fenix do Phoenix, que vira cinzas e renasce, e o broadcast do PubSub.
 */
#pragma static-locals(on)
#pragma code-name("LUCASCODE")
#pragma rodata-name("LUCASRO")
#pragma bss-name("LUCASBSS")

#include <string.h>
#include "game.h"

#define K_TAGB  TA(T_TAG, A_TAG)
#define K_PROM  TA(T_PROMESSA, A_PROMESSA)
#define K_MSG   TA(T_MENSAGEM, A_MENSAGEM)
#define K_PIPE  TA(T_PIPE, A_PIPE)
#define K_PENA  TA(T_PENA, A_PENA)
#define K_GOTA  TA(T_GOTA, A_GOTA)
#define K_CSS   TA(LT_REGRA_CSS, LA_REGRA_CSS)
#define K_JS    TA(LT_REGRA_JS, LA_REGRA_JS)
#define K_GOSMA0 TA(LT_GOSMA0, LA_GOSMA0)
#define K_GOSMA1 TA(LT_GOSMA1, LA_GOSMA1)
#define K_TOCHA0 TA(LT_TOCHA0, LA_TOCHA0)
#define K_TOCHA1 TA(LT_TOCHA1, LA_TOCHA1)

static u8 tm[4];

static u8 tick(u8 i, u8 period) {
    if (tm[i]) {
        --tm[i];
        return 0;
    }
    tm[i] = period - 1;
    return 1;
}

static void sweep(u8 amp, u8 slow) {
    u8 a = (u8)(boss_t >> slow);
    boss_px = 128 + cosm(a, amp);
    boss_py = 46 + (costab[(u8)(boss_t << 1)] >> 5);
}

/* um passo de (x, y) rumo a (tx, ty), 'v' em 12.4; devolve 1 quando chegou */
static s16 wx, wy;          /* 12.4 */
static u8 walk_to(s16 tx, s16 ty, s16 v) {
    s16 dx = (tx << 4) - wx, dy = (ty << 4) - wy;
    u8 done = 1;
    if (dx > v) { wx += v; done = 0; } else if (dx < -v) { wx -= v; done = 0; } else wx += dx;
    if (dy > v) { wy += v; done = 0; } else if (dy < -v) { wy -= v; done = 0; } else wy += dy;
    boss_px = wx >> 4;
    boss_py = wy >> 4;
    return done;
}

/* ================================================================== a <div> */
#define DF_RED    1
#define DF_GRID   2
#define DF_PULSA  4
#define DF_CENTRA 8
#define DF_DESCE  16
#define DF_SEGUE  32
#define DF_SOBRE  64
#define DF_REVIDA 128

static u8 dv_on, dv_w, dv_h, dv_f, dv_spd, dv_flash, dv_warn, dv_drawn_w, dv_drawn_h, dv_drawn_pal;
static u8 dv_drawn_warn, dv_clone;         /* dv_clone: a copia do cloneNode, ao lado dela */
static s16 dv_x, dv_y, dv_vx, dv_vy;      /* canto de cima a esquerda, 12.4 */
static u8 dv_over_p, dv_over_t, dv_int_p, dv_int_t, dv_fan_p, dv_fan_t, dv_tel_p, dv_tel_t;
static u8 dv_bomb, dv_drop, dv_rev, dv_recuo, dv_blink;
static s16 dv_tx, dv_ty;
static u8 dv_solta, dv_linha;             /* so um comando JS solta a rota dela; dv_linha: a altura da linha reta */
static u8 nbox;
static s16 bx0[4], by0[4], bx1[4], by1[4];   /* as caixas de agora, em pixels */

static u8 cur_w(void) {
    u8 w = dv_w;
    if ((dv_f & DF_PULSA) && (boss_t & 64)) ++w;
    if (dv_clone && w > 7) w = 7;               /* as duas cabem nos 16 tiles do BG2 */
    return w;
}

/* a largura do conjunto: a <div> e a copia, com um tile entre elas */
static u8 tot_w(void) {
    u8 w = cur_w();
    if (dv_clone) w += w + 1;
    return w;
}

static u8 cur_h(void) {
    return (dv_f & DF_PULSA) && (boss_t & 64) ? dv_h + 1 : dv_h;
}

static void box_map(u8 x0, u8 y0, u8 w, u8 h, u16 attr) {
    u8 x, y, k;
    u8 red = (dv_f & DF_RED) && w >= 2 && h >= 2;
    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x) {
            if (y == 0) k = x == 0 ? (red ? DIV_OTL : DIV_TL) : x == w - 1 ? (red ? DIV_OTR : DIV_TR) : DIV_T;
            else if (y == h - 1) k = x == 0 ? (red ? DIV_OBL : DIV_BL) : x == w - 1 ? (red ? DIV_OBR : DIV_BR) : DIV_B;
            else k = x == 0 ? DIV_L : x == w - 1 ? DIV_R : DIV_FILL;
            bg2_patch[(y0 + y) * 16 + x0 + x] = k | attr;
        }
    }
    if (dv_warn) {
        for (x = 0; x < w; ++x) {
            k = (u8)bg2_patch[(y0 + h - 1) * 16 + x0 + x];
            bg2_patch[(y0 + h - 1) * 16 + x0 + x] = k | (5 << 10) | 0x2000;
        }
    }
}

/* refaz o mapa da <div> (so quando o tamanho, a cor ou o aviso mudam) e as caixas de colisao */
static void div_layout(void) {
    u8 w = cur_w(), h = cur_h(), bw, bh, pal;
    s16 x = dv_x >> 4, y = dv_y >> 4;
    pal = dv_flash ? 5 : (phase == 1 ? 4 : 3);
    if (dv_f & DF_GRID) {
        bw = (w - 1) >> 1;
        bh = (h - 1) >> 1;
        if (bw < 2) bw = 2;
        if (bh < 2) bh = 2;
        nbox = 4;
        bx0[0] = x; by0[0] = y;
        bx0[1] = x + ((bw + 1) << 3); by0[1] = y;
        bx0[2] = x; by0[2] = y + ((bh + 1) << 3);
        bx0[3] = bx0[1]; by0[3] = by0[2];
        for (pal = 0; pal < 4; ++pal) {
            bx1[pal] = bx0[pal] + (bw << 3);
            by1[pal] = by0[pal] + (bh << 3);
        }
        pal = dv_flash ? 5 : (phase == 1 ? 4 : 3);
    } else {
        nbox = 1;
        bx0[0] = x; by0[0] = y;
        bx1[0] = x + (w << 3);
        by1[0] = y + (h << 3);
        if (dv_clone) {
            nbox = 2;
            bx0[1] = bx1[0] + 8; by0[1] = y;
            bx1[1] = bx0[1] + (w << 3); by1[1] = by1[0];
        }
    }
    if (w == dv_drawn_w && h == dv_drawn_h && pal == dv_drawn_pal && dv_warn == dv_drawn_warn) return;
    dv_drawn_w = w;
    dv_drawn_h = h;
    dv_drawn_pal = pal;
    dv_drawn_warn = dv_warn;
    memset(bg2_patch, 0, sizeof bg2_patch);
    if (nbox == 4) {
        bw = (w - 1) >> 1;
        bh = (h - 1) >> 1;
        if (bw < 2) bw = 2;
        if (bh < 2) bh = 2;
        box_map(0, 0, bw, bh, ((u16)pal << 10) | 0x2000);
        box_map(bw + 1, 0, bw, bh, ((u16)pal << 10) | 0x2000);
        box_map(0, bh + 1, bw, bh, ((u16)pal << 10) | 0x2000);
        box_map(bw + 1, bh + 1, bw, bh, ((u16)pal << 10) | 0x2000);
    } else {
        box_map(0, 0, w, h, ((u16)pal << 10) | 0x2000);
        if (nbox == 2) box_map(w + 1, 0, w, h, ((u16)pal << 10) | 0x2000);
    }
    bg2_dirty = 1;
}

static u8 in_div(s16 x, s16 y, s16 m) {
    u8 i;
    for (i = 0; i < nbox; ++i)
        if (x >= bx0[i] + m && x < bx1[i] - m && y >= by0[i] + m && y < by1[i] - m) return 1;
    return 0;
}

static void div_new(void) {
    dv_on = 1;
    dv_w = 3;
    dv_h = 2;
    dv_f = 0;
    dv_spd = dificil ? 8 : 6;
    dv_x = 116 << 4;                        /* comeca no meio, e vai e volta numa linha reta */
    dv_y = 40 << 4;
    dv_vx = dv_spd;
    dv_vy = 0;
    dv_solta = 0;
    dv_linha = 40;
    dv_over_p = 168;            /* entreTransbordos = 2,8 s */
    dv_over_t = 168;
    dv_int_p = dv_fan_p = dv_tel_p = 0;
    dv_clone = 0;
    dv_bomb = dv_drop = dv_rev = dv_recuo = dv_blink = dv_flash = 0;
    dv_drawn_w = 0;
    REG(0x212C) = 0x17;
}

static void div_off(void) {
    dv_on = 0;
    memset(bg2_patch, 0, sizeof bg2_patch);
    bg2_dirty = 1;
    REG(0x212C) = 0x15;
}

static void div_speed(u8 mais) {
    dv_spd += mais;
    if (dv_spd > 19) dv_spd = 19;          /* nunca mais rapida que 80% do aluno */
    dv_vx = dv_vx < 0 ? -(s16)dv_spd : dv_spd;
    if (dv_solta) dv_vy = dv_vy < 0 ? -(s16)((dv_spd * 2) / 3) : (dv_spd * 2) / 3;
}

/* mousemove e requestAnimationFrame: ela sai da linha */
static void sai_da_linha(void) {
    dv_solta = 1;
    if (!dv_vy) dv_vy = (dv_spd * 2) / 3;
}

static void div_move(void) {
    s16 maxx, maxy, x, y, tx;
    u8 p;
    u8 w = tot_w(), h = cur_h();
    maxx = (248 - (w << 3)) << 4;
    maxy = (((dv_f & DF_DESCE) ? 186 : 128) - (h << 3)) << 4;
    if (dv_blink) {
        if (!--dv_blink) {
            dv_x = dv_tx << 4;
            dv_y = dv_ty << 4;
            dv_linha = (u8)dv_ty;
        }
    } else if (dv_recuo) {
        --dv_recuo;
        p = nearest_player(dv_x >> 4, dv_y >> 4);
        dv_x += ppx(p) < (dv_x >> 4) + (w << 2) ? dv_spd : -(s16)dv_spd;
        dv_y -= dv_spd;
    } else if (dv_f & DF_SEGUE) {
        p = nearest_player(dv_x >> 4, dv_y >> 4);
        x = (ppx(p) - (w << 2)) << 4;
        y = (ppy(p) - (h << 2) - 40) << 4;
        dv_x += x > dv_x ? dv_spd : -(s16)dv_spd;
        dv_y += y > dv_y ? (dv_spd >> 1) : -(s16)(dv_spd >> 1);
    } else {
        dv_x += dv_vx;
        if (dv_solta) dv_y += dv_vy;
        else {
            y = dv_linha;
            y <<= 4;
            if (dv_y < y) dv_y += dv_spd;
            if (dv_y > y + 16) dv_y -= dv_spd;
        }
        if (dv_f & DF_CENTRA) {          /* margin: 0 auto - fica em cima do aluno */
            p = nearest_player(dv_x >> 4, dv_y >> 4);
            tx = (ppx(p) - (w << 2)) << 4;
            dv_x += tx > dv_x ? 8 : -8;
        }
    }
    if (dv_x < (8 << 4)) { dv_x = 8 << 4; dv_vx = dv_spd; }
    if (dv_x > maxx) { dv_x = maxx; dv_vx = -(s16)dv_spd; }
    if (dv_y < (28 << 4)) { dv_y = 28 << 4; if (dv_vy < 0) dv_vy = -dv_vy; }
    if (dv_y > maxy) { dv_y = maxy; if (dv_vy > 0) dv_vy = -dv_vy; }
    /* Math.random(): o salto sorteado, piscando antes */
    if (dv_tel_p && !dv_blink && !--dv_tel_t) {
        dv_tel_t = dv_tel_p;
        p = nearest_player(128, 120);
        dv_tx = 16 + (rnd() & 127);
        if (dv_tx > 248 - (w << 3)) dv_tx = 248 - (w << 3);
        if ((dv_tx + (w << 2)) - ppx(p) < 40 && ppx(p) - (dv_tx + (w << 2)) < 40)
            dv_tx = ppx(p) > 128 ? 16 : 248 - (w << 3);
        dv_ty = 30 + (rnd() & 63);
        dv_blink = 42;
    }
    bg2_hofs = (u16)(-(dv_x >> 4));
    bg2_vofs = (u16)(-(dv_y >> 4) - 1);
    if (dv_blink) REG(0x212C) = (dv_blink & 4) ? 0x15 : 0x17;
    else REG(0x212C) = 0x17;
}

static void div_attack(void) {
    u8 i, p;
    s16 x, cx, cy;
    cx = (bx0[0] + bx1[nbox - 1]) >> 1;
    cy = (by0[0] + by1[nbox - 1]) >> 1;
    /* o overflow: as gotas que caem da borda de baixo */
    dv_warn = dv_over_t < 24;              /* kAvisoDoTransbordo */
    if (!--dv_over_t) {
        dv_over_t = dv_over_p;
        if (dv_f & DF_RED) {
            for (i = 0; i < 5; ++i) fire1(cx, by1[nbox - 1] - 4, 32 + i * 16, 10, K_GOTA, F_GRAV);
        } else {
            for (i = nbox == 4 ? 2 : 0; i < nbox; ++i)
                for (x = bx0[i] + 6; x < bx1[i] - 2; x += 12)
                    fire1(x, by1[i], 64, 8, K_GOTA, F_GRAV);
        }
    }
    /* setInterval: um anel */
    if (dv_int_p && !--dv_int_t) {
        dv_int_t = dv_int_p;
        ring(cx, cy, 8, (u8)boss_t, 12, K_PROM, 0);
    }
    /* forEach: um leque mirado */
    if (dv_fan_p && !--dv_fan_t) {
        dv_fan_t = dv_fan_p;
        p = pick_target();
        fan(cx, cy, aim_at(cx, cy, p), 3, 9, 14, K_TAGB, TGT(p));
    }
    /* onmouseover: o aluno embaixo dela, ela despeja */
    if (dv_drop) --dv_drop;
    if ((dv_f & DF_SOBRE) && !dv_drop) {
        for (p = 0; p < nplayers; ++p) {
            if (ppx(p) >= bx0[0] && ppx(p) < bx1[nbox - 1] && ppy(p) > by1[nbox - 1]) {
                fire1(ppx(p), by1[nbox - 1], 64, 18, K_GOTA, 0);
                fire1(ppx(p) - 8, by1[nbox - 1], 64, 18, K_GOTA, 0);
                fire1(ppx(p) + 8, by1[nbox - 1], 64, 18, K_GOTA, 0);
                dv_drop = 54;                       /* kEntreQuedas */
                break;
            }
        }
    }
    /* setTimeout: estoura (e continua la) */
    if (dv_bomb && !--dv_bomb) {
        ring(cx, cy, 14, 0, 13, K_TAGB, 0);
        dv_flash = 12;
        play(SFX_DISPARO_A, 1);
    }
    /* o corpo dela machuca; depois de acertar, ela se afasta */
    for (p = 0; p < nplayers; ++p) {
        if (!inv[p] && !p_elixir[p] && in_div(ppx(p), ppy(p), 2)) {
            take_hit(p);
            dv_recuo = 72;                         /* Dom::kRecuo */
        }
    }
    /* onclick: o tiro do aluno nela volta como leque */
    if (dv_rev) --dv_rev;
    if (dv_f & DF_REVIDA) {
        for (i = 0; i < MAXS; ++i) {
            if (sa[i] && in_div(sx[i] >> 4, sy[i] >> 4, 0)) {
                p = (u8)sa[i] - 1;
                sa[i] = 0;
                if (!dv_rev) {
                    fan(sx[i] >> 4, by1[nbox - 1], aim_at(sx[i] >> 4, by1[nbox - 1], p), 3, 10, 16, K_TAGB, TGT(p));
                    dv_rev = 60;                   /* kEntreRevides */
                }
            }
        }
    }
}

/* ---- as regras */
#define NEFEITOS 19
static const char T0[] = "width: 200%;";
static const char T1[] = "height: 200%;";
static const char T2[] = "padding: 40px;";
static const char T3[] = "border-radius: 50%;";
static const char T4[] = "transition: 0.1s;";
static const char T5[] = "display: grid;";
static const char T6[] = "animation: pulsar 1s infinite;";
static const char T7[] = "margin: 0 auto;";
static const char T8[] = "overflow: scroll;";
static const char T9[] = "z-index: 9999;";
static const char T10[] = "setInterval(atirar, 1500);";
static const char T11[] = "tiros.forEach(mirar);";
static const char T12[] = "div.onclick = revidar;";
static const char T13[] = "on(\"mousemove\", seguir);";
static const char T14[] = "div.onmouseover = despejar;";
static const char T15[] = "div.x = Math.random();";
static const char T16[] = "setTimeout(explodir, 3000);";
static const char T17[] = "requestAnimationFrame(acelerar);";
static const char T18[] = "div.cloneNode(true);";
static const char* const texto[NEFEITOS] = { T0, T1, T2, T3, T4, T5, T6, T7, T8, T9,
                                             T10, T11, T12, T13, T14, T15, T16, T17, T18 };

/* se a regra ja nao mudaria nada (Dom::Inutil) */
static u8 inutil(u8 e) {
    switch (e) {
    case 0: return dv_w >= 12;
    case 1: return dv_h >= 8;
    case 2: return dv_w >= 12 && dv_h >= 8;
    case 3: return (dv_f & DF_RED) != 0;
    case 4: case 17: return dv_spd >= 19;
    case 5: return (dv_f & DF_GRID) != 0;
    case 6: return (dv_f & DF_PULSA) != 0;
    case 7: return (dv_f & DF_CENTRA) != 0;
    case 8: return dv_over_p <= 108;
    case 9: return (dv_f & DF_DESCE) != 0;
    case 12: return (dv_f & DF_REVIDA) != 0;
    case 13: return (dv_f & DF_SEGUE) != 0;
    case 14: return (dv_f & DF_SOBRE) != 0;
    case 16: return dv_bomb != 0;
    case 18: return dv_clone || (dv_f & DF_GRID);
    }
    return 0;
}

static void aplicar(u8 e) {
    switch (e) {
    case 0: dv_w = dv_w + (dv_w >> 1) + 1; if (dv_w > 12) dv_w = 12; break;
    case 1: dv_h = dv_h + (dv_h >> 1) + 1; if (dv_h > 8) dv_h = 8; break;
    case 2: if (dv_w < 12) ++dv_w; if (dv_w < 12) ++dv_w; if (dv_h < 8) ++dv_h; break;
    case 3: dv_f |= DF_RED; break;
    case 4: div_speed(5); break;
    case 5: dv_f |= DF_GRID; dv_clone = 0; if (dv_w < 7) dv_w = 7; if (dv_h < 5) dv_h = 5; break;
    case 6: dv_f |= DF_PULSA; break;
    case 7: dv_f |= DF_CENTRA; break;
    case 8: dv_over_p = (dv_over_p * 3) >> 2; if (dv_over_p < 108) dv_over_p = 108;
            if (dv_over_t > 30) dv_over_t = 30; break;
    case 9: dv_f |= DF_DESCE; dv_linha = 96; break;
    case 10: dv_int_p = dv_int_p ? (u8)((dv_int_p * 7) / 10) : 90; if (dv_int_p < 50) dv_int_p = 50;
             dv_int_t = 48; break;
    case 11: dv_fan_p = dv_fan_p ? (u8)((dv_fan_p * 7) / 10) : 120; if (dv_fan_p < 60) dv_fan_p = 60;
             dv_fan_t = 42; break;
    case 12: dv_f |= DF_REVIDA; break;
    case 13: dv_f |= DF_SEGUE; sai_da_linha(); break;
    case 14: dv_f |= DF_SOBRE; break;
    case 15: dv_tel_p = dv_tel_p ? (u8)((dv_tel_p * 7) / 10) : 150; if (dv_tel_p < 80) dv_tel_p = 80;
             dv_tel_t = 60; break;
    case 16: dv_bomb = 180; break;               /* kPavio = 3 s */
    case 17: sai_da_linha(); div_speed(4); break;
    case 18: dv_clone = 1; dv_drawn_w = 0; break;
    }
    dv_flash = 20;
}

#define MAXR 4
static u8 r_on[MAXR], r_slot[MAXR], r_eff[MAXR], r_ang[MAXR], r_home[MAXR];
static u8 lances, rule_text_t;

static void show_rule(u8 e, u8 pal) {
    clear_row(3);
    txtc(3, pal, texto[e]);
    rule_text_t = 90;
}

static void lance(void) {
    u8 i, e, js = phase == 1, tries, ang, p;
    s16 tx, ty;
    for (i = 0; i < MAXR && r_on[i]; ++i) ;
    if (i == MAXR) return;
    tries = 0;
    do {
        e = js ? 10 + (u8)(rnd() % 9) : (u8)(rnd() % 10);
        if (js && e == 17 && (rnd() & 1)) e = 15;
    } while (inutil(e) && ++tries < 8);
    /* os primeiros lances vao na <div>; depois, 3 em 4 (Dom::kChanceDeMirarADiv) */
    r_home[i] = lances < 2 || (rnd() & 3) != 0;
    if (r_home[i]) {
        tx = (bx0[0] + bx1[nbox - 1]) >> 1;
        ty = (by0[0] + by1[nbox - 1]) >> 1;
    } else {
        tx = 24 + (rnd() & 127) + (rnd() & 63);
        ty = 130 + (rnd() & 63);
    }
    p = nearest_player(tx, ty);
    ang = 0;
    aim_x0 = boss_px; aim_y0 = boss_py + 8; aim_x1 = tx; aim_y1 = ty;
    aim_angle();
    ang = (u8)aim_ret;
    fire1(boss_px, boss_py + 8, ang, 12, js ? K_JS : K_CSS, F_DESTR | F_BIG | TGT(p));
    if (sp_ret == 0xFFFF) return;
    r_on[i] = 1;
    r_slot[i] = (u8)sp_ret;
    r_eff[i] = e;
    r_ang[i] = ang;
    ++lances;
    show_rule(e, js ? 1 : 2);
}

static void rules_update(void) {
    u8 i, s, a;
    s8 d;
    u16 kind = phase == 1 ? K_JS : K_CSS;
    for (i = 0; i < MAXR; ++i) {
        if (!r_on[i]) continue;
        s = r_slot[i];
        if (!(bf[s] & F_ALIVE) || bk[s] != kind) {     /* derrubada ou fora da tela */
            r_on[i] = 0;
            continue;
        }
        if (r_home[i] && !(boss_t & 3)) {
            /* vai atras da <div>, virando pouco por vez (Dom::kGiroDaRegra) */
            aim_x0 = bx[s] >> 4; aim_y0 = by[s] >> 4;
            aim_x1 = (bx0[0] + bx1[nbox - 1]) >> 1;
            aim_y1 = (by0[0] + by1[nbox - 1]) >> 1;
            aim_angle();
            a = (u8)aim_ret;
            d = (s8)(a - r_ang[i]);
            if (d > 6) d = 6;
            if (d < -6) d = -6;
            r_ang[i] += d;
            bvx[s] = cosm(r_ang[i], 15);
            bvy[s] = sinm(r_ang[i], 15);
        }
        if (in_div(bx[s] >> 4, by[s] >> 4, 0)) {
            /* acertou a <div>: muda, e soma ao que ja havia */
            bf[s] = 0;
            r_on[i] = 0;
            aplicar(r_eff[i]);
            show_rule(r_eff[i], 0);
            play(SFX_PECA, 2);
        }
    }
    if (rule_text_t && !--rule_text_t) clear_row(3);
}

static void phase_dom(void) {
    u8 p;
    if (!dv_on) div_new();
    div_move();
    if (dv_flash) --dv_flash;
    div_layout();
    if (phase_t < 70) return;
    div_attack();
    rules_update();
    if (tick(0, phase ? 110 : 120)) lance();
    if (phase == 0) {
        if (tick(1, 150)) {
            p = pick_target();
            fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 9, 14, K_TAGB, TGT(p));
            boss_sound();
        }
    } else {
        if (tick(1, 96)) {                        /* kTagsNoJs = 1,6 s */
            p = pick_target();
            fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 9, 15, K_TAGB, TGT(p));
            boss_sound();
        }
        if (tick(2, 220)) {                       /* o anel de promessas: param, e depois partem */
            p = pick_target();
            ring(boss_px, boss_py, 8, (u8)(boss_t >> 2), 20, K_PROM, F_PROMISE | TGT(p));
        }
    }
}

/* ================================================================== a masmorra do Elixir */
#define M_PAUSA 0
#define M_CACADA 1
#define M_ALUNO 2
#define M_FURIA 3
static u8 m_state, m_t8;
static u16 m_t;
static s16 chest_x, chest_y;
static u8 chest_open;
static u8 sl_slot[3], sl_on[3], sl_hp[3];
static s16 sl_vx[3], sl_vy[3];
static u8 key_on, key_held;
static s16 key_x, key_y;
static s16 torch_x[2];
#define TORCH_Y 56
static u8 torch_lit[2], torch_slot[2], torch_order[2];
static u8 lighting;
static s16 fada_x, fada_y;     /* 12.4 */
static u8 spiral_a, drink_t, drink_p;

static u8 slimes_alive(void) {
    return sl_on[0] + sl_on[1] + sl_on[2];
}

static void spawn_slime(u8 i, s16 x, s16 y) {
    fire1(x, y, 0, 0, K_GOSMA0, F_DESTR | F_BIG | F_SOLID);
    if (sp_ret == 0xFFFF) { sl_on[i] = 0; return; }
    sl_slot[i] = (u8)sp_ret;
    bvx[sl_slot[i]] = sl_vx[i];
    bvy[sl_slot[i]] = sl_vy[i];
    sl_on[i] = 1;
}

static void light_torch(u8 i) {
    fire1(torch_x[i], TORCH_Y, 0, 0, K_TOCHA0, F_DESTR | F_BIG | F_SOLID | F_HARMLESS);
    if (sp_ret == 0xFFFF) return;
    torch_slot[i] = (u8)sp_ret;
    torch_lit[i] = 1;
}

static void new_round(void) {
    u8 i, p;
    s16 x;
    p = nearest_player(128, 150);
    chest_x = ppx(p) < 128 ? 160 + (rnd() & 63) : 32 + (rnd() & 63);      /* longe do aluno */
    chest_y = 150 + (rnd() & 31);
    chest_open = 0;
    for (i = 0; i < 3; ++i) {
        x = 24 + (rnd() & 127) + (rnd() & 63);
        if (x - chest_x < 24 && chest_x - x < 24) x = chest_x < 128 ? x + 48 : x - 48;
        sl_vx[i] = (rnd() & 1) ? 5 : -5;
        sl_vy[i] = (rnd() & 1) ? 3 : -3;
        sl_hp[i] = 2;
        spawn_slime(i, x, 84 + (rnd() & 47));
    }
    key_on = key_held = 0;
    torch_x[0] = chest_x < 128 ? 216 : 40;
    torch_x[1] = chest_x < 128 ? 40 : 216;
    torch_lit[0] = torch_lit[1] = 0;
    /* a mais perto do professor primeiro */
    if ((torch_x[0] > boss_px ? torch_x[0] - boss_px : boss_px - torch_x[0]) >
        (torch_x[1] > boss_px ? torch_x[1] - boss_px : boss_px - torch_x[1])) {
        torch_order[0] = 1; torch_order[1] = 0;
    } else {
        torch_order[0] = 0; torch_order[1] = 1;
    }
    lighting = 0;
    m_state = M_CACADA;
    m_t = 0;
    tm[0] = 60;
}

static void end_round(u8 state) {
    u8 i;
    for (i = 0; i < 3; ++i) {
        if (sl_on[i] && (bf[sl_slot[i]] & F_ALIVE)) bf[sl_slot[i]] = 0;
        sl_on[i] = 0;
    }
    for (i = 0; i < 2; ++i) {
        if (torch_lit[i] && (bf[torch_slot[i]] & F_ALIVE)) bf[torch_slot[i]] = 0;
        torch_lit[i] = 0;
    }
    key_on = key_held = 0;
    m_state = state;
    m_t = 0;
}

static void phase_masmorra(void) {
    u8 i, p, goal, s;
    s16 tx, ty;
    ++m_t;
    if (m_state == M_PAUSA) {
        walk_to(128, 46, 12);
        if (m_t > 70) new_round();
        return;
    }
    if (m_state == M_FURIA) {
        /* o professor bebeu: a espiral e os aneis */
        if (m_t < 210) {
            if (!(m_t % 7)) {
                for (i = 0; i < 3; ++i) fire1(boss_px, boss_py, spiral_a + i * 85, 11, K_PIPE, 0);
                spiral_a += 6;
            }
            if (!(m_t % 60)) ring(boss_px, boss_py, 12, spiral_a, 10, K_MSG, 0);
            if (!(m_t % 21)) boss_sound();
        } else {
            walk_to(128, 46, 14);
            if (m_t > 270) new_round();
        }
        return;
    }
    if (m_state == M_ALUNO) {
        walk_to(128, 46, 14);
        if (m_t > 120) new_round();                 /* kPausaDepoisDoAluno */
        return;
    }
    /* ---- a cacada */
    ++m_t8;
    for (i = 0; i < 3; ++i) {
        if (!sl_on[i]) continue;
        s = sl_slot[i];
        if (!(bf[s] & F_ALIVE) || (bk[s] != K_GOSMA0 && bk[s] != K_GOSMA1)) { sl_on[i] = 0; continue; }
        if ((bx[s] >> 4) < 16 && bvx[s] < 0) bvx[s] = -bvx[s];
        if ((bx[s] >> 4) > 240 && bvx[s] > 0) bvx[s] = -bvx[s];
        if ((by[s] >> 4) < 72 && bvy[s] < 0) bvy[s] = -bvy[s];
        if ((by[s] >> 4) > 140 && bvy[s] > 0) bvy[s] = -bvy[s];
        sl_vx[i] = bvx[s];
        sl_vy[i] = bvy[s];
        bk[s] = (m_t8 & 16) ? K_GOSMA1 : K_GOSMA0;
    }
    for (i = 0; i < 2; ++i)
        if (torch_lit[i] && (bf[torch_slot[i]] & F_ALIVE))
            bk[torch_slot[i]] = (m_t8 & 8) ? K_TOCHA1 : K_TOCHA0;
    /* a chave */
    if (key_on && !key_held) {
        for (p = 0; p < nplayers; ++p) {
            tx = ppx(p) - key_x; ty = ppy(p) - key_y;
            if (tx > -10 && tx < 10 && ty > -12 && ty < 12) {
                key_held = p + 1;
                message("Você pegou a chave pequena!", 1);
                play(SFX_PONTO_EXTRA, 3);
            }
        }
    }
    /* o bau: o aluno com a chave abre e ergue o Elixir */
    if (key_held) {
        p = key_held - 1;
        tx = ppx(p) - chest_x; ty = ppy(p) - chest_y;
        if (tx > -12 && tx < 12 && ty > -14 && ty < 14) {
            chest_open = 1;
            p_elixir[p] = 360;                       /* Degrau::bonus = 6 s */
            drink_t = 72;                            /* kErguido */
            drink_p = p;
            message("Você bebeu o Elixir!", 5);
            play(SFX_APROVADO, 3);
            end_round(M_ALUNO);
            return;
        }
    }
    /* o professor: as tochas, na ordem, e depois o bau */
    goal = 2;
    if (!torch_lit[torch_order[0]]) goal = torch_order[0];
    else if (!torch_lit[torch_order[1]]) goal = torch_order[1];
    if (goal < 2) {
        if (walk_to(torch_x[goal], TORCH_Y + 30, 13)) {       /* fica logo abaixo da tocha */
            if (++lighting >= 54) {                            /* Degrau::acender = 0,9 s */
                lighting = 0;
                light_torch(goal);
            }
        } else lighting = 0;
    } else if (walk_to(chest_x, chest_y - 34, 13)) {
        chest_open = 1;
        message("O professor bebeu o Elixir!", 4);
        play(SFX_REPROVADO, 2);
        end_round(M_FURIA);
        return;
    }
    /* o leque com que ele atrapalha a cacada */
    if (tick(0, 108)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 10, 14, K_TAGB, TGT(p));
    }
}

static void draw_masmorra(void) {
    u8 i, p, tgt_big = 0;
    s16 tx = 0, ty = 0, best, d, r;
    if (m_state != M_PAUSA || m_t > 0) {
        if (m_state == M_CACADA || chest_open)
            spr(chest_x - 8, chest_y - 8, chest_open ? TA(LT_BAU_ABERTO, LA_BAU_ABERTO) : TA(LT_BAU, LA_BAU), 1);
    }
    if (m_state == M_CACADA) {
        for (i = 0; i < 2; ++i)
            if (!torch_lit[i]) spr(torch_x[i] - 8, TORCH_Y - 8, TA(LT_TOCHA, LA_TOCHA), 1);
        if (key_on && !key_held) spr(key_x - 8, key_y - 8, TA(LT_CHAVE, LA_CHAVE), 1);
        if (key_held) spr(ppx(key_held - 1) + 2, ppy(key_held - 1) - 30, TA(LT_CHAVE, LA_CHAVE), 1);
        /* a fadinha: o inimigo mais perto do aluno; sem gosmas, o professor */
        best = 0x7FFF;
        for (i = 0; i < 3; ++i) {
            if (!sl_on[i]) continue;
            d = (bx[sl_slot[i]] >> 4) - ppx(0); if (d < 0) d = -d;
            r = (by[sl_slot[i]] >> 4) - ppy(0); if (r < 0) r = -r;
            if (d + r < best) {
                best = d + r;
                tx = bx[sl_slot[i]] >> 4;
                ty = by[sl_slot[i]] >> 4;
            }
        }
        if (best == 0x7FFF) {
            tx = boss_px;
            ty = boss_py;
            tgt_big = 1;
        }
        fada_x += ((tx << 4) - fada_x) >> 3;
        fada_y += (((ty - (tgt_big ? 30 : 14)) << 4) - fada_y) >> 3;
        spr((fada_x >> 4) - 4, (fada_y >> 4) - 4 + ((boss_t & 32) ? 1 : 0), TA(LT_FADA, LA_FADA), 0);
        r = (tgt_big ? 20 : 11) + ((boss_t & 16) ? 1 : 0);
        spr(tx - 4, ty - r - 4, TA(LT_SETA_V, LA_SETA_V), 0);
        spr(tx - 4, ty + r - 4, TA(LT_SETA_V, LA_SETA_V | 0x80), 0);
        spr(tx - r - 4, ty - 4, TA(LT_SETA_H, LA_SETA_H), 0);
        spr(tx + r - 4, ty - 4, TA(LT_SETA_H, LA_SETA_H | 0x40), 0);
    }
    if (drink_t) {
        --drink_t;
        p = drink_p;
        spr(ppx(p) - 8, ppy(p) - 42, TA(LT_ELIXIR, LA_ELIXIR), 1);
    }
}

/* ================================================================== a fenix do Phoenix */
#define F_VOANDO 1
#define F_CINZAS 2
#define F_APAGADA 3
static u8 fe_state, fe_hp, fe_ver, ash_hp, bc_warn;
static u16 fe_th, fe_timer;     /* fe_th: o angulo do oito, 8.8 */
static s16 fe_mx;               /* o meio do oito, 12.4 */
static s16 fe_x, fe_y;
static const s16 sock_x[4] = { 16, 240, 80, 176 };
static const s16 sock_y[4] = { 118, 118, 150, 150 };

static void fenix_box(void) {
    if (fe_state == F_VOANDO) {
        t2_on = 1;
        t2x = fe_x << 4; t2y = fe_y << 4;
        t2hw = 12 << 4; t2hh = 12 << 4;
    } else if (fe_state == F_CINZAS) {
        t2_on = 1;
        t2x = fe_x << 4; t2y = fe_y << 4;
        t2hw = 9 << 4; t2hh = 7 << 4;
    } else t2_on = 0;
}

static void fenix_start(void) {
    fe_state = F_VOANDO;
    fe_hp = 30;
    fe_ver = 0;
    fe_th = 0;
    fe_mx = 128 << 4;
    bc_warn = 0;
    tm[1] = 120;
    tm[2] = 40;
}

static void phase_fenix(void) {
    u8 p, i, a;
    s16 tx;
    sweep(40, 1);
    if (phase_t < 70) return;
    if (tick(0, 150)) {
        p = pick_target();
        fan(boss_px, boss_py + 6, aim_at(boss_px, boss_py + 6, p), 3, 9, 14, K_TAGB, TGT(p));
    }
    if (fe_state == F_VOANDO) {
        /* o oito deitado; o meio anda atras do aluno com atraso (o LiveView) */
        p = nearest_player(fe_x, fe_y);
        tx = ppx(p) << 4;
        if (tx > fe_mx + 8) fe_mx += 6; else if (tx < fe_mx - 8) fe_mx -= 6;
        if (fe_mx < (80 << 4)) fe_mx = 80 << 4;
        if (fe_mx > (176 << 4)) fe_mx = 176 << 4;
        fe_th += 182 + fe_ver * 27;                   /* uma volta a cada 6 s, mais rapida a cada versao */
        a = (u8)(fe_th >> 8);
        fe_x = (fe_mx >> 4) + sinm(a, 66);
        fe_y = 96 + sinm((u8)(a << 1), 26);
        if (tick(2, 66 - fe_ver * 6))
            fan(fe_x, fe_y + 8, 64, 4, 12, 13 + fe_ver, K_PENA, 0);
        /* o broadcast: o PubSub manda aos quatro sockets, e cada um responde com um anel */
        if (bc_warn) {
            if (!--bc_warn) {
                for (i = 0; i < 4; ++i) ring(sock_x[i], sock_y[i], 6, (u8)(boss_t + i * 16), 10, K_MSG, 0);
                boss_sound();
                clear_row(3);
            }
        } else if (tick(1, 240)) {
            bc_warn = 36;                              /* kAvisoDoBroadcast */
            txtc(3, 7, "PubSub.broadcast");
        }
        /* o corpo dela queima */
        for (p = 0; p < nplayers; ++p) {
            tx = ppx(p) - fe_x;
            a = (u8)(ppy(p) - fe_y + 10);
            if (tx > -9 && tx < 9 && a < 20) take_hit(p);
        }
    } else if (fe_state == F_CINZAS) {
        if (!--fe_timer) {
            /* renasce, mais forte, com um anel de fogo */
            ring(fe_x, fe_y, 16, (u8)boss_t, 12 + fe_ver, K_PENA, 0);
            ++fe_ver;
            fe_hp = 30;
            fe_state = F_VOANDO;
            message("A fênix renasceu!", 4);
            play(SFX_DISPARO_A, 1);
        }
    } else if (fe_state == F_APAGADA) {
        if (!--fe_timer) {
            fe_hp = 30;
            fe_state = F_VOANDO;
        }
    }
    fenix_box();
}

static void draw_fenix(void) {
    u8 i, f, k;
    u8 t;
    for (i = 0; i < 4; ++i) spr(sock_x[i] - 4, sock_y[i] - 4, TA(LT_SOCKET, LA_SOCKET), 0);
    if (fe_state == F_VOANDO) {
        f = (u8)((boss_t >> 3) & 3);
        t = f == 0 ? LT_FENIX0 : f == 1 ? LT_FENIX1 : f == 2 ? LT_FENIX2 : LT_FENIX3;
        spr(fe_x - 16, fe_y - 16, TA(t, LA_FENIX0), 1);
        spr(fe_x, fe_y - 16, TA(t + 2, LA_FENIX0), 1);
        spr(fe_x - 16, fe_y, TA(t + 32, LA_FENIX0), 1);
        spr(fe_x, fe_y, TA(t + 34, LA_FENIX0), 1);
        if (bc_warn && (bc_warn & 2)) {
            for (i = 0; i < 4; ++i)
                for (k = 1; k < 4; ++k)
                    spr(fe_x + (((sock_x[i] - fe_x) * k) >> 2) - 4, fe_y + (((sock_y[i] - fe_y) * k) >> 2) - 4,
                        TA(LT_LINHA, LA_LINHA), 0);
        }
    } else if (fe_state == F_CINZAS) {
        spr(fe_x - 8, fe_y - 8 + ((fe_timer & 8) ? 1 : 0), TA(LT_CINZAS, LA_CINZAS), 1);
    }
}

/* ================================================================== as entradas */
void lucas_begin(void) {
    dv_on = 0;
    set_cg(&pal_editor[0], 32, 9);
}

void lucas_phase(void) {
    memset(r_on, 0, sizeof r_on);
    memset(tm, 0, sizeof tm);
    tm[0] = 20;
    tm[1] = 60;
    tm[2] = 100;
    lances = 0;
    rule_text_t = 0;
    clear_row(3);
    t2_on = 0;
    if (phase == 0) {
        div_new();
    } else if (phase == 1) {
        /* document.querySelector("div"): a MESMA <div>, com tudo o que o CSS fez */
        dv_drawn_w = 0;
        dv_over_t = 60;
    } else {
        div_off();
    }
    if (phase == 2) {
        set_cg(&pal_editor[9], 32, 9);
        m_state = M_PAUSA;
        m_t = 0;
        sl_on[0] = sl_on[1] = sl_on[2] = 0;
        torch_lit[0] = torch_lit[1] = 0;
        key_on = key_held = 0;
        chest_open = 0;
        drink_t = 0;
        wx = boss_px << 4;
        wy = boss_py << 4;
        fada_x = 128 << 4;
        fada_y = 160 << 4;
    }
    if (phase == 3) {
        set_cg(&pal_editor[18], 32, 9);
        fenix_start();
    }
}

void lucas_update(void) {
    switch (phase) {
    case 0:
        sweep(76, 0);
        phase_dom();
        break;
    case 1:
        sweep(76, 0);
        phase_dom();
        break;
    case 2:
        phase_masmorra();
        break;
    default:
        phase_fenix();
        break;
    }
}

void lucas_draw(void) {
    if (phase == 2) draw_masmorra();
    else if (phase == 3) draw_fenix();
}

void lucas_event(void) {
    u8 i, s, p, a;
    s16 c;
    switch (evc_t) {
    case 0:
        /* as promessas que pararam: then() - partem no aluno */
        for (i = 0; i < MAXB; ++i) {
            if (!(bf[i] & F_NEEDAIM)) continue;
            p = (u8)(bf[i] >> 8) & 3;
            p = p ? p - 1 : 0;
            aim_x0 = bx[i] >> 4; aim_y0 = by[i] >> 4;
            aim_x1 = ppx(p); aim_y1 = ppy(p);
            aim_angle();
            a = (u8)aim_ret;
            c = costab[a];
            bvx[i] = (c * 22) >> 7;
            c = costab[(u8)(a - 64)];
            bvy[i] = (c * 22) >> 7;
            bf[i] &= ~F_NEEDAIM;
        }
        need_aim = 0;
        break;
    case EV_PLAYERHIT:
        /* a regra que acerta o aluno pesa (CSS) ou trava (JavaScript) */
        if (evc_b == K_CSS) p_slow[evc_a] = 90;
        else if (evc_b == K_JS) p_freeze[evc_a] = 42;
        break;
    case EV_DESTR:
        s = (u8)evc_b;
        if (phase != 2) break;
        for (i = 0; i < 3; ++i) {
            if (sl_on[i] && sl_slot[i] == s) {
                evc_used = 1;
                if (--sl_hp[i]) {
                    spawn_slime(i, evc_x, evc_y);   /* ainda de pe */
                    play(SFX_PECA, 2);
                } else {
                    sl_on[i] = 0;
                    add_nota(nplayers == 1 ? 48 : 24);
                    fx_add(FX_SPARK, evc_x, evc_y, TA(T_BRILHO, A_BRILHO), 12);
                    play(SFX_PECA, 2);
                    if (!slimes_alive() && m_state == M_CACADA) {
                        key_on = 1;                 /* cai a chave pequena onde caiu a ultima */
                        key_x = evc_x;
                        key_y = evc_y;
                    }
                }
                return;
            }
        }
        for (i = 0; i < 2; ++i) {
            if (torch_lit[i] && torch_slot[i] == s) {
                evc_used = 1;
                torch_lit[i] = 0;                   /* o tiro apaga a tocha: ele tem de voltar */
                fx_add(FX_SPARK, evc_x, evc_y, TA(T_BRILHO, A_BRILHO), 10);
                play(SFX_PECA, 2);
                return;
            }
        }
        break;
    case EV_T2HIT:
        if (fe_state == F_VOANDO) {
            fx_add(FX_RISE, evc_x, evc_y, evc_a ? TA(T_RESP2, A_RESP2) : TA(T_RESP1, A_RESP1), 14);
            if (!--fe_hp) {
                fe_state = F_CINZAS;
                fe_timer = 210;                     /* kRenascer = 3,5 s */
                ash_hp = 6;
                if (fe_y > 190) fe_y = 190;
                add_nota(300);                      /* kPremioPorDerrubar */
                message("A fênix virou cinzas!", 1);
                play(SFX_EXPLICOU, 3);
                bc_warn = 0;
                clear_row(3);
            }
        } else if (fe_state == F_CINZAS) {
            if (!--ash_hp) {
                fe_state = F_APAGADA;
                fe_timer = 240;                     /* kApagada = 4 s */
                add_nota(200);                      /* kPremioPorApagar */
                message("As cinzas se apagaram!", 5);
                play(SFX_PONTO_EXTRA, 3);
            }
        }
        fenix_box();
        break;
    }
}

void lucas_end(void) {
    t2_on = 0;
    div_off();
    clear_row(3);
}
