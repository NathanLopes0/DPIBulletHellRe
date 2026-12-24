/*
 * O professor Andre, INF 110 - Programacao 1 (banco 2).
 *
 * O placar (BG3, linhas 4 e 5) mostra o codigo que ele esta rodando, e o campo e a execucao dele:
 * Fase 1 (Attacks/Condicional.h): o fluxograma. Baloes do BOCA, cada um com um numero n, descem
 *   ate o losango da decisao e seguem para o ramo que a condicao escolhe; o ramo recebe o confete.
 * Fase 2 (Attacks/Laco.h): o vetor do chao, v[0] a v[11]. O i passa pelas casas e de cada uma
 *   sobe um cacho de baloes. O laco que sai do vetor capota (segfault) e despeja a memoria; o
 *   while (1) e morto pelo juiz (Time limit exceeded).
 * Fase 3 (Attacks/Funcao.h): as funcoes - baloes(a, b), leque(n), as de dentro (dobro, meio) e a
 *   passagem por valor e por referencia. Cada funcao tem um cartao, e os valores voam ate ele.
 * Final (Attacks/Prova.h): a maratona no BOCA, cinco problemas, e o ultimo da NO.
 */
#pragma static-locals(on)
#pragma code-name("ANDRECODE")
#pragma rodata-name("ANDRERO")
#pragma bss-name("ANDREBSS")

#include <string.h>
#include "game.h"

#define K_PTVIRG TA(DT_PONTO, DA_PONTO)
#define K_BYTE  TA(DT_BYTE, DA_BYTE)

static const u8 bal_tile[4] = { DT_BALAO_BRANCO, DT_BALAO_VERMELHO, DT_BALAO_AZUL, DT_BALAO_AMARELO };
static const u8 bola_tile[4] = { DT_BOLA_BRANCO, DT_BOLA_VERMELHO, DT_BOLA_AZUL, DT_BOLA_AMARELO };
static const u8 conf_tile[4] = { DT_CONF_BRANCO, DT_CONF_VERMELHO, DT_CONF_AZUL, DT_CONF_AMARELO };
static const u8 dig_tile[15] = { DT_DIG_0, DT_DIG_1, DT_DIG_2, DT_DIG_3, DT_DIG_4, DT_DIG_5, DT_DIG_6,
                                 DT_DIG_7, DT_DIG_8, DT_DIG_9, DT_DIG_A, DT_DIG_B, DT_DIG_C, DT_DIG_D, DT_DIG_E };
/* o meio de cada casa do vetor (12 casas de 256/12 px) */
static const u8 cell_x[12] = { 11, 32, 53, 75, 96, 117, 139, 160, 181, 203, 224, 245 };

/* ------------------------------------------------------------------ o professor anda */
static s16 goal_x, goal_y;

static void boss_walk(void) {
    if (boss_px < goal_x - 2) boss_px += 2; else if (boss_px > goal_x + 2) boss_px -= 2; else boss_px = goal_x;
    if (boss_py < goal_y) ++boss_py; else if (boss_py > goal_y) --boss_py;
}

static void mudar_de_lugar(s16 y) {
    goal_x = 84 + (rnd() & 63) + (rnd() & 31);   /* entre 84 e 176 */
    goal_y = y;
}

/* ================================================================== o desvio condicional */
#define MAXBAL 3
static u8 cform, ca, cb, lanes, cbal_left, cbal_t;
static u8 b_on[MAXBAL], b_st[MAXBAL], b_n[MAXBAL], b_cor[MAXBAL], b_lane[MAXBAL], b_wait[MAXBAL];
static s16 b_x[MAXBAL], b_y[MAXBAL];
static u8 lit_lane, lit_t;
static u8 casc_lane, casc_cor, casc_t;      /* o switch sem break: os cases de baixo, em cascata */
static u8 dec_on;

static s16 lane_x0(u8 l) { return (s16)(((u16)l << 8) / lanes); }
static s16 lane_x1(u8 l) { return (s16)((((u16)l + 1) << 8) / lanes); }

