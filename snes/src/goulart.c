/*
 * O professor Goulart, INF 451 - Sistemas Operacionais.
 *
 * Fase 1 (Attacks/Escalonador.h): o Round Robin. Cada processo tem uma faixa do campo, e rodar e chover
 *   instrucoes nela; a do proximo da fila fica marcada. O aluno pode matar um processo a tiros.
 * Fase 2 (Attacks/Paginacao.h): o aluno e a referencia. A pagina fora da memoria e uma falta: o
 *   ponteiro do relogio escolhe a vitima, e a coluna dela desaba.
 * Fase 3 (Attacks/Disco.h): o professor e o braco do disco: FCFS, SSTF e SCAN.
 * Exame (Attacks/Virtualizacao.h): as maquinas virtuais. O kernel quica preso na caixa; so o trap sai.
 */
#pragma static-locals(on)
#pragma code-name("GOULARTCODE")
#pragma rodata-name("GOULARTRO")
#pragma bss-name("GOULARTBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo;

/* ================================================================== o escalonador */
#define NPR 5
#define FX_X(i) (1 + (i) * 6)                   /* a faixa do processo, em tiles: 6 de largura */
static const u16 cartao[NPR] = { GOK_P1, GOK_P2, GOK_P3, GOK_P4, GOK_P5 };
/* 0 = de CPU, 1 = de E/S (roda pouco e pede o disco), 2 = de tres threads (tres faixas) */
static const u8 tipo[NPR] = { 0, 1, 2, 0, 1 };
static u8 fila[NPR], fila_n, roda, quantum, pr_s[NPR], pr_v[NPR], pr_es[NPR], pr_novo[NPR];

static s16 meio(u8 i) { return ((s16)i * 48) + 32; }

static void pinta(u8 i, u8 tile, u8 pal) {
    bg2_ret(FX_X(i), 13, 6, 14, tile, pal);
}

static void poe_na_fila(u8 i) {
    if (fila_n < NPR) fila[fila_n++] = i;
}

static void tira_da_fila(u8 i) {
    u8 k, j = 0;
    for (k = 0; k < fila_n; ++k) if (fila[k] != i) fila[j++] = fila[k];
    fila_n = j;
}

static void cria(u8 i) {
    pr_s[i] = solta(((s16)i * 48) + 16, 92, 0, 0, cartao[i], F_BIG | F_DESTR);
    pr_v[i] = dificil ? 10 : 7;
    pr_es[i] = 0;
    pr_novo[i] = 0;
    poe_na_fila(i);
}

static void mostra_fila(void) {
    u8 k;
    ps_reset(); ps_add("CPU: "); if (roda == 255) ps_ch('-'); else { ps_ch('P'); ps_num(roda + 1); }
    ps_add("   fila:");
    for (k = 0; k < fila_n; ++k) { ps_ch(' '); ps_ch('P'); ps_ch('1' + fila[k]); }
    placar(3, 1);
}

