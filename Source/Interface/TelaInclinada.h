//
// A tela do jogo como um objeto no espaco: tombada, girada e segurada a distancia.
//

#pragma once

#include <algorithm>

#include "../Motor/Math.h"

/// Na Fase Final da prova final do semestre o motor do jogo mexe no desenho dele (TruquesDoMotor.h): a tela tomba em
/// perspectiva, e depois ele a segura nas maos. A luta continua a mesma, no plano de sempre: so onde cada ponto dela
/// aparece muda. Aqui fica essa conta; quem desenha e o DrawTelaInclinadaComponent.
namespace TelaInclinada {

    /// Quanto maior, mais longe o olho, e menor a diferenca entre o perto e o longe (px).
    constexpr float kOlho = 1000.0f;

    struct Pose {
        float tomba = 0.0f;    ///< graus: o alto da tela vai para longe
        float gira = 0.0f;     ///< graus, no sentido do relogio, como quem vira um volante
        float escala = 1.0f;
        Vector2 pivo;          ///< o ponto da tela que nao sai do lugar ao tombar e girar
        Vector2 leva;          ///< e quanto ele anda
    };

    struct Ponto {
        Vector2 onde;
        float perto = 1.0f;    ///< a escala ali: 1 no pivo, menor longe
    };

    /// Onde aparece o ponto 'p' da tela, 'altura' px acima dela.
    inline Ponto NaTela(const Vector2 p, const Pose& pose, const float altura = 0.0f) {
        const Vector2 d = p - pose.pivo;
        const float t = Math::ToRadians(pose.tomba);
        const float y = d.y * Math::Cos(t) - altura * Math::Sin(t);
        const float fundo = -d.y * Math::Sin(t) - altura * Math::Cos(t);
        const float perto = kOlho / std::max(80.0f, kOlho + fundo);
        const float g = Math::ToRadians(pose.gira), e = pose.escala * perto;
        const Vector2 v(d.x * e, y * e);
        return Ponto{pose.pivo + pose.leva + Vector2(v.x * Math::Cos(g) - v.y * Math::Sin(g), v.x * Math::Sin(g) + v.y * Math::Cos(g)),
                     perto};
    }

    /// Para onde a gravidade de quem segura a tela puxa o que esta dentro dela, girada de 'gira' graus.
    inline Vector2 ParaBaixo(const float gira) {
        const float g = Math::ToRadians(gira);
        return Vector2(Math::Sin(g), Math::Cos(g));
    }
}
