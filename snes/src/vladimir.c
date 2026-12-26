/*
 * O professor Vladimir, INF 331 - Linguagens Formais e Automatos.
 *
 * Fase 1 (Attacks/Automato.h): o automato le a palavra e atira cada letra lida: o a vai reto, o b
 *   persegue, ate o Programa de Intercambio trocar os dois.
 * Fase 2 (Attacks/Compilador.h): a linha vira tokens, a arvore sintatica e as instrucoes, que miram.
 * Fase 3 (Attacks/Fita.h): a maquina de Turing, o castor ocupado de 4 estados: 107 passos e 13 marcas.
 * Exame (Attacks/Parada.h): o 3x + 1.
 */
#pragma static-locals(on)
#pragma code-name("VLADIMIRCODE")
#pragma rodata-name("VLADIMIRRO")
#pragma bss-name("VLADIMIRBSS")

#include "game.h"
#include "prof.h"

#define PA TA(VLT_PA, VLA_PA)
#define PB TA(VLT_PB, VLA_PB)
static u8 espera, passo;

/* ---- os que perseguem */
#define MAXPE 6
static u8 pe_s[MAXPE], pe_t[MAXPE];

static void perseguidor(s16 x, s16 y, u8 ang, u16 kind) {
    u8 i;
    for (i = 0; i < MAXPE; ++i) {
        if (pe_t[i]) continue;
        fire1(x, y, ang, 17, kind, F_DESTR);
        if (sp_ret == 0xFFFF) return;
        pe_s[i] = (u8)sp_ret;
        pe_t[i] = 130;
        bt[pe_s[i]] = ang;
        return;
    }
}

static void perseguem(void) {
    u8 i;
    for (i = boss_t & 1; i < MAXPE; i += 2) {
        if (!pe_t[i]) continue;
        if (!(bf[pe_s[i]] & F_ALIVE) || pe_t[i] < 3) { pe_t[i] = 0; continue; }
        pe_t[i] -= 2;
        if (pe_t[i] & 2) persegue(pe_s[i], 4, 17);
    }
}

/* ================================================================== o automato */
static const u8 est_x[3] = { 7, 15, 23 };
static const u8 delta[3][2] = { { 1, 0 }, { 1, 2 }, { 1, 0 } };      /* termina em ab */
static u8 estado, pal[8], pal_n, pal_i, troca;

static void bola_estado(u8 q, u8 cor) {
    u8 x = est_x[q];
    bg2n(x, 11, 1, 0, BG_OTL, cor);
    bg2n(x + 1, 11, 1, 0, BG_OTR, cor);
    bg2n(x, 12, 1, 0, BG_OBL, cor);
    bg2n(x + 1, 12, 1, 0, BG_OBR, cor);
    putch(x, 13, cor == PAL_AVISO ? 1 : 6, 'q');
    putch(x + 1, 13, cor == PAL_AVISO ? 1 : 6, '0' + q);
}

static void mostra_palavra(void) {
    u8 i;
    clear_row(3);
    for (i = 0; i < pal_n; ++i) putch(16 - pal_n + (i << 1), 3, i == pal_i ? 1 : i < pal_i ? 6 : 0, pal[i] ? 'b' : 'a');
}

/* o proximo passo, a vista antes de ele dar: o estado de destino acende na cor da letra (verde vai
 * reto, vermelho persegue), e os pontos correm pela seta ate la (o desenho, em vladimir_draw) */
static u8 destino, vai_para;                    /* vai_para: 1 com um passo anunciado */
static void anuncia(void) {
    vai_para = pal_i < pal_n;
    if (!vai_para) return;
    destino = delta[estado][pal[pal_i]];
    bola_estado(destino, pal[pal_i] ^ troca ? PAL_PERIGO : PAL_VERDE);
}

