/*
 * DPI Bullet Hell - versao Super Nintendo (em desenvolvimento).
 *
 * As telas (titulo, grade do curso, resultado) e o laco da batalha. O que e de cada professor -
 * movimento, ataques, o que aparece no campo - mora no banco dele (lucas.c, andre.c) e e chamado
 * pelas entradas far_*. A nota segue Regras/Nota.h do original.
 */
#pragma static-locals(on)
#pragma code-name("MAINCODE")

#include <string.h>
#include "game.h"

/* ------------------------------------------------------------------ chefes: as entradas */
static void b_begin(void)  { if (boss_id) far_andre_begin(); else far_lucas_begin(); }
static void b_phase(void)  { if (boss_id) far_andre_phase(); else far_lucas_phase(); }
static void b_update(void) { if (boss_id) far_andre_update(); else far_lucas_update(); }
static void b_draw(void)   { if (boss_id) far_andre_draw(); else far_lucas_draw(); }
static void b_event(void)  { if (boss_id) far_andre_event(); else far_lucas_event(); }
static void b_end(void)    { if (boss_id) far_andre_end(); else far_lucas_end(); }

/* ------------------------------------------------------------------ controles */
static void read_pads(void) {
    pad_old[0] = pad[0];
    pad_old[1] = pad[1];
    pad[0] = joy1;
    pad[1] = joy2;
    pad_new[0] = pad[0] & ~pad_old[0];
    pad_new[1] = pad[1] & ~pad_old[1];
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

static void load(u8 asset, u16 vram) {
    arg0 = asset;
    arg1 = vram;
    vram_load();
}

static void video_common(u8 obj) {
    REG(0x2105) = 0x09;     /* modo 1, BG3 por cima de tudo */
    REG(0x2101) = 0x03;     /* sprites 8x8 e 16x16, tiles em $6000 */
    REG(0x2107) = 0x58;     /* BG1 mapa $5800 */
    REG(0x2108) = 0x5C;     /* BG2 mapa $5C00 */
    REG(0x2109) = 0x70;     /* BG3 mapa $7000 */
    REG(0x210B) = 0x40;     /* BG1 tiles $0000, BG2 $4000 */
    REG(0x210C) = 0x05;     /* BG3 tiles $5000 */
    REG(0x2130) = 0x00;
    REG(0x2131) = 0x3F;     /* soma a cor fixa (os lampejos) em tudo */
    load(AS_FONT, 0x5000);
    load(obj, 0x6000);
    flash_r = flash_g = flash_b = 0;
    bg1_hofs = bg2_hofs = 0;
    bg1_vofs = bg2_vofs = 0xFFFF;
    arg0 = 0; arg1 = 0x5C00; arg2 = 0x400;     /* o BG2 limpo */
    vram_fill();
    memset(bg3_map, 0, sizeof bg3_map);
}

static void clear_engine(void) {
    memset(bf, 0, sizeof bf);
    memset(sa, 0, sizeof sa);
    pcol[0] = pcol[1] = 0;
    pshield[0] = pshield[1] = 0;
    wave_r = 0;
    boss_on = 0;
    need_aim = 0;
    t2_on = 0;
}

/* ------------------------------------------------------------------ o boletim (SRAM) */
static u16 best[NMATERIAS][2];

static void load_save(void) {
    u8 i;
    sram_read();
    if (save_buf[0] == 'D' && save_buf[1] == 'P' && save_buf[2] == 'I' && save_buf[3] == '3') {
        memcpy(best, &save_buf[4], sizeof best);
        for (i = 0; i < NMATERIAS; ++i) {
            if (best[i][0] > 10000) best[i][0] = 0;
            if (best[i][1] > 10000) best[i][1] = 0;
        }
    } else {
        memset(best, 0, sizeof best);
    }
}

static void store_save(void) {
    save_buf[0] = 'D'; save_buf[1] = 'P'; save_buf[2] = 'I'; save_buf[3] = '3';
    memcpy(&save_buf[4], best, sizeof best);
    sram_write();
}

static u8 aprovada(u8 i) {
    return best[i][0] >= 6000 || best[i][1] >= 6000;
}

static u8 aprovadas(void) {
    u8 i, n = 0;
    for (i = 0; i < NMATERIAS; ++i)
        if (aprovada(i)) ++n;
    return n;
}

/* ------------------------------------------------------------------ desenho comum */
static u8 anim;

static void draw_player(u8 p, s16 x, s16 y, u8 frame) {
    u8 attr = 0x30 | (p << 1);
    u8 t = (u8)(T_PLAYER0 + (frame << 1));
    spr(x - 8, y - 22, TA(t, attr), 1);
    spr(x - 8, y - 6, TA(t + 32, attr), 1);
}

/* uma linha com varios pedacos (texto codificado) */
static char line[40];
static u8 line_n;

static void ln_reset(void) { line_n = 0; line[0] = 0; }
static void ln_add(const char* s) {
    while (*s && line_n < 39) line[line_n++] = *s++;
    line[line_n] = 0;
}
static void ln_ch(u8 c) {
    if (line_n < 39) line[line_n++] = c;
    line[line_n] = 0;
}

static void aprovadas_line(u8 x, u8 y) {
    ln_reset();
    ln_add(S_APROVADAS);
    ln_ch(' ');
    fmt_u(aprovadas());
    ln_add(nbuf);
    ln_ch(' ');
    ln_add(S_DE);
    ln_ch(' ');
    fmt_u(NMATERIAS);
    ln_add(nbuf);
    txt(x, y, 6, line);
}

/* ================================================================== titulo */
static u8 menu_sel;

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
    clear_row(23);
    aprovadas_line(9, 23);
}

