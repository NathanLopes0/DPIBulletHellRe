/*
 * O professor Luizinho, INF 340 - Linguagens de Programacao.
 *
 * Fase 1 (Attacks/Amarracao.h): tres blocos, um dentro do outro. A busca do x anda de dentro para
 *   fora ate o bloco que o declara, e ele responde com um leque de x tiros. No fim, g() chama f(), e o
 *   escopo estatico e o dinamico respondem de blocos diferentes.
 * Fase 2 (Attacks/Coercao.h): a mesma conta em JavaScript, PHP, Python e Haskell; o resultado ataca
 *   do jeito do tipo dele.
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
    static const char* const nome[3] = { "main", "g()", "f()" };
    clear_cols(blx[i] + 1, bly[i], 9);
    ps_reset();
    ps_add(nome[i]);
    if (bl_x[i]) { ps_add(" x="); ps_num(bl_x[i]); }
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
    ps_add(bl_modo == 0 ? "quem declara o x?" : bl_modo == 1 ? "g() chama f(): estático" : "g() chama f(): dinâmico");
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
        /* o estatico sai do f() direto para onde ele foi escrito, o main */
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

/* ================================================================== a coercao */
#define T_TEXTO 0       /* o resultado e um texto: as letras vao em fila */
#define T_NUMERO 1      /* um numero n: um leque de n */
#define T_ERRO 2        /* TypeError: a mensagem despenca */
#define T_NAN 3         /* NaN: nao e numero, e nem um padrao */
#define T_BOOL 4        /* verdadeiro ou falso: metade do campo */
static const char* const co_txt[12] = {
    "JS:  \"5\" + 3 = \"53\"", "JS:  \"5\" - 3 = 2", "PHP: \"5\" + 3 = 8", "Py:  \"5\" + 3 = TypeError",
    "Py:  \"5\" * 3 = \"555\"", "Hs:  \"5\" + 3 = erro de tipo", "JS:  \"a\" * 3 = NaN", "JS:  \"5\" == 5 = true",
    "PHP: \"5\" . 3 = \"53\"", "JS:  \"5\" === 5 = false", "Py:  5 * 3 = 15", "JS:  [] + {} = NaN?"
};
static const u8 co_tipo[12] = { 0, 1, 1, 2, 0, 2, 3, 4, 0, 4, 1, 3 };
static const u8 co_v[12] = { 53, 5, 8, 0, 55, 0, 0, 1, 53, 0, 15, 0 };
static u8 co_i, co_t, co_ang, co_n;

static void coercao(void) {
    u8 p, i;
    if (co_t) {                                 /* o ataque do texto e do NaN dura */
        --co_t;
        if (co_tipo[co_i] == T_TEXTO && !(co_t % 6)) {
            p = pick_target();
            i = co_v[co_i];
            fire1(boss_px - 6, boss_py + 10, aim_at(boss_px, boss_py + 10, p), 24, NUM((co_t / 6) & 1 ? i / 10 : i % 10), TGT(p));
            fire1(boss_px + 6, boss_py + 10, (u8)(aim_at(boss_px, boss_py + 10, p) + (co_t & 1 ? 14 : -14)), 20, NUM(i % 10), 0);
        }
        if (co_tipo[co_i] == T_NAN && !(co_t & 3))
            fire1(boss_px, boss_py + 10, (u8)rnd(), 14 + (u8)(rnd() & 7), K_XIS, 0);
        if (co_t) return;
        espera = 34;
        return;
    }
    if (--espera) return;
    if (!co_n) {                                /* a conta aparece antes de ser feita */
        do i = (u8)sorteia(12); while (i == co_i);
        co_i = i;
        ps_reset(); ps_add(co_txt[i]);
        placar(3, co_tipo[i] == T_ERRO ? 4 : co_tipo[i] == T_TEXTO ? 5 : co_tipo[i] == T_NUMERO ? 2 : 1);
        co_n = 1;
        espera = 40;
        return;
    }
    co_n = 0;
    p = pick_target();
    switch (co_tipo[co_i]) {
    case T_TEXTO: case T_NAN:
        co_t = 60;
        break;
    case T_NUMERO:
        i = co_v[co_i];
        if (i < 5) i = 5;
        if (i > 13) ring(boss_px, boss_py + 10, i, 0, 15, K_BOLA_AZUL, 0);
        else fan(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p), i, 11, 19, K_BOLA_AZUL, TGT(p));
        espera = 40;
        break;
    case T_ERRO:
        for (i = 0; i < 14; ++i)
            solta(10 + i * 18, 70 + (i & 3) * 4, (s16)(rnd() & 7) - 4, 4 + (rnd() & 15), K_BOLA_VERMELHA, F_GRAV);
        espera = 50;
        play(SFX_DANO, 1);
        break;
    default:
        faixa(co_v[co_i] ? 16 : 0, 9, 16, 18, 56, 22, 0, 0);
        espera = 84;
        break;
    }
    boss_sound();
}

