/*
 * A prova final do semestre: o que vem depois das sete provas do Lucas Ferreira (ferreira.c), numa versao
 * reduzida da Fase Final do PC. Ele quebra o jogo, e quem dali em diante ataca e o motor, em quatro atos:
 *   7. o crash, sem perigo;
 *   8. processarEntrada(): as selecoes do mouse, as setas, e copias que refazem o caminho do aluno;
 *   9. atualizar(dt): blocos que descem um passo por vez, e os professores do semestre voltam;
 *  10. desenhar(): fotons, e os raios que riscam colunas e linhas;
 *  11. while (jogando): tudo junto, e a condicao do laco e um alvo: derrubou, da o break.
 *
 * Mora no banco do Julio. main.c troca as entradas do chefe por estas quando a fase chega a 7; os desenhos ja
 * estao na VRAM, na folha do Ferreira.
 */
#pragma static-locals(on)
#pragma code-name("FASEFINALCODE")
#pragma rodata-name("FASEFINALRO")
#pragma bss-name("FASEFINALBSS")

#include "game.h"
#include "prof.h"
#include "semestre.h"

extern const u16 pal_motor[15], pal_prof[][15];

#define ATO_CRASH 7
#define ATO_ENTRADA 8
#define ATO_ATUALIZA 9
#define ATO_DESENHA 10
#define ATO_LACO 11

static u16 pontos_ant;
static u8 motor_on;                             /* 1: o motor; 2: so o arame dele */

static void diz(const char* s, u8 pal) {
    ps_reset();
    ps_add(s);
    placar(3, pal);
}

/* ================================================================== as copias que refazem o caminho */
#define NRASTRO 64
static u8 ra_x[2 * NRASTRO], ra_y[2 * NRASTRO], ra_i;
static u8 co_slot[2], co_viva[2];

static void copias(u8 quantas) {
    u8 p, c, k;
    if (!(phase_t & 1)) {
        ra_i = (ra_i + 1) & (NRASTRO - 1);
        for (p = 0; p < nplayers; ++p) {
            k = (p ? NRASTRO : 0) + ra_i;
            ra_x[k] = (u8)ppx(p);
            ra_y[k] = (u8)ppy(p);
        }
    }
    if (phase_t < 140) return;                  /* o rastro ja esta cheio */
    for (c = 0; c < quantas; ++c) {
        k = (ra_i - (c && nplayers == 1 ? 62 : 44)) & (NRASTRO - 1);
        if (c && nplayers == 2) k += NRASTRO;
        p = co_slot[c];
        if (!co_viva[c] || !(bf[p] & F_ALIVE)) {
            fire1(ra_x[k], ra_y[k], 0, 0, TA(96, 0x3F), F_BIG | F_SOLID);
            if (sp_ret == 0xFFFF) { co_viva[c] = 0; continue; }
            co_slot[c] = p = (u8)sp_ret;
            co_viva[c] = 1;
        }
        bx[p] = (s16)ra_x[k] << 4;
        by[p] = (s16)ra_y[k] << 4;
        bk[p] = TA(96 + (((u8)phase_t >> 3 & 3) << 1), 0x3F);
    }
}

/* ================================================================== a entrada: o mouse e as setas */
static u8 mo_x, mo_y, mo_t, tecla;
static const char* const tecla_nome[3] = { "KEY_RIGHT", "KEY_LEFT", "KEY_DOWN" };

/* seleciona o pedaco em que o aluno esta */
static void seleciona(u8 w, u8 h) {
    u8 p = pick_target(), x = (u8)(ppx(p) >> 3), y = (u8)(ppy(p) >> 3);
    x = x > (w >> 1) ? x - (w >> 1) : 0;
    y = y > (h >> 1) ? y - (h >> 1) : 0;
    if (x + w > 32) x = 32 - w;
    if (y + h > 28) y = 28 - h;
    if (y < 9) y = 9;
    if (faixa(x, y, w, h, 58, 24, BG_VAZIO, 0) == 255) return;
    mo_x = x + w > 31 ? 248 : (x + w) << 3;
    mo_y = (y + h) << 3;
    mo_t = 82;
}

