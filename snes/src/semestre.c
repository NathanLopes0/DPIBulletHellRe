/*
 * O Modo Semestre, em versao de cartucho: oito provas seguidas (o plano sai de Assets/semestre.json) e, a
 * cada aprovacao, um aprendizado entre tres. Os doze aprendizados sao passivos, como no PC, e valem para
 * os dois em dupla.
 *
 * Mora no banco do Julio, que tem folga, e entra pelas mesmas seis entradas de um chefe (main.c,
 * sem_call): begin, update e event na batalha; phase, draw e end nas telas. As variaveis ficam na RAM
 * comum, e nao na dos chefes, porque as duas coisas rodam juntas.
 */
#pragma static-locals(on)
#pragma code-name("SEMESTRECODE")
#pragma rodata-name("SEMESTRERO")

#include "game.h"
#include "semestre.h"

u16 sem_cartas;
u8 sem_on, sem_etapa, sem_agravante, sem_tela, sem_fim;
u8 sem_final, sem_prof[8], prof_pede;

typedef struct { const char* nome; const char* de; const char* l1; const char* l2; } Carta;
static const Carta carta[NCARTAS] = {
    { "PONTO EXTRA", "de toda matéria", "a estrela do professor volta", "a cair, e você já tem uma" },
    { "THREADS", "INF 310", "perguntando, saem mais duas", "Dúvidas, uma de cada lado" },
    { "AGENTE", "INF 420", "ele pergunta com você, sempre", "embaixo do professor" },
    { "ROLLBACK", "INF 220", "o primeiro acerto da fase", "não tira nota" },
    { "TESTE UNITÁRIO", "INF 221", "um escudo de 3 segundos", "a cada 15" },
    { "COLETA DE LIXO", "INF 340", "a cada 8 segundos, somem os", "tiros da metade de baixo" },
    { "INTERRUPÇÃO", "INF 250", "quando um tiro acerta você,", "os outros somem" },
    { "ÁRVORE AVL", "INF 213", "você anda mais depressa", "" },
    { "GULOSO", "INF 332", "pergunta de perto vale", "o dobro" },
    { "REGRESSÃO", "INF 425", "acertar vale mais enquanto", "ninguém apanha na fase" },
    { "TRY / EXCEPT", "INF 340", "o tempo de invencível depois", "de um acerto dobra" },
    { "DROPOUT", "INF 429", "o tiro mais perto some,", "um por segundo" }
};

static u8 oferta[3], sel, muda;
static u8 faltam[NCARTAS], nfaltam, topo;       /* na prova final, a escolha e entre todos os que faltam */

/* ================================================================== na batalha */
static u8 viu_h, voltou, fase_v, dr_i, dr_m, dr_d, dr_p, dr_t;
static u16 viu_a, viu_p, antes, relogio;

void semestre_begin(void) {
    viu_h = voltou = dr_i = dr_t = dr_p = 0;
    dr_m = dr_d = 255;
    viu_a = viu_p = relogio = 0;
    fase_v = 255;
    antes = nota;
    extra[0] = extra[1] = TEM(C_PONTO) ? 1 : 0;
}

/* uma Duvida a mais do aluno p, no lugar livre dele */
static void duvida(u8 p, s16 x, s16 y) {
    u8 i = p ? 6 : 0, end = i + 6;
    if (x < 8 || x > 248) return;
    for (; i < end; ++i) {
        if (sa[i]) continue;
        sx[i] = x << 4;
        sy[i] = y << 4;
        sk[i] = TA(T_ESTRELA, A_ESTRELA);
        sa[i] = p + 1;
        return;
    }
}

/* some com os tiros soltos abaixo de y */
static void varre(s16 y) {
    u8 i;
    y <<= 4;
    for (i = 0; i < MAXB; ++i)
        if ((bf[i] & F_ALIVE) && !(bf[i] & (F_SOLID | F_HARMLESS)) && by[i] >= y) bf[i] = 0;
}

static void apanhou(void) {
    u8 p, base = dificil ? 45 : 120;
    viu_h = hits_taken;
    if (TEM(C_ROLLBACK) && !voltou) {
        voltou = 1;
        if (nota < antes) nota = antes;
        hud_dirty = 1;
        message("ROLLBACK: a nota voltou", 5);
    }
    if (TEM(C_INTERRUPCAO)) { varre(0); flash_g = 8; }
    if (TEM(C_TRY))
        for (p = 0; p < nplayers; ++p) if (inv[p] > base - 3 && inv[p] <= base) inv[p] = base << 1;
}