static u8 title(void) {
    u16 t = 0;
    screen_off();
    clear_engine();
    video_common(AS_OBJ_LUCAS);
    arg0 = AS_CG_TITLE; cgram_load();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    load(AS_LOGO, 0x4000);
    load(AS_LOGO_MAP, 0x5C00);
    REG(0x212C) = 0x17;
    title_text();
    bg3_upload();
    oam_begin();
    oam_finish();
    play(MUSICA_LIGA, 0);
    fade_in();
    for (;;) {
        ++t;
        oam_begin();
        draw_player(0, 40, 160, (u8)((t >> 4) & 3));
        draw_boss(216, 150, 2);
        oam_finish();
        bg2_vofs = 0xFFFF - ((costab[(u8)(t << 1)] + 64) >> 6);
        wait_frame();
        read_pads();
        rnd();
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

/* ================================================================== a grade do curso */
static u8 grade_sel;
static u8 grade_page;

static const u8 los_tile[12] = { GT_LOS0, GT_LOS1, GT_LOS2, GT_LOS3, GT_LOS4, GT_LOS5, GT_LOS6, GT_LOS7,
                                 GT_LOS7, GT_LOS9, GT_LOS10, GT_LOS11 };
static const u8 los_attr[12] = { GA_LOS0, GA_LOS1, GA_LOS2, GA_LOS3, GA_LOS4, GA_LOS5, GA_LOS6, GA_LOS7,
                                 GA_LOS7, GA_LOS9, GA_LOS10, GA_LOS11 };

static u8 jogavel(u8 i) {
    return mat_chefe[i] != 255;
}

static void grade_labels(void) {
    u8 i, pal;
    for (i = 1; i < 24; ++i) clear_row(i);
    txtc(1, 1, grade_page ? S_OPTATIVAS : S_GRADE);
    clear_row(2);
    aprovadas_line(1, 2);
    txt(1, 3, 6, S_GRADE_DICA);
    if (grade_page == 0) txt(20, 3, 7, S_MAIS);
    else txt(18, 3, 7, S_VOLTA_OBRIG);
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_pagina[i] != grade_page) continue;
        pal = !jogavel(i) ? 6 : aprovada(i) ? 5 : 0;
        if (i == grade_sel) pal = 1;
        txt(mat_k[i], mat_r[i] + 2, pal, mat_rotulo[i]);
    }
    REG(0x212C) = grade_page ? 0x15 : 0x17;    /* as ligacoes so na primeira pagina */
}

