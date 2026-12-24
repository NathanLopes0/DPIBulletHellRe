/*
 * O professor Thiago, INF 220 - Banco de Dados.
 *
 * A tabela alunos esta escrita no campo, e cada ataque e uma consulta sobre ela: o aluno le a
 * consulta e sai da faixa que ela vai buscar.
 * Fase 1 (Attacks/Banco.h): SELECT ... WHERE (as linhas), a projecao (a coluna) e o ORDER BY.
 * Fase 2 (Attacks/Dml.h): INSERT arremessa o registro, DELETE derruba a linha, UPDATE chuta o valor velho.
 * Fase 3 (Attacks/Transacao.h): BEGIN abre um selo e prepara rascunhos; no COMMIT tudo acontece.
 *   Derrubar o selo antes e o ROLLBACK.
 * Exame: o produto cartesiano, casa por casa.
 */
#pragma static-locals(on)
#pragma code-name("THIAGOCODE")
#pragma rodata-name("THIAGORO")
#pragma bss-name("THIAGOBSS")

#include "game.h"
#include "prof.h"

/* a tabela: 6 linhas de 16 px a partir da linha de tiles 13, e 4 colunas de 8 tiles */
#define NLIN 6
#define LIN_Y(l) (13 + ((l) << 1))
static u8 nota_de[NLIN], quem[NLIN], curso[NLIN], viva[NLIN];
static const char* const nomes[8] = { "Ana", "Bia", "Caio", "Davi", "Eva", "Gil", "Lia", "Rui" };
static const char* const cursos[3] = { "BCC", "LIC", "ENG" };
static u8 espera, marca, passo;

static void linha(u8 l) {
    u8 y = LIN_Y(l), i;
    clear_row(y);
    bg2n(0, y, 32, 0, BG_B, PAL_CINZA);
    if (!viva[l]) return;
    putch(3, y, 6, '1' + quem[l]);
    txt(9, y, 6, nomes[quem[l]]);
    txt(18, y, 6, cursos[curso[l]]);
    fmt_u(nota_de[l]);
    i = nota_de[l] >= 60 ? 5 : 4;
    txt(26, y, i, nbuf);
}

static void tabela(void) {
    u8 l;
    clear_row(11);
    txt(3, 11, 7, "id");
    txt(9, 11, 7, "nome");
    txt(18, 11, 7, "curso");
    txt(26, 11, 7, "nota");
    bg2n(0, 12, 32, 0, BG_H, PAL_CINZA);
    for (l = 0; l < NLIN; ++l) linha(l);
}

static void enche(void) {
    u8 l;
    for (l = 0; l < NLIN; ++l) {
        viva[l] = 1;
        quem[l] = (l + (u8)(rnd() & 1) * 2) & 7;
        nota_de[l] = 20 + (u8)sorteia(79);
        curso[l] = (u8)sorteia(3);
    }
}

/* a linha l entra no resultado: a faixa dela avisa e machuca */
static void acerta_linha(u8 l, u8 aviso) {
    faixa(0, LIN_Y(l), 32, 2, aviso, 20, 0, 0);
}

static void acerta_coluna(u8 c, u8 aviso) {
    faixa(c << 3, 13, 8, 14, aviso, 20, 0, 0);
}

/* ================================================================== as consultas */
static void consulta(void) {
    u8 l, n, v, tipo;
    if (--espera) return;
    espera = dificil ? 86 : 104;
    ps_reset();
    tipo = passo++ % 5;
    n = 0;
    if (tipo == 2) {                            /* a projecao: uma ou duas colunas */
        v = (u8)(rnd() & 3);
        ps_add("SELECT ");
        ps_add(v == 0 ? "id" : v == 1 ? "nome" : v == 2 ? "curso" : "nota");
        l = (v + 2) & 3;
        ps_add(", ");
        ps_add(l == 0 ? "id" : l == 1 ? "nome" : l == 2 ? "curso" : "nota");
        ps_add(" FROM alunos");
        acerta_coluna(v, 54);
        acerta_coluna(l, 54);
    } else if (tipo == 4) {                     /* o ORDER BY: as linhas trocam, e a primeira responde */
        ps_add("ORDER BY nota DESC LIMIT 2");
        for (l = 0; l < NLIN - 1; ++l)
            for (n = 0; n < NLIN - 1; ++n)
                if (nota_de[n] < nota_de[n + 1]) {
                    v = nota_de[n]; nota_de[n] = nota_de[n + 1]; nota_de[n + 1] = v;
                    v = quem[n]; quem[n] = quem[n + 1]; quem[n + 1] = v;
                    v = curso[n]; curso[n] = curso[n + 1]; curso[n + 1] = v;
                }
        for (l = 0; l < NLIN; ++l) linha(l);
        acerta_linha(0, 60);
        acerta_linha(1, 60);
    } else {
        do {
            v = tipo == 3 ? (u8)sorteia(3) : 30 + (u8)sorteia(6) * 10;
            for (l = n = 0; l < NLIN; ++l)
                if (tipo == 0 ? nota_de[l] >= v : tipo == 1 ? nota_de[l] < v : curso[l] == v) ++n;
            if (!n || n > 4) nota_de[(u8)sorteia(NLIN)] = 20 + (u8)sorteia(79);
            if (!n) curso[(u8)sorteia(NLIN)] = (u8)sorteia(3);
        } while (!n || n > 4);
        for (l = 0; l < NLIN; ++l) linha(l);
        ps_add("SELECT * WHERE ");
        if (tipo == 3) { ps_add("curso = '"); ps_add(cursos[v]); ps_ch('\''); }
        else { ps_add(tipo ? "nota < " : "nota >= "); ps_num(v); }
        for (l = 0; l < NLIN; ++l)
            if (tipo == 0 ? nota_de[l] >= v : tipo == 1 ? nota_de[l] < v : curso[l] == v)
                acerta_linha(l, 58);
    }
    placar(3, 1);
}