static void round_robin(void) {
    u8 i = (u8)boss_t & 7;
    if (i < NPR) {                              /* um processo por quadro: a E/S, o cartao e o fork */
        if (pr_s[i] != 255 && !(bf[pr_s[i]] & F_BIG)) {       /* o Ponto Extra nao mata processo */
            pr_s[i] = solta(((s16)i * 48) + 16, 92, 0, 0, cartao[i], F_BIG | F_DESTR);
        }
        if (pr_es[i] && !--pr_es[i]) {
            poe_na_fila(i);
            if (pr_s[i] != 255) bk[pr_s[i]] = cartao[i];
            mostra_fila();
        }
        if (pr_novo[i] && !--pr_novo[i]) { cria(i); mostra_fila(); }
    }
    if (roda == 255) {                          /* a troca de contexto */
        if (--espera) return;
        if (!fila_n) { espera = 10; return; }
        roda = fila[0];
        tira_da_fila(roda);
        quantum = tipo[roda] == 1 ? 34 : dificil ? 78 : 66;
        pinta(roda, BG_DENSO, PAL_PERIGO);
        if (fila_n) {
            pinta(fila[0], BG_PONTOS, PAL_AVISO);
            vai(meio(fila[0]), 56);
        }
        mostra_fila();
        play(SFX_TOQUE, 1);
        return;
    }
    /* rodar: chovem instrucoes na faixa dele */
    --quantum;
    if (!(quantum & 3)) {
        solta(meio(roda) - 20 + (s16)sorteia(41), 100, 0, 36 + (rnd() & 7), GOK_INSTR, 0);
        if (tipo[roda] == 2 && !(quantum & 4)) {
            if (roda) solta(meio(roda - 1) - 20 + (s16)sorteia(41), 100, 0, 34, GOK_CHAMADA, 0);
            if (roda < NPR - 1) solta(meio(roda + 1) - 20 + (s16)sorteia(41), 100, 0, 34, GOK_CHAMADA, 0);
        }
        if (!(quantum & 15)) play(SFX_TOQUE, 1);
    }
    if (quantum) return;
    pinta(roda, 0, 0);
    if (tipo[roda] == 1) {                      /* pediu E/S: espera o disco */
        pr_es[roda] = 14;
        if (pr_s[roda] != 255) bk[pr_s[roda]] = GOK_PEDIDO;
        ps_reset(); ps_ch('P'); ps_num(roda + 1); ps_add(" pediu E/S"); placar(4, 2);
    } else {
        poe_na_fila(roda);
        ps_reset(); ps_add("acabou o quantum de P"); ps_num(roda + 1); placar(4, 6);
    }
    roda = 255;
    espera = dificil ? 14 : 22;
    pergunta(dificil ? 5 : 3, 13, 18, K_BOLA_BRANCA);
}

/* ================================================================== a memoria */
static const u16 pagina[8] = { GOK_PAG0, GOK_PAG1, GOK_PAG2, GOK_PAG3, GOK_PAG4, GOK_PAG5, GOK_PAG6, GOK_PAG7 };
static u8 mo_p[5], mo_r[5], mo_n, mao, ref_a[2];

static s16 mo_x(u8 i) { return 128 - ((s16)mo_n * 12) + 12 + ((s16)i * 24); }

static void referencia(u8 p) {
    u8 i, v;
    for (i = 0; i < mo_n; ++i) if (mo_p[i] == p) {
        mo_r[i] = 1;
        ps_reset(); ps_add("página "); ps_num(p); ps_add(": acerto"); placar(3, 5);
        return;
    }
    while (mo_r[mao]) {                         /* a segunda chance: quem tem R perde o R */
        mo_r[mao] = 0;
        if (++mao >= mo_n) mao = 0;
    }
    v = mo_p[mao];
    mo_p[mao] = p;
    mo_r[mao] = 1;
    if (++mao >= mo_n) mao = 0;
    ps_reset(); ps_add("página "); ps_num(p); ps_add(": falta!");
    if (v < 8) {
        ps_add("  sai a "); ps_num(v);
        faixa(v << 2, 13, 4, 14, dificil ? 30 : 40, 20, 0, 0);
    }
    placar(3, 4);
    play(SFX_PECA, 1);
}

static void molduras(u8 n) {
    u8 i, v;
    while (mo_n > n) {                          /* a memoria encolhe: as que sobram desabam */
        --mo_n;
        v = mo_p[mo_n];
        if (v < 8) faixa(v << 2, 13, 4, 14, 44, 20, 0, 0);
    }
    if (mao >= mo_n) mao = 0;
    for (i = 0; i < mo_n; ++i) mo_r[i] = 0;
    ps_reset(); ps_num(mo_n); ps_add(" molduras"); placar(4, 1);
}

static void paginacao(void) {
    u8 p, c;
    faixas();
    if (!(phase_t & 15)) {                      /* a cortina apaga a divisa da coluna: refaz uma por vez */
        c = (u8)(phase_t >> 4) & 7;
        for (p = 0; p < MAXFA; ++p) if (fa_on[p] && fa_x[p] == (u8)(c << 2)) break;
        if (c && p == MAXFA) bg2n(c << 2, 13, 14, 1, BG_L, PAL_CINZA);
    }
    if (phase_t == 480) molduras(4);
    if (phase_t == 780) molduras(3);
    p = (u8)boss_t & 1;
    if (p < nplayers) {
        c = (u8)(ppx(p) >> 5);
        if (c != ref_a[p]) {
            ref_a[p] = c;
            referencia(c);
        }
    }
    if (phase_t == 780 + 100) { ps_reset(); ps_add("thrashing!"); placar(4, 4); }
    if (--espera) return;
    /* outro processo tambem le a memoria: ninguem fica so com a dele */
    espera = dificil ? 44 : 60;
    if (++passo & 1) pergunta(dificil ? 5 : 3, 15, 18, GOK_BLOCO);
    else {
        c = (u8)sorteia(8);
        if (c != ref_a[0]) referencia(c);
        for (p = 0; p < 4; ++p) solta(((s16)c << 5) + 4 + ((s16)p << 3), 108, 0, 22, GOK_CHAMADA, 0);
    }
}