/* a parede de pixels que a seta anunciou, com um vao */
static void parede(void) {
    u8 i, vao = 1 + (u8)sorteia(6);
    s16 q;
    for (i = 0; i < 10; ++i) {
        if (i >= vao && i < vao + 3) continue;
        if (tecla == 2) { q = 14 + (s16)i * 25; solta(q, 82, 0, 21, FEK_PIXEL, 0); }
        else { q = 86 + (s16)i * 14; solta(tecla ? 252 : 4, q, tecla ? -22 : 22, 0, FEK_PIXEL, 0); }
    }
    play(SFX_DISPARO_A, 1);
}

static void anuncia(void) {
    tecla = (u8)sorteia(3);
    diz(tecla_nome[tecla], 4);
    play(SFX_TOQUE, 1);
}

static void entrada(void) {
    u8 t = (u8)(phase_t % 200);
    copias(nplayers);
    faixas();
    if (phase_t < 50) return;
    if (t == 60) seleciona(10, 7);
    if (t == 20 || t == 120) anuncia();
    if ((t == 60 && phase_t > 60) || t == 160) parede();
    if (t == 170) pergunta(3, 14, 19, FEK_GLITCH);
}

/* ================================================================== a atualizacao: os blocos em passos */
#define VAO 7
static u8 bl_vao[4], bl_y, bl_t, bl_n, visita;
static const u16 de_visita[4] = { K_BOLA_VERDE, K_BOLA_LARANJA, K_BOLA_AZUL, K_BOLA_ROXA };

static void blocos_monta(void) {
    u8 r, y, g = 12;
    for (r = 0; r < 4; ++r) {
        g += (u8)sorteia(17);                   /* o vao seguinte fica a no maximo 8 colunas */
        g = g > 10 ? g - 8 : 2;
        if (g > 23) g = 23;
        bl_vao[r] = g;
        y = r << 3;
        bg2_ret(0, y, g, 2, BG_CHEIO, PAL_AZUL);
        bg2_ret(g + VAO, y, 32 - VAO - g, 2, BG_CHEIO, PAL_AZUL);
    }
    bl_y = 0;
    bl_t = 90;
    bl_n = 0;
}

/* onde o bloco machuca, para o bot dos testes; 'ja': conta tambem o passo que vem */
static void perigo_ret(u8 i, s16 x0, u8 y, s16 x1, u8 ja) {
    fa_x[i] = (u8)(x0 >> 3);
    fa_y[i] = y >> 3;
    fa_w[i] = (u8)((x1 - x0) >> 3);
    fa_h[i] = ja ? 4 : 2;
    fa_av[i] = 0;
    fa_on[i] = 1;
}

static void blocos(void) {
    u8 r, y, k, anda_n = 0;
    s16 cima, a, b;
    if (!--bl_t) {
        ++bl_n;
        if ((bl_n & 7) == 7) {                  /* o quadro engasga: avisa, e o proximo passo vale tres */
            diz("dt = 0,048", 4);
            play(SFX_SINAL, 1);
            bl_t = 60;
        } else {
            anda_n = 1;
            if (!(bl_n & 7) && bl_n) { anda_n = 3; diz("dt = 0,016", 1); play(SFX_DANO, 1); }
            bl_y += anda_n << 4;
            bl_t = 28;
        }
    }
    bg2_vofs = 0xFFFF - bl_y;
    for (r = 0; r < 4; ++r) {
        y = (r << 6) + bl_y;
        k = r << 1;
        if (y < 48 || y > 215) { fa_on[k] = fa_on[k + 1] = 0; continue; }
        cima = y;
        if (anda_n > 1) cima -= 32;             /* passou por cima do caminho todo */
        a = (s16)bl_vao[r] << 3;
        b = a + (VAO << 3);
        if (phase_t >= 75) {                    /* no comeco, so mostra: da tempo de achar o vao */
            golpe(0, cima, a, (s16)y + 16);
            golpe(b, cima, 256, (s16)y + 16);
        }
        perigo_ret(k, 0, y, a, bl_t < 20);
        perigo_ret(k + 1, b, y, 256, bl_t < 20);
    }
}

