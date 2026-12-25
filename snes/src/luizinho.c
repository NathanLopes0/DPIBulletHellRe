/*
 * O professor Luizinho, INF 340 - Linguagens de Programacao.
 *
 * Todo codigo do campo e Pascal, a linguagem favorita dele.
 * Fase 1 (Attacks/Amarracao.h): tres blocos, um dentro do outro. A busca do x anda de dentro para
 *   fora ate o bloco que o declara, e ele responde com um leque de x tiros. No fim, G chama F, e o
 *   escopo estatico e o dinamico respondem de blocos diferentes.
 * Fase 2 (Attacks/Conjuntos.h): o campo e um vetor de nove colunas, que comeca em 1, em 'a' ou em 60,
 *   e acendem as que cumprem a condicao: a lista, a uniao, a diferenca, a intersecao, o not e o
 *   subintervalo, em que cai o que ficou de fora.
 * Fase 3 (Attacks/Termina.h): o Termina diz se o laco para, e o laco roda numa espiral. No fim, o
 *   paradoxo.
 * Exame (Attacks/Excecao.h): a excecao sobe pela pilha de chamadas; a faixa que nao trata cai.
 */
#pragma static-locals(on)
#pragma code-name("LUIZINHOCODE")
#pragma rodata-name("LUIZINHORO")
#pragma bss-name("LUIZINHOBSS")

#include "game.h"
#include "prof.h"

static const u8 resp_tile[9] = { LUT_R1, LUT_R2, LUT_R3, LUT_R4, LUT_R5, LUT_R6, LUT_R7, LUT_R8, LUT_R9 };
static u8 espera, passo;

/* ================================================================== as amarracoes */
static const u8 blx[3] = { 1, 6, 11 }, bly[3] = { 11, 14, 17 }, blw[3] = { 30, 20, 10 }, blh[3] = { 15, 10, 5 };
static u8 bl_x[3], bl_busca, bl_modo;

static void bloco_texto(u8 i, u8 pal) {
    static const char* const nome[3] = { "program Aula;", "G", "F" };
    clear_cols(blx[i] + 1, bly[i], i ? 8 : 20);
    ps_reset();
    ps_add(nome[i]);
    if (bl_x[i]) { ps_add(" x:="); ps_num(bl_x[i]); }
    txt(blx[i] + 1, bly[i], pal, ps);
}

static void blocos_novos(void) {
    u8 i;
    bl_modo = passo < 4 ? 0 : 1 + (passo & 1);
    ++passo;
    bl_x[0] = 3 + (u8)sorteia(dificil ? 7 : 5);
    bl_x[1] = (bl_modo || (rnd() & 1)) ? 3 + (u8)sorteia(5) : 0;
    bl_x[2] = !bl_modo && (rnd() & 1) && bl_x[1] ? 3 + (u8)sorteia(5) : 0;
    if (bl_modo && bl_x[1] == bl_x[0]) ++bl_x[1];
    for (i = 0; i < 3; ++i) {
        bg2_caixa(blx[i], bly[i], blw[i], blh[i], PAL_CINZA);
        bloco_texto(i, 6);
    }
    ps_reset();
    ps_add(bl_modo == 0 ? "quem declara o x?" : bl_modo == 1 ? "G chama F: escopo estático" : "G chama F: escopo dinâmico");
    placar(3, 7);
    bl_busca = 3;
}

