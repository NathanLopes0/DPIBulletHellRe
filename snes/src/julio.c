/*
 * O professor Julio, INF 420 - Inteligencia Artificial.
 *
 * Fase 1 (Attacks/Geracao.h, Temperatura.h): o modelo gera "o mo de lo te pre diz" token a token, cada
 *   um com o leque das chances do proximo; quente, a frase ziguezagueia e alucina.
 * Fase 2 (Attacks/ReAct.h): tres agentes no ciclo pensa, age (manda a ferramenta) e observa.
 * Fase 3 (Attacks/Guardrail.h): os guardrails comem o tiro do aluno, e o modelo mira onde ele vai estar.
 * Exame: o modelo entrou em loop e so gera "e".
 */
#pragma static-locals(on)
#pragma code-name("JULIOCODE")
#pragma rodata-name("JULIORO")
#pragma bss-name("JULIOBSS")

#include "game.h"
#include "prof.h"

static const u8 tk[8] = { JUT_TK0, JUT_TK1, JUT_TK2, JUT_TK3, JUT_TK4, JUT_TK5, JUT_TK6, JUT_TK7 };
static const char* const tk_txt[7] = { "o ", "mo", "de", "lo ", "te ", "pre", "diz" };
#define TOKEN(i) TA(tk[i], JUA_TK0)
#define DADO(i) TA((i) == 0 ? JUT_DADO0 : (i) == 1 ? JUT_DADO1 : JUT_DADO2, JUA_DADO0)
static u8 espera, passo;

/* ================================================================== os tokens */
static u8 temp;                                 /* a temperatura, em decimos */

static void geracao(void) {
    u8 p, a, i, w;
    if (--espera) return;
    temp = 2 + (u8)(phase_t / 72);              /* de 0.2 a 1.8 */
    i = passo % 7;
    if (!i) {
        clear_row(3);
        ps_reset(); ps_add("temperatura = "); ps_num(temp / 10); ps_ch('.'); ps_num(temp % 10);
        placar(4, temp < 8 ? 2 : temp < 13 ? 1 : 4);
        ps_reset();
    }
    if (temp > 12 && !(rnd() & 3)) {           /* alucinou: outro token no lugar */
        i = (u8)sorteia(7);
    }
    ps_add(tk_txt[i]);
    placar(3, 0);
    ++passo;
    p = pick_target();
    a = aim_at(boss_px, boss_py + 10, p);
    w = temp >> 1;                              /* quanto o token foge do mais provavel */
    a += (u8)sorteia(w * 2 + 1) - w;
    fire1(boss_px, boss_py + 10, a, 20, TOKEN(i), F_BIG | TGT(p));
    /* as chances do proximo: fria, quase todas no meio; quente, para todo lado */
    w = 3 + temp;
    for (i = 0; i < (dificil ? 9 : 7); ++i)
        fire1(boss_px, boss_py + 10, (u8)(a + (i - 3) * w), 13 + (i == 3 ? 0 : (u8)(rnd() & 3)), DADO(i == 3 ? 2 : i & 1), 0);
    boss_sound();
    espera = passo % 7 ? 27 : 50;
}

/* ================================================================== os agentes */
static s16 ag_x[3], ag_y[3], ag_tx[3], ag_ty[3];
static u8 ag_t[3], ag_e[3];

static void agentes(void) {
    u8 i, p;
    for (i = 0; i < 3; ++i) {
        if (ag_x[i] < ag_tx[i]) ++ag_x[i]; else if (ag_x[i] > ag_tx[i]) --ag_x[i];
        if (ag_y[i] < ag_ty[i]) ++ag_y[i]; else if (ag_y[i] > ag_ty[i]) --ag_y[i];
        golpe(ag_x[i] - 7, ag_y[i] - 7, ag_x[i] + 7, ag_y[i] + 7);
        if (--ag_t[i]) continue;
        ag_e[i] = (ag_e[i] + 1) % 3;
        ps_reset();
        ps_add("agente "); ps_num(i + 1);
        p = pick_target();
        switch (ag_e[i]) {
        case 0:                                 /* pensa: escolhe outro lugar */
            ps_add(": penso...");
            ag_tx[i] = 24 + (rnd() & 127) + (rnd() & 63);
            ag_ty[i] = 92 + (rnd() & 63);
            ag_t[i] = 50;
            break;
        case 1:                                 /* age: a ferramenta */
            ps_add(": ajo(ferramenta)");
            fire1(ag_x[i], ag_y[i], aim_at(ag_x[i], ag_y[i], p), 26, TA(JUT_ENGRENAGEM, JUA_ENGRENAGEM), F_BIG | F_DESTR | TGT(p));
            fan(ag_x[i], ag_y[i], aim_at(ag_x[i], ag_y[i], p), dificil ? 5 : 4, 19, 15, DADO(1), 0);
            boss_sound();
            ag_t[i] = 34;
            break;
        default:                                /* observa: o que viu volta em anel */
            ps_add(": observo");
            ring(ag_x[i], ag_y[i], 7, (u8)rnd(), 12, DADO(0), 0);
            ag_t[i] = 40;
            break;
        }
        placar(3, ag_e[i] == 1 ? 4 : ag_e[i] ? 7 : 6);
    }
}

/* ================================================================== os guardrails */
static s16 vx_[2], vy_[2], ax_[2], ay_[2], pv_x, pv_y;
static u8 gr_t[4], pv_t, comidos;

