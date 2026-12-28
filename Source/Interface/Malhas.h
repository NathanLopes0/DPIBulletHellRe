//
// Os solidos que ficam em pe sobre a tela inclinada: caixas, torres e naves.
//

#pragma once

#include <array>
#include <vector>

#include "../Motor/Math.h"
#include "TelaInclinada.h"

/// Com a tela tombada em perspectiva (TelaInclinada.h), o que o motor do jogo poe na luta ganha altura: cubos, torres que
/// tombam, naves. Aqui fica a conta de cada solido - onde estao os cantos dele, que faces se veem e com quanta luz -, sem
/// SDL; quem os pinta e o DrawTelaInclinadaComponent.
namespace Malhas {

    /// Um ponto sobre a tela: onde, e a que altura (px).
    struct Ponto3 {
        Vector2 p;
        float h = 0.0f;
    };

    /// Um solido convexo, de ate oito cantos e seis faces. A face de tres lados repete o ultimo canto.
    struct Malha {
        std::array<Ponto3, 8> cantos{};
        int quantos = 0;
        std::array<std::array<int, 4>, 6> faces{};
        int quantasFaces = 0;
        [[nodiscard]] Ponto3 Centro() const;
    };

    /// Uma caixa de base quadrada (2 x 'meio'), de 'altura', com a base a 'chao' px da tela, girada de 'gira' graus.
    Malha Caixa(Vector2 centro, float meio, float altura, float chao = 0.0f, float gira = 0.0f);
    /// O pedaco de 'de' a 'ate' px (da base para cima) de uma torre de base quadrada, que tomba 'graus' para o lado 'rumo'
    /// em volta da aresta de baixo desse lado: 0, em pe; 90, deitada. Um cubo que rola e a mesma conta.
    Malha Tombando(Vector2 pe, float meio, float de, float ate, Vector2 rumo, float graus);
    /// Uma nave de papel, com o bico para baixo (quem joga), a 'altura' da tela, inclinada de 'inclina' graus.
    Malha Nave(Vector2 onde, float altura, float tamanho, float inclina);

    /// Uma face que se ve, ja na tela, com a luz dela (0 a 1): a de cima clara, a da frente a meia luz, os lados no escuro.
    struct Face {
        std::array<Vector2, 4> cantos{};
        float luz = 1.0f;
    };
    std::vector<Face> Visiveis(const Malha& m, const TelaInclinada::Pose& pose);
    /// Quanto ele esta longe do olho: quem esta mais longe se pinta antes.
    float Longe(const Malha& m, const TelaInclinada::Pose& pose);
    float Longe(const Ponto3& p, const TelaInclinada::Pose& pose);
    /// Se 'ponto', na tela, fica atras de alguma de 'faces'.
    bool Cobre(const std::vector<Face>& faces, Vector2 ponto);
}