/* ================================================================== o disco */
#define MAXRQ 6
#define TRILHA 92
static s16 rq_x[MAXRQ];
static u8 rq_e[MAXRQ], rq_n, alg, sobe, alvo, chega, le;
static u16 andou;
static s16 le_x;
static const char* const alg_nome[3] = { "FCFS", "SSTF", "SCAN" };

static void mostra_alg(void) {
    ps_reset(); ps_add(alg_nome[alg]); ps_add(": o braço andou "); ps_num((s16)(andou >> 3)); placar(3, 1);
}

/* para onde o braco vai, pelo algoritmo da vez; 255 = a ponta (SCAN) ou ninguem */
static u8 escolhe(void) {
    u8 i, m = 255;
    s16 d, md = 1000;
    if (!rq_n) return 255;
    if (alg == 0) return 0;                     /* a ordem de chegada */
    for (i = 0; i < rq_n; ++i) {
        d = rq_x[i] - boss_px;
        if (alg == 2 && !sobe) d = -d;
        if (d < 0) { if (alg == 2) continue; d = -d; }
        if (d < md) { md = d; m = i; }
    }
    return m;
}

static void disco(void) {
    u8 i, n;
    s16 x;
    i = phase_t < 390 ? 0 : phase_t < 790 ? 1 : 2;
    if (i != alg) {
        alg = i;
        andou = 0;
        ps_reset(); ps_add(alg == 1 ? "o mais perto primeiro" : "o elevador: vai e volta"); placar(4, 7);
        mostra_alg();
        play(SFX_SINAL, 3);
        alvo = 255;
    }
    if (!--chega) {                             /* outro pedido cai na trilha */
        chega = dificil ? 26 : 31;
        if (rq_n < MAXRQ) {
            rq_x[rq_n] = 20 + (rnd() & 127) + (rnd() & 63) + (rnd() & 15);
            rq_e[rq_n] = 0;
            ++rq_n;
            play(SFX_TOQUE, 2);
        }
    }
    if (!(boss_t & 7)) for (i = 0; i < rq_n; ++i) if (rq_e[i] < 250) ++rq_e[i];
    if (le) {                                   /* lendo: o bloco desce na coluna do pedido */
        --le;
        if (le & 7) return;
        n = passo ? 5 : 3;
        x = le_x - (passo ? 24 : 12);
        for (i = 0; i < n; ++i) { solta(x, TRILHA + 6, 0, 34, GOK_SETOR, 0); x += 12; }
        play(SFX_DISPARO_A, 1);
        return;
    }
    if (alvo == 255 || alvo >= rq_n) alvo = escolhe();
    if (alvo == 255) {
        if (alg == 2) {                         /* sem pedido adiante: ate a ponta, e vira */
            x = sobe ? 236 : 20;
            if (boss_px == x) sobe ^= 1;
        } else return;
    } else x = rq_x[alvo];
    n = dificil ? 4 : 3;
    vai(x, 56);
    anda(n);
    andou += n;
    if (alvo == 255) { alvo = escolhe(); return; }
    if (boss_px != x) return;
    /* chegou: quem esperou demais passou fome, e o bloco dele desce largo */
    passo = rq_e[alvo] > 20;
    le_x = x;
    le = dificil ? 24 : 17;
    if (passo) { ps_reset(); ps_add("este passou fome: desce largo"); placar(4, 4); }
    --rq_n;
    for (i = alvo; i < rq_n; ++i) { rq_x[i] = rq_x[i + 1]; rq_e[i] = rq_e[i + 1]; }
    alvo = 255;
    mostra_alg();
    if (rnd() & 1) pergunta(3, 16, 17, K_BOLA_BRANCA);
}