static void automato(void) {
    u8 l, p;
    s16 x;
    perseguem();
    if (phase_t == 640) {
        troca = 1;
        message("Intercâmbio: a persegue!", 4);
        play(SFX_SINAL, 3);
        if (vai_para) anuncia();
    }
    if (--espera) return;
    if (pal_i >= pal_n) {
        if (pal_n) {                            /* acabou: aceita no q2 */
            x = ((s16)est_x[estado] << 3) + 8;
            ps_reset(); ps_add(estado == 2 ? "aceita" : "rejeita");
            placar(4, estado == 2 ? 5 : 4);
            if (estado == 2) ring(x, 96, dificil ? 16 : 12, 0, 15, K_BOLA_VERDE, 0);
            else { p = pick_target(); fan(x, 96, aim_at(x, 96, p), 5, 9, 21, K_BOLA_VERMELHA, TGT(p)); }
            boss_sound();
        }
        bola_estado(estado, PAL_AZUL);
        estado = 0;
        bola_estado(0, PAL_AVISO);
        pal_n = 5 + (u8)(rnd() & 3);
        for (l = 0; l < pal_n; ++l) pal[l] = (u8)(rnd() >> 5) & 1;
        pal_i = 0;
        mostra_palavra();
        anuncia();
        espera = 40;
        return;
    }
    l = pal[pal_i++];
    mostra_palavra();
    clear_row(4);
    bola_estado(estado, PAL_AZUL);
    estado = delta[estado][l];
    bola_estado(estado, PAL_AVISO);
    x = ((s16)est_x[estado] << 3) + 8;
    if (l ^ troca) {
        perseguidor(x, 98, 64, l ? PB : PA);
        if (dificil) perseguidor(x, 98, 100, l ? PB : PA);
    } else {
        fan(x, 98, 64, 5, 14, 19, l ? PB : PA, 0);
    }
    play(SFX_DISPARO_A, 1);
    anuncia();
    espera = 25;
}

/* ================================================================== o compilador */
/* a arvore de  x = 2 + 3 * y  : os nos, na ordem em que o codigo sai (pos-ordem) */
static const u8 no_x[7] = { 10, 16, 26, 21, 15, 4, 9 };       /* 2, 3, y, *, +, x, = */
static const u8 no_y[7] = { 17, 20, 20, 17, 14, 14, 11 };
static const u8 no_op[7] = { 0, 0, 1, 2, 3, 4, 5 };
static const u8 no_pai[7] = { 4, 3, 3, 4, 6, 6, 6 };
static u8 no_v[7], cp_est, cp_i;

static void moldura(u8 i, u8 cor) {
    bg2_caixa(no_x[i] - 1, no_y[i] - 1, 3, 3, cor);
}

static void compilador(void) {
    u8 p, i, x;
    s16 nx, ny;
    if (--espera) return;
    switch (cp_est) {
    case 0:                                     /* a linha nova */
        for (i = 0; i < 7; ++i) clear_cols(no_x[i], no_y[i], 2);
        bg2_limpa();
        no_v[0] = '1' + (u8)sorteia(9);
        no_v[1] = '1' + (u8)sorteia(9);
        no_v[2] = 'y'; no_v[3] = '*'; no_v[4] = '+'; no_v[5] = 'x'; no_v[6] = '=';
        ps_reset();
        ps_add("x = "); ps_ch(no_v[0]); ps_add(" + "); ps_ch(no_v[1]); ps_add(" * y;");
        placar(3, 0);
        clear_row(4);
        cp_est = 1;
        cp_i = 0;
        espera = 40;
        break;
    case 1:                                     /* os tokens caem, um a um */
        x = 40 + cp_i * 25;
        for (i = 0; i < 3; ++i) solta(x + (i - 1) * 7, 74, 0, 20 - (i & 1) * 3, K_BLOCO, 0);
        play(SFX_TOQUE, 1);
        espera = 7;
        if (++cp_i == 8) { cp_est = 2; cp_i = 7; espera = 30; ps_reset(); ps_add("árvore sintática"); placar(4, 7); }
        break;
    case 2:                                     /* a arvore, da raiz para as folhas */
        --cp_i;
        putch(no_x[cp_i], no_y[cp_i], 5, no_v[cp_i]);
        moldura(cp_i, PAL_VERDE);
        espera = 6;
        if (!cp_i) { cp_est = 3; espera = 24; moldura(0, PAL_AVISO); }
        break;
    default:                                    /* as instrucoes miram no aluno */
        p = pick_target();
        nx = ((s16)no_x[cp_i] << 3) + 4;
        ny = ((s16)no_y[cp_i] << 3) + 4;
        ps_reset();
        switch (no_op[cp_i]) {
        case 0: ps_add("PUSH "); ps_ch(no_v[cp_i]); break;
        case 1: ps_add("LOAD y"); break;
        case 2: ps_add("MUL"); break;
        case 3: ps_add("ADD"); break;
        default: ps_add("STORE x"); break;
        }
        placar(4, 1);
        x = aim_at(nx, ny, p);
        if (no_op[cp_i] == 2 || no_op[cp_i] == 3) fan(nx, ny, x, dificil ? 9 : 7, 12, 18, K_BOLA_VERDE, TGT(p));
        else fan(nx, ny, x, 3, 7, 23, K_BOLA_CIANO, TGT(p));
        moldura(cp_i, PAL_PERIGO);
        boss_sound();
        espera = 19;
        if (++cp_i == 6) { cp_est = 0; espera = 50; }
        else moldura(cp_i, PAL_AVISO);          /* o proximo a virar instrucao acende */
        break;
    }
}