static void amarracoes(void) {
    u8 i, p;
    s16 x, y;
    if (--espera) return;
    if (!bl_busca) { blocos_novos(); espera = 34; return; }
    if (bl_busca == 3) bl_busca = 2;
    else {
        bg2_caixa(blx[bl_busca], bly[bl_busca], blw[bl_busca], blh[bl_busca], PAL_CINZA);
        bloco_texto(bl_busca, 6);
        /* o estatico sai do F direto para onde ele foi escrito, o programa */
        bl_busca = bl_modo == 1 ? 0 : bl_busca - 1;
    }
    i = bl_busca;
    if (!bl_x[i]) {
        bg2_caixa(blx[i], bly[i], blw[i], blh[i], PAL_AVISO);
        bloco_texto(i, 1);
        play(SFX_TOQUE, 1);
        espera = 20;
        return;
    }
    /* amarrou: o bloco responde das quatro quinas de cima e de baixo */
    bg2_caixa(blx[i], bly[i], blw[i], blh[i], PAL_VERDE);
    bloco_texto(i, 5);
    p = pick_target();
    x = ((s16)blx[i] << 3) + ((s16)blw[i] << 2);
    y = (s16)bly[i] << 3;
    fan(x, y, aim_at(x, y, p), bl_x[i], 13, 17, K_BOLA_VERDE, TGT(p));
    x = (s16)blx[i] << 3;
    fan(x + 4, y, aim_at(x + 4, y, p), bl_x[i] >> 1, 11, 14, TA(resp_tile[bl_x[i] - 1], LUA_R1), F_BIG);
    x += ((s16)blw[i] << 3) - 8;
    fan(x, y, aim_at(x, y, p), bl_x[i] >> 1, 11, 14, TA(resp_tile[bl_x[i] - 1], LUA_R1), F_BIG);
    boss_sound();
    bl_busca = 0;
    espera = 62;
}

/* ================================================================== os conjuntos */
#define NCOL 9
#define C_LISTA 0       /* x in [a, b] */
#define C_UNIAO 1       /* x in [a] + [b] */
#define C_MENOS 2       /* x in [tudo] - [b] */
#define C_E 3           /* x in [a] * [b] */
#define C_NAO 4         /* not (x in [a]) */
#define C_FAIXA 5       /* var x: a..b, e cai o que ficou de fora */
static const u8 cj_x[NCOL + 1] = { 0, 4, 8, 11, 14, 18, 21, 24, 28, 32 };    /* onde comeca cada coluna, em tiles */
static u8 cj_forma, cj_ini, cj_indice, cj_e;
static u8 cj_a0, cj_a1, cj_b0, cj_b1;

/* o nome da coluna i: 1, 'a' ou 60 */
static void cj_nome(u8 i) {
    if (cj_indice == 1) { ps_ch(39); ps_ch('a' + i); ps_ch(39); }
    else ps_num((cj_indice ? 60 : 1) + i);
}

static void cj_ate(u8 de, u8 ate) {
    cj_nome(de);
    if (ate != de) { ps_add(".."); cj_nome(ate); }
}

static void cj_colunas(void) {
    u8 i;
    clear_row(10);
    for (i = 0; i < NCOL; ++i) {
        ps_reset();
        if (cj_indice == 1) ps_ch('a' + i); else cj_nome(i);
        txt(cj_x[i] + 1, 10, 7, ps);
        if (i) bg2n(cj_x[i], 11, 15, 1, BG_L, PAL_CINZA);
    }
}

/* a coluna i cumpre a condicao? */
static u8 cj_vale(u8 i) {
    u8 a = i >= cj_a0 && i <= cj_a1, b = i >= cj_b0 && i <= cj_b1;
    switch (cj_forma) {
    case C_LISTA: case C_UNIAO: return a | b;
    case C_MENOS: return !b;
    case C_E: return a & b;
    default: return !a;
    }
}

