//
// A fase 1 do Arroyo: as Torres de Hanoi.
//

#pragma once

#include <array>
#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"
#include "Fase.h"

/// Tres pinos no campo e uma torre de discos, o maior embaixo. O professor resolve a torre como se
/// resolve em sala - T(n) = 2T(n - 1) + 1, 2^n - 1 lances -, mas e gente: de vez em quando ele se
/// distrai e faz um lance que nao estava no plano (o desvio), ou tenta por um disco maior sobre um
/// menor (o erro), que bate, estoura e volta. Depois de um desvio, o algoritmo recalcula a partir de
/// onde os discos estao: a torre nem sempre fica pronta nos 20 s, e cada luta tem a sua sequencia.
///
/// O disco e uma fileira de contas, e machuca. No ar, ele pinga; ao pousar, paga o lance com um leque
/// mirado do tamanho dele (TirosNoPouso). A torre pronta comemora, e o professor a manda para
/// outro pino.
namespace Hanoi {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateOne";
    constexpr const char* kGatilhoDaConta = "bloco";
    constexpr const char* kGatilhoDaGota = "chuva";
    constexpr const char* kGatilhoDoPouso = "leque";
    constexpr const char* kGatilhoDoTombo = "estouro";
    constexpr const char* kGatilhoDaTorre = "anel";
    constexpr const char* kGatilhoDoPino = "rotulo";

    constexpr int kPinos = 3;

    /// As tres pilhas, cada uma do disco de baixo ao de cima. O disco 1 e o menor.
    using Torres = std::array<std::vector<int>, kPinos>;

    /// Os discos 'discos'..1 empilhados no pino 'pino'.
    Torres Inicio(int discos, int pino);

    /// O pino em que o disco 'disco' esta, ou -1.
    int PinoDo(const Torres& t, int disco);

    /// Os discos todos no pino 'destino'?
    bool Pronta(const Torres& t, int discos, int destino);

    /// O disco de cima do pino 'de' cabe no pino 'para' (vazio, ou com um maior em cima)?
    bool Cabe(const Torres& t, int de, int para);

    enum class Tipo {
        Certo,    ///< o lance do algoritmo
        Desvio,   ///< um lance que vale, mas nao e o do algoritmo
        Erro,     ///< um disco maior sobre um menor: bate e volta
    };

    struct Lance {
        int disco = 0;
        int de = 0;
        int para = 0;
        Tipo tipo = Tipo::Certo;
        int destino = 0;          ///< o pino para onde a torre ia quando o lance saiu
        bool completou = false;   ///< com este lance a torre ficou pronta
    };

    /// O lance do algoritmo a partir de qualquer arrumacao valida: o maior disco fora do lugar vai para
    /// o destino, e os menores que estao no caminho vao antes para o pino que sobra. E o lance otimo.
    Lance Proximo(const Torres& t, int discos, int destino);

    /// Quantos lances o algoritmo ainda faz ate a torre ficar pronta em 'destino'.
    int Faltam(const Torres& t, int discos, int destino);

    /// 2^n - 1.
    constexpr int Minimo(int discos) { return (1 << discos) - 1; }

    /// Faz o lance. O erro nao muda nada: o disco volta para onde estava.
    void Aplicar(Torres& t, const Lance& l);

    /// O plano de uma luta: os discos comecam no pino 'origem', e cada lance tem 'chanceDeErro' de
    /// sair torto - metade desvio, metade erro -, menos os kSemErro primeiros (o conceito primeiro) e
    /// o lance logo depois de um torto. Quando a torre fica pronta, o destino seguinte e sorteado.
    struct Plano {
        int discos = 0;
        int origem = 0;
        std::vector<Lance> lances;
    };
    constexpr int kSemErro = 2;
    Plano Planejar(Variacao::Sorteio& s, int discos, float chanceDeErro, int lances);

    /// "A", "B" ou "C".
    std::string NomeDoPino(int pino);

    // ---- O tempo ----

    /// O que o Dificil muda.
    struct Degrau {
        int discos = 4;
        float chanceDeErro = 0.16f;
        float porLance = 0.50f;          ///< segundos de um lance entre pinos vizinhos
        float porPino = 0.22f;           ///< segundos a mais por pino de distancia
        float entreGotas = 0.4f;         ///< segundos entre duas gotas do disco no ar
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// Os tiros do leque do pouso: um a menos que o tamanho do disco - o menor, que e o que mais
    /// anda, pousa quieto.
    constexpr int TirosNoPouso(const int disco) { return disco - 1; }

    /// Quanto o lance 'l' dura no ar. O erro vai, bate e volta: dura kIdaEVolta vezes mais.
    constexpr float kIdaEVolta = 1.7f;
    float Duracao(const Lance& l, const Degrau& d);

    /// Onde, de 0 a 1 do lance de erro, o disco bate.
    constexpr float kBatida = 0.55f;

    /// A pausa entre dois lances, e a de quando a torre fica pronta.
    constexpr float kEntreLances = 0.10f;
    constexpr float kTorrePronta = 0.9f;

    /// Quando cada lance comeca, em segundos desde o comeco da fase.
    constexpr float kPrimeiroLance = 0.8f;
    std::vector<float> Inicios(const Plano& p, const Degrau& d);

    // ---- A geometria ----

    constexpr float kLarguraDaConta = 16.0f;
    constexpr float kAlturaDoDisco = 18.0f;

    /// Quantas contas o disco tem: 2 * disco + 1.
    constexpr int Contas(int disco) { return 2 * disco + 1; }

    /// O x do pino, com os tres espalhados na largura do campo.
    float XDoPino(int pino, float esquerda, float largura);

    /// O y do centro do disco na altura 'altura' da pilha (0 e o de baixo).
    float YNaAltura(int altura, float base);

    /// O x da conta 'j' (0 a Contas - 1) do disco centrado em 'cx'.
    float XDaConta(int j, int disco, float cx);

    /// O disco no ar, 'u' (0 a 1) do caminho de 'de' a 'para', num arco cujo alto passa em 'topo'.
    Vector2 NoArco(const Vector2& de, const Vector2& para, float topo, float u);
}