/* ================================================================== a nuvem */
#define NVM 4
#define KVM 4
#define VM_W 9
#define VM_H 6
static const u8 ho_x[6] = { 1, 11, 21, 2, 12, 22 };
static const u8 ho_y[6] = { 12, 12, 12, 20, 20, 20 };
static u8 vm_on[NVM], vm_x[NVM], vm_y[NVM], vm_v[NVM], vm_h[NVM], vm_s[NVM * KVM], vm_k[NVM], vm_tr[NVM];
static u8 mig, mig_h, tr_s[NVM];

static u8 host_livre(void) {
    u8 h = (u8)sorteia(6), n, i;
    for (n = 0; n < 6; ++n) {
        for (i = 0; i < NVM; ++i) if (vm_on[i] && vm_h[i] == h) break;
        if (i == NVM && !(mig && h == mig_h)) return h;
        if (++h == 6) h = 0;
    }
    return 255;
}

static void sobe_vm(u8 i) {
    u8 h = host_livre();
    if (h == 255) return;
    vm_h[i] = h;
    vm_x[i] = ho_x[h];
    vm_y[i] = ho_y[h];
    vm_on[i] = 30;                              /* o aviso: a caixa aparece antes do kernel */
    vm_v[i] = dificil ? 16 : 11;
    vm_k[i] = 0;
    vm_tr[i] = 60 + (u8)(rnd() & 63);
    bg2_caixa(vm_x[i], vm_y[i], VM_W, VM_H, PAL_AVISO);
    ps_reset(); ps_add("sobe a VM "); ps_num(i + 1); ps_add(" no host "); ps_ch('A' + h); placar(3, 2);
    play(SFX_TOQUE, 2);
}

static void derruba_vm(u8 i) {
    u8 k, s;
    for (k = i << 2; k < (u8)((i << 2) + KVM); ++k) {
        s = vm_s[k];
        if (s != 255) { if (bk[s] == GOK_BLOCO) bf[s] = 0; vm_s[k] = 255; }
    }
    bg2_ret(vm_x[i], vm_y[i], VM_W, VM_H, 0, 0);
    vm_on[i] = 0;
    vm_tr[i] = 90;
}

/* os tiros do kernel da VM i quicam dentro dela */
static void quica(u8 i, s16 dx) {
    static u8 k, s, fim;
    static s16 x0, x1, y0, y1;
    x0 = (((s16)vm_x[i] << 3) + 10) << 4;
    x1 = x0 + ((VM_W * 8 - 20) << 4);
    y0 = (((s16)vm_y[i] << 3) + 10) << 4;
    y1 = y0 + ((VM_H * 8 - 20) << 4);
    fim = (i << 2) + KVM;
    for (k = i << 2; k < fim; ++k) {
        s = vm_s[k];
        if (s == 255) continue;
        /* morreu, ou o lugar ja e de outro tiro */
        if (!(bf[s] & F_ALIVE) || bk[s] != GOK_BLOCO) { vm_s[k] = 255; --vm_k[i]; continue; }
        if (dx) bx[s] += dx;
        if (bx[s] < x0) { bx[s] = x0; if (bvx[s] < 0) bvx[s] = -bvx[s]; }
        else if (bx[s] > x1) { bx[s] = x1; if (bvx[s] > 0) bvx[s] = -bvx[s]; }
        if (by[s] < y0) { by[s] = y0; if (bvy[s] < 0) bvy[s] = -bvy[s]; }
        else if (by[s] > y1) { by[s] = y1; if (bvy[s] > 0) bvy[s] = -bvy[s]; }
    }
}

/* a migracao ao vivo: a caixa anda um tile de cada vez, com tudo o que tem dentro */
static void migra(void) {
    u8 i = mig - 1, x = vm_x[i];
    s16 dx = 0;
    if (x < ho_x[mig_h]) { bg2n(x, vm_y[i], VM_H, 1, 0, 0); ++vm_x[i]; dx = 128; }
    else if (x > ho_x[mig_h]) { bg2n(x + VM_W - 1, vm_y[i], VM_H, 1, 0, 0); --vm_x[i]; dx = -128; }
    bg2_ret(vm_x[i] + 1, vm_y[i] + 1, VM_W - 2, VM_H - 2, 0, 0);
    if (!dx) {
        vm_h[i] = mig_h;
        mig = 0;
        bg2_caixa(vm_x[i], vm_y[i], VM_W, VM_H, PAL_AZUL);
        return;
    }
    bg2_caixa(vm_x[i], vm_y[i], VM_W, VM_H, PAL_CINZA);
    quica(i, dx);
}

