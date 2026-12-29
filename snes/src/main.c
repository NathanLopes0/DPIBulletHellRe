/*
 * DPI Bullet Hell - versao Super Nintendo (em desenvolvimento).
 *
 * As telas (titulo, grade do curso, resultado) e o laco da batalha. O que e de cada professor -
 * movimento, ataques, o que aparece no campo - mora no banco dele (um arquivo por
 * chefe) e e chamado pelas entradas de far.s. A nota segue Regras/Nota.h do original.
 */
#pragma static-locals(on)
#pragma code-name("MAINCODE")

#include <string.h>
#include "game.h"
#include "semestre.h"

/* os graficos do chefe b (assets.h): 0 sprites, 1 cores, 2 fundo, 3 mapa do fundo */
#define AS_DO_CHEFE(b, k) (u8)(AS_CHEFES + ((b) << 2) + (k))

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
    bg2q_ini = bg2q_fim = 0;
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

/* ------------------------------------------------------------------ o que fica gravado (SRAM)
 * O save mora em save_buf: "DPI5", o nivel, os avisos, as duas personagens, e por materia as quatro
 * melhores notas (Normal solo e dupla, Dificil solo e dupla), as mencoes e quantas provas fez. O
 * save "DPI4" (17 materias) e o "DPI3", das duas primeiras provas, sao convertidos. */
#define sv_nivel  save_buf[4]
#define sv_avisos save_buf[5]                          /* bit 0: o codigo secreto */
#define sv_pers   ((u8 (*)[5])&save_buf[6])            /* corte, pele, cabelo, camisa, calca */
#define sv_best   ((u16 (*)[4])&save_buf[16])
#define sv_menc   ((u16*)&save_buf[160])
#define sv_provas (&save_buf[196])
#define sv_vistas (&save_buf[214])                     /* as materias que a grade ja mostrou abertas */

static u8 soma_save(void) {
    u8 i, c = 0x5A;
    for (i = 0; i < 255; ++i) c += save_buf[i];
    return c;
}

static void store_save(void) {
    save_buf[255] = soma_save();
    sram_write();
}

static void save_novo(void) {
    memset(save_buf, 0, sizeof save_buf);
}

static void save_cabecalho(void) {
    u8 p;
    save_buf[0] = 'D'; save_buf[1] = 'P'; save_buf[2] = 'I'; save_buf[3] = '5';
    sv_nivel = sv_avisos = 0;
    for (p = 0; p < 2; ++p) {
        sv_pers[p][0] = p ? CORTE_LONGO : PADRAO_CORTE;
        sv_pers[p][1] = p ? 5 : PADRAO_PELE;
        sv_pers[p][2] = p ? 0 : PADRAO_CABELO;
        sv_pers[p][3] = p ? 7 : PADRAO_CAMISA;         /* o jogador 2 de laranja, como os tiros dele */
        sv_pers[p][4] = PADRAO_CALCA;
    }
}

static u16 menc_da_nota(u16 n) {
    u16 m = 0;
    if (n >= 6000) m |= ME_BRONZE;
    if (n >= 8000) m |= ME_PRATA;
    if (n >= 9000) m |= ME_OURO;
    if (n >= 10000) m |= ME_NOTACHEIA;
    return m;
}

static void load_save(void) {
    u8 i;
    u16 a, b;
    sram_read();
    if (save_buf[0] == 'D' && save_buf[1] == 'P' && save_buf[2] == 'I') {
        if (save_buf[3] == '5' && save_buf[255] == soma_save()) return;
        if (save_buf[3] == '4' && save_buf[255] == soma_save()) {     /* 17 materias: abre lugar para mais uma */
            memmove(&save_buf[214], &save_buf[203], 3);
            memmove(&save_buf[196], &save_buf[186], 17);
            memmove(&save_buf[160], &save_buf[152], 34);
            memset(&save_buf[152], 0, 8);
            memset(&save_buf[194], 0, 2);
            save_buf[213] = 0;
            memset(&save_buf[217], 0, 255 - 217);
            save_buf[3] = '5';
            return;
        }
        if (save_buf[3] == '3') {
            /* de tras para a frente: o lugar novo fica sempre depois do velho */
            for (i = 16; i-- > 0; ) {
                a = *(u16*)&save_buf[4 + (i << 2)];
                b = *(u16*)&save_buf[6 + (i << 2)];
                if (a > 10000) a = 0;
                if (b > 10000) b = 0;
                sv_best[i][0] = a;
                sv_best[i][1] = b;
                sv_best[i][2] = sv_best[i][3] = 0;
            }
            memset(&save_buf[144], 0, 256 - 144);
            for (i = 0; i < 16; ++i)
                sv_menc[i] = menc_da_nota(sv_best[i][0]) | menc_da_nota(sv_best[i][1])
                             | (sv_best[i][1] >= 6000 ? ME_DUPLA : 0);
            save_cabecalho();
            return;
        }
    }
    save_novo();
    save_cabecalho();
}

static u8 aprovada(u8 i) {
    return (sv_menc[i] & ME_BRONZE) != 0;
}

static u8 aprovadas(void) {
    u8 i, n = 0;
    for (i = 0; i < NA_GRADE; ++i)
        if (aprovada(i)) ++n;
    return n;
}

static u8 com_mencao(u8 bit) {
    u8 i, n = 0;
    u16 m = (u16)1 << bit;
    for (i = 0; i < NA_GRADE; ++i)
        if (sv_menc[i] & m) ++n;
    return n;
}

/* ------------------------------------------------------------------ o desbloqueio (materias.json) */
static u8 aberta(u8 i) {
    u8 k, n;
    if (i == MAT_SECRETA && (sv_avisos & 1)) return aprovada(MAT_213);     /* o codigo secreto */
    switch (reg_tipo[i]) {
    case 1:
        if (!aprovada(reg_a[i])) return 0;
        break;
    case 2:
        for (k = n = 0; k < NA_GRADE; ++k)
            if (mat_coluna[k] == reg_a[i] && aprovada(k)) ++n;
        if (n < reg_b[i]) return 0;
        break;
    }
    for (k = 0; k < 4 && reg_mencao[i][k] != 255; ++k)
        if (com_mencao(reg_mencao[i][k]) < reg_quantas[i][k]) return 0;
    return 1;
}

