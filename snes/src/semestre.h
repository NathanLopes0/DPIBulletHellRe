/* O Modo Semestre: o que main.c e semestre.c dividem. */
#ifndef SEMESTRE_H
#define SEMESTRE_H

/* os aprendizados, na ordem da tabela de semestre.c; sem_cartas tem um bit para cada */
#define C_PONTO 0
#define C_THREADS 1
#define C_AGENTE 2
#define C_ROLLBACK 3
#define C_TESTE 4
#define C_COLETA 5
#define C_INTERRUPCAO 6
#define C_VELOZ 7
#define C_GULOSO 8
#define C_REGRESSAO 9
#define C_TRY 10
#define C_DROPOUT 11
#define NCARTAS 12
#define TEM(c) (sem_cartas & ((u16)1 << (c)))
extern u16 sem_cartas;

/* sem_on: 1 durante o semestre. sem_etapa: a prova da vez, de 0 a 7 */
extern u8 sem_on, sem_etapa, sem_agravante;

#define SEM_ABRE 0
#define SEM_CARTA 1
#define SEM_FIM 2
#define SEM_FINAL 3
extern u8 sem_tela, sem_fim;                    /* a tela, e como ela acabou: 1 segue, 2 volta */

/* a prova final (INF 216, para quem ja passou nela): 1 durante ela; e os boss_id das oito provas */
extern u8 sem_final, sem_prof[8];
extern u8 prof_pede;                            /* 1 + o professor cujos quadros draw_boss passa a mostrar */
#define SV_FINAL 223                            /* na gravacao: um bit para solo e outro para dupla */
#endif
