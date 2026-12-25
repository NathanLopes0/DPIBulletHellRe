//
// Os aprendizados do Modo Semestre, inteiros (Documentacao/requisitos-semestre.md, secao 5): o que o
// aluno leva de cada materia aprovada - um poder passivo com um conceito dela, que age sozinho e tem a
// sua cara. Cada materia tem sete - um de tiro, um de raspao, um de defesa, um de campo, um quinto de
// qualquer dessas classes (D14), um de Ponto Extra (D16) e um de Foco (D20) -, e o aluno escolhe um entre
// tres sorteados deles (D8); cada um se aprende uma vez so (D9).
//
// Nesta pasta mora o que e regra; quem joga e o AprendizadosEmCampo, na batalha, e quem mostra as
// cartas e a EscolhaDoAprendizado. Nada aqui conhece Game, Scene nem SDL. Cada parte no seu arquivo:
//   Catalogo.h   quais existem, de que materia e de que classe, e o texto de cada carta
//   Caderno.h    o que o aluno ja aprendeu, e o caderno da linha de comando (--aprendizados)
//   Cartas.h     as cartas de cada escolha
//   Combos.h     tres da mesma classe dao o combo dela (S12)
//   Estrelas.h   o Ponto Extra no semestre: quem o libera, o bolso e a conta da estrela (D16)
//   Foco.h       o modo foco no semestre: quem o libera, e o que os poderes contam com ele segurado (D20)
//   Conexoes.h   dois certos, de classes diferentes, mudam o jeito de um agir (Buildcraft)
//   Ritmo.h      os poderes que agem sozinhos de tempos em tempos, e a barra de cada um na grade
//   Raspoes.h    a conta de raspoes dos poderes da classe Raspao
//   Rumo.h       para onde o aluno anda, para os poderes que leem isso
//   Poderes/     as contas de cada poder, um arquivo por materia, e as dos combos em campo
//   Previas/     o poder em miniatura, para a carta da escolha (Previa.h)
// Quem usa uma parte inclui so ela; este arquivo junta todas, para quem usa quase tudo (os testes).
//

#pragma once

#include "Caderno.h"
#include "Cartas.h"
#include "Catalogo.h"
#include "Combos.h"
#include "Conexoes.h"
#include "Estrelas.h"
#include "Foco.h"
#include "Raspoes.h"
#include "Ritmo.h"
#include "Rumo.h"
#include "Poderes/INF213.h"
#include "Poderes/INF220.h"
#include "Poderes/INF250.h"
#include "Poderes/INF321.h"
#include "Poderes/INF331.h"
#include "Poderes/INF332.h"
#include "Poderes/INF340.h"
#include "Poderes/INF110.h"
#include "Poderes/INF310.h"
#include "Poderes/INF420.h"
#include "Poderes/INF425.h"
#include "Poderes/INF221.h"
#include "Poderes/INF451.h"
#include "Poderes/CombosEmCampo.h"
#include "Previas/Previa.h"