static void header(u8 l, u8 pal) {
    const char* s;
    u8 x;
    ps_reset();
    switch (cform) {
    case 0: if (l == 0) { ps_add("n > "); ps_num(ca); } else ps_add("else"); break;
    case 1: if (l == 0) { ps_num(ca); ps_add(" < n < "); ps_num(cb); } else ps_add("else"); break;
    case 2: if (l == 0) ps_add(ca ? "n % 2 == 1" : "n % 2 == 0"); else ps_add("else"); break;
    case 3: if (l == 0) { ps_add("n < "); ps_num(ca); }
            else if (l == 1) { ps_add("n < "); ps_num(cb); } else ps_add("else"); break;
    case 4: ps_add("case "); ps_num(l); break;
    default: if (l == 0) { ps_add("n = "); ps_num(ca); } else ps_add("else"); break;
    }
    s = ps;
    x = (u8)((lane_x0(l) + lane_x1(l)) >> 4) - (slen(s) >> 1);
    txt(x, 6, pal, s);
}

static void headers(void) {
    u8 l;
    clear_row(6);
    for (l = 0; l < lanes; ++l) header(l, l == lit_lane && lit_t ? 1 : 6);
}

/* o ramo do valor n (Condicional::Ramos) */
static u8 ramo(u8 n) {
    switch (cform) {
    case 0: return n > ca ? 0 : 1;
    case 1: return (n > ca && n < cb) ? 0 : 1;
    case 2: return (n & 1) == ca ? 0 : 1;
    case 3: return n < ca ? 0 : (n < cb ? 1 : 2);
    case 4: return n < 4 ? n : 255;            /* sem case: nada executa */
    default: return ca != 0 ? 0 : 1;           /* if (n = a): o valor da atribuicao decide */
    }
}

static void confete(u8 l, u8 cor) {
    s16 x, x0 = lane_x0(l), x1 = lane_x1(l);
    u16 k = TA(conf_tile[cor], DA_CONF_BRANCO);
    for (x = x0 + 8; x < x1 - 4; x += 16) fire1(x, 62, 64, 20, k, 0);
    for (x = x0 + 16; x < x1 - 4; x += 16) fire1(x, 52, 64, 20, k, 0);
    lit_lane = l;
    lit_t = 30;
    headers();
    play(SFX_DISPARO_B, 1);
}

static void cond_start(u8 form) {
    u8 i;
    cform = form;
    switch (form) {
    case 0: ca = 3 + (u8)(rnd() % 4); lanes = 2; break;
    case 1: ca = 1 + (u8)(rnd() % 3); cb = ca + 3 + (u8)(rnd() % 3); lanes = 2; break;
    case 2: ca = (u8)(rnd() & 1); lanes = 2; break;
    case 3: ca = 2 + (u8)(rnd() % 3); cb = ca + 3; lanes = 3; break;
    case 4: lanes = 4; break;
    default: ca = (u8)(rnd() % 6); lanes = 2; break;
    }
    ps_reset();
    switch (form) {
    case 0: ps_add("if (n > "); ps_num(ca); ps_add(") { ... } else { ... }"); break;
    case 1: ps_add("if (n > "); ps_num(ca); ps_add(" && n < "); ps_num(cb); ps_add(") ... else ..."); break;
    case 2: ps_add(ca ? "if (n % 2 == 1)" : "if (n % 2 == 0)"); ps_add(" {...} else {...}"); break;
    case 3: ps_add("if (n < "); ps_num(ca); ps_add(") ... else if (n < "); ps_num(cb); ps_add(")"); break;
    case 4: ps_add("switch (n) - sem break!"); break;
    default: ps_add("if (n = "); ps_num(ca); ps_add(") { ... } else { ... }"); break;
    }
    placar(3, 0);
    ps_reset();
    if (form == 3) ps_add("... else ...");
    placar(4, 6);
    lit_t = 0;
    lit_lane = 255;
    headers();
    cbal_left = 3;                              /* kBaloesPorComando */
    cbal_t = 9;                                 /* kPrimeiroBalao */
    casc_t = 0;
    for (i = 0; i < MAXBAL; ++i) b_on[i] = 0;
    dec_on = 1;
    mudar_de_lugar(84);
}