static void nuvem(void) {
    u8 i, k, h, quer;
    s16 x, y;
    i = (u8)boss_t & 3;
    x = ((s16)vm_x[i] << 3) + VM_W * 4;
    y = ((s16)vm_y[i] << 3) + VM_H * 4;
    quer = phase_t < 420 ? 2 : phase_t < 760 ? 3 : 4;
    /* o trap desta VM: chegou ao hipervisor, que emula a instrucao no aluno */
    k = tr_s[i];
    if (k != 255) {
        if (!(bf[k] & F_HARMLESS)) tr_s[i] = 255;
        else if ((by[k] >> 4) < 72) {
            bf[k] = 0;
            tr_s[i] = 255;
            ps_reset(); ps_add("trap: o hipervisor emula"); placar(4, 4);
            pergunta(dificil ? 7 : 5, 10, 21, K_BOLA_LARANJA);
        }
    }
    if (!vm_on[i]) {
        if (vm_tr[i] > 3) vm_tr[i] -= 2;
        else if (i < quer) sobe_vm(i);
        return;
    }
    if (vm_on[i] > 1) {
        if (vm_on[i] > 5) vm_on[i] -= 4;
        else { vm_on[i] = 1; bg2_caixa(vm_x[i], vm_y[i], VM_W, VM_H, PAL_AZUL); }
        return;
    }
    quica(i, 0);
    if (!((boss_t >> 2) & 7)) {                 /* a cada 32 quadros, mais um tiro do kernel */
        if (vm_k[i] < (dificil ? KVM : 3)) {
            for (k = i << 2; vm_s[k] != 255; ++k) if (k == (i << 2) + KVM - 1) break;
            if (vm_s[k] == 255) {
                vm_s[k] = solta(x, y, (rnd() & 1) ? 13 : -13, (rnd() & 1) ? 11 : -11, GOK_BLOCO, 0);
                if (vm_s[k] != 255) ++vm_k[i];
            }
        }
    }
    if (mig != i + 1) {                         /* o tiro na caixa a derruba; na copia, nao pega */
        k = come_tiros(x - VM_W * 4, y - VM_H * 4, x + VM_W * 4, y + VM_H * 4);
        if (k) {
            play(SFX_TOQUE, 2);
            if (vm_v[i] <= k) {
                derruba_vm(i);
                add_nota(96);
                ps_reset(); ps_add("a VM "); ps_num(i + 1); ps_add(" caiu: a nuvem repõe"); placar(3, 5);
                play(SFX_PECA, 3);
                return;
            }
            vm_v[i] -= k;
        }
    }
    if (vm_tr[i] > 1) { --vm_tr[i]; return; }
    vm_tr[i] = dificil ? 26 : 36;               /* a instrucao privilegiada: so ela sai da caixa */
    if (tr_s[i] == 255) {
        fire1(x, y, aim_at(x, y, 0), 0, GOK_TRAP, F_BIG | F_HARMLESS);
        if (sp_ret != 0xFFFF) {
            tr_s[i] = (u8)sp_ret;
            bvy[sp_ret] = -24;
            bvx[sp_ret] = (boss_px - x) >> 2;
        }
    }
    if (phase_t > 420 && !mig && (vm_y[i] == 12 || vm_y[i] == 20)) {
        for (h = 0; h < 6; ++h) {               /* para um host livre na mesma fileira */
            if (ho_y[h] != vm_y[i]) continue;
            for (k = 0; k < NVM; ++k) if (vm_on[k] && vm_h[k] == h) break;
            if (k < NVM) continue;
            if ((h == 0 && vm_h[i] == 2) || (h == 2 && vm_h[i] == 0) ||
                (h == 3 && vm_h[i] == 5) || (h == 5 && vm_h[i] == 3)) continue;     /* sem atravessar outra */
            mig = i + 1;
            mig_h = h;
            ps_reset(); ps_add("migra a VM "); ps_num(i + 1); ps_add(" ao vivo"); placar(3, 7);
            return;
        }
    }
}

