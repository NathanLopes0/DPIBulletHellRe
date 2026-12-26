/*
 * O professor Ricardo, INF 250 - Organizacao de Computadores.
 *
 * Fase 1 (Attacks/Logica.h): duas palavras de 8 bits entram nas portas; o resultado cai no campo, e
 *   so o bit 1 machuca. A porta de cada palavra e sorteada.
 * Fase 2 (Attacks/Relogio.h): o clock. Os registradores so andam na borda de subida, de 1 a 8 Hz, e o
 *   professor e a ponta da onda: ela passa por ele, que sobe e desce com o nivel.
 * Fase 3 (Attacks/Pipeline.h): as instrucoes passam por IF, ID, EX, MEM e WB, e a que esta no EX
 *   ataca do jeito dela; o desvio tomado esvazia o pipeline.
 * Exame: quatro Arduinos rodando o Blink, cada um com o seu delay.
 */
#pragma static-locals(on)
#pragma code-name("RICARDOCODE")
#pragma rodata-name("RICARDORO")
#pragma bss-name("RICARDOBSS")

#include "game.h"
#include "prof.h"

static u8 espera;

/* ================================================================== as portas logicas */
static u8 pa, pb, pr, porta, pt;
static const char* const porta_nome[5] = { "AND", "OR", "XOR", "NOT A", "NAND" };
static const u8 porta_tile[5] = { RIT_AND, RIT_OR, RIT_XOR, RIT_NOT, RIT_AND };

static u8 opera(u8 a, u8 b) {
    switch (porta) {
    case 0: return a & b;
    case 1: return a | b;
    case 2: return a ^ b;
    case 3: return ~a;
    default: return ~(a & b);
    }
}

static u8 conta_bits(u8 v) {
    u8 n = 0;
    while (v) { n += v & 1; v >>= 1; }
    return n;
}

static void palavra(u8 y, u8 v, u8 pal) {
    u8 i;
    for (i = 0; i < 8; ++i) putch((i << 2) + 2, y, (v & (0x80 >> i)) ? pal : 6, (v & (0x80 >> i)) ? '1' : '0');
}

static void portas(void) {
    u8 i, k;
    if (--pt) {
        if (pt == 40) {                         /* o resultado aparece antes de cair */
            for (i = 0; i < 8; ++i)
                bg2_ret((i << 2) + 1, 13, 3, 2, BG_DENSO, (pr & (0x80 >> i)) ? PAL_PERIGO : PAL_VERDE);
        }
        if (pt == 1) {
            for (i = 0; i < 8; ++i) {
                if (!(pr & (0x80 >> i))) continue;
                for (k = 0; k < 3; ++k)
                    solta(12 + ((s16)i << 5) + (k << 3), 116 - ((k & 1) << 3), 0, dificil ? 28 : 22, TA(T_NUM1, A_NUM1), 0);
            }
            bg2_ret(0, 13, 32, 2, 0, 0);
            play(SFX_DISPARO_A, 1);
        }
        return;
    }
    pt = 78;
    porta = (u8)sorteia(5);
    do {                                        /* sempre ha por onde passar, e do que fugir */
        pa = (u8)rnd();
        pb = (u8)(rnd() >> 4);
        pr = opera(pa, pb);
        k = conta_bits(pr);
    } while (k < 3 || k > 6);
    ps_reset();
    ps_add("y = "); ps_add(porta == 3 ? "" : "a "); ps_add(porta_nome[porta]);
    if (porta != 3) ps_add(" b");
    placar(3, 1);
    palavra(10, pa, 7);
    if (porta == 3) clear_row(11); else palavra(11, pb, 7);
}

/* ================================================================== o clock */
/* A onda mora no BG2 e corre 2 pixels por quadro, pela rolagem. O nivel de agora e o da coluna em que
 * o professor esta (x = 128): quem marca a hora e a propria onda. Meio periodo tem 8, 4, 2 e 1 tiles,
 * que da 1, 2, 4 e 8 Hz. */
#define ONDA_ALTA 7                             /* a linha do nivel alto e a do baixo, em tiles */
#define ONDA_BAIXA 10
static u8 ck_nivel, ck_meio, ck_n, ck_col;
static s16 rx[MAXB], ry[MAXB];                  /* a velocidade de cada registrador na borda */
static const char* const ck_nome[4] = { "clk = 1 Hz", "clk = 2 Hz", "clk = 4 Hz", "clk = 8 Hz: overclock!" };