static void conjuntos(void) {
    u8 i, k;
    if (--espera) return;
    if (!cj_e) {                                /* o comando aparece, e da tempo de ler */
        if (!(passo % 3)) cj_indice = (cj_indice + 1) % 3;
        cj_colunas();
        cj_forma = (u8)(cj_ini + passo++) % 6;
        cj_a0 = (u8)sorteia(3);
        cj_a1 = cj_a0 + (u8)sorteia(3);
        ps_reset();
        switch (cj_forma) {
        case C_LISTA: case C_UNIAO:
            cj_b0 = cj_a1 + 2 + (u8)sorteia(2);
            cj_b1 = cj_b0 + (u8)sorteia(3);
            if (cj_b1 > 8) cj_b1 = 8;
            ps_add("x in ["); cj_ate(cj_a0, cj_a1);
            ps_add(cj_forma == C_LISTA ? ", " : "] + [");
            cj_ate(cj_b0, cj_b1); ps_ch(']');
            break;
        case C_MENOS:
            cj_b0 = 1 + (u8)sorteia(5);
            cj_b1 = cj_b0 + 2;
            ps_add("x in ["); cj_ate(0, 8); ps_add("] - ["); cj_ate(cj_b0, cj_b1); ps_ch(']');
            break;
        case C_E:
            cj_a1 = cj_a0 + 3 + (u8)sorteia(2);
            cj_b0 = cj_a0 + 1 + (u8)sorteia(2);
            cj_b1 = cj_a1 + 1 + (u8)sorteia(2);
            ps_add("x in ["); cj_ate(cj_a0, cj_a1); ps_add("] * ["); cj_ate(cj_b0, cj_b1); ps_ch(']');
            break;
        default:
            cj_a0 = 1 + (u8)sorteia(4);
            cj_a1 = cj_a0 + 2 + (u8)sorteia(2);
            if (cj_forma == C_NAO) { ps_add("not (x in ["); cj_ate(cj_a0, cj_a1); ps_add("])"); }
            else { ps_add("var x: "); cj_ate(cj_a0, cj_a1); ps_ch(';'); }
            break;
        }
        placar(3, 1);
        clear_row(4);
        cj_e = 1;
        espera = dificil ? 66 : 90;
        play(SFX_TOQUE, 1);
        return;
    }
    cj_e = 0;                                   /* as colunas vizinhas acendem numa faixa so */
    for (i = 0; i < NCOL; ++i) {
        if (!cj_vale(i)) continue;
        for (k = i; i < NCOL && cj_vale(i); ++i) ;
        faixa(cj_x[k], 11, cj_x[i] - cj_x[k], 16, dificil ? 26 : 34, 24, 0, 0);
    }
    ps_reset();
    ps_add(cj_forma == C_FAIXA ? "Runtime error 201: range check" : "then nota := nota - 1;");
    placar(4, 4);
    boss_sound();
    espera = 84;
}

/* ================================================================== a parada */
static const char* const pg_txt[6] = {
    "for i := 1 to 9 do", "while true do", "while n > 0 do n := n - 1;", "while n > 0 do n := n + 1;",
    "while n > 1 do n := n div 2;", "repeat until false;"
};
static const u8 pg_passo[6] = { 9, 21, 13, 37, 29, 85 };
static u8 pg_i, pg_ang;
static u16 pg_t;

static void parada(void) {
    u8 i, k;
    if (phase_t > 900) {                        /* o paradoxo: SIM e NAO ate estourar */
        if (phase_t == 901) { ps_reset(); ps_add("Termina(Paradoxo) = ?"); placar(3, 4); clear_row(4); pg_ang = 0; }
        if (phase_t > 1130) {
            if (phase_t == 1131) {
                ring(boss_px, boss_py + 8, dificil ? 28 : 22, 0, 16, TA(LUT_CONTRA, LUA_CONTRA), F_BIG);
                ps_reset(); ps_add("contradição!"); placar(4, 4);
                play(SFX_DANO, 1);
            }
            return;
        }
        if (!(phase_t % 14)) {
            k = (u8)((phase_t / 14) & 1);
            ps_reset(); ps_add(k ? "true" : "false");
            placar(4, k ? 5 : 4);
            for (i = 0; i < 6; ++i)
                fire1(boss_px, boss_py + 8, (u8)(pg_ang + i * 43), 17, k ? K_BOLA_VERDE : K_BOLA_VERMELHA, 0);
            pg_ang = k ? pg_ang + 11 : pg_ang - 17;
            play(SFX_TOQUE, 1);
        }
        return;
    }
    if (!pg_t) {
        if (--espera) return;
        pg_i = (u8)(passo++ % 6);
        ps_reset(); ps_add(pg_txt[pg_i]);
        placar(3, 1);
        ps_reset(); ps_add(pg_i & 1 ? "Termina: false" : "Termina: true");
        placar(4, pg_i & 1 ? 4 : 5);
        pg_t = pg_i & 1 ? 170 : 110;
        return;
    }
    --pg_t;
    if (pg_t > 150 || (!(pg_i & 1) && pg_t > 90)) return;      /* a resposta vem antes do laco */
    if (!(pg_t % (dificil ? 3 : 4))) {
        pg_ang += pg_passo[pg_i];
        fire1(boss_px, boss_py + 8, pg_ang, 16, K_BOLA_ROXA, 0);
        fire1(boss_px, boss_py + 8, (u8)(pg_ang + 128), 16, K_BOLA_CIANO, 0);
    }
    if (!pg_t) {
        espera = 40;
        ps_reset(); ps_add(pg_i & 1 ? "Ctrl+Break" : "parou");
        placar(4, 6);
    }
}