/* um professor do semestre no lugar do motor, por dois segundos e meio */
static void visitas(void) {
    u8 t = (u8)(phase_t % 225), k;
    if (phase_t < 60) return;
    if (t == 20) {
        k = sem_prof[visita & 7];
        ++visita;
        set_cg(pal_prof[k], 161, 15);
        prof_pede = k + 1;
        play(SFX_PECA, 1);
    } else if (t == 24) {
        motor_on = 0;
        boss_hidden = 0;
        fx_add(FX_SPARK, boss_px, boss_py, TA(T_BRILHO, A_BRILHO), 16);
    } else if (t == 60 || t == 110 || t == 160) pergunta(3, 15, 19, de_visita[visita & 3]);
    else if (t == 190) {
        motor_on = 1;
        boss_hidden = 1;
        fx_add(FX_SPARK, boss_px, boss_py, TA(T_BRILHO, A_BRILHO), 16);
    }
}

/* ================================================================== o desenho: a luz e os raios */
static u8 raio_t, raio_x[3];

static void raios(u8 n) {
    u8 i, x;
    x = (u8)(ppx(pick_target()) >> 3);
    if (x > 29) x = 29;
    if (x) --x;
    for (i = 0; i < n; ++i) {
        raio_x[i] = x;
        faixa(x, 9, 3, 19, 54, 20, BG_VAZIO, 0);
        x = (x + 9 + (u8)sorteia(4)) % 29;
    }
    for (; i < 3; ++i) raio_x[i] = 255;
    raio_t = 54;
}

static void desenho(void) {
    u8 t = (u8)(phase_t % 220), k = (u8)(phase_t >> 3) & 15;
    if (k > 7) k = 15 - k;
    bright = 15 - k + (k >> 2);                           /* a tela apaga um pouco e volta, devagar */
    faixas();
    if (phase_t < 50) return;
    if (t == 60) raios(3);
    if (t == 170) {
        k = (u8)(ppy(pick_target()) >> 3) - 1;
        if (k > 25) k = 25;
        faixa(0, k, 32, 3, 54, 18, BG_VAZIO, 0);
    }
    if (t == 20 || t == 130) { ring(boss_px, boss_py + 8, 12, (u8)rnd(), 13, K_BOLA_AMARELA, 0); boss_sound(); }
}

/* ================================================================== o laco: tudo junto, ate o break */
#define VIDA_DO_LACO 96
static u8 vida, parou;

static void laco(void) {
    u8 t = (u8)(phase_t % 240);
    if (parou) return;
    copias(nplayers);
    faixas();
    t2_on = 1;
    t2x = boss_px << 4;
    t2y = (boss_py + 34) << 4;
    t2hw = 24 << 4;
    t2hh = 6 << 4;
    if (phase_t < 50) return;
    if (t == 50) seleciona(8, 6);
    if (t == 100) raios(2);
    if (t == 150 || t == 20) ring(boss_px, boss_py + 8, 11, (u8)rnd(), 14, FEK_PLASMA, 0);
    if (t == 160) anuncia();
    if (t == 200 && phase_t > 60) { parede(); diz("jogando = true", 1); }
}

/* ================================================================== o crash */
static void crash(void) {
    bg1_hofs = phase_t < 150 ? (rnd() & 7) - 4 : 0;
    if (phase_t < 150) boss_hidden = (u8)(rnd() & 16) != 0;
    if (phase_t == 20) { diz("Segmentation fault", 4); play(SFX_REPROVADO, 1); }
    if (phase_t == 90) diz("(core dumped)", 6);
    if (phase_t == 150) {
        set_cg(pal_motor, 241, 15);
        boss_hidden = 1;
        motor_on = 2;
        flash_g = 10;
        diz("reiniciando o motor...", 7);
        play(SFX_EXPLICOU, 1);
    }
    if (phase_t == 240) motor_on = 1;
}

/* ================================================================== as entradas */
void fasefinal_begin(void) {
}

void fasefinal_phase(void) {
    quadro_limpo();
    bg2_vofs = bg2_hofs = 0xFFFF;
    bg1_hofs = 0;
    bright = 15;
    t2_on = 0;
    visita = tecla = mo_t = raio_t = ra_i = 0;
    co_viva[0] = co_viva[1] = 0;
    pontos_ant = nota;
    fase_quadros = phase == ATO_CRASH ? 300 : phase == ATO_LACO ? 1200 : 900;
    motor_on = 0;                               /* o crash comeca com o professor na tela */
    if (phase != ATO_CRASH) {
        motor_on = phase == ATO_DESENHA ? 2 : 1;
        boss_hidden = 1;
        set_cg(pal_motor, 241, 15);
    }
    if (phase == ATO_ATUALIZA) { blocos_monta(); diz("dt = 0,016", 1); }
    if (phase == ATO_LACO) { vida = VIDA_DO_LACO; parou = 0; diz("jogando = true", 1); }
    play(SFX_DISPARO_B, 1);
}