static s16 gr_x(u8 i) { return 128 + cosm((u8)((boss_t >> 1) + (i << 6)), 84); }
static s16 gr_y(u8 i) { return 96 + (sinm((u8)((boss_t >> 1) + (i << 6)), 84) >> 3); }

static void guardrails(void) {
    u8 i, p, n;
    s16 x, y;
    /* cada um come os tiros que passam por ele; um quadro sim, um nao */
    for (i = boss_t & 1; i < 4; i += 2) {
        x = gr_x(i); y = gr_y(i);
        n = come_tiros(x - 10, y - 10, x + 10, y + 10);
        if (n) { gr_t[i] = 10; comidos += n; play(SFX_TOQUE, 2); }
        if (gr_t[i]) gr_t[i] = gr_t[i] > 2 ? gr_t[i] - 2 : 0;
    }
    if (comidos >= 12) {                        /* conteudo bloqueado: o guardrail devolve */
        comidos = 0;
        ps_reset(); ps_add("conteúdo bloqueado"); placar(4, 4);
        for (i = 0; i < 4; ++i) fan(gr_x(i), gr_y(i), 64, 3, 20, 16, DADO(2), 0);
    }
    /* o quanto cada aluno andou nos ultimos 8 quadros */
    if (!(boss_t & 7)) {
        for (p = 0; p < nplayers; ++p) {
            vx_[p] = ppx(p) - ax_[p]; vy_[p] = ppy(p) - ay_[p];
            ax_[p] = ppx(p); ay_[p] = ppy(p);
        }
    }
    if (pv_t) {
        if (--pv_t) return;
        /* o que ele previu */
        aim_x0 = boss_px; aim_y0 = boss_py + 10; aim_x1 = pv_x; aim_y1 = pv_y;
        aim_angle();
        for (i = 0; i < 4; ++i) fire1(boss_px, boss_py + 10, (u8)aim_ret, 34 - i * 4, DADO(2), 0);
        fan(boss_px, boss_py + 10, (u8)aim_ret, dificil ? 7 : 5, 16, 17, DADO(1), 0);
        boss_sound();
        espera = 30;
        return;
    }
    if (--espera) return;
    p = pick_target();
    pv_x = ppx(p) + vx_[p] * 5;                 /* 40 quadros na frente */
    pv_y = ppy(p) + vy_[p] * 5;
    if (pv_x < 8) pv_x = 8;
    if (pv_x > 248) pv_x = 248;
    if (pv_y < 60) pv_y = 60;
    if (pv_y > 212) pv_y = 212;
    pv_t = 22;
    ps_reset(); ps_add("previsto: ("); ps_num(pv_x); ps_add(", "); ps_num(pv_y); ps_ch(')');
    placar(3, 7);
}

/* ================================================================== o loop */
static u8 lp_a;

static void loop_e(void) {
    u8 i;
    if (!(phase_t & 31)) {
        ps_reset();
        for (i = 0; i < 1 + ((phase_t >> 5) & 15); ++i) ps_add("e ");
        placar(3, 1);
    }
    if (!(phase_t % (dificil ? 7 : 9))) {
        lp_a += 11;
        for (i = 0; i < 3; ++i) fire1(boss_px, boss_py + 10, (u8)(lp_a + i * 85), 15, TOKEN(7), F_BIG);
        play(SFX_TOQUE, 1);
    }
    if (!(phase_t % 90)) pergunta(5, 11, 20, DADO(2));
}

/* ================================================================== as entradas */
void julio_begin(void) {
}

void julio_phase(void) {
    u8 i;
    quadro_limpo();
    espera = 50;
    passo = 0;
    comidos = pv_t = 0;
    ps_reset();
    for (i = 0; i < 3; ++i) {
        ag_x[i] = boss_px; ag_y[i] = boss_py;
        ag_tx[i] = 48 + (s16)i * 80; ag_ty[i] = 104;
        ag_t[i] = 70 + i * 26;
        ag_e[i] = 0;
    }
}

void julio_update(void) {
    if (phase == 3) { vai(128, 72); anda(1); }
    else balanca(phase == 2 ? 60 : 80, 56);
    if (phase_t < 40) return;
    switch (phase) {
    case 0: geracao(); break;
    case 1:
        agentes();
        if (!(phase_t % 110)) pergunta(3, 12, 17, DADO(2));
        break;
    case 2: guardrails(); break;
    default: loop_e(); break;
    }
}

void julio_draw(void) {
    u8 i;
    if (phase == 1) {
        for (i = 0; i < 3; ++i) {
            spr(ag_x[i] - 8, ag_y[i] - 8, TA((boss_t & 32) ? JUT_ROBO0 : JUT_ROBO1, JUA_ROBO0), 1);
            if (ag_e[i] == 0) spr(ag_x[i] + 6, ag_y[i] - 16, K_BOLA_BRANCA, 0);
            if (ag_e[i] == 2) spr(ag_x[i] + 6, ag_y[i] - 16, K_BOLA_CIANO, 0);
        }
    } else if (phase == 2) {
        for (i = 0; i < 4; ++i) spr(gr_x(i) - 8, gr_y(i) - 8 - (gr_t[i] ? 2 : 0), TA(JUT_GUARDA, JUA_GUARDA), 1);
        if (pv_t) spr(pv_x - 4, pv_y - 4, K_XIS, 0);
    }
}

void julio_event(void) {
}

void julio_end(void) {
    quadro_limpo();
}