static void grade_panel(void) {
    u8 i = grade_sel;
    clear_row(24);
    clear_row(25);
    clear_row(26);
    txtc(24, 0, mat_nome[i]);
    ln_reset();
    ln_add(mat_codigo[i]);
    ln_ch(' ');
    ln_ch(CH_DOT);
    ln_ch(' ');
    ln_add(S_PROF_);
    ln_ch(' ');
    ln_add(mat_prof[i]);
    txtc(25, 7, line);
    if (!jogavel(i)) {
        txtc(26, 6, S_EM_BREVE);
        return;
    }
    ln_reset();
    ln_add(S_MELHOR_SOLO);
    ln_ch(' ');
    if (best[i][0]) { fmt_nota(best[i][0]); ln_add(nbuf); } else ln_add(S_SEM_NOTA);
    ln_add("  ");
    ln_ch(CH_DOT);
    ln_add("  ");
    ln_add(S_MELHOR_DUPLA);
    ln_ch(' ');
    if (best[i][1]) { fmt_nota(best[i][1]); ln_add(nbuf); } else ln_add(S_SEM_NOTA);
    txtc(26, aprovada(i) ? 5 : 0, line);
}

/* a materia mais perto da linha r na coluna c */
static u8 in_column(u8 c, u8 r) {
    u8 i, best_i = 255, d, best_d = 255;
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_coluna[i] != c) continue;
        d = mat_r[i] > r ? mat_r[i] - r : r - mat_r[i];
        if (d < best_d) {
            best_d = d;
            best_i = i;
        }
    }
    return best_i;
}

static void grade_move(s8 dc, s8 dr) {
    u8 c = mat_coluna[grade_sel], r = mat_r[grade_sel], i, n = 255, best_r;
    if (dr) {
        best_r = dr < 0 ? 0 : 255;
        for (i = 0; i < NMATERIAS; ++i) {
            if (mat_coluna[i] != c) continue;
            if (dr < 0 && mat_r[i] < r && mat_r[i] >= best_r) { best_r = mat_r[i]; n = i; }
            if (dr > 0 && mat_r[i] > r && mat_r[i] <= best_r) { best_r = mat_r[i]; n = i; }
        }
    } else {
        if (dc < 0 && c > 0) n = in_column(c - 1, r);
        if (dc > 0 && c < 7) n = in_column(c + 1, r);
    }
    if (n == 255) return;
    play(SFX_TOQUE, 3);
    grade_sel = n;
    if (mat_pagina[n] != grade_page) {
        grade_page = mat_pagina[n];
    }
    grade_labels();
    grade_panel();
}

static void grade_draw(u16 t) {
    u8 i, f;
    s16 x, y;
    oam_begin();
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_pagina[i] != grade_page) continue;
        if (!jogavel(i)) f = i == grade_sel ? 11 : 10;
        else if (i == grade_sel) {
            f = (u8)((t >> 2) & 15);
            f = f < 7 ? f + 1 : 7;
        } else f = aprovada(i) ? 9 : 0;
        x = ((s16)mat_k[i] << 3) - 4;
        y = (s16)mat_r[i] << 3;
        if (i == grade_sel) y -= (t & 16) ? 1 : 0;
        spr(x, y, TA(los_tile[f], los_attr[f]), 1);
        spr(x + 16, y, TA(los_tile[f] + 2, los_attr[f]), 1);
    }
    oam_finish();
}