/* ================================================================== a maquina de Turing */
static u8 fita[32], cab, mt_q, mt_n, mt_fim;
/* o castor ocupado de 4 estados: escreve, anda (1 = direita), vai para */
static const u8 mt_w[4][2] = { { 1, 1 }, { 1, 0 }, { 1, 1 }, { 1, 0 } };
static const u8 mt_d[4][2] = { { 1, 0 }, { 0, 0 }, { 1, 0 }, { 1, 1 } };
static const u8 mt_p[4][2] = { { 1, 1 }, { 0, 2 }, { 4, 3 }, { 3, 0 } };

static void casa(u8 i) {
    bg2n(i, 11, 1, 0, i == cab ? BG_CHEIO : BG_TL, i == cab ? PAL_AVISO : PAL_AZUL);
    putch(i, 11, fita[i] ? 5 : 6, '0' + fita[i]);
}

static void turing_zera(void) {
    u8 i;
    memset(fita, 0, sizeof fita);
    cab = 18;
    mt_q = mt_n = mt_fim = 0;
    for (i = 0; i < 32; ++i) casa(i);
}

static void turing(void) {
    u8 l, w, i, velha;
    s16 x;
    if (--espera) return;
    if (mt_fim) {                               /* parou: as marcas caem todas */
        if (mt_fim == 1) {
            for (i = 0; i < 32; ++i)
                if (fita[i]) solta(((s16)i << 3) + 4, 100, 0, 14 + (i & 3) * 5, TA(T_NUM1, A_NUM1), 0);
            play(SFX_DANO, 1);
        }
        mt_fim = 0;
        turing_zera();
        espera = 60;
        return;
    }
    espera = dificil ? 8 : 9;
    l = fita[cab];
    w = mt_w[mt_q][l];
    x = ((s16)cab << 3) + 4;
    ps_reset();
    ps_ch('A' + mt_q); ps_ch('0' + l); ps_add(" -> "); ps_ch('0' + w);
    ps_ch(mt_d[mt_q][l] ? 'D' : 'E'); ps_ch(mt_p[mt_q][l] == 4 ? '!' : 'A' + mt_p[mt_q][l]);
    ps_add("  passo "); ps_num(++mt_n);
    placar(3, 1);
    if (w && !l) {                              /* escreveu: a marca cai */
        solta(x, 100, 0, 22, TA(T_NUM1, A_NUM1), 0);
        fire1(x, 100, 48, 17, K_BOLA_AZUL, 0);
        fire1(x, 100, 80, 17, K_BOLA_AZUL, 0);
    } else if (!w) {                            /* apagou: o zero mira */
        i = pick_target();
        fan(x, 100, aim_at(x, 100, i), 3, 9, 22, TA(T_NUM0, A_NUM0), TGT(i));
    } else if (!(mt_n & 1)) {
        solta(x, 100, 0, 26, K_BOLA_ROXA, 0);
    }
    fita[cab] = w;
    velha = cab;
    if (mt_d[mt_q][l]) ++cab; else --cab;
    cab &= 31;
    casa(velha);
    casa(cab);
    mt_q = mt_p[mt_q][l];
    play(SFX_TOQUE, 1);
    if (mt_q == 4) {
        ps_reset(); ps_add("parou: 107 passos, 13 marcas");
        placar(3, 5);
        mt_fim = 1;
        mt_q = 0;
        espera = 40;
    }
}