/* ================================================================== o DML */
static u8 dm_tipo, dm_l, dm_t;

static void despenca(u8 l) {
    u8 i;
    for (i = 0; i < 8; ++i) {
        solta(16 + ((s16)i << 5), ((s16)LIN_Y(l) << 3) + 8, (s16)(rnd() & 7) - 4, (rnd() & 7) - 6,
              TA((i & 1) ? THT_CACO0 : THT_CACO1, THA_CACO0), F_GRAV);
    }
}

static void dml_faz(u8 tipo, u8 l) {
    u8 i, p;
    s16 y = ((s16)LIN_Y(l) << 3) + 8;
    switch (tipo) {
    case 0:                                     /* INSERT: o registro voa de lado ate a linha dele */
        viva[l] = 1;
        quem[l] = (u8)(rnd() & 7);
        nota_de[l] = 20 + (u8)sorteia(79);
        curso[l] = (u8)sorteia(3);
        for (i = 0; i < 7; ++i)
            solta((l & 1) ? 252 : 4, y - 6 + (i % 3) * 6, (l & 1) ? -(s16)(20 + i * 3) : 20 + i * 3, 0,
                  TA(THT_CELULA, THA_CELULA), 0);
        break;
    case 1:                                     /* DELETE: a linha riscada desaba */
        despenca(l);
        viva[l] = 0;
        break;
    default:                                    /* UPDATE: o valor velho e chutado no aluno */
        p = pick_target();
        i = aim_at(216, y, p);
        fire1(216, y, i, 24, NUM(nota_de[l] / 10), F_DESTR | TGT(p));
        fire1(208, y, (u8)(i + 5), 21, NUM(nota_de[l] % 10), F_DESTR | TGT(p));
        fan(216, y, i, 5, 16, 16, TA(THT_CELULA, THA_CELULA), TGT(p));
        nota_de[l] = nota_de[l] > 26 ? nota_de[l] - 6 : 98;
        break;
    }
    linha(l);
    play(SFX_DISPARO_A, 1);
}

static void dml_texto(u8 tipo, u8 l) {
    ps_reset();
    switch (tipo) {
    case 0: ps_add("INSERT INTO alunos ..."); break;
    case 1: ps_add("DELETE ... WHERE id = "); ps_num(quem[l] + 1); break;
    default: ps_add("UPDATE nota = nota - 6 ..."); break;
    }
}

static void dml(void) {
    u8 k;
    if (dm_t) {
        if (--dm_t) return;
        dml_faz(dm_tipo, dm_l);
        if (dificil || !(passo & 1)) pergunta(3, 12, 17, TA(THT_CELULA, THA_CELULA));
        bg2n(0, LIN_Y(dm_l), 32, 0, BG_B, PAL_CINZA);
        bg2n(0, LIN_Y(dm_l) + 1, 32, 0, 0, 0);
        return;
    }
    if (--espera) return;
    espera = 22;
    ++passo;
    for (k = 0; k < 20; ++k) {
        dm_l = (u8)sorteia(NLIN);
        dm_tipo = viva[dm_l] ? 1 + (u8)(rnd() & 1) : 0;
        if (!viva[dm_l] || (rnd() & 1)) break;
    }
    dml_texto(dm_tipo, dm_l);
    placar(3, dm_tipo == 1 ? 4 : dm_tipo ? 1 : 5);
    bg2_ret(0, LIN_Y(dm_l), 32, 2, BG_PONTOS, dm_tipo == 1 ? PAL_PERIGO : PAL_AVISO);
    dm_t = 36;
}

/* ================================================================== as transacoes */
static u8 tr_on, tr_slot, tr_n, tr_t, tr_l[4], tr_tipo[4], tr_num;