/* devolve a materia escolhida, ou 255 para voltar ao titulo */
static u8 grade(void) {
    u16 t = 0;
    u8 escolha = 255;
    screen_off();
    clear_engine();
    video_common(AS_OBJ_GRADE);
    arg0 = AS_CG_GRADE; cgram_load();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    load(AS_GRADE_LIN, 0x4000);
    load(AS_GRADE_LIN_MAP, 0x5C00);
    grade_page = mat_pagina[grade_sel];
    grade_labels();
    grade_panel();
    bg3_upload();
    grade_draw(0);
    fade_in();
    for (;;) {
        ++t;
        grade_draw(t);
        wait_frame();
        read_pads();
        rnd();
        if (pad_new[0] & K_UP) grade_move(0, -1);
        else if (pad_new[0] & K_DOWN) grade_move(0, 1);
        else if (pad_new[0] & K_LEFT) grade_move(-1, 0);
        else if (pad_new[0] & K_RIGHT) grade_move(1, 0);
        else if (pad_new[0] & (K_B | K_START | K_A)) {
            if (jogavel(grade_sel)) {
                play(SFX_PONTO_EXTRA, 3);
                escolha = grade_sel;
                break;
            }
            play(SFX_REPROVADO, 3);
        } else if (pad_new[0] & (K_Y | K_SELECT | K_X)) {
            play(SFX_TOQUE, 3);
            break;
        }
    }
    fade_out();
    return escolha;
}

/* ================================================================== batalha */
static u8 fire_cd[2], nofire[2];
static u16 last_extra[2];
static u8 star_on, star_cnt;
static s16 star_x, star_y;
static u8 announce_t;
static u8 sec_left, sec_frames;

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
                spr(fx_x[i] - 4 + cosm(a, r), fx_y[i] - 4 + sinm(a, r), fx_tile[i], 0);
            }
            break;
        }
    }
}

/* as posicoes prontas dos aneis (sem multiplicar a cada quadro) */
static s8 shield_dx[16], shield_dy[16];
static s16 wave_ix[12], wave_iy[12];
static s16 wave_ox[12], wave_oy[12];