static void soltar_balao(void) {
    u8 i;
    for (i = 0; i < MAXBAL && b_on[i]; ++i) ;
    if (i == MAXBAL) return;
    b_on[i] = 1;
    b_st[i] = 0;
    b_x[i] = boss_px << 4;
    b_y[i] = (boss_py + 4) << 4;
    /* no switch, quase sempre um case que tem quem caia depois dele */
    if (cform == 4) b_n[i] = (rnd() & 7) == 0 ? 4 + (u8)(rnd() % 6) : (u8)(rnd() % 3);
    else b_n[i] = (u8)(rnd() % 10);
    b_cor[i] = (u8)(rnd() & 3);
}

/* move (x, y) rumo a (tx, ty) a 4 px por quadro; 1 quando chegou */
static u8 voar(s16* x, s16* y, s16 tx, s16 ty) {
    s16 dx = (tx << 4) - *x, dy = (ty << 4) - *y;
    u8 ok = 1;
    if (dx > 64) { *x += 64; ok = 0; } else if (dx < -64) { *x -= 64; ok = 0; } else *x += dx;
    if (dy > 64) { *y += 64; ok = 0; } else if (dy < -64) { *y -= 64; ok = 0; } else *y += dy;
    return ok;
}

/* devolve 1 quando o comando acabou (todos os baloes resolvidos) */
static u8 cond_update(void) {
    u8 i, busy = 0, r;
    s16 tx;
    if (cbal_left && !--cbal_t) {
        soltar_balao();
        --cbal_left;
        cbal_t = 54;                            /* kEntreBaloes */
    }
    for (i = 0; i < MAXBAL; ++i) {
        if (!b_on[i]) continue;
        busy = 1;
        switch (b_st[i]) {
        case 0:   /* descendo ate o losango */
            if (voar(&b_x[i], &b_y[i], boss_px, boss_py + 28)) { b_st[i] = 1; b_wait[i] = 18; }
            break;
        case 1:   /* na decisao */
            if (!--b_wait[i]) {
                if (cform == 5) b_n[i] = ca;   /* a atribuicao troca n */
                r = ramo(b_n[i]);
                b_lane[i] = r;
                b_st[i] = r == 255 ? 3 : 2;
            }
            break;
        case 2:   /* seguindo a seta do ramo ate o cabecalho */
            tx = (lane_x0(b_lane[i]) + lane_x1(b_lane[i])) >> 1;
            if (voar(&b_x[i], &b_y[i], tx, 58)) {
                confete(b_lane[i], b_cor[i]);
                if (cform == 4 && b_lane[i] < 3) {   /* sem break: cai nos cases de baixo */
                    casc_lane = b_lane[i] + 1;
                    casc_cor = b_cor[i];
                    casc_t = 18;                       /* kCascata */
                }
                b_st[i] = 3;
            }
            break;
        default:  /* saindo por cima */
            b_y[i] -= 40;
            if (b_y[i] < (-16 << 4)) b_on[i] = 0;
            break;
        }
    }
    if (casc_t && !--casc_t) {
        confete(casc_lane, casc_cor);
        if (++casc_lane < 4) casc_t = 18;
    }
    if (lit_t && !--lit_t) headers();
    if (casc_t) busy = 1;
    return !busy && !cbal_left;
}

static void cond_draw(void) {
    u8 i, attr = DA_BALAO_BRANCO;
    s16 x, y;
    if (dec_on) {
        spr(boss_px - 16, boss_py + 20, TA(DT_DECISAO, DA_DECISAO), 1);
        spr(boss_px, boss_py + 20, TA(DT_DECISAO + 2, DA_DECISAO), 1);
    }
    for (i = 0; i < MAXBAL; ++i) {
        if (!b_on[i]) continue;
        x = b_x[i] >> 4;
        y = b_y[i] >> 4;
        spr(x - 4, y - 6, TA(dig_tile[b_n[i]], DA_DIG_0), 0);
        spr(x - 8, y - 9, TA(bal_tile[b_cor[i]], attr), 1);
    }
}