static void transacao(void) {
    u8 i, j;
    if (!tr_on) {
        if (--espera) return;
        tr_on = 1;
        tr_n = 0;
        tr_t = 26;
        tr_num = (tr_num + 1) & 3;
        i = solta(boss_px, boss_py + 28, 0, 0, TA(THT_T1 + (tr_num << 1), THA_T1), F_BIG | F_DESTR | F_SOLID | F_HARMLESS);
        tr_slot = i;
        ps_reset(); ps_add("BEGIN;  T"); ps_num(tr_num + 1);
        placar(3, 7);
        return;
    }
    if (tr_slot < MAXB && (bf[tr_slot] & F_ALIVE)) {
        bx[tr_slot] = (boss_px + 26) << 4;
        by[tr_slot] = (boss_py + 20) << 4;
    }
    if (--tr_t) return;
    if (tr_n < (dificil ? 4 : 3)) {            /* mais um comando no rascunho */
        for (;;) {
            i = (u8)sorteia(NLIN);
            for (j = 0; j < tr_n; ++j) if (tr_l[j] == i) break;
            if (j == tr_n) break;
        }
        tr_l[tr_n] = i;
        tr_tipo[tr_n] = viva[i] ? 1 + (u8)(rnd() & 1) : 0;
        dml_texto(tr_tipo[tr_n], i);
        placar(3, 6);
        bg2_ret(0, LIN_Y(i), 32, 2, BG_PONTOS, PAL_AZUL);
        ++tr_n;
        tr_t = 30;
        return;
    }
    if (tr_n < 10) {
        ps_reset(); ps_add("COMMIT;");
        placar(3, 1);
        tr_n += 10;
        tr_t = 24;
        for (i = 0; i < tr_n - 10; ++i) bg2_ret(0, LIN_Y(tr_l[i]), 32, 2, BG_PONTOS, PAL_PERIGO);
        return;
    }
    for (i = 0; i < tr_n - 10; ++i) {
        bg2n(0, LIN_Y(tr_l[i]) + 1, 32, 0, 0, 0);
        dml_faz(tr_tipo[i], tr_l[i]);
    }
    if (tr_slot < MAXB) bf[tr_slot] = 0;
    tr_on = 0;
    espera = 50;
}

static void rollback(void) {
    u8 i, n = tr_n >= 10 ? tr_n - 10 : tr_n;
    for (i = 0; i < n; ++i) {
        bg2n(0, LIN_Y(tr_l[i]) + 1, 32, 0, 0, 0);
        linha(tr_l[i]);
    }
    tr_on = 0;
    espera = 60;
    add_nota(200);
    message("ROLLBACK!", 5);
    play(SFX_EXPLICOU, 3);
}

/* ================================================================== o produto cartesiano */
static u8 pc_l, pc_c, pc_modo;

static void produto(void) {
    u8 n;
    if (--espera) return;
    espera = dificil ? 9 : 12;
    faixa(pc_c << 2, 13 + (pc_l << 1), 4, 2, 40, 12, 0, 0);
    if (pc_modo & 1) {                          /* por coluna, e por linha na outra volta */
        if (++pc_l == NLIN + 1) { pc_l = 0; pc_c = (pc_c + 3) & 7; n = 1; } else n = 0;
    } else {
        if (++pc_c == 8) { pc_c = 0; pc_l = (pc_l + 3) % (NLIN + 1); n = 1; } else n = 0;
    }
    if (n) {
        ++pc_modo;
        ps_reset();
        ps_add((pc_modo & 1) ? "FROM cursos, alunos" : "FROM alunos CROSS JOIN cursos");
        placar(3, 1);
        pergunta(5, 14, 16, TA(THT_CELULA, THA_CELULA));
    }
}

/* ================================================================== as entradas */
void thiago_begin(void) {
    enche();
}

void thiago_phase(void) {
    quadro_limpo();
    espera = 60;
    passo = 0;
    dm_t = 0;
    tr_on = 0;
    pc_l = pc_c = pc_modo = 0;
    if (phase < 3) tabela();
    else for (marca = 11; marca < 27; ++marca) clear_row(marca);
}

void thiago_update(void) {
    faixas();
    passeia(110, 58);
    /* o anuncio da fase e os avisos passam por cima de duas linhas da tabela */
    if (phase < 3 && phase_t > 120 && !msg_t && !(phase_t & 63)) { linha(0); linha(1); }
    if (phase_t < 30) return;
    switch (phase) {
    case 0:
        consulta();
        if (!(phase_t % 76)) pergunta(3, 14, 16, TA(THT_CELULA, THA_CELULA));
        break;
    case 1: dml(); break;
    case 2:
        transacao();
        if (!(phase_t % 90)) pergunta(3, 14, 16, TA(THT_CELULA, THA_CELULA));
        break;
    default: produto(); break;
    }
}

void thiago_draw(void) {
}

void thiago_event(void) {
    if (evc_t == EV_DESTR && tr_on && (u8)evc_b == tr_slot) {
        evc_used = 1;
        rollback();
    }
}

void thiago_end(void) {
    u8 i;
    quadro_limpo();
    for (i = 11; i < 27; ++i) clear_row(i);
}