static void make_tables(void) {
    u8 k;
    for (k = 0; k < 16; ++k) {
        shield_dx[k] = (s8)cosm((u8)(k << 4), 13);
        shield_dy[k] = (s8)sinm((u8)(k << 4), 13);
    }
    for (k = 0; k < 12; ++k) {
        wave_ix[k] = costab[(u8)(k * 21)] * 12;
        wave_iy[k] = costab[(u8)(k * 21 - 64)] * 12;
    }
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

static void hud_phase(void) {
    clear_cols(12, 1, 14);
    txt(12, 1, 7, phase_name[phase]);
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
    txtc(12, 1, phase_name[phase]);
    txtc(13, 0, phase_sub[phase]);
    announce_t = 120;
}

/* ---- os alunos */
static void spawn_shot(u8 p, s16 dx) {
    u8 i = p ? 6 : 0, end = i + 6;
    for (; i < end; ++i) {
        if (!sa[i]) {
            sx[i] = px[p] + (dx << 4);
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
    if (p_freeze[p]) { sp = sp / 5; --p_freeze[p]; }
    else if (p_slow[p]) { sp = (sp * 3) / 5; --p_slow[p]; }
    if (p_elixir[p]) { sp += sp >> 2; --p_elixir[p]; }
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
    if ((k & K_B) && !fire_cd[p] && !nofire[p] && !p_freeze[p]) {
        if (p_elixir[p]) {              /* o Elixir: as Duvidas saem em duas */
            spawn_shot(p, -4);
            spawn_shot(p, 4);
        } else {
            spawn_shot(p, 0);
        }
        fire_cd[p] = 7;                /* PontoExtra::kEntreTiros = 0,12 s */
        if (p == 0 || !(frame_count & 1)) play(SFX_TIRO, (u8)p * 4);
    }

    if ((pad_new[p] & K_A) && extra[p]) {
        --extra[p];
        ++spent;
        hud_extras();
        play(SFX_PONTO_EXTRA, 3);
        if (nplayers == 1) {
            start_wave(ppx(p), ppy(p));
            nofire[p] = 90;
            add_nota(12 * 48);
        } else {
            pshield[p ^ 1] = 180;
            fx_add(FX_SPARK, ppx(p ^ 1), ppy(p ^ 1) - 14, TA(T_ESCUDO, A_ESCUDO), 20);
            if ((u16)(frame_count - last_extra[p ^ 1]) <= 30) {
                start_wave(((px[0] + px[1]) >> 5), ((py[0] + py[1]) >> 5));
                message(S_SINCRONIA, 1);
            }
            last_extra[p] = frame_count;
        }
    }
    if (nplayers == 2 && (pad_new[p] & (K_Y | K_X))) {
        fx_add(FX_SINAL, ppx(p), ppy(p) - 4, TA(T_ANEL, A_ANEL), 30);
        play(SFX_SINAL, 3);
    }

    if (inv[p]) --inv[p];
    pcol[p] = (inv[p] || p_elixir[p]) ? 0 : 1;
    if (pshield[p]) --pshield[p];
}

static void process_events(void) {
    u8 i, p, tgt;
    u16 f, raw;
    for (i = 0; i < (u8)(ev_n >> 1); ++i) {
        p = (u8)ev_a[i];
        evc_t = (u8)ev_t[i];
        evc_a = p;
        evc_b = ev_b[i];
        evc_x = ev_x[i] >> 4;
        evc_y = ev_y[i] >> 4;
        evc_used = 0;
        switch (evc_t) {
        case EV_BOSSHIT:
            raw = nplayers == 1 ? 48 : 24;          /* kGanhoPorAcerto, repartido */
            f = near_factor(p);
            raw = (raw * f) >> 8;
            if (p_elixir[p]) raw += raw >> 1;       /* o Elixir: cada acerto vale mais */
            add_nota(raw);
            ++answered;
            ++team_hits;
            if (hr[p] < 250) ++hr[p];
            boss_flash = 3;
            fx_add(FX_RISE, evc_x, evc_y,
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
            b_event();
            if (!evc_used) take_hit(p);
            break;
        case EV_DESTR:
            b_event();
            if (evc_used) break;
            tgt = (u8)(evc_b >> 8);
            fx_add(FX_SPARK, evc_x, evc_y, TA(T_BRILHO, A_BRILHO), 10);
            if (nplayers == 2 && tgt && tgt != p + 1) {
                add_nota(48);
                ++covers;
                fx_add(FX_HEART, ppx(tgt - 1), ppy(tgt - 1) - 18,
                       p ? TA(T_CORACAO2, A_CORACAO2) : TA(T_CORACAO1, A_CORACAO1), 40);
            } else {
                add_nota(nplayers == 1 ? 48 : 24);
            }
            play(SFX_PECA, 2);
            break;
        default:
            b_event();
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
        dx = ppx(p) - star_x;
        dy = ppy(p) - star_y;
        if (dx > -11 && dx < 11 && dy > -14 && dy < 14) {
            if (extra[p] < 3) ++extra[p];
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
        if (focus[p]) spr(ppx(p) - 4, ppy(p) - 4, TA(T_HITBOX, A_HITBOX), 0);
    if (nplayers == 2 && boss_on)
        spr(ppx(target) - 4, ppy(target) - 32, TA(T_MIRA, A_MIRA), 0);
    fx_draw();
    for (p = 0; p < nplayers; ++p) {
        if (inv[p] && (inv[p] & 4)) continue;
        draw_player(p, ppx(p), ppy(p), moving[p] ? (u8)((anim >> 3) & 3) : 0);
        if (pshield[p] && (pshield[p] > 40 || (pshield[p] & 4))) {
            for (k = 0; k < 6; ++k) {
                u8 a = (u8)((k * 3 + (frame_count >> 2)) & 15);
                spr(ppx(p) - 4 + shield_dx[a], ppy(p) - 4 + shield_dy[a], TA(T_ESCUDO, A_ESCUDO), 0);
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
    if (boss_on || result) b_draw();
    if (boss_on && !boss_hidden) draw_boss(boss_px, boss_py, boss_flash ? 7 : boss_pal);
    oam_finish();
}

static void start_phase(u8 ph) {
    phase = ph;
    phase_t = 0;
    phase_hit = 0;
    kill_bullets();
    sec_left = 20;
    sec_frames = 0;
    b_phase();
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
    u8 p;
    screen_off();
    clear_engine();
    video_common(boss_id ? AS_OBJ_ANDRE : AS_OBJ_LUCAS);
    arg0 = boss_id ? AS_CG_ANDRE : AS_CG_LUCAS; cgram_load();
    load(boss_id ? AS_ED_ANDRE : AS_ED_LUCAS, 0x0000);
    load(boss_id ? AS_ED_ANDRE_MAP : AS_ED_LUCAS_MAP, 0x5800);
    if (boss_id) {
        load(AS_VETOR, 0x4000);
        load(AS_VETOR_MAP, 0x5C00);
    } else {
        load(AS_DIV, 0x4000);
    }
    REG(0x212C) = 0x15;     /* BG1, BG3 e sprites; o chefe liga o BG2 quando quer */
    memset(fx_t, 0, sizeof fx_t);
    memset(bg2_patch, 0, sizeof bg2_patch);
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
    boss_hidden = 0;
    boss_pal = 2;
    gain_mult = 256;
    extra[0] = extra[1] = 1;
    last_extra[0] = last_extra[1] = 0x8000;
    for (p = 0; p < 2; ++p) {
        inv[p] = fire_cd[p] = nofire[p] = focus[p] = moving[p] = 0;
        p_slow[p] = p_freeze[p] = 0;
        p_elixir[p] = 0;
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
    bossx = boss_px << 4;
    bossy = (boss_py + 2) << 4;
    b_begin();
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
        if (!(anim & 3)) --bg1_vofs;

        for (p = 0; p < nplayers; ++p) player_update(p);
        if (!result) {
            ++boss_t;
            b_update();
            bossx = boss_px << 4;
            bossy = (boss_py + 2) << 4;
            ++phase_t;
        }
        engine_update();
        if (need_aim) { evc_t = 0; b_event(); }   /* as promessas do Lucas */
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
                if (nota >= 10000) {            /* Nota::AposTerceiraFase */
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
                kill_bullets();
                clear_cols(29, 1, 2);
                boss_on = 0;
                t2_on = 0;
                b_end();
                play(result == 1 ? SFX_APROVADO : SFX_REPROVADO, 2);
            }
        }
    }
    if (result == 3) b_end();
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
    if (nota > best[materia][nplayers - 1]) {
        best[materia][nplayers - 1] = nota;
        store_save();
        rec = 1;
    }
    screen_off();
    video_common(boss_id ? AS_OBJ_ANDRE : AS_OBJ_LUCAS);
    arg0 = AS_CG_TITLE; cgram_load();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    REG(0x212C) = 0x15;
    ln_reset();
    ln_add(mat_codigo[materia]);
    ln_ch(' ');
    ln_ch(CH_DOT);
    ln_ch(' ');
    ln_add(mat_nome[materia]);
    txtc(3, 6, line);
    ln_reset();
    ln_add(S_PROF_);
    ln_ch(' ');
    ln_add(mat_prof[materia]);
    txtc(4, 6, line);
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
    u8 m;
    make_tables();
    load_save();
    for (;;) {
        nplayers = title();
        for (;;) {
            m = grade();
            if (m == 255) break;
            materia = m;
            grade_sel = m;
            boss_id = mat_chefe[m];
            battle();
            if (result != 3) result_screen();
        }
    }
}