/* a coluna x da onda na frequencia da vez; a borda de subida, a que vale, e verde */
static void onda(u8 x) {
    u8 m = 3 - ck_n, alto = (x >> m) & 1, borda = !(x & ((1 << m) - 1));
    bg2n(x, ONDA_ALTA, 4, 1, borda ? BG_L : 0, alto ? PAL_VERDE : PAL_CINZA);
    if (borda) bg2n(x, ONDA_BAIXA, 1, 0, 0, 0);
    bg2n(x, alto ? ONDA_ALTA : ONDA_BAIXA, 1, 0, borda && alto ? BG_TL : BG_T, alto ? PAL_VERDE : PAL_CINZA);
}

static void registrador(s16 x, s16 y, u8 ang, u8 v) {
    u8 s;
    fire1(x, y, ang, v, K_BLOCO, 0);
    if (sp_ret == 0xFFFF) return;
    s = (u8)sp_ret;
    rx[s] = bvx[s];
    ry[s] = bvy[s];
    bt[s] = 1;
    if (!ck_nivel) bvx[s] = bvy[s] = 0;
}

static void clock(void) {
    u8 i, f, p;
    f = phase_t < 330 ? 0 : phase_t < 620 ? 1 : phase_t < 920 ? 2 : 3;
    if (f != ck_n && !(bg2_hofs & 127)) {       /* troca de frequencia: a onda para, e e redesenhada */
        ck_n = f;
        ck_col = 0;
        ps_reset(); ps_add(ck_nome[f]); placar(3, f == 3 ? 4 : 7);
    }
    if (ck_col < 32) {
        for (i = 0; i < 4; ++i) onda(ck_col++);
        return;
    }
    bg2_hofs = (bg2_hofs + 2) & 255;
    i = (u8)((u8)(bg2_hofs + 128) >> (6 - ck_n)) & 1;
    if (i != ck_nivel) {
        ck_nivel = i;
        for (i = 0; i < MAXB; ++i) {
            if (!(bf[i] & F_ALIVE) || !bt[i]) continue;
            bvx[i] = ck_nivel ? rx[i] : 0;
            bvy[i] = ck_nivel ? ry[i] : 0;
        }
        if (ck_nivel) {
            play(SFX_TOQUE, 1);
            ++ck_meio;
            /* na borda de subida entram os proximos bits */
            if (f < 2 || !(ck_meio & 1) || (f == 3 && !(ck_meio & 3))) {
                p = pick_target();
                if (ck_meio & 2) {
                    f = aim_at(boss_px, boss_py + 10, p);
                    for (i = 0; i < 5; ++i) registrador(boss_px, boss_py + 10, (u8)(f + (i - 2) * 12), 34);
                } else {
                    for (i = 0; i < 6; ++i) registrador(24 + i * 42 - (ck_meio & 4) * 4, 92, 64, 30);
                }
            }
        }
    }
    /* ele acompanha o nivel; quanto mais depressa a onda, menos ele alcanca */
    p = ck_nivel ? 58 : 80;
    if ((u8)boss_py < p) boss_py += 3; else if ((u8)boss_py > p + 2) boss_py -= 3;
}

/* ================================================================== o pipeline */
#define I_LW 0
#define I_SW 1
#define I_ADD 2
#define I_ADDI 3
#define I_BNE 4
#define I_J 5
#define I_NOP 6
static u8 est[5], pc_t, dreno;
static const char* const est_nome[5] = { "IF", "ID", "EX", "MEM", "WB" };
static const u8 ins_tile[7] = { RIT_LW, RIT_SW, RIT_ADD, RIT_ADDI, RIT_BNE, RIT_J, RIT_NOP };
#define EX_X 128
#define EX_Y 100

static void executa(u8 op) {
    u8 p = pick_target(), i, a = aim_at(EX_X, EX_Y, p);
    ps_reset();
    switch (op) {
    case I_LW:                                  /* busca na memoria: a coluna do aluno */
        ps_add("lw $t0, 0($voce)");
        i = (u8)(ppx(p) >> 3);
        faixa(i > 1 ? (i > 28 ? 28 : i - 1) : 0, 14, 3, 13, 40, 16, 0, 0);
        break;
    case I_SW:
        ps_add("sw $t0, 4($voce)");
        for (i = 0; i < 5; ++i) fire1(EX_X, EX_Y, a, 12 + i * 4, K_BOLA_AZUL, TGT(p));
        break;
    case I_ADD:
        ps_add("add $t2, $t0, $t1");
        fan(EX_X, EX_Y, a, 7, 10, 18, K_BOLA_VERDE, TGT(p));
        break;
    case I_ADDI:
        ps_add("addi $t2, $t2, 1");
        fan(EX_X, EX_Y, a, 4, 14, 22, K_BOLA_CIANO, TGT(p));
        break;
    case I_BNE:                                 /* desvio tomado: o que vinha atras vira bolha */
        ps_add("bne: desvio! flush");
        ring(EX_X, EX_Y, dificil ? 20 : 16, (u8)rnd(), 15, K_BOLA_VERMELHA, 0);
        est[0] = est[1] = I_NOP;
        break;
    case I_J:
        ps_add("j laco");
        ring(EX_X, EX_Y, 10, a, 20, K_BOLA_AMARELA, 0);
        break;
    default:
        ps_add("nop (bolha)");
        break;
    }
    placar(3, op == I_NOP ? 6 : op == I_BNE ? 4 : 1);
    if (op != I_NOP) boss_sound();
}