/* ================================================================== as entradas */
void goulart_begin(void) {
}

void goulart_phase(void) {
    u8 i;
    quadro_limpo();
    clear_row(9);
    espera = 40;
    passo = 0;
    switch (phase) {
    case 0:
        fila_n = 0;
        roda = 255;
        for (i = 0; i < NPR; ++i) cria(i);
        mostra_fila();
        break;
    case 1:
        mo_n = 5;
        mao = 0;
        for (i = 0; i < 5; ++i) { mo_p[i] = 255; mo_r[i] = 0; }
        ref_a[0] = ref_a[1] = 255;
        for (i = 1; i < 8; ++i) bg2n(i << 2, 13, 14, 1, BG_L, PAL_CINZA);
        break;
    case 2:
        rq_n = 0;
        alg = le = 0;
        sobe = 1;
        alvo = 255;
        chega = 1;
        andou = 0;
        bg2n(1, TRILHA / 8, 30, 0, BG_H, PAL_CINZA);
        ps_reset(); ps_add("na ordem de chegada"); placar(4, 7);
        mostra_alg();
        break;
    default:
        mig = 0;
        for (i = 0; i < NVM; ++i) { vm_on[i] = 0; vm_tr[i] = 4; tr_s[i] = 255; }
        for (i = 0; i < NVM * KVM; ++i) vm_s[i] = 255;
        break;
    }
}

void goulart_update(void) {
    if (phase == 0) anda(2);
    else if (phase == 1) balanca(90, 56);
    else if (phase == 3) passeia(150, 56);
    else if (phase_t < 40) { vai(128, 56); anda(2); }
    if (phase_t < 40) return;
    switch (phase) {
    case 0: round_robin(); break;
    case 1: paginacao(); break;
    case 2: disco(); break;
    default:
        nuvem();
        if (mig && !(boss_t & 7)) migra();
        if (!(phase_t % 110)) pergunta(3, 14, 18, K_BOLA_BRANCA);
        break;
    }
}

void goulart_draw(void) {
    u8 i;
    s16 x;
    switch (phase) {
    case 1:
        for (i = 0; i < mo_n; ++i) {            /* a memoria fisica: as molduras e o ponteiro */
            x = mo_x(i);
            if (mo_p[i] < 8) spr(x - 8, 88, pagina[mo_p[i]], 1); else spr(x - 4, 92, K_LINHA, 0);
            if (mo_r[i]) spr(x - 4, 80, K_BOLA_VERDE, 0);
            if (i == mao) spr(x - 4, 105, K_SETA, 0);
        }
        for (i = 0; i < 8; ++i) spr(((s16)i << 5) + 8, 208, pagina[i], 1);       /* a tabela, no chao */
        break;
    case 2:
        for (i = 0; i < rq_n; ++i)
            spr(rq_x[i] - 8, TRILHA - 8, rq_e[i] > 20 ? GOK_FOME : i == alvo ? GOK_PEDIDO1 : GOK_PEDIDO, 1);
        if (le) spr(le_x - 8, TRILHA - 8, GOK_PEDIDO1, 1);
        else if (alvo < rq_n) {
            x = rq_x[alvo];
            pontilha(boss_px, 76, x, TRILHA, 5, K_PONTO);
            pontilha(x, TRILHA + 10, x, 212, 7, K_PONTO);
        }
        break;
    }
}

void goulart_event(void) {
    u8 i, k;
    if (evc_t != EV_DESTR || phase) return;
    k = (u8)evc_b;
    for (i = 0; i < NPR; ++i) {
        if (pr_s[i] != k) continue;
        if (--pr_v[i]) {                        /* aguenta alguns tiros */
            bf[k] = F_ALIVE | F_BIG | F_DESTR;
            evc_used = 1;
            play(SFX_TOQUE, 2);
            return;
        }
        pr_s[i] = 255;
        ps_reset(); ps_add("kill -9 P"); ps_num(i + 1); placar(4, 5);
        tira_da_fila(i);
        pr_es[i] = 0;
        pr_novo[i] = 40;
        if (roda == i) { pinta(i, 0, 0); roda = 255; espera = 20; }
        else pinta(i, 0, 0);
        mostra_fila();
        return;
    }
}

void goulart_end(void) {
    quadro_limpo();
}