/* ================================================================== a excecao */
#define FAIXAS_EX 7
static const char* const ex_nome[4] = { "EInOutError", "EDivByZero", "EReprovade", "EExternal" };
static u8 ex_tipo, ex_trata, ex_i, ex_on;
static u8 ex_c[FAIXAS_EX];

static void excecao(void) {
    u8 i, p;
    if (--espera) return;
    if (!ex_on) {
        ex_tipo = (u8)(rnd() & 3);
        ex_trata = 1 + (u8)sorteia(FAIXAS_EX - 2);     /* quem trata nunca e a de baixo nem a de cima */
        for (i = 0; i < FAIXAS_EX; ++i) {
            ex_c[i] = i == ex_trata ? ex_tipo : (rnd() & 1) ? (ex_tipo + 1 + (u8)sorteia(3)) & 3 : 255;
            clear_row(13 + (i << 1));
            bg2n(0, 13 + (i << 1), 32, 0, BG_T, PAL_CINZA);
            ps_reset();
            if (i == 0) ps_add("program"); else ps_ch('E' + i);
            txt(1, 13 + (i << 1), 6, ps);
            if (ex_c[i] != 255) {
                ps_reset(); ps_add("except "); ps_add(ex_nome[ex_c[i]]);
                txt(12, 13 + (i << 1), 7, ps);
            }
        }
        ps_reset(); ps_add("raise "); ps_add(ex_nome[ex_tipo]);
        placar(3, 4);
        ex_on = 1;
        ex_i = FAIXAS_EX;
        espera = dificil ? 60 : 80;
        play(SFX_DISPARO_B, 1);
        return;
    }
    --ex_i;
    if (ex_i == ex_trata) {                    /* achou o except: o finally responde */
        clear_row(13 + (ex_i << 1));
        txt(1, 13 + (ex_i << 1), 5, "capturada; finally ... end;");
        p = pick_target();
        i = (ex_i << 4) + 112;
        fan(128, 72, aim_at(128, 72, p), 7, 12, 16, K_BOLA_AMARELA, TGT(p));
        ex_on = 0;
        espera = 70;
        play(SFX_EXPLICOU, 2);
        return;
    }
    faixa(0, 13 + (ex_i << 1), 32, 2, 44, 18, 0, 0);
    espera = 13;
}

/* ================================================================== as entradas */
static void limpa_texto(void) {
    u8 i;
    for (i = 10; i < 28; ++i) clear_row(i);
}

void luizinho_begin(void) {
}

void luizinho_phase(void) {
    quadro_limpo();
    limpa_texto();
    espera = 60;
    passo = 0;
    bl_busca = 0;
    cj_e = 0;
    cj_ini = (u8)sorteia(6);
    cj_indice = (u8)sorteia(3);
    pg_t = 0;
    ex_on = 0;
}

void luizinho_update(void) {
    faixas();
    if (phase == 2) { vai(128, 62); anda(1); }
    else balanca(76, 56);
    if (phase_t < 40) return;
    switch (phase) {
    case 0:
        amarracoes();
        if (!(phase_t % 110)) pergunta(3, 12, 17, K_BOLA_AMARELA);
        break;
    case 1:
        conjuntos();
        if (!(phase_t % 130)) pergunta(3, 12, 17, K_BOLA_AZUL);
        break;
    case 2: parada(); break;
    default:
        excecao();
        if (!(phase_t % 80)) pergunta(3, 12, 17, K_BOLA_VERMELHA);
        break;
    }
}

void luizinho_draw(void) {
    if (phase == 2 && pg_t && pg_t < 150)
        spr(boss_px + 18, boss_py - 4 + ((pg_t >> 3) & 1), TA(LUT_VOLTA, LUA_VOLTA), 0);
    if (phase == 3 && ex_on && ex_i < FAIXAS_EX)
        spr(236, 104 + ((s16)ex_i << 4), TA(LUT_CONTRA, LUA_CONTRA), 1);
}

void luizinho_event(void) {
}

void luizinho_end(void) {
    quadro_limpo();
    limpa_texto();
}