static void cond_end(void) {
    u8 i;
    for (i = 0; i < MAXBAL; ++i) b_on[i] = 0;
    dec_on = 0;
    clear_row(5);
    clear_row(6);
}

/* ================================================================== o vetor do chao */
#define MAXCACHO 12
static u8 lform, la, lp, lcount, lt, lend, lcor, lfail;
static s8 li;
static u8 lseq[16], lskip[16], nseq;
static u8 lit_cell, lit_cell_t, err_t;
static u8 c_cell[MAXCACHO], c_t[MAXCACHO], c_cor[MAXCACHO], c_on[MAXCACHO], c_while[MAXCACHO];
static u8 w_slots[24], nw;

static void agendar(u8 cell, u8 cor, u8 dono_while) {
    u8 k;
    for (k = 0; k < MAXCACHO && c_on[k]; ++k) ;
    if (k == MAXCACHO) return;
    c_on[k] = 1;
    c_cell[k] = cell;
    c_t[k] = 36;                                /* kAviso = 0,6 s */
    c_cor[k] = cor;
    c_while[k] = dono_while;
}

static void subir_cacho(u8 k) {
    s16 x = cell_x[c_cell[k]];
    u16 kind = TA(bola_tile[c_cor[k]], DA_BOLA_BRANCO);
    u8 j;
    for (j = 0; j < 3; ++j) {                    /* kBaloesPorCacho */
        fire1(x + (j == 0 ? -5 : j == 1 ? 5 : 0), j == 2 ? 236 : 228, 192, 16, kind, 0);
        if (c_while[k] && sp_ret != 0xFFFF && nw < 24) w_slots[nw++] = (u8)sp_ret;
    }
}

static void cachos_update(void) {
    u8 k;
    for (k = 0; k < MAXCACHO; ++k) {
        if (c_on[k] && !--c_t[k]) {
            subir_cacho(k);
            c_on[k] = 0;
        }
    }
}

static void lit(u8 cell) {
    lit_cell = cell;
    lit_cell_t = 12;
}

static void loop_header(void) {
    ps_reset();
    switch (lform) {
    case 0: ps_add("for (i = "); ps_num(la); ps_add("; i < 12; i += "); ps_num(lp); ps_add(")"); break;
    case 1: ps_add("for (i = 11; i >= 0; i -= "); ps_num(lp); ps_add(")"); break;
    case 2: ps_add("for (i = 1; i < 12; i *= 2)"); break;
    case 3: ps_add("for (...) if (i%3==0) continue;"); break;
    case 4: ps_add("for(j<2) for(i=j; i<12; i+=4)"); break;
    case 5: ps_add("for (i = 0; i <= 12; i += 2)"); break;
    default: ps_add("while (1) v[rand() % 12]++;"); break;
    }
    placar(3, 0);
}

static void loop_start(u8 form) {
    u8 i, j;
    lform = form;
    nseq = 0;
    memset(lskip, 0, sizeof lskip);
    switch (form) {
    case 0: la = (u8)(rnd() & 1); lp = 2 + (u8)(rnd() & 1);
            for (i = la; i < 12; i += lp) lseq[nseq++] = i; break;
    case 1: lp = 2 + (u8)(rnd() & 1);
            for (i = 11; ; i -= lp) { lseq[nseq++] = i; if (i < lp) break; } break;
    case 2: for (i = 1; i < 12; i <<= 1) lseq[nseq++] = i; break;
    case 3: for (i = 0; i < 12; ++i) { lskip[nseq] = (i % 3) == 0; lseq[nseq++] = i; } break;
    case 4: for (j = 0; j < 2; ++j) for (i = j; i < 12; i += 4) lseq[nseq++] = i; break;
    case 5: for (i = 0; i <= 12; i += 2) lseq[nseq++] = i; break;
    default: break;
    }
    lcount = 0;
    lt = 18;                                    /* kPrimeiro */
    lend = 0;
    lfail = 0;
    lcor = (u8)(rnd() & 3);
    nw = 0;
    li = -1;
    loop_header();
    clear_row(4);
    mudar_de_lugar(68);
}