/* o dropout: 12 tiros por quadro, a procura do mais perto */
static void dropout(void) {
    u8 k, d;
    s16 x, y;
    if (dr_t) { --dr_t; return; }
    for (k = 0; k < 12; ++k, ++dr_i) {
        if (!(bf[dr_i] & F_ALIVE) || (bf[dr_i] & (F_SOLID | F_HARMLESS))) continue;
        x = (bx[dr_i] - px[dr_p]) >> 4; if (x < 0) x = -x;
        y = (by[dr_i] - py[dr_p]) >> 4; if (y < 0) y = -y;
        x += y;
        if (x >= 80) continue;
        d = (u8)x;
        if (d < dr_d) { dr_d = d; dr_m = dr_i; }
    }
    if (dr_i < MAXB) return;
    dr_i = 0;
    if (dr_m != 255 && (bf[dr_m] & (F_ALIVE | F_SOLID | F_HARMLESS)) == F_ALIVE) {
        fx_add(FX_SPARK, bx[dr_m] >> 4, by[dr_m] >> 4, TA(T_BRILHO, A_BRILHO), 12);
        bf[dr_m] = 0;
        dr_t = 60;
    }
    if (nplayers == 2) dr_p ^= 1;
    dr_m = dr_d = 255;
}

/* os tiros a mais das ultimas provas: poucos e lentos, do alto, por cima do que o professor faz */
static void agrava(void) {
    static const u8 cada[4] = { 0, 170, 120, 84 };
    u8 i;
    u16 k = boss_id == CH_LUCAS ? TA(T_TAG, A_TAG) : boss_id == CH_ANDRE ? DK_CONF_BRANCO : K_LOSANGO;
    if (!sem_agravante || phase_t < 120 || phase_t % cada[sem_agravante] || bullet_count > 44) return;
    for (i = 0; i < 2; ++i) solta(12 + (s16)((rnd() >> 3) % 232), 70, 0, 10, k, 0);
}

void semestre_update(void) {
    u8 p;
    u16 d;
    ++relogio;
    if (phase != fase_v) { fase_v = phase; voltou = 0; }
    if (hits_taken != viu_h) apanhou();
    if (gain_mult) {
        d = de_perto - viu_p;
        if (d && TEM(C_GULOSO)) add_nota(d * (nplayers == 1 ? 72 : 36));
        d = answered - viu_a;
        if (d && TEM(C_REGRESSAO) && !phase_hit) add_nota(d * (nplayers == 1 ? 16 : 8));
    }
    viu_p = de_perto;
    viu_a = answered;
    if (TEM(C_THREADS) && !(relogio & 31))
        for (p = 0; p < nplayers; ++p)
            if (pad[p] & K_B) { duvida(p, ppx(p) - 15, ppy(p) - 6); duvida(p, ppx(p) + 15, ppy(p) - 6); }
    if (TEM(C_AGENTE) && relogio % 40 == 20) duvida(nplayers == 2 ? (u8)(relogio >> 6) & 1 : 0, boss_px, 206);
    if (TEM(C_TESTE) && relogio % 900 == 300) {
        for (p = 0; p < nplayers; ++p) pshield[p] = 180;
        play(SFX_SINAL, 3);
    }
    if (TEM(C_COLETA) && relogio % 480 == 240) {
        varre(132);
        for (p = 0; p < 6; ++p) fx_add(FX_SPARK, 20 + (s16)p * 43, 136, TA(T_BRILHO, A_BRILHO), 14);
    }
    if (TEM(C_DROPOUT)) dropout();
    agrava();
    antes = nota;
}

void semestre_event(void) {
}

/* ================================================================== as telas */
/* tres cartas que o aluno ainda nao tem */
static void sorteia_cartas(void) {
    u8 i, k, j;
    for (i = 0; i < 3; ++i) {
        do {
            k = (u8)((rnd() >> 3) % NCARTAS);
            for (j = 0; j < i; ++j) if (oferta[j] == k) k = 255;
        } while (k == 255 || TEM(k));
        oferta[i] = k;
    }
}

