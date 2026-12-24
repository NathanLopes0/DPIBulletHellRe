//
// O cartao da prova da semana, na selecao de fases.
//

#pragma once

#include <vector>

#include "../../Curso/MapaDaGrade.h"

class Actor;
class CameraDaGrade;
class Font;
class Game;
class Scene;
class StageSelectButton;

/// A prova da semana (ProvaDaSemana.h), no canto de baixo a direita: a materia, quanto falta, o podio e o
/// lugar de quem esta jogando - e a marca em cima do botao da materia. O cartao so aparece com o cursor nela.
class CartaoDaProvaDaSemana {
public:
    CartaoDaProvaDaSemana(Scene& cena, Font* fonte, CameraDaGrade& camera, const std::vector<StageSelectButton*>& botoes);

    /// Aparece se 'materia' e a da semana.
    void Mostrar(int materia);
    void Esconder();

    /// O canto da tela que ele cobre: a grade fica acima dele.
    [[nodiscard]] static MapaDaGrade::Cartao Canto() {
        return {kX - kLargura / 2.0f, kX + kLargura / 2.0f, kY - kAltura / 2.0f};
    }

private:
    static constexpr float kX = 1046.0f;
    static constexpr float kY = 652.0f;
    static constexpr float kLargura = 272.0f;
    static constexpr float kAltura = 176.0f;
    static constexpr int kOrdem = 70;
    /// Mais perto que isto da de cima, a marca cairia em cima do nome dela.
    static constexpr float kFolgaDaMarca = 106.0f;

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    int mMateria = -1;
    std::vector<Actor*> mAtores;
};