/* 1 quando o laco acabou (e o capotamento ou o juiz ja passaram) */
static u8 loop_update(void) {
    u8 c, k;
    cachos_update();
    if (lit_cell_t) --lit_cell_t;
    if (err_t) { --err_t; if (!err_t) lend = 1; return 0; }
    if (lend) {
        for (k = 0; k < MAXCACHO; ++k) if (c_on[k]) return 0;
        return 1;
    }
    if (--lt) return 0;
    lt = 12;                                    /* kPasso = 0,2 s */
    if (lform == 6) {
        /* while (1): uma casa sorteada a cada kPassoInfinito, ate o limite de tempo */
        lt = 15;
        if (++lcount > 8) {
            ps_reset();
            ps_add("Time limit exceeded");
            placar(4, 4);
            for (k = 0; k < nw; ++k)              /* o juiz mata o programa (e os baloes dele) */
                if ((bf[w_slots[k]] & F_ALIVE) && bk[w_slots[k]] == TA(bola_tile[lcor], DA_BOLA_BRANCO))
                    bf[w_slots[k]] = 0;
            for (k = 0; k < MAXCACHO; ++k) c_on[k] = 0;
            play(SFX_REPROVADO, 2);
            err_t = 30;
            return 0;
        }
        c = (u8)(rnd() % 12);
        lit(c);
        agendar(c, lcor, 1);
        ps_reset(); ps_add("i = "); ps_num(c); placar(4, 7);
        return 0;
    }
    if (lcount >= nseq) {
        lend = 1;
        return 0;
    }
    c = lseq[lcount];
    if (c >= 12) {
        /* v[12]: fora do vetor - o programa capota e despeja a memoria */
        ps_reset();
        ps_add("Segmentation fault (core dumped)");
        placar(4, 4);
        fan(250, 200, 139, 12, 5, 18, K_BYTE, 0);
        play(SFX_DANO, 1);
        lfail = 1;
        err_t = 48;                             /* kCapotando = 0,8 s */
        return 0;
    }
    lit(c);
    ps_reset(); ps_add("i = "); ps_num(c);
    if (lskip[lcount]) ps_add("   continue;");
    placar(4, lskip[lcount] ? 6 : 7);
    if (!lskip[lcount]) agendar(c, lcor, 0);
    ++lcount;
    return 0;
}

static void loop_draw(void) {
    u8 k;
    if (lit_cell_t) spr(cell_x[lit_cell] - 4, 203, TA(DT_ACESO, DA_ACESO), 0);
    for (k = 0; k < MAXCACHO; ++k)
        if (c_on[k] && (c_t[k] & 4)) spr(cell_x[c_cell[k]] - 4, 203, TA(DT_ACESO, DA_ACESO), 0);
    if (err_t && (err_t & 4))
        for (k = 0; k < 12; k += 2) spr(cell_x[k] - 4, 203, TA(DT_ERRO, DA_ERRO), 0);
}

/* ================================================================== as funcoes */
static u8 fform, fa, fb, fstage, fi, fend_t, fcell;
static u16 ft;

/* os cartoes: as cinco funcoes na linha 5, a chamada acesa, e embaixo dela o que ela recebeu. Os
 * valores saem do codigo (ou do aluno, por valor) e voam ate o cartao; o retorno da funcao de
 * dentro voa dele ate o da de fora. */
#define C_BALOES 0
#define C_LEQUE 1
#define C_DOBRO 2
#define C_MEIO 3
#define C_SEGUE 4
static const char* const c_nome[5] = { "baloes", "leque", "dobro", "meio", "segue" };
static const u8 c_col[5] = { 1, 8, 14, 20, 25 };
static u8 v_on[2], v_n[2], v_col[2], pos_a, pos_b;
static s16 v_x[2], v_y[2];

static void cartoes(u8 aceso) {
    u8 i;
    clear_row(5);
    clear_row(6);
    for (i = 0; i < 5; ++i) txt(c_col[i], 5, i == aceso ? 1 : 6, c_nome[i]);
}