/* ------------------------------------------------------------------ desenho comum */
static u8 anim;

/* O professor: seis pecas de 16x16 na segunda tabela de sprites ($7C00). O quadro da animacao mora no
 * banco do chefe (boss_bank), e o vblank copia o da vez quando ele muda. */
static u8 prof_q;                              /* 1 + o quadro que esta na VRAM; 0 = nenhum */

static void entra_no_chefe(u8 c) {
    boss_bank = prof_banco = chefe_banco[c];
    boss_entra = chefe_entra[c];
    prof_arte = chefe_arte[c];
    prof_q = prof_pede = 0;
}

/* uma entrada de semestre.c, sem perder o chefe da vez */
static void sem_call(u8 entrada) {
    static u8 b, e;
    b = boss_bank;
    e = boss_entra;
    boss_bank = chefe_banco[CH_SEMESTRE];
    boss_entra = chefe_entra[CH_SEMESTRE];
    chefe_call(entrada);
    boss_bank = b;
    boss_entra = e;
}

static void draw_boss(s16 x, s16 y, u8 pal) {
    static const u8 passo[4] = { Q_PASSO1, Q_PARADO, Q_PASSO2, Q_PARADO };
    static s16 antes;
    static u8 anda_t;
    u8 i, q, attr = 0x31 | (pal << 1), t = (u8)frame_count;
    s16 l = x - 16;
    if (prof_pede) {
        prof_banco = chefe_banco[prof_pede - 1];
        prof_arte = chefe_arte[prof_pede - 1];
        prof_q = prof_pede = 0;
    }
    if (x != antes) {
        antes = x;
        anda_t = 10;
    }
    if (anda_t) --anda_t;
    if (boss_fala) {
        --boss_fala;
        q = Q_ATACA;
    } else if (anda_t) {
        q = passo[(t >> 3) & 3];
    } else if (t > 200 && t < 209) {
        q = Q_PISCA;
    } else {
        q = t & 32 ? Q_RESPIRA : Q_PARADO;
    }
    if (prof_arte == chefe_arte[CH_GENERICO]) q = Q_PARADO;    /* o tutorial so tem esse quadro */
    if (++q != prof_q) prof_n = prof_q = q;
    y -= 24;
    for (i = 0; i < 6; i += 2) {
        spr(l, y, TA(T_PROF + (i << 1), attr), 1);
        spr(l + 16, y, TA(T_PROF + 2 + (i << 1), attr), 1);
        y += 16;
    }
}

/* Os alunos moram na segunda tabela de sprites, no fim da VRAM ($7400): o jogador 1 nas colunas 0 a
 * 7 e o 2 nas 8 a 15. O corte de cabelo escolhe o desenho e as cores vao para a CGRAM. */
static void veste(u8 p) {
    u8 r, c, k;
    const u16* q;
    static const u8 base[5] = { PC_PELE, PC_CABELO, PC_CAMISA, PC_CALCA, PC_SAPATO };
    static u16 cores[15];
    arg0 = aprovada(MAT_TCC) ? AS_CAPELOS : AS_ALUNOS;
    arg3 = 256;
    for (r = 0; r < 4; ++r) {
        arg1 = 0x7400 + ((u16)r << 8) + (p ? 0x80 : 0);
        arg2 = ((u16)sv_pers[p][0] << 10) + ((u16)r << 8);
        vram_part();
    }
    for (c = 0; c < 5; ++c) {
        k = base[c] + (c == 4 ? PADRAO_SAPATO : sv_pers[p][c + 1]);
        q = pc_cor[k];
        cores[c * 3] = q[0];
        cores[c * 3 + 1] = q[1];
        cores[c * 3 + 2] = q[2];
    }
    set_cg(cores, p ? 145 : 129, 15);
    wait_frame();
}

/* com a tela apagada, depois do cgram_load */
static void veste_todos(void) {
    veste(0);
    veste(1);
}

static void draw_player(u8 p, s16 x, s16 y, u8 frame) {
    u8 attr = 0x31 | (p << 1);
    u8 t = (u8)(64 + (p << 3) + (frame << 1));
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
    fmt_u(NA_GRADE);
    ln_add(nbuf);
    txt(x, y, 6, line);
}

/* ================================================================== titulo */
static u8 menu_sel;

#define NMENU 6