/* ================================================================== a parada */
static const char* const pg_txt[6] = {
    "for i in 1..9: SIM, para", "while True: NÃO para", "x > 0: x = x - 1: SIM", "x > 0: x = x + 1: NÃO",
    "while x != 1: ...?", "goto 10: NÃO para"
};
static const u8 pg_passo[6] = { 9, 21, 13, 37, 29, 85 };
static u8 pg_i, pg_ang;
static u16 pg_t;

static void parada(void) {
    u8 i, k;
    if (phase_t > 900) {                        /* o paradoxo: SIM e NAO ate estourar */
        if (phase_t == 901) { ps_reset(); ps_add("termina(paradoxo) = ?"); placar(3, 4); pg_ang = 0; }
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
            ps_reset(); ps_add(k ? "SIM" : "NÃO");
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
        placar(3, pg_i & 1 ? 4 : 5);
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
        ps_reset(); ps_add(pg_i & 1 ? "^C  (cansou de esperar)" : "parou.");
        placar(3, 6);
    }
}

/* ================================================================== a excecao */
#define FAIXAS_EX 7
static const char* const ex_nome[4] = { "IOException", "NullPointer", "Reprovade", "Runtime" };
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
            if (i == 0) ps_add("main()"); else { ps_ch('f' + i); ps_add("()"); }
            txt(1, 13 + (i << 1), 6, ps);
            if (ex_c[i] != 255) {
                ps_reset(); ps_add("catch "); ps_add(ex_nome[ex_c[i]]);
                txt(12, 13 + (i << 1), 7, ps);
            }
        }
        ps_reset(); ps_add("throw "); ps_add(ex_nome[ex_tipo]);
        placar(3, 4);
        ex_on = 1;
        ex_i = FAIXAS_EX;
        espera = dificil ? 60 : 80;
        play(SFX_DISPARO_B, 1);
        return;
    }
    --ex_i;
    if (ex_i == ex_trata) {                    /* achou o catch: o finally responde */
        clear_row(13 + (ex_i << 1));
        txt(1, 13 + (ex_i << 1), 5, "tratada: finally { ... }");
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
    for (i = 11; i < 28; ++i) clear_row(i);
}

void luizinho_begin(void) {
}

void luizinho_phase(void) {
    quadro_limpo();
    limpa_texto();
    espera = 60;
    passo = 0;
    bl_busca = 0;
    co_t = co_n = 0;
    co_i = 255;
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
    case 1: coercao(); break;
    case 2: parada(); break;
    default:
        excecao();
        if (!(phase_t % 80)) pergunta(3, 12, 17, K_BOLA_VERMELHA);
        break;
    }
}

void luizinho_draw(void) {
    if (phase == 1 && (co_n || co_t))
        spr(boss_px + 18, boss_py - 4, TA(co_tipo[co_i] == T_ERRO ? LUT_SOMAX : LUT_SOMA, LUA_SOMA), 1);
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