/* o valor n sai de (x, y) para o lugar k (0 ou 1) do cartao c */
static void voa(u8 k, u8 n, s16 x, s16 y, u8 c) {
    v_on[k] = 1;
    v_n[k] = n;
    v_x[k] = x << 4;
    v_y[k] = y << 4;
    v_col[k] = c_col[c] + k * 3;
}

static void voam(void) {
    u8 k;
    for (k = 0; k < 2; ++k) {
        if (!v_on[k]) continue;
        if (!voar(&v_x[k], &v_y[k], ((s16)v_col[k] << 3) + 4, 52)) continue;
        v_on[k] = 0;
        fmt_u(v_n[k]);
        txt(v_col[k], 6, 5, nbuf);
        play(SFX_TOQUE, 2);
    }
}

static void valores_draw(void) {
    u8 k, n;
    s16 x, y;
    for (k = 0; k < 2; ++k) {
        if (!v_on[k]) continue;
        n = v_n[k];
        x = v_x[k] >> 4;
        y = (v_y[k] >> 4) - 4;
        if (n > 9) {
            n -= 10;
            spr(x - 7, y, TA(dig_tile[1], DA_DIG_0), 0);
            spr(x - 1, y, TA(dig_tile[n], DA_DIG_0), 0);
        } else {
            spr(x - 4, y, TA(dig_tile[n], DA_DIG_0), 0);
        }
        spr(x - 8, y - 3, TA(bal_tile[3], DA_BALAO_BRANCO), 1);      /* num balao, para ler no escuro */
    }
}

/* o centro, em pixels, do caractere 'pos' da linha de codigo que esta em ps */
static s16 no_codigo(u8 pos) {
    return ((s16)((u8)((32 - ps_n) >> 1) + pos) << 3) + 4;
}

static u8 casa_do_aluno(u8 p) {
    s16 x = ppx(p);
    u8 c = (u8)(((u16)x * 12) >> 8);
    return c > 11 ? 11 : c;
}

static void func_start(u8 form) {
    u8 k;
    fform = form;
    switch (form) {
    case 0: fa = (u8)(rnd() % 6); fb = fa + 3 + (u8)(rnd() % 4); break;
    case 1: fa = 4 + (u8)(rnd() % 4); break;
    case 2: fa = 1 + (u8)(rnd() % 4); fb = 2 * fa + 3 + (u8)(rnd() % 3); if (fb > 11) fb = 11; break;
    case 3: fa = 2 + (u8)(rnd() % 3); fb = fa + 4; break;
    default: break;
    }
    ps_reset();
    switch (form) {
    case 0: ps_add("baloes("); pos_a = ps_n; ps_num(fa); ps_add(", "); pos_b = ps_n; ps_num(fb); ps_add(");"); break;
    case 1: ps_add("leque("); pos_a = ps_n; ps_num(fa); ps_add(");"); break;
    case 2: ps_add("baloes(dobro("); pos_a = ps_n; ps_num(fa); ps_add("), "); pos_b = ps_n; ps_num(fb); ps_add(");"); break;
    case 3: ps_add("leque(meio("); pos_a = ps_n; ps_num(fa); ps_add(", "); pos_b = ps_n; ps_num(fb); ps_add("));"); break;
    case 4: ps_add("segue(aluno);  /* por valor */"); break;
    default: ps_add("segue(&aluno);  /* referencia */"); break;
    }
    placar(3, 0);
    clear_row(4);
    cartoes(form == 0 ? C_BALOES : form == 1 ? C_LEQUE : form == 2 ? C_DOBRO : form == 3 ? C_MEIO : C_SEGUE);
    v_on[0] = v_on[1] = 0;
    switch (form) {
    case 0: voa(0, fa, no_codigo(pos_a), 28, C_BALOES); voa(1, fb, no_codigo(pos_b), 28, C_BALOES); break;
    case 1: voa(0, fa, no_codigo(pos_a), 28, C_LEQUE); break;
    case 2: voa(0, fa, no_codigo(pos_a), 28, C_DOBRO); break;
    case 3: voa(0, fa, no_codigo(pos_a), 28, C_MEIO); voa(1, fb, no_codigo(pos_b), 28, C_MEIO); break;
    case 4:                                     /* por valor: a copia sai do aluno na chamada */
        k = pick_target();
        fcell = casa_do_aluno(k);
        voa(0, fcell, ppx(k), ppy(k), C_SEGUE);
        break;
    }
    pos_b = no_codigo(pos_b) >> 3;
    fstage = 0;
    ft = 0;
    fend_t = 0;
    mudar_de_lugar(84);
}