void fasefinal_update(void) {
    u16 d;
    if (nota > pontos_ant) {                    /* sao mais provas: cada acerto paga a metade */
        d = nota - pontos_ant;
        if (d < 400) nota -= d >> 1;
        hud_dirty = 1;
    }
    balanca(phase == ATO_CRASH ? 1 : 44, 58);
    switch (phase) {
    case ATO_CRASH: crash(); break;
    case ATO_ENTRADA: entrada(); break;
    case ATO_ATUALIZA: blocos(); visitas(); break;
    case ATO_DESENHA: desenho(); break;
    default: laco(); break;
    }
    if (mo_t) --mo_t;
    if (raio_t) --raio_t;
    if (phase_t == fase_quadros - 1 && !phase_hit) {
        phase_hit = 1;
        if (phase != ATO_CRASH) { add_nota(330); message("prova sem um arranhão!", 1); }
    }
    pontos_ant = nota;
}

void fasefinal_draw(void) {
    u8 i, c;
    u16 ta;
    s16 x, y;
    if (phase == ATO_ATUALIZA) boss_flash = 0;  /* a paleta do lampejo e a do motor, e nao a das visitas */
    if (phase == ATO_LACO && !parou && boss_on)
        for (i = 0; i < 8; ++i) spr(boss_px - 32 + ((s16)i << 3), boss_py + 30, vida > i * 12 ? K_BLOCO : K_XIS, 0);
    if (mo_t > 24 && (mo_t & 4)) spr(mo_x - 3, mo_y - 3, FEK_CURSOR, 0);
    for (c = 0; c < 2; ++c)                     /* a cabeca das copias: o corpo e o projetil */
        if (co_viva[c] && (bf[co_slot[c]] & F_ALIVE)) {
            i = co_slot[c];
            spr((bx[i] >> 4) - 8, (by[i] >> 4) - 24, TA(64, 0x3F), 1);
        }
    if (raio_t)
        for (i = 0; i < 3; ++i)
            if (raio_x[i] != 255) pontilha(boss_px, boss_py, ((s16)raio_x[i] << 3) + 12, 76, 4, K_PONTO);
    if (!motor_on || !boss_on) return;
    x = boss_px - 32 + (boss_flash ? (s16)(boss_t & 2) - 1 : 0);
    y = boss_py - 24;
    ta = motor_on == 2 ? FEK_MOTORB : FEK_MOTOR;
    for (c = 0; c < 3; ++c, y += 16, ta += 32)
        for (i = 0; i < 4; ++i) spr(x + ((s16)i << 4), y, ta + (i << 1), 1);
    y = boss_py - 20;                           /* as chaves, dos dois lados */
    for (c = 0; c < 5; ++c, y += 8) {
        ta = c == 0 ? FEK_CHAVE_P : c == 2 ? FEK_CHAVE_M : c == 4 ? FEK_CHAVE_P | 0x8000 : FEK_CHAVE_R;
        spr(boss_px - 40, y, ta, 0);
        spr(boss_px + 32, y, ta | 0x4000, 0);
    }
}

void fasefinal_event(void) {
    if (evc_t != EV_T2HIT || phase != ATO_LACO || parou) return;
    if (!(vida & 3)) play(SFX_TOQUE, 2);
    if (--vida) return;
    parou = 1;                                  /* o break */
    t2_on = 0;
    co_viva[0] = co_viva[1] = 0;
    kill_bullets();
    faixas_zera();
    bg2_limpa();
    diz("jogando = false", 5);
    message("break;", 1);
    play(SFX_REPROVADO, 1);
    flash_g = 10;
    motor_on = 2;
    if (phase_t < 1100) phase_t = 1100;
}

void fasefinal_end(void) {
    quadro_limpo();
    bg2_vofs = bg2_hofs = 0xFFFF;
    bg1_hofs = 0;
    bright = 15;
    boss_hidden = 1;
}
