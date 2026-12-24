//
// O que esta escrito embaixo de cada losango da selecao de fases.
//

#pragma once

#include <string>
#include <vector>

#include "../../Motor/Math.h"

class CameraDaGrade;
class DrawTextComponent;
class Font;
class Game;
class Scene;
class StageSelectButton;

/// Embaixo da materia aberta, a maior nota dela, na cor da mencao: o andamento do curso se le sem passar o
/// cursor. Embaixo da fechada, o nome; e, com o cursor nela ou numa das que ela pede, quanto falta: "TCC  0 de 2".
class RotulosDaGrade {
public:
    /// Le a posicao dos 'botoes', ja no lugar.
    RotulosDaGrade(Scene& cena, Font* fonte, CameraDaGrade& camera, const std::vector<StageSelectButton*>& botoes);

    /// Se ha algo escrito embaixo do losango desta materia.
    [[nodiscard]] static bool Tem(Game& jogo, int materia);
    /// O foco foi para a 'materia'.
    void Focar(int materia);

private:
    /// Quanto o rotulo fica abaixo do centro do losango. Ele tem 64 de altura, entao fica logo embaixo.
    static constexpr float kAbaixo = 44.0f;
    static constexpr int kTamanho = 18;
    static constexpr int kLargura = 170;

    /// O nome de uma materia fechada: visivel, mas claramente apagado; aceso quando a materia em foco e uma das
    /// que ela pede, e branco quando o foco e ela, que e quando o aluno quer le-lo.
    static inline const Vector3 kFechada{0.56f, 0.56f, 0.68f};
    static inline const Vector3 kAFrente{0.62f, 0.86f, 1.00f};
    static inline const Vector3 kEmFoco{1.00f, 1.00f, 1.00f};

    struct Fechada {
        int materia = -1;
        std::string nome;
        std::string comQuantoFalta;   ///< igual ao nome quando nao ha o que contar
        DrawTextComponent* texto = nullptr;
    };
    std::vector<Fechada> mFechadas;
};