static void draw_menu(void) {
    u8 i;
    static const char* const items[NMENU] = { S_SOLO, S_DUPLA, S_TUTORIAL, S_SEMESTRE, S_PERSONAGEM, S_COMO };
    for (i = 0; i < NMENU; ++i) {
        clear_row(13 + i * 2);
        txt(11, 13 + i * 2, menu_sel == i ? 1 : 0, items[i]);
        if (menu_sel == i) putch(9, 13 + i * 2, 1, CH_TRI_R);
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
    txt(3, 20, 0, S_EXTRA_TCC);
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
    clear_row(12);
    txtc(11, 7, S_SUBTITULO);
    draw_menu();
    clear_row(25);
    aprovadas_line(9, 25);
}

/* a personagem de cada jogador: o corte e as cores */
static void pers_linhas(u8 p, u8 sel) {
    static const char* const rot[5] = { "Corte", "Pele", "Cabelo", "Camisa", "Calça" };
    static const u8 base[5] = { 0, PC_PELE, PC_CABELO, PC_CAMISA, PC_CALCA };
    u8 i, v;
    clear_row(12);
    txtc(12, p ? 3 : 2, p ? S_JOGADOR2 : S_JOGADOR1);
    for (i = 0; i < 5; ++i) {
        v = sv_pers[p][i];
        clear_row(14 + i * 2);
        txt(5, 14 + i * 2, i == sel ? 1 : 0, rot[i]);
        if (i == sel) {
            putch(3, 14 + i * 2, 1, CH_TRI_R);
            putch(12, 14 + i * 2, 1, CH_TRI_L);
            putch(30, 14 + i * 2, 1, CH_TRI_R);
        }
        txt(14, 14 + i * 2, 7, i ? pc_nome[base[i] + v] : corte_nome[v]);
    }
}

static void personagem(void) {
    static const u8 quantos[5] = { N_CORTES, N_PELE, N_CABELO, N_CAMISA, N_CALCA };
    u8 i, p = 0, sel = 0, v, t = 0, muda;
    for (i = 12; i < 27; ++i) clear_row(i);
    txtc(24, 6, S_P_DICA1);
    txtc(25, 6, S_P_DICA2);
    pers_linhas(0, 0);
    for (;;) {
        ++t;
        oam_begin();
        draw_player(p, 190, 109, (u8)((t >> 4) & 3));
        oam_finish();
        wait_frame();
        read_pads();
        muda = 0;
        if (pad_new[0] & (K_B | K_START | K_Y)) break;
        if (pad_new[0] & K_UP) { sel = sel ? sel - 1 : 4; muda = 1; }
        if (pad_new[0] & K_DOWN) { sel = sel == 4 ? 0 : sel + 1; muda = 1; }
        if (pad_new[0] & (K_L | K_R)) { p ^= 1; muda = 1; }
        if (pad_new[0] & (K_LEFT | K_RIGHT)) {
            v = sv_pers[p][sel];
            if (pad_new[0] & K_LEFT) v = v ? v - 1 : quantos[sel] - 1;
            else v = v + 1 == quantos[sel] ? 0 : v + 1;
            sv_pers[p][sel] = v;
            muda = 2;
        }
        if (muda) {
            play(SFX_TOQUE, 3);
            pers_linhas(p, sel);
            if (muda == 2) {                    /* os tiles so entram com a tela apagada: um piscar */
                screen_off();
                veste(p);
                bright = 15;
            }
        }
    }
    store_save();
    play(SFX_TOQUE, 3);
    for (i = 12; i < 27; ++i) clear_row(i);
}

/* cima, cima, baixo, baixo, esquerda, direita, esquerda, direita, B, A: abre o atalho da secreta */
static u8 codigo_n;

/* 1 quando o botao foi o ultimo do codigo: o menu nao o ve */
static u8 codigo(void) {
    static const u16 seq[10] = { K_UP, K_UP, K_DOWN, K_DOWN, K_LEFT, K_RIGHT, K_LEFT, K_RIGHT, K_B, K_A };
    u16 k = pad_new[0];
    if (!k) return 0;
    if (k == seq[codigo_n]) ++codigo_n;
    else codigo_n = k == K_UP ? 1 : 0;
    if (codigo_n == 10) {
        codigo_n = 0;
        sv_avisos |= 1;
        store_save();
        play(SFX_APROVADO, 2);
        clear_row(26);
        txtc(26, 1, S_ATALHO);
        return 1;
    }
    return 0;
}

/* 1 solo, 2 dupla, 3 tutorial, 4 semestre */
static u8 title(void) {
    u16 t = 0;
    screen_off();
    clear_engine();
    video_common(AS_DO_CHEFE(CH_LUCAS, 0));
    arg0 = AS_CG_TITLE; cgram_load();
    veste_todos();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    load(AS_LOGO, 0x4000);
    entra_no_chefe(CH_LUCAS);
    load(AS_LOGO_MAP, 0x5C00);
    REG(0x212C) = 0x17;
    title_text();
    bg3_upload();
    oam_begin();
    oam_finish();
    play(MUS_SELECAO, 0);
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
        if (codigo()) continue;
        if (pad_new[0] & K_UP) {
            menu_sel = menu_sel ? menu_sel - 1 : NMENU - 1;
            draw_menu();
            play(SFX_TOQUE, 3);
        }
        if (pad_new[0] & (K_DOWN | K_SELECT)) {
            menu_sel = menu_sel == NMENU - 1 ? 0 : menu_sel + 1;
            draw_menu();
            play(SFX_TOQUE, 3);
        }
        /* no meio do codigo secreto, o B e do codigo */
        if ((pad_new[0] & (K_B | K_START | K_A)) && codigo_n != 9) {
            if (menu_sel == 3 && !aprovada(MAT_TCC)) {
                clear_row(26);
                txtc(26, 4, S_SEM_FECHADO);
                play(SFX_REPROVADO, 3);
            } else if (menu_sel >= 4) {
                play(SFX_TOQUE, 3);
                if (menu_sel == 4) personagem(); else como_jogar();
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
u8 grade_sel;                       /* global: os testes escolhem a materia por ele */
static u8 grade_page;

static const u8 los_tile[12] = { GT_LOS0, GT_LOS1, GT_LOS2, GT_LOS3, GT_LOS4, GT_LOS5, GT_LOS6, GT_LOS7,
                                 GT_LOS7, GT_LOS9, GT_LOS10, GT_LOS11 };
static const u8 los_attr[12] = { GA_LOS0, GA_LOS1, GA_LOS2, GA_LOS3, GA_LOS4, GA_LOS5, GA_LOS6, GA_LOS7,
                                 GA_LOS7, GA_LOS9, GA_LOS10, GA_LOS11 };

/* esta na grade? a secreta so aparece depois de aberta, e o tutorial nunca */
static u8 visivel(u8 i) {
    return i < NA_GRADE && (i != MAT_SECRETA || aberta(i));
}

static void grade_nivel(void) {
    clear_row(2);
    aprovadas_line(1, 2);
    txt(24, 2, sv_nivel ? 4 : 5, sv_nivel ? S_DIFICIL : S_NORMAL);
}

/* o que abriu desde a ultima vez: uma linha no alto, e o cursor vai ate la */
static void grade_novidades(void) {
    u8 i, b;
    for (i = 1; i < NA_GRADE; ++i) {
        b = 1 << (i & 7);
        if (sv_vistas[i >> 3] & b || !aberta(i)) continue;
        sv_vistas[i >> 3] |= b;
        clear_row(3);
        if (i == MAT_SECRETA) {
            txtc(3, 1, S_SECRETA);
            grade_sel = i;
        } else {
            ln_reset();
            ln_add(S_ABRIU);
            for (; i < NA_GRADE; ++i) {
                b = 1 << (i & 7);
                if (i == MAT_SECRETA || sv_vistas[i >> 3] & b && line_n > S_ABRIU_LEN) {
                    if (i == MAT_SECRETA) break;
                    continue;
                }
                if (!aberta(i) || (sv_vistas[i >> 3] & b && line_n > S_ABRIU_LEN)) continue;
                sv_vistas[i >> 3] |= b;
                ln_ch(' ');
                ln_add(mat_rotulo[i]);
            }
            txtc(3, 1, line);
        }
        store_save();
        play(SFX_APROVADO, 2);
        return;
    }
}

static void grade_labels(void) {
    u8 i, pal;
    for (i = 1; i < 24; ++i) clear_row(i);
    txtc(1, 1, grade_page ? S_OPTATIVAS : S_GRADE);
    grade_nivel();
    txt(1, 3, 6, S_GRADE_DICA);
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_pagina[i] != grade_page || !visivel(i)) continue;
        pal = !aberta(i) ? 6 : aprovada(i) ? 5 : 0;
        if (i == grade_sel) pal = 1;
        txt(mat_k[i], mat_r[i] + 2, pal, mat_rotulo[i]);
    }
    REG(0x212C) = grade_page ? 0x15 : 0x17;    /* as ligacoes so na primeira pagina */
}

static void ln_nota(u16 n) {
    if (n) { fmt_nota(n); ln_add(nbuf); } else ln_add(S_SEM_NOTA);
}

static void grade_panel(void) {
    u8 i = grade_sel, k;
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
    ln_reset();
    if (!aberta(i)) {
        if (reg_mencao[i][0] == 255) {
            txtc(26, 6, mat_abre[i]);
            return;
        }
        /* a optativa: quantas mencoes de cada, das que ela pede */
        for (k = 0; k < 4 && reg_mencao[i][k] != 255; ++k) {
            if (k) ln_ch(' ');
            ln_add(menc_letra[reg_mencao[i][k]]);
            ln_ch(' ');
            fmt_u(com_mencao(reg_mencao[i][k]));
            ln_add(nbuf);
            ln_ch('/');
            fmt_u(reg_quantas[i][k]);
            ln_add(nbuf);
        }
        txtc(26, 6, line);
        return;
    }
    k = sv_nivel << 1;
    ln_add(S_MELHOR_SOLO);
    ln_ch(' ');
    ln_nota(sv_best[i][k]);
    ln_add("  ");
    ln_ch(CH_DOT);
    ln_add("  ");
    ln_add(S_MELHOR_DUPLA);
    ln_ch(' ');
    ln_nota(sv_best[i][k + 1]);
    txtc(26, aprovada(i) ? 5 : 0, line);
}

/* a materia mais perto da linha r na coluna c */
static u8 in_column(u8 c, u8 r) {
    u8 i, best_i = 255, d, best_d = 255;
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_coluna[i] != c || !visivel(i)) continue;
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
        if (dc > 0 && c < COL_ULTIMA) n = in_column(c + 1, r);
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

/* aberta() conta a grade inteira: a conta e feita uma vez, ao entrar */
u8 aberta_ja[NMATERIAS];             /* global: o teste do desbloqueio (tools/desbloqueio.py) o le */

static void grade_draw(u16 t) {
    u8 i, f;
    s16 x, y;
    oam_begin();
    for (i = 0; i < NMATERIAS; ++i) {
        if (mat_pagina[i] != grade_page || !visivel(i)) continue;
        if (!aberta_ja[i]) f = i == grade_sel ? 11 : 10;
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

/* ---- o boletim: a melhor nota e as mencoes de cada materia */
static void boletim(void) {
    u8 i, k, y;
    u16 n, soma = 0, m;
    u8 feitas = 0, total = 0;
    oam_begin();
    oam_finish();
    for (i = 1; i < 28; ++i) clear_row(i);
    REG(0x212C) = 0x15;
    txtc(1, 1, S_BOLETIM);
    for (i = 0; i < NA_GRADE; ++i) {
        if (!visivel(i)) continue;
        y = 3 + i;
        txt(1, y, !aberta(i) ? 6 : aprovada(i) ? 5 : 0, mat_rotulo[i]);
        ln_reset();
        ln_add(mat_prof[i]);
        if (line_n > 9) line[9] = 0;
        txt(5, y, aberta(i) ? 0 : 6, line);
        for (n = k = 0; k < 4; ++k) if (sv_best[i][k] > n) n = sv_best[i][k];
        ln_reset();
        ln_nota(n);
        txt(20 - line_n, y, n >= 6000 ? 5 : n ? 4 : 6, line);
        if (n) { ++feitas; soma += n / 100; }
        m = sv_menc[i];
        for (k = 0; k < NMENCOES; ++k, m >>= 1) {
            if (!(m & 1)) { putch(21 + k, y, 6, CH_DOT); continue; }
            ++total;
            if (k == 3) putch(21 + k, y, 1, CH_STAR);
            else putch(21 + k, y, k < 3 ? 1 : k < 7 ? 2 : 3, menc_letra[k][0]);
        }
    }
    ln_reset();
    ln_add(S_CR);
    ln_ch(' ');
    fmt_u(feitas ? soma / feitas : 0);
    ln_add(nbuf);
    ln_ch(' ');
    ln_ch(CH_DOT);
    ln_ch(' ');
    ln_add(S_MENCOES);
    ln_ch(' ');
    fmt_u(total);
    ln_add(nbuf);
    ln_add("/197");
    txtc(21, 1, line);
    txt(1, 23, 6, "B 60 P 80 O 90 ★ 100 D Difícil");
    txt(1, 24, 6, "2 dupla T TCC Q sem perguntas");
    txt(1, 25, 6, "I intocável  A 70% de acerto");
    txt(1, 26, 6, "F metade de perto");
    txt(23, 26, 7, "Y volta");
    do {
        wait_frame();
        read_pads();
    } while (!(pad_new[0] & (K_B | K_Y | K_X | K_START | K_SELECT)));
    play(SFX_TOQUE, 3);
    for (i = 1; i < 28; ++i) clear_row(i);
}

/* devolve a materia escolhida, ou 255 para voltar ao titulo */
static u8 grade(void) {
    u16 t = 0;
    u8 escolha = 255, i;
    screen_off();
    clear_engine();
    video_common(AS_OBJ_GRADE);
    arg0 = AS_CG_GRADE; cgram_load();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    load(AS_GRADE_LIN, 0x4000);
    load(AS_GRADE_LIN_MAP, 0x5C00);
    if (!visivel(grade_sel)) grade_sel = 0;
    for (i = 0; i < NMATERIAS; ++i) aberta_ja[i] = aberta(i);
    grade_page = mat_pagina[grade_sel];
    grade_labels();
    grade_novidades();
    if (mat_pagina[grade_sel] != grade_page) {
        grade_page = mat_pagina[grade_sel];
        grade_labels();
        txtc(3, 1, S_SECRETA);
    }
    grade_panel();
    bg3_upload();
    grade_draw(0);
    play(MUS_SELECAO, 0);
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
        else if (pad_new[0] & (K_L | K_R)) {            /* o nivel: Normal ou Dificil */
            sv_nivel ^= 1;
            store_save();
            play(SFX_TOQUE, 3);
            grade_nivel();
            grade_panel();
        } else if (pad_new[0] & (K_X | K_SELECT)) {
            play(SFX_TOQUE, 3);
            boletim();
            grade_labels();
            grade_panel();
        } else if (pad_new[0] & (K_B | K_START | K_A)) {
            if (aberta_ja[grade_sel]) {
                play(SFX_PONTO_EXTRA, 3);
                escolha = grade_sel;
                break;
            }
            play(SFX_REPROVADO, 3);
        } else if (pad_new[0] & K_Y) {
            play(SFX_TOQUE, 3);
            break;
        }
    }
    fade_out();
    return escolha;
}

/* ---- o orientador do TCC: os professores em que o aluno passou, da maior nota para a menor */
static const char* const poder_nome[] = {
    "Promise.all(): desfaz e devolve", "for (i) for (j): a matriz 5 x 8", "push e pop: a capivara come",
    "HLT: o clock para", "BEGIN: se cair, ROLLBACK", "try/catch: o acerto é capturado",
    "o autômato rejeita os tiros", "busca binária: some a metade", "agentes: os tiros caçam",
    "a bala de prata: abre o Hugo", "P(s): um tiro de cada vez", "Round Robin: um grupo por vez",
    "", "k-médias: muitos viram poucos", "câmera escura: volta invertido", "dupla hélice: varre os tiros",
    "modo deus: invencível", "", "caramelo: limpa em volta"
};

static void escolhe_orientador(void) {
    static u8 lista[NA_GRADE];
    u8 i, j, n = 0, sel = 0, k;
    u16 a, b;
    for (i = 0; i < NA_GRADE; ++i) {
        if (i == MAT_TCC || !aprovada(i)) continue;
        a = 0;
        for (k = 0; k < 4; ++k) if (sv_best[i][k] > a) a = sv_best[i][k];
        for (j = n; j; --j) {
            b = 0;
            for (k = 0; k < 4; ++k) if (sv_best[lista[j - 1]][k] > b) b = sv_best[lista[j - 1]][k];
            if (b >= a) break;
            lista[j] = lista[j - 1];
        }
        lista[j] = i;
        ++n;
    }
    orientador = 255;
    if (!n) return;                        /* so com o save mexido: o TCC pede aprovacoes */
    if (n > 8) n = 8;
    screen_off();
    video_common(AS_OBJ_GRADE);
    arg0 = AS_CG_GRADE; cgram_load();
    veste_todos();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    REG(0x212C) = 0x15;
    txtc(3, 1, S_ORIENTADOR);
    txtc(26, 6, S_ORI_DICA);
    k = 1;
    bg3_upload();
    oam_begin();
    oam_finish();
    fade_in();
    for (;;) {
        if (k) {
            for (i = 0; i < n; ++i) {
                clear_row(6 + i * 2);
                txt(6, 6 + i * 2, i == sel ? 1 : 0, mat_prof[lista[i]]);
                txt(22, 6 + i * 2, i == sel ? 1 : 6, mat_codigo[lista[i]]);
                if (i == sel) putch(4, 6 + i * 2, 1, CH_TRI_R);
            }
            clear_row(24);
            txtc(24, 7, poder_nome[mat_chefe[lista[sel]]]);
            k = 0;
        }
        wait_frame();
        read_pads();
        if (pad_new[0] & K_UP) { sel = sel ? sel - 1 : n - 1; k = 1; }
        if (pad_new[0] & K_DOWN) { sel = sel + 1 == n ? 0 : sel + 1; k = 1; }
        if (k) play(SFX_TOQUE, 3);
        if (pad_new[0] & (K_B | K_START | K_A)) break;
    }
    play(SFX_PONTO_EXTRA, 3);
    orientador = mat_chefe[lista[sel]];
    fade_out();
}

/* ================================================================== batalha */
static u8 fire_cd[2], nofire[2];
static u16 last_extra[2];
static u8 star_on, star_cnt;
static s16 star_x, star_y;
static u8 announce_t;
static u8 sec_left, sec_frames;
static u8 cem;                                  /* bit 0: a nota chegou a 100; bit 1: o 100 saiu do alcance */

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
        case FX_VALEU:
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
    u8 pal = nota >= 10000 ? (frame_count & 8 ? 1 : 0) : nota >= 6000 ? 5 : nota >= 4000 ? 1 : 4;
    txt(1, 1, 0, S_NOTA);
    clear_cols(6, 1, 5);
    fmt_nota(nota);
    txt(6, 1, pal, nbuf);
}

/* o lugar do nome da fase em fase_nome */
static u8 nome_i(void) {
    if (sem_final && phase > 6) return FASE_FINAL + phase - 7;
    return (boss_id << 3) + phase;
}

static void hud_phase(void) {
    clear_cols(12, 1, 16);
    txt(12, 1, 7, fase_nome[nome_i()]);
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
    txtc(12, 1, fase_nome[nome_i()]);
    txtc(13, 0, fase_sub[nome_i()]);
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
            ++tiros;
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
    if (TEM(C_VELOZ)) sp += sp >> 2;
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
        if (p == 0 || !(frame_count & 1)) play(SFX_TIRO, 0);
    }

    if ((pad_new[p] & K_A) && extra[p] && !result) {        /* depois do veredito a nota nao muda */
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
    if (nplayers == 2 && (pad_new[p] & (boss_id == CH_HUGO ? K_Y : K_Y | K_X))) {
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
            raw = !gain_mult ? 0 : nplayers == 1 ? 48 : 24;     /* kGanhoPorAcerto, repartido */
            f = near_factor(p);
            raw = (raw * f) >> 8;
            if (p_elixir[p]) raw += raw >> 1;       /* o Elixir: cada acerto vale mais */
            add_nota(raw);
            ++answered;
            ++team_hits;
            if (f >= 346) ++de_perto;
            if (hr[p] < 250) ++hr[p];
            boss_flash = 3;
            fx_add(FX_RISE, evc_x, evc_y,
                   f >= 346 ? (p ? TA(T_RESP22, A_RESP22) : TA(T_RESP21, A_RESP21))
                            : (p ? TA(T_RESP2, A_RESP2) : TA(T_RESP1, A_RESP1)), 20);
            if (++star_cnt >= 80 && !star_on && (!sem_on || TEM(C_PONTO))) {      /* PontoExtra::kAcertosParaCair */
                star_cnt = 0;
                star_on = 1;
                star_x = boss_px;
                star_y = boss_py + 20;
            }
            break;
        case EV_PLAYERHIT:
            chefe_call(EN_EVENT);
            if (!evc_used) take_hit(p);
            break;
        case EV_DESTR:
            chefe_call(EN_EVENT);
            if (evc_used) break;
            tgt = (u8)(evc_b >> 8);
            fx_add(FX_SPARK, evc_x, evc_y, TA(T_BRILHO, A_BRILHO), 10);
            if (nplayers == 2 && tgt && tgt != p + 1) {
                add_nota(48);
                ++covers;
                fx_add(FX_VALEU, ppx(tgt - 1), ppy(tgt - 1) - 18,
                       p ? TA(T_JOINHA2, A_JOINHA2) : TA(T_JOINHA1, A_JOINHA1), 40);
            } else {
                add_nota(nplayers == 1 ? 48 : 24);
            }
            play(SFX_PECA, 2);
            break;
        default:
            chefe_call(EN_EVENT);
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
    if (boss_on || result) chefe_call(EN_DRAW);
    if (boss_on && !boss_hidden) draw_boss(boss_px, boss_py, boss_flash ? 7 : boss_pal);
    oam_finish();
}

static void start_phase(u8 ph) {
    phase = ph;
    phase_t = 0;
    phase_hit = 0;
    kill_bullets();
    if (sem_final && ph == 7) {                 /* o resto da prova final mora em outro banco */
        boss_bank = chefe_banco[CH_FASEFINAL];
        boss_entra = chefe_entra[CH_FASEFINAL];
    }
    chefe_call(EN_PHASE);                       /* ele pode mudar o tamanho da fase */
    sec_left = (u8)(fase_quadros / 60);
    sec_frames = 0;
    hud_phase();
    announce();
}

static u8 pause_menu(void) {
    u8 y;
    bg3_guarda();                              /* o chefe pode ter texto nas linhas 11 a 15 */
    for (y = 11; y < 16; ++y) clear_row(y);
    txtc(11, 1, S_PAUSA);
    txtc(13, 0, S_PAUSA1);
    txtc(14, 6, S_PAUSA2);
    for (;;) {
        wait_frame();
        read_pads();
        if ((pad_new[0] | pad_new[1]) & K_START) break;
        if ((pad_new[0] | pad_new[1]) & K_SELECT) return 1;
    }
    bg3_devolve();
    for (y = 11; y < 16; ++y) bg3_dirty[y] = 1;
    return 0;
}

static void battle_setup(void) {
    u8 p;
    screen_off();
    spawn_base = 0;
    clear_engine();
    video_common(AS_DO_CHEFE(boss_id, 0));
    arg0 = AS_DO_CHEFE(boss_id, 1); cgram_load();
    veste_todos();
    load(AS_DO_CHEFE(boss_id, 2), 0x0000);
    load(AS_DO_CHEFE(boss_id, 3), 0x5800);
    if (boss_id == CH_ANDRE) {
        load(AS_VETOR, 0x4000);
        load(AS_VETOR_MAP, 0x5C00);
    } else {
        load(boss_id == CH_LUCAS ? AS_DIV : AS_KIT, 0x4000);
    }
    entra_no_chefe(boss_id);
    boss_fala = 0;
    memset((void*)OVL_INICIO, 0, OVL_TAM);      /* as variaveis do chefe */
    REG(0x212C) = 0x15;     /* BG1, BG3 e sprites; o chefe liga o BG2 quando quer */
    memset(fx_t, 0, sizeof fx_t);
    memset(bg2_patch, 0, sizeof bg2_patch);
    nota = NOTA_INICIAL;
    hits_taken = 0;
    tiros = de_perto = 0;
    dificil = materia == MAT_TUTORIAL ? 0 : sem_final ? 1 : sem_on ? et_dificil[sem_etapa] : sv_nivel;
    rigor = sem_final ? 3 : sem_on ? et_aperto[sem_etapa] : 0;
    cem = 0;
    fases_n = 3;
    tem_exame = 1;
    fase_quadros = FASE_QUADROS;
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
    chefe_call(EN_BEGIN);
    if (sem_on) sem_call(EN_BEGIN);
    start_phase(0);
    hud_nota();
    hud_extras();
    bg3_upload();
    draw_battle();
    play(sem_final ? MUS_FASEFINAL : sem_on && sem_etapa == NETAPAS - 1 ? MUS_ULTIMA
        : materia == MAT_TCC ? MUS_TCC : boss_id == CH_FERREIRA ? MUS_SECRETA
        : sem_on && et_musica[sem_etapa] ? MUS_DIFICIL : MUS_BATALHA, 0);
    fade_in();
}

static void battle(void) {
    u8 p, end_t = 0;
    battle_setup();
    for (;;) {
        wait_frame();
        read_pads();
        ++anim;
        if (!result && ((pad_new[0] | pad_new[1]) & K_START)) {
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
            chefe_call(EN_UPDATE);
            if (sem_on) sem_call(EN_UPDATE);
            bossx = boss_px << 4;
            bossy = (boss_py + 2) << 4;
            ++phase_t;
        }
        engine_update();
        if (need_aim) { evc_t = 0; chefe_call(EN_EVENT); }   /* as promessas que pararam */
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
            if (nota >= 10000 && !(cem & 1)) {  /* a festa do 100: o aviso, o clarao e as estrelas na nota */
                cem |= 1;
                message(S_CEM, 1);
                play(SFX_EXPLICOU, 3);
                flash_r = flash_g = 10;
                for (p = 0; p < 5; ++p) fx_add(FX_RISE, 44 + (p << 3), 26 + ((p & 1) << 2), TA(T_ESTRELA, A_ESTRELA), 40);
            }
            if (hits_taken >= 3 && !(cem & 2)) {
                cem |= 2;
                message(S_CEM_PERDIDO, 6);
            }
        } else if (nota >= 10000 && !(anim & 7)) hud_nota();   /* o 100 fica piscando em dourado */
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
        if (phase_t >= fase_quadros) {
            if (!phase_hit) {
                add_nota(1200);                 /* kBonusDeFaseLimpa */
                message(S_LIMPA, 1);
                play(SFX_EXPLICOU, 3);
            }
            if (phase + 1 < fases_n) {
                start_phase(phase + 1);
            } else if (phase + 1 == fases_n && tem_exame) {
                if (nota >= 10000) {            /* Nota::AposTerceiraFase */
                    message(S_CHEIA, 1);
                    start_phase(phase + 1);
                } else if (nota >= 6000) {
                    result = 1;
                } else if (nota >= 4000) {
                    message(S_EXAME, 1);
                    start_phase(phase + 1);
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
                chefe_call(EN_END);
                play(result == 1 ? SFX_APROVADO : SFX_REPROVADO, 2);
            }
        }
    }
    if (result == 3) chefe_call(EN_END);
    fade_out();
    clear_engine();
}

/* ================================================================== resultado */
static void stat_line(u8 y, const char* label, u16 v) {
    txt(4, y, 6, label);
    fmt_u(v);
    txt(27 - slen(nbuf), y, 0, nbuf);
}

/* as mencoes que esta prova deu (Source/Aluno/Mencoes.cpp) */
static u16 mencoes_da_prova(void) {
    u16 m;
    if (result != 1) return 0;
    m = menc_da_nota(nota);
    if (sv_nivel) m |= ME_DIFICIL;
    if (nplayers == 2) m |= ME_DUPLA;
    if (!tiros) m |= ME_PACIFISTA;
    if (!hits_taken) m |= ME_INTOCAVEL;
    if (tiros >= 50 && answered * 10 >= tiros * 7) m |= ME_MIRA;
    if (answered >= 50 && de_perto * 2 >= answered) m |= ME_DEPERTO;
    return m;
}

static void result_screen(void) {
    u8 rec = 0, k = (dificil << 1) + nplayers - 1, i;
    u16 t = 0, novas = 0, m;
    if (materia != MAT_TUTORIAL && !sem_on) {   /* o semestre nao mexe no curso */
        if (nota > sv_best[materia][k]) {
            sv_best[materia][k] = nota;
            rec = 1;
        }
        m = mencoes_da_prova();
        novas = m & ~sv_menc[materia];
        sv_menc[materia] |= m;
        if (materia == MAT_TCC && result == 1)
            for (i = 0; i < NA_GRADE; ++i)
                if (mat_chefe[i] == orientador) sv_menc[i] |= ME_ORIENTADOR;
        if (sv_provas[materia] < 255) ++sv_provas[materia];
        store_save();
    }
    screen_off();
    video_common(AS_DO_CHEFE(CH_LUCAS, 0));
    arg0 = AS_CG_TITLE; cgram_load();
    veste_todos();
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
    if (dificil) txtc(5, 4, S_DIFICIL);
    if (rec) txtc(21, 1, S_NOVO);
    if (novas) {                                /* uma linha: os nomes ate caberem */
        ln_reset();
        for (i = NMENCOES; i-- > 0; ) {
            if (!(novas >> i & 1)) continue;
            if (line_n + slen(menc_nome[i]) > 28) continue;
            if (line_n) { ln_ch(' '); ln_ch(CH_DOT); ln_ch(' '); }
            ln_add(menc_nome[i]);
        }
        txtc(22, 7, S_MENCAO_NOVA);
        txtc(23, 1, line);
    }
    txtc(25, 6, sem_on ? S_PAUSA1 : S_VOLTA);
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

/* ================================================================== o Modo Semestre (semestre.c) */
#define sv_sem (&save_buf[nplayers == 2 ? 220 : 217])   /* o recorde: aprovadas e CR, solo e dupla */
static u8 sem_plano[NETAPAS];
static u16 sem_nota[NETAPAS];

/* de cada grupo saem tantas materias quantas etapas ele tem, da mais facil para a mais dificil */
static void planeja(void) {
    u8 g, i, e = 0, falta, resta;
    for (g = 0; g < NGRUPOS; ++g) {
        for (i = falta = 0; i < NETAPAS; ++i) if (et_grupo[i] == g) ++falta;
        resta = sem_quantas[g];
        for (i = 0; falta; ++i, --resta) {
            if ((u8)((rnd() >> 3) % resta) >= falta) continue;
            sem_plano[e++] = sem_grupo[g][i];
            --falta;
        }
    }
}

static void linha_da_prova(u8 y, u8 i, u8 pal, u8 cabe) {
    putch(1, y, pal, '1' + i);
    txt(3, y, pal, mat_codigo[sem_plano[i]]);
    ln_reset();
    ln_add(mat_nome[sem_plano[i]]);
    if (line_n > cabe) { line[cabe - 1] = '.'; line[cabe] = 0; }
    txt(11, y, pal, line);
}

static u8 tela_do_semestre(u8 qual) {
    u8 i, n = sem_etapa;
    u8 t = 0;
    u16 cr = 0;
    sem_tela = qual;
    sem_fim = 0;
    screen_off();
    video_common(AS_OBJ_GRADE);
    arg0 = AS_CG_GRADE; cgram_load();
    veste_todos();
    load(AS_CORREDOR, 0x0000);
    load(AS_CORREDOR_MAP, 0x5800);
    REG(0x212C) = 0x15;
    play(MUS_SELECAO, 0);
    if (qual == SEM_CARTA) {
        txt(1, 22, 7, S_SEM_PROXIMA);
        linha_da_prova(23, n, 0, 20);
    } else if (qual == SEM_FIM) {               /* n provas feitas; so a ultima pode ser reprovada */
        i = n && sem_nota[n - 1] < 6000 ? n - 1 : n;
        txtc(2, i == NETAPAS ? 1 : 4, i == NETAPAS ? S_SEM_CONCLUIDO : S_SEM_ACABOU);
        t = i;
        for (i = 0; i < n; ++i) {
            linha_da_prova(5 + i, i, 0, 15);
            fmt_nota(sem_nota[i]);
            txt(31 - slen(nbuf), 5 + i, sem_nota[i] >= 6000 ? 5 : 4, nbuf);
            /* a media sem somar tudo, que nao cabe em 16 bits */
            cr = i ? cr + ((s16)(sem_nota[i] - cr) / (s16)(i + 1)) : sem_nota[0];
        }
        ln_reset(); ln_add(S_CR); ln_ch(' '); fmt_nota(cr); ln_add(nbuf);
        txtc(15, 1, line);
        if (n && (t > sv_sem[0] || (t == sv_sem[0] && cr > *(u16*)&sv_sem[1]))) {
            sv_sem[0] = t;
            *(u16*)&sv_sem[1] = cr;
            store_save();
            txtc(17, 1, S_NOVO);
        }
        txtc(26, 6, S_VOLTA);
    }
    sem_call(EN_PHASE);
    bg3_upload();
    oam_begin();
    oam_finish();
    fade_in();
    while (!sem_fim) {
        ++t;
        oam_begin();
        if (qual == SEM_ABRE) {
            draw_player(0, nplayers == 2 ? 112 : 128, 196, (u8)((t >> 4) & 3));
            if (nplayers == 2) draw_player(1, 144, 196, (u8)((t >> 4) + 2 & 3));
        }
        oam_finish();
        wait_frame();
        read_pads();
        rnd();
        sem_call(EN_DRAW);
    }
    fade_out();
    return sem_fim;
}

/* a prova final, opcional e so para quem ja passou na INF 216: nao mexe no semestre, que ja acabou */
static void prova_final(void) {
    u8 i;
    if (tela_do_semestre(SEM_FINAL) == 2) return;
    for (i = 0; i < NETAPAS; ++i) sem_prof[i] = mat_chefe[sem_plano[i]];
    sem_final = 1;
    sem_agravante = 0;
    materia = MAT_SECRETA;
    boss_id = CH_FERREIRA;
    battle();
    if (result != 3) result_screen();
    if (result == 1) {
        save_buf[SV_FINAL] |= nplayers;
        store_save();
    }
    sem_final = 0;
}

static void semestre(void) {
    nplayers = 1;
    sem_etapa = 0;
    if (tela_do_semestre(SEM_ABRE) == 2) return;
    planeja();
    sem_on = 1;
    sem_cartas = 0;
    orientador = 255;
    for (;;) {
        materia = sem_plano[sem_etapa];
        boss_id = mat_chefe[materia];
        sem_agravante = et_agravante[sem_etapa];
        battle();
        if (result == 3) break;                 /* saiu no meio: a prova nao conta */
        result_screen();
        sem_nota[sem_etapa++] = nota;
        if (result != 1 || sem_etapa == NETAPAS) break;
        tela_do_semestre(SEM_CARTA);
    }
    tela_do_semestre(SEM_FIM);
    if (sem_etapa == NETAPAS && result == 1 && aprovada(MAT_SECRETA)) prova_final();
    sem_on = 0;
    sem_cartas = 0;
}

/* ================================================================== */
void main(void) {
    u8 m;
    make_tables();
    load_save();
    for (;;) {
        m = title();
        if (m == 3) {
            nplayers = 1;
            materia = MAT_TUTORIAL;
            boss_id = CH_GENERICO;
            orientador = 255;
            battle();
            if (result != 3) result_screen();
            continue;
        }
        if (m == 4) { semestre(); continue; }
        nplayers = m;
        for (;;) {
            m = grade();
            if (m == 255) break;
            materia = m;
            grade_sel = m;
            boss_id = mat_chefe[m];
            if (m == MAT_TCC) escolhe_orientador();
            battle();
            if (result != 3) result_screen();
        }
    }
}
