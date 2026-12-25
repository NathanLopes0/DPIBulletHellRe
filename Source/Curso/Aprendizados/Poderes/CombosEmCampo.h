//
// Os combos em campo (S12): o efeito proprio de cada um, e as alavancas que ele puxa. O lado SDL
// esta em Scenes/Battle/PoderesDoAluno/.
//

#pragma once

#include <vector>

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

    // ---- O off-by-one (o combo de raspao): errar por um, de proposito ----
    namespace OffByOne {
        /// A conta de cada poder de raspao comeca em 1, e nao em zero (Raspoes::Conta::ComecarDeUm).
        ///
        /// A faixa do raspao fica kMaisLarga vezes mais larga (Regras/Raspao.h), e cada raspao solta uma Duvida a
        /// mais no professor: no maximo kMaximo a cada kJanela (s).
        constexpr float kMaisLarga = 1.4f;
        constexpr int kMaximo = 5;
        constexpr float kJanela = 1.0f;
    }

    // ---- A redundancia (o combo de defesa): o RAID 1 ----
    namespace Redundancia {
        /// Quando um poder de defesa e util - barra, apaga ou desfaz -, um dos outros enche esta fracao da
        /// recarga: o disco mais vazio. So um, e no maximo um a cada kEntre s de luta: com todos enchendo
        /// a cada vez, tres defesas se pagavam umas as outras, e o ciclo nao parava mais.
        constexpr float kEncher = 0.5f;
        constexpr float kEntre = 3.0f;
        /// O primeiro acerto da prova e desfeito, e o espelho volta a ter a copia kVolta s depois de cada um.
        constexpr float kVolta = 20.0f;
        /// Qual enche: o mais vazio de 'recargas', fora 'quem' (o que foi util), os que estao agindo e os
        /// ja cheios. No empate, o primeiro; -1 sem nenhum.
        int MaisVazio(const std::vector<Recarga>& recargas, int quem);
    }

    // ---- A interrupcao (o combo de campo): o professor para, e os de campo agem juntos ----
    namespace Interrupcao {
        /// A cada 10 s, o professor para por 1,5 s, e os poderes de campo agem juntos (Ritmo::Pular).
        constexpr Ritmo kRitmo{5.0f, 10.0f, 1.5f};
        /// A vez dos poderes de campo fica 50% mais longa.
        constexpr float kNaVez = 1.5f;
    }

    // ---- O overflow (o combo de Ponto Extra): estrelas demais para o bolso ----
    namespace Overflow {
        /// Com ele, a onda do gasto vai kNoGasto px mais longe (Campo::AlargarAOnda), alem do que os poderes da
        /// classe pedem.
        constexpr float kNoGasto = 220.0f;
        /// Cada acerto conta por kVezes na conta da proxima estrela. O que outro poder da classe somar soma a
        /// isto, e nao multiplica.
        constexpr float kVezes = 2.0f;
        /// A que nao cabe no bolso transborda: uma onda curta, ate tantos px do aluno.
        constexpr float kAlcance = 260.0f;
    }

    // ---- O modo kernel (o combo de Foco): o foco sem o preco dele ----
    namespace ModoKernel {
        /// Com ele, o aluno anda no foco a kAnda da velocidade de sempre, e nao pela metade, e o que os poderes
        /// da classe contam com o foco segurado anda kRapidez vezes mais depressa.
        constexpr float kAnda = 0.8f;
        constexpr float kRapidez = 1.25f;
    }
}