static void pipeline(void) {
    u8 i;
    if (--pc_t) return;
    pc_t = dificil ? 34 : 44;
    for (i = 4; i; --i) est[i] = est[i - 1];
    est[0] = (rnd() & 7) == 7 ? I_NOP : (u8)sorteia(6);
    /* hazard: o lw logo antes de quem usa pede uma bolha */
    if (est[1] == I_LW && est[0] == I_ADD) est[0] = I_NOP;
    executa(est[2]);
}

/* ================================================================== os Arduinos */
static const u8 uno_x[4] = { 40, 216, 40, 216 }, uno_y[4] = { 82, 82, 132, 132 };
static const u8 uno_d[4] = { 60, 84, 102, 126 };
static u8 uno_t[4], uno_on[4];

static void arduinos(void) {
    u8 i, p;
    for (i = 0; i < 4; ++i) {
        if (--uno_t[i]) continue;
        uno_t[i] = uno_d[i];
        uno_on[i] ^= 1;
        ps_reset();
        ps_add("digitalWrite(13, "); ps_add(uno_on[i] ? "HIGH);" : "LOW);");
        placar(3, uno_on[i] ? 1 : 6);
        if (uno_on[i]) {
            ring(uno_x[i], uno_y[i], dificil ? 11 : 8, (u8)(boss_t + i * 30), 13, K_BOLA_VERMELHA, 0);
            play(SFX_DISPARO_B, 1);
        } else {
            p = pick_target();
            fan(uno_x[i], uno_y[i], aim_at(uno_x[i], uno_y[i], p), 2, 8, 18, K_BOLA_AZUL, TGT(p));
        }
    }
}

/* ================================================================== as entradas */
void ricardo_begin(void) {
}

void ricardo_phase(void) {
    u8 i;
    bg2_hofs = 0;
    quadro_limpo();
    clear_row(10);
    clear_row(11);
    clear_row(13);
    memset(bt, 0, sizeof bt);
    switch (phase) {
    case 0: pt = 60; pr = 0; break;
    case 1: ck_n = 255; ck_col = 32; ck_nivel = 0; boss_px = 128; boss_py = 80; break;
    case 2:
        for (i = 0; i < 5; ++i) {
            est[i] = I_NOP;
            bg2_caixa(1 + i * 6, 11, 6, 3, i == 2 ? PAL_PERIGO : PAL_AZUL);
            txt(2 + i * 6, 10, i == 2 ? 4 : 7, est_nome[i]);
        }
        pc_t = 60;
        break;
    default:
        for (i = 0; i < 4; ++i) { uno_t[i] = 50 + i * 20; uno_on[i] = 0; }
        break;
    }
}

void ricardo_update(void) {
    faixas();
    if (phase != 1) balanca(phase == 2 ? 90 : 76, 56);
    if (phase_t < 40) return;
    switch (phase) {
    case 0:
        portas();
        if (!(phase_t % 120)) pergunta(3, 14, 16, K_BOLA_AZUL);
        break;
    case 1: clock(); break;
    case 2: pipeline(); break;
    default:
        arduinos();
        if (!(phase_t % 100)) pergunta(3, 12, 17, K_BOLA_VERDE);
        break;
    }
}

void ricardo_draw(void) {
    u8 i;
    if (phase == 0) {
        if (pt > 1) spr(boss_px + 18, boss_py - 8, TA(porta_tile[porta], RIA_AND), 1);
    } else if (phase == 2) {
        for (i = 0; i < 5; ++i) spr(24 + i * 48, 92, TA(ins_tile[est[i]], RIA_LW), 1);
    } else if (phase == 3) {
        for (i = 0; i < 4; ++i)
            spr32(uno_x[i] - 16, uno_y[i] - 16, TA(uno_on[i] ? RIT_UNO1 : RIT_UNO0, RIA_UNO0));
    }
}

void ricardo_event(void) {
}

void ricardo_end(void) {
    bg2_hofs = 0;
    quadro_limpo();
    clear_row(10);
    clear_row(11);
}