static void mostra_cartas(void) {
    u8 i, y, on;
    const Carta* c;
    if (sem_tela == SEM_FINAL) {
        for (i = 0; i < 3; ++i) oferta[i] = faltam[topo + i];
        ps_reset(); ps_num(topo + sel + 1); ps_add(" de "); ps_num(nfaltam);
        placar(21, 7);
    }
    for (i = 0; i < 3; ++i) {
        c = &carta[oferta[i]];
        y = 6 + i * 5;
        on = i == sel;
        clear_row(y);
        if (on) putch(1, y, 1, CH_TRI_R);
        txt(3, y, on ? 1 : 0, c->nome);
        txt(31 - slen(c->de), y, on ? 7 : 6, c->de);
        clear_row(y + 1);
        txt(3, y + 1, on ? 0 : 6, c->l1);
        clear_row(y + 2);
        txt(3, y + 2, on ? 0 : 6, c->l2);
    }
}

static void mostra_jogadores(void) {
    u8 r = nplayers == 2 ? 220 : 217;
    clear_row(17);
    putch(8, 17, 1, CH_TRI_L);
    txtc(17, 1, nplayers == 2 ? "MODO DUPLA" : "MODO SOLO");
    putch(23, 17, 1, CH_TRI_R);
    clear_row(20);
    ps_reset();
    if (save_buf[r] | save_buf[r + 1] | save_buf[r + 2]) {
        ps_add("recorde: "); ps_num(save_buf[r]); ps_add(" de 8 · CR ");
        fmt_nota(*(u16*)&save_buf[r + 1]);
        ps_add(nbuf);
    } else ps_add("nenhum semestre ainda");
    placar(20, 6);
    clear_row(21);
    if (save_buf[SV_FINAL] & nplayers) txtc(21, 1, "prova final vencida");
}

void semestre_phase(void) {
    u8 i, x, y;
    sel = 0;
    switch (sem_tela) {
    case SEM_ABRE:
        txtc(3, 1, "MODO SEMESTRE");
        txtc(6, 0, "Oito provas seguidas,");
        txtc(7, 0, "cada uma mais difícil.");
        txtc(9, 0, "A cada aprovação, você escolhe");
        txtc(10, 0, "um aprendizado entre três.");
        txtc(12, 0, "Reprovou, o semestre acaba.");
        txtc(13, 6, "As notas do curso não mudam.");
        txtc(26, 6, "B começa · Y volta");
        mostra_jogadores();
        break;
    case SEM_CARTA:
        txtc(3, 1, "ESCOLHA UM APRENDIZADO");
        txtc(26, 6, "B escolhe");
        sorteia_cartas();
        mostra_cartas();
        break;
    case SEM_FINAL:
        txtc(2, 1, "PROVA FINAL");
        txtc(3, 6, "INF 216, com o Lucas Ferreira");
        txtc(4, 0, "Leve mais um aprendizado:");
        for (i = nfaltam = 0; i < NCARTAS; ++i) if (!TEM(i)) faltam[nfaltam++] = i;
        topo = 0;
        txtc(24, 6, "o semestre já está aprovado");
        txtc(26, 6, "B enfrenta · Y recusa");
        mostra_cartas();
        break;
    default:                                    /* o fim: os aprendizados levados, em duas colunas */
        x = 1; y = 21;
        for (i = 0; i < NCARTAS; ++i) {
            if (!TEM(i)) continue;
            txt(x, y, 7, carta[i].nome);
            if (x == 1) x = 17; else { x = 1; ++y; }
        }
        break;
    }
}

/* um quadro da tela: os controles */
void semestre_draw(void) {
    u16 k = pad_new[0] | pad_new[1];
    muda = 0;
    if (sem_tela == SEM_ABRE) {
        if (k & (K_LEFT | K_RIGHT)) { nplayers ^= 3; mostra_jogadores(); muda = 1; }
        if (k & K_Y) sem_fim = 2;
    } else if (sem_tela == SEM_CARTA) {
        if (k & K_UP) { sel = sel ? sel - 1 : 2; muda = 1; }
        if (k & K_DOWN) { sel = sel == 2 ? 0 : sel + 1; muda = 1; }
        if (muda) mostra_cartas();
    }
    if (sem_tela == SEM_FINAL) {
        if (k & K_UP) { if (sel) --sel; else if (topo) --topo; muda = 1; }
        if (k & K_DOWN) { if (sel < 2) ++sel; else if (topo + 3 < nfaltam) ++topo; muda = 1; }
        if (muda) mostra_cartas();
        if (k & K_Y) { sem_fim = 2; return; }
    }
    if (muda) play(SFX_TOQUE, 3);
    if (k & (K_B | K_START | K_A)) {
        if (sem_tela == SEM_CARTA || sem_tela == SEM_FINAL) sem_cartas |= (u16)1 << oferta[sel];
        play(SFX_PONTO_EXTRA, 3);
        sem_fim = 1;
    }
}

void semestre_end(void) {
}