static u8 func_update(void) {
    u8 p, c;
    cachos_update();
    if (lit_cell_t) --lit_cell_t;
    ++ft;
    voam();
    if (fstage == 3) {                          /* o retorno voa ate a funcao de fora */
        if (ft < 30 || v_on[0] || v_on[1]) return 0;
        fstage = 1;
        ft = 0;
        return 0;
    }
    if (fstage == 0) {
        if (ft < 30 || v_on[0] || v_on[1]) return 0;    /* os valores voam ate o cartao */
        fstage = 1;
        ps_reset();
        switch (fform) {
        case 0: ps_add("baloes("); ps_num(fa); ps_add(", "); ps_num(fb); ps_add(");"); fi = fa; break;
        case 1: ps_add("leque("); ps_num(fa); ps_add(");"); break;
        case 2: ps_add("dobro("); ps_num(fa); ps_add(") = "); ps_num(fa * 2);
                ps_add(" -> baloes("); ps_num(fa * 2); ps_add(", "); ps_num(fb); ps_add(")");
                fi = fa * 2; fa = fa * 2;
                cartoes(C_BALOES);
                voa(0, fa, (c_col[C_DOBRO] << 3) + 4, 52, C_BALOES);
                voa(1, fb, (pos_b << 3) + 4, 28, C_BALOES);
                fstage = 3; break;
        case 3: ps_add("meio("); ps_num(fa); ps_add(", "); ps_num(fb); ps_add(") = ");
                ps_num((fa + fb) >> 1); ps_add(" -> leque("); ps_num((fa + fb) >> 1); ps_add(")");
                fa = (fa + fb) >> 1;
                cartoes(C_LEQUE);
                voa(0, fa, (c_col[C_MEIO] << 3) + 4, 52, C_LEQUE);
                fstage = 3; break;
        case 4: ps_add("aluno = "); ps_num(fcell); ps_add(" (a copia)"); break;
        default: ps_add("&aluno: segue onde ele estiver"); break;
        }
        placar(4, 7);
        ft = 0;
        return 0;
    }
    if (fstage == 1) {
        switch (fform) {
        case 0: case 2:
            if (!(ft % 7)) {                     /* kEntreCachos */
                if (fi > fb) { fstage = 2; break; }
                lit(fi);
                agendar(fi, (u8)(fi & 3), 0);
                ++fi;
            }
            break;
        case 1: case 3:
            p = pick_target();
            fan(boss_px, boss_py + 8, aim_at(boss_px, boss_py + 8, p), fa, (u8)(36 / (fa > 1 ? fa - 1 : 1)),
                21, K_PTVIRG, TGT(p));
            boss_sound();
            fstage = 2;
            break;
        default:
            if (!(ft % 24)) {                    /* kEntreSegue */
                p = pick_target();
                c = fform == 4 ? fcell : casa_do_aluno(p);
                if (fform == 5) {               /* por referencia: o cartao ve o aluno andar */
                    clear_cols(c_col[C_SEGUE], 6, 3);
                    fmt_u(c);
                    txt(c_col[C_SEGUE], 6, 5, nbuf);
                }
                lit(c);
                agendar(c, 1, 0);
            }
            if (ft >= 144) fstage = 2;           /* kDuracaoDoSegue */
            break;
        }
        return 0;
    }
    for (c = 0; c < MAXCACHO; ++c) if (c_on[c]) return 0;
    return ++fend_t > 24;
}