/* ================================================================== o 3x + 1 */
static u16 cx;
static u8 cx_ang;
static const u8 cx_ini[8] = { 7, 9, 11, 15, 19, 25, 27, 31 };

static void collatz(void) {
    u8 p, n;
    if (--espera) return;
    espera = dificil ? 17 : 21;
    if (cx <= 1) {
        if (cx) { ring(boss_px, boss_py + 8, 18, 0, 16, K_BOLA_VERDE, 0); play(SFX_EXPLICOU, 1); espera = 50; }
        cx = cx ? 0 : cx_ini[(u8)(rnd() >> 3) & 7];
        return;
    }
    ps_reset();
    ps_num(cx);
    if (cx & 1) {
        ps_add(" é ímpar: 3x + 1");
        placar(3, 4);
        cx = cx * 3 + 1;
        cx_ang += 9;
        n = 7 + (u8)(cx % 5);
        ring(boss_px, boss_py + 8, n, cx_ang, 19, K_BOLA_VERMELHA, 0);
    } else {
        ps_add(" é par: x / 2");
        placar(3, 2);
        cx >>= 1;
        p = pick_target();
        fan(boss_px, boss_py + 8, aim_at(boss_px, boss_py + 8, p), 2 + (u8)(cx % 3), 13, 17, K_BOLA_AZUL, TGT(p));
    }
    boss_sound();
}

/* ================================================================== as entradas */
void vladimir_begin(void) {
}

void vladimir_phase(void) {
    u8 i;
    quadro_limpo();
    for (i = 10; i < 24; ++i) clear_row(i);
    memset(pe_t, 0, sizeof pe_t);
    espera = 60;
    switch (phase) {
    case 0:
        estado = troca = pal_n = pal_i = vai_para = 0;
        for (i = 0; i < 3; ++i) bola_estado(i, PAL_AZUL);
        bg2n(9, 11, 6, 0, BG_HT, PAL_CINZA);
        bg2n(17, 11, 6, 0, BG_HT, PAL_CINZA);
        break;
    case 1: cp_est = 0; break;
    case 2: turing_zera(); break;
    default: cx = 0; break;
    }
}

void vladimir_update(void) {
    if (phase == 3) { vai(128 + cosm((u8)boss_t, 60), 66); anda(2); }
    else passeia(120, 56);
    if (phase_t < 40) return;
    switch (phase) {
    case 0: automato(); break;
    case 1: compilador(); break;
    case 2:
        turing();
        if (!(phase_t % 120)) pergunta(3, 14, 15, K_BOLA_AMARELA);
        break;
    default: collatz(); break;
    }
}

void vladimir_draw(void) {
    u8 i, k;
    s16 x, d;
    if (phase == 0 && vai_para && phase_t >= 40 && destino != estado && espera < 26) {
        x = ((s16)est_x[estado] << 3) + 4;
        d = ((s16)est_x[destino] - est_x[estado]) << 3;
        k = pal[pal_i] ^ troca;
        for (i = 0; i < 3; ++i) {               /* tres pontos, que andam conforme a hora chega */
            s16 f = 28 - espera - (i << 2);
            if (f > 0) spr(x + (d * f >> 5), 92, k ? K_BOLA_VERMELHA : K_BOLA_VERDE, 0);
        }
    }
    if (phase == 1 && cp_est >= 2)              /* os ramos da arvore, metade por quadro */
        for (i = boss_t & 1; i < 6; i += 2) {
            if (cp_est == 2 && i < cp_i) continue;
            k = no_pai[i];
            pontilha(((s16)no_x[k] << 3) + 4, ((s16)no_y[k] << 3) + 8, ((s16)no_x[i] << 3) + 4, ((s16)no_y[i] << 3) - 4, 4, K_PONTO);
        }
}

void vladimir_event(void) {
}

void vladimir_end(void) {
    u8 i;
    quadro_limpo();
    for (i = 10; i < 24; ++i) clear_row(i);
}
