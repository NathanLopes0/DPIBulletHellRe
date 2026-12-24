//
// Por onde a luz corre na selecao de fases: de uma materia a outra, e de uma materia ao que ela abre.
//

#pragma once

#include <vector>

#include "MapaDaGrade.h"

/// As ligacoes da grade como caminhos. Entre duas colunas ha um tronco em pe, e cada materia se liga a ele por
/// um ramo deitado; a luz anda por eles sem parar nas emendas. Puro: so contas de onde ela esta e de quanto
/// brilha; quem desenha e a LigacoesDaGrade.
namespace CaminhoDaGrade {

    using MapaDaGrade::Ponto;

    /// O ramo de uma materia: da ponta do losango ate o tronco.
    struct Ramo {
        int tronco = 0;        ///< o numero do par de colunas
        int botao = -1;
        Ponto ponta;
        float xTronco = 0.0f;

        /// Se ele sai da materia para as seguintes; senao, chega nela vindo das de tras.
        [[nodiscard]] bool Sai() const { return ponta.x < xTronco; }
    };

    /// Um pedaco reto do caminho, no sentido em que a luz anda. 'inicio' e a distancia que ela ja andou
    /// quando entra nele.
    struct Fio {
        Ponto de;
        Ponto ate;
        float inicio = 0.0f;
        /// Se ele comeca e se termina numa quina entre um ramo e o tronco: ali quem desenha emenda os dois.
        bool quinaNoComeco = false;
        bool quinaNoFim = false;

        [[nodiscard]] float Comprimento() const;
        /// O ponto a 'distancia' do comeco do caminho; fora do fio, a ponta mais perto.
        [[nodiscard]] Ponto Em(float distancia) const;
    };

    /// O caminho do botao 'anterior' ao 'novo': o ramo de um, o tronco entre as alturas (de
    /// comprimento zero, se for a mesma) e o ramo do outro. Um tronco que os dois tocam dos dois lados (a mesma
    /// coluna) e o da direita. Sem tronco comum, ou sem anterior (-1, ao abrir a tela), vazio.
    std::vector<Fio> Rota(const std::vector<Ramo>& ramos, int anterior, int novo);

    /// O que o botao abre: o ramo dele, o tronco para os dois lados e o ramo de cada um de 'destinos'. Os que nao
    /// estao no tronco dele ficam de fora.
    std::vector<Fio> Adiante(const std::vector<Ramo>& ramos, int botao, const std::vector<int>& destinos);

    /// A distancia da ponta mais longe.
    float Alcance(const std::vector<Fio>& caminho);

    // ---- O pulso: a luz que vai com o cursor ----

    /// Um risco de luz com cabeca e cauda, como um cometa. A cabeca parte devagar, corre e chega devagar; a
    /// cauda faz o mesmo kAtrasoDaCauda depois, e o risco se recolhe em quem chegou.
    struct Pulso {
        float cabeca = 0.0f;
        float cauda = 0.0f;
    };
    Pulso PulsoEm(float t, float alcance);
    /// O brilho (0 a 1) a 'distancia' do comeco: cheio na cabeca, sumindo ate a cauda.
    float Brilho(const Pulso& pulso, float distancia);
    /// Quanto a cabeca leva: mais no caminho mais comprido, entre os dois limites.
    float Ida(float alcance);
    constexpr float kIdaMinima = 0.18f;
    constexpr float kIdaMaxima = 0.30f;
    constexpr float kPixelsPorSegundo = 1300.0f;
    constexpr float kAtrasoDaCauda = 0.14f;
    /// Quanto o pulso inteiro dura.
    float Duracao(float alcance);

    // ---- O que a materia abre: uma luz calma, que cresce e fica ----

    /// O brilho (0 a 1) a 'distancia' do botao, 't' segundos depois de a luz sair dele: ela avanca em
    /// kCrescer, com a ponta macia, e depois respira de leve.
    float BrilhoAdiante(float t, float distancia, float alcance);
    constexpr float kCrescer = 0.38f;
    constexpr float kPontaMacia = 46.0f;
    /// O foco saiu: ela some neste tempo.
    constexpr float kSumir = 0.20f;
}
