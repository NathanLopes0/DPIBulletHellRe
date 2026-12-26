//
// A fase 3 do Mauro (INF 281): a programacao inteira - o branch and bound.
//

#pragma once

#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// O campo e o problema, e o professor o divide em dois ramos: x <= 3 de um lado, x >= 4 do outro. Cada
/// ramo mostra o limite dele, z, e o pior dos dois e podado - o lado inteiro se fecha. Quem le os numeros
/// ja esta no outro. Dividido de novo, e de novo, sobra a solucao inteira, com uma bala de caramelo.
///
/// A pegadinha esta escrita no alto do campo: max z ou min z. No minimo, o pior e o maior.
namespace BranchAndBound {

    constexpr const char* kFase = "StateThree";
    constexpr const char* kGatilhoDaPoda = "poda";
    /// Os numeros quebrados que caem no que ainda esta aberto.
    constexpr const char* kGatilhoDaPena = "chuva";

    /// Um pedaco do campo, em pixels.
    struct Ret {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        [[nodiscard]] Vector2 Centro() const { return Vector2(x + w / 2.0f, y + h / 2.0f); }
        [[nodiscard]] bool Contem(const Vector2 p) const { return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h; }
        /// O ponto do pedaco mais perto de 'p', a 'folga' px da borda (no meio, se ela nao cabe).
        [[nodiscard]] Vector2 MaisPerto(Vector2 p, float folga) const;
    };

    /// Uma divisao: 'emPe' corta em x (esquerda e direita); deitada, em y (em cima e embaixo).
    struct Divisao {
        bool emPe = true;
        int corte = 0;            ///< o lado 0 e "<= corte"; o 1, ">= corte + 1"
        float fracao = 0.5f;      ///< onde a reta passa no pedaco que se divide
        int z[2] = {0, 0};        ///< o limite de cada lado
        int podado = 0;           ///< o lado que se fecha
    };

    struct Arvore {
        bool maximizar = true;
        std::vector<Divisao> divisoes;
    };

    /// O pior dos dois limites: o menor quando se maximiza, o maior quando se minimiza.
    int Pior(bool maximizar, int z0, int z1);

    /// Uma arvore com 'divisoes' divisoes, alternando em pe e deitada. Os limites nunca melhoram ao descer
    /// (um ramo e o mesmo problema com uma restricao a mais), e os dois de uma divisao nunca empatam.
    Arvore Sortear(bool maximizar, int divisoes, Variacao::Sorteio& s);

    /// O lado 'lado' de 'r' na divisao 'd'.
    Ret Lado(const Ret& r, const Divisao& d, int lado);
    /// O que sobra de 'r' depois das 'quantas' primeiras podas.
    Ret Sobra(Ret r, const Arvore& a, int quantas);

    /// O que cada lado diz: "x ≤ 3", "x ≥ 4" (em y, na deitada).
    std::string Texto(const Divisao& d, int lado);

    /// Onde nascem os X que fecham 'r': uma grade com kEntrePodas px, centrada nele.
    constexpr float kEntrePodas = 58.0f;
    std::vector<Vector2> Grade(const Ret& r);

    /// Quantas divisoes tem a arvore da vez, e se ela e de maximo: a primeira e, a segunda nao.
    int DivisoesDaVez(int vez);

    /// Quanto o caramelo da solucao fica, depois da ultima poda (s).
    constexpr float kSolucao = 1.5f;

    struct Degrau {
        float aviso = 2.5f;                ///< da divisao a poda
        float entreLeques = 2.0f;
        int tirosDoLeque = 5;
        float entrePenas = 0.6f;          ///< os numeros que caem no que sobrou
        float velocidadeDaPena = 190.0f;
        int tirosDaPoda = 10;              ///< o anel que sai do ramo que se fecha
        float velocidadeDaPoda = 130.0f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
