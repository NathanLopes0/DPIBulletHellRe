//
// Os combos em campo (S12): o efeito proprio de cada um, e as alavancas que ele puxa. O lado SDL
// esta em Scenes/Battle/PoderesDoAluno/.
//

#pragma once

#include <vector>

#include "../../../Motor/Math.h"
#include "../Caderno.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A compilacao (o combo de tiro): os de tiro agem juntos, e sai a Duvida compilada ----
    namespace Compilacao {
        /// A cada 10 s os poderes de tiro agem juntos (Ritmo::Pular), e sai a Duvida compilada; a vez e
        /// o anel dela saindo.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 1.0f};
        /// A Duvida compilada e grande e lenta (px/s), e vale uma Duvida por poder de tiro do caderno -
        /// no minimo kParaCombo: sao tantas Duvidas juntas, uma em cima da outra.
        constexpr float kRapidez = 520.0f;
        /// Grande: o tamanho dela, e o do acerto, e este tanto o de uma Duvida.
        constexpr float kEscala = 2.2f;
        int Vale(const Caderno& caderno);
    }

    // ---- O cache (o combo de movimento): o ritmo mais rapido, e os lugares guardados ----
    namespace Cache {
        /// Os poderes de movimento andam o relogio 30% mais depressa fora da vez.
        constexpr float kNaEspera = 1.3f;
        /// Um lugar guardado a cada tanto (s) sem levar tiro, ate kLugares: sai o mais velho. Levar
        /// tiro invalida o cache inteiro.
        constexpr float kEntreLugares = 0.5f;
        constexpr int kLugares = 8;
        /// O cache hit: armado, o acerto nao conta - o aluno volta ao lugar guardado mais livre, a pelo
        /// menos kLonge px de onde o tiro pegou (mais perto, o mesmo tiro pegaria de novo). Arma aos
        /// kPrimeiro s de luta, e de novo kRecarga s depois de cada hit.
        constexpr float kPrimeiro = 6.0f;
        constexpr float kRecarga = 10.0f;
        constexpr float kLonge = 70.0f;
        /// O lugar mais livre: o que tem menos tiros a menos de kVizinhanca px - no empate, o mais novo.
        constexpr float kVizinhanca = 120.0f;
        /// O indice do lugar mais livre entre 'lugares' (do mais velho ao mais novo), com os tiros do
        /// professor em 'tiros'; -1 sem lugar nenhum.
        int MaisLivre(const std::vector<Vector2>& lugares, const std::vector<Vector2>& tiros);
        /// O lugar do cache hit, com o tiro pegando em 'aqui': o indice, em 'lugares', do mais livre
        /// entre os que ficam a pelo menos kLonge px dali; -1 sem nenhum.
        int Destino(const std::vector<Vector2>& lugares, Vector2 aqui, const std::vector<Vector2>& tiros);
        /// Se esta armado aos 't' s, com o ultimo hit aos 'ultimo' s (negativo: nenhum).
        bool Armado(float t, float ultimo);
        /// A barra aos 't' s: cheia armado; enchendo ate armar.
        Recarga EmT(float t, float ultimo);
    }

    // ---- A redundancia (o combo de defesa): o RAID 1 ----
    namespace Redundancia {
        /// Quando um poder de defesa e util - barra, apaga ou desfaz -, um dos outros enche esta fracao da
        /// recarga: o disco mais vazio. So um, e no maximo um a cada kEntre s de luta: com todos enchendo
        /// a cada vez, tres defesas se pagavam umas as outras, e o ciclo nao parava mais.
        constexpr float kEncher = 0.5f;
        constexpr float kEntre = 4.0f;
        /// Qual enche: o mais vazio de 'recargas', fora 'quem' (o que foi util), os que estao agindo e os
        /// ja cheios. No empate, o primeiro; -1 sem nenhum.
        int MaisVazio(const std::vector<Recarga>& recargas, int quem);
    }

    // ---- A interrupcao (o combo de campo): o professor para, e os de campo agem juntos ----
    namespace Interrupcao {
        /// A cada 12 s, o professor para por 1 s, e os poderes de campo agem juntos (Ritmo::Pular).
        constexpr Ritmo kRitmo{6.0f, 12.0f, 1.0f};
        /// A vez dos poderes de campo fica 50% mais longa.
        constexpr float kNaVez = 1.5f;
    }

    // ---- O overflow (o combo de Ponto Extra): estrelas demais para o bolso ----
    namespace Overflow {
        /// Com ele, gastar limpa a tela toda (PontoExtra::kTelaToda), como fora do semestre.
        ///
        /// Cada acerto conta por kVezes na conta da proxima estrela. O que outro poder da classe somar soma a
        /// isto, e nao multiplica.
        constexpr float kVezes = 3.0f;
        /// A que nao cabe no bolso transborda: uma onda curta, ate tantos px do aluno.
        constexpr float kAlcance = 260.0f;
    }
}
