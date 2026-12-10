//
// O exame do Arroyo: o caixeiro viajante.
//

#pragma once

#include <array>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"
#include "Fase.h"

/// O problema que talvez nao tenha algoritmo rapido: visitar todas as cidades e voltar, pelo caminho
/// mais curto. As cidades se espalham pelo campo inteiro, sorteadas por luta, e o professor faz o que
/// se faz com um problema NP-dificil - uma heuristica:
///   - o vizinho mais proximo (o guloso) monta uma rota, aresta por aresta;
///   - o 2-opt a melhora: duas arestas saem, a volta do meio se inverte, e a rota descruza;
///   - quando nenhuma troca melhora, a rota e um otimo local - e um cliente se muda (uma cidade vai
///     para outro lugar), ou um cliente novo aparece, e a melhora recomeca.
/// Os caixeiros correm a rota da vez, cada um num sentido, e machucam; cada cidade em que um chega
/// atira no aluno.
namespace Caixeiro {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateFinal";
    constexpr const char* kGatilhoDaCidade = "cidade";
    constexpr const char* kGatilhoDoCaixeiro = "caixeiro";
    constexpr const char* kGatilhoDaVisita = "visita";
    constexpr const char* kGatilhoDoOtimoLocal = "rota";
    constexpr const char* kGatilhoDaTroca = "trocar";

    /// 'n' cidades sorteadas no retangulo (x, y, largura, altura), longe umas das outras.
    std::vector<Vector2> Cidades(Variacao::Sorteio& s, int n, float x, float y, float largura, float altura);

    /// Um lugar novo no retangulo, o mais longe possivel das outras cidades (menos a 'fora').
    Vector2 LugarNovo(Variacao::Sorteio& s, const std::vector<Vector2>& cidades, int fora, float x, float y,
                      float largura, float altura);

    /// O comprimento da rota fechada que visita as cidades na ordem 'rota'.
    float Comprimento(const std::vector<Vector2>& cidades, const std::vector<int>& rota);

    /// O vizinho mais proximo: de 'inicio', sempre para a cidade mais perto que falta.
    std::vector<int> VizinhoMaisProximo(const std::vector<Vector2>& cidades, int inicio);

    /// Uma troca do 2-opt: as arestas (rota[i], rota[i+1]) e (rota[j], rota[j+1]) saem, e o trecho de
    /// i+1 a j se inverte. 'ganho' e quanto a rota encurta.
    struct Troca {
        int i = 0;
        int j = 0;
        float ganho = 0.0f;
    };

    /// As trocas que encurtam a rota em mais de kGanhoMinimo pixels.
    constexpr float kGanhoMinimo = 0.5f;
    std::vector<Troca> Melhoras(const std::vector<Vector2>& cidades, const std::vector<int>& rota);

    /// Faz a troca.
    void Aplicar(std::vector<int>& rota, const Troca& t);

    /// Os segmentos (a, b) e (c, d) se cruzam? Onde, em 'onde'.
    bool Cruzam(const Vector2& a, const Vector2& b, const Vector2& c, const Vector2& d, Vector2* onde = nullptr);

    /// Onde por a cidade 'nova' na rota para ela crescer o minimo: o indice em que ela entra.
    int OndeInserir(const std::vector<Vector2>& cidades, const std::vector<int>& rota, int nova);

    /// O que o Dificil muda.
    struct Degrau {
        int cidades = 7;              ///< as do comeco; os clientes novos vem depois
        int caixeiros = 2;
        float velocidade = 250.0f;    ///< px/s dos caixeiros
        float porTroca = 0.95f;       ///< segundos entre duas trocas do 2-opt
        float porAresta = 0.28f;      ///< segundos entre duas arestas do vizinho mais proximo
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// Quando os clientes novos chegam, em segundos desde o comeco da fase.
    constexpr std::array<float, 2> kClientesNovos = {9.0f, 14.0f};
    /// Quanto a mudanca de uma cidade leva, deslizando ate o lugar novo.
    constexpr float kMudanca = 0.8f;
    /// Quando o vizinho mais proximo comeca.
    constexpr float kComeco = 0.5f;

    /// A cidade tao perto do aluno nao atira (nem na visita, nem no otimo local): ali, a ameaca ja
    /// e o caixeiro, e o tiro sairia em cima dele, sem tempo de desviar.
    constexpr float kPertoDoAluno = 110.0f;
}