/* ================================================================== a maratona no BOCA */
static u8 prob, pstage, pt, troph_on, troph_k;
static s16 troph_y, troph_x;
static const char* const pname[5] = { "Problema A: if / else", "Problema B: for aninhado",
                                      "Problema C: baloes(dobro(a), b)", "Problema D: switch",
                                      "Problema E: o vetor" };

static void prova_next(void) {
    clear_row(4);
    ps_reset();
    ps_add(pname[prob]);
    placar(3, 1);
    pstage = 0;
    pt = 36;                                    /* kAbertura = 0,6 s */
}

static u8 prova_running(void) {
    switch (prob) {
    case 0: case 3: return !cond_update();
    case 1: case 4: return !loop_update();
    default: return !func_update();
    }
}

static void prova_update(void) {
    if (prob >= 5) return;
    if (pstage == 0) {
        if (--pt) return;
        switch (prob) {
        case 0: cond_start(0); break;
        case 1: loop_start(4); break;
        case 2: func_start(2); break;
        case 3: cond_start(4); break;
        default: loop_start(5); break;
        }
        pstage = 1;
        return;
    }
    if (prova_running()) return;
    cond_end();
    /* o veredito: so o aceito ganha balao */
    ps_reset();
    ps[0] = 'A' + prob;
    ps[1] = 0;
    ps_n = 1;
    if (prob < 4) {
        ps_add(": YES");
        placar(4, 5);
        troph_on = 1;
        troph_k = prob;
        troph_x = boss_px;
        troph_y = boss_py;
        play(SFX_PONTO_EXTRA, 3);
    } else {
        ps_add(": NO - Runtime error");
        placar(4, 4);
    }
    ++prob;
    if (prob < 5) prova_next();
}

/* ================================================================== o roteiro de cada fase */
static u8 step, busy;

void andre_begin(void) {
    goal_x = 128;
    goal_y = 84;
}

void andre_phase(void) {
    step = 0;
    busy = 0;
    cond_end();
    memset(c_on, 0, sizeof c_on);
    lit_cell_t = err_t = 0;
    troph_on = 0;
    clear_row(3);
    clear_row(4);
    clear_row(6);
    REG(0x212C) = phase == 0 ? 0x15 : 0x17;   /* o vetor do chao a partir da fase 2 */
    if (phase == 3) {
        prob = 0;
        prova_next();
    }
}

void andre_update(void) {
    boss_walk();
    if (troph_on) {
        troph_y -= 1;
        if (troph_y < -20) troph_on = 0;
    }
    if (phase_t < 70) return;
    if (phase < 3 && !(phase_t % (phase == 0 ? 140 : 170))) {
        u8 p = pick_target();
        fan(boss_px, boss_py + 8, aim_at(boss_px, boss_py + 8, p), 3, 10, 16, K_PTVIRG, TGT(p));
    }
    switch (phase) {
    case 0:
        /* seis comandos: as formas na ordem, a mais simples primeiro */
        if (!busy) {
            if (step < 6) { cond_start(step); busy = 1; ++step; }
        } else if (cond_update()) {
            busy = 0;
        }
        break;
    case 1:
        if (!busy) {
            loop_start((u8)(step % 7));
            busy = 1;
            ++step;
        } else if (loop_update()) {
            busy = 0;
        }
        break;
    case 2:
        if (!busy) {
            func_start((u8)(step % 6));
            busy = 1;
            ++step;
        } else if (func_update()) {
            busy = 0;
        }
        break;
    default:
        prova_update();
        break;
    }
}

void andre_draw(void) {
    if (phase == 0 || (phase == 3 && (prob == 0 || prob == 3))) cond_draw();
    if (phase >= 1) loop_draw();
    if (phase == 2 || (phase == 3 && prob == 2)) valores_draw();
    if (troph_on) {
        spr(troph_x - 4, troph_y - 6, TA(dig_tile[10 + troph_k], DA_DIG_0), 0);
        spr(troph_x - 8, troph_y - 9, TA(bal_tile[troph_k & 3], DA_BALAO_BRANCO), 1);
    }
}

void andre_event(void) {
}

void andre_end(void) {
    cond_end();
    clear_row(3);
    clear_row(4);
}
