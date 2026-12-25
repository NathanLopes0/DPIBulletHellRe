//
// O que falta para abrir a optativa: o painel ao lado do cartao, na selecao de fases.
//

#pragma once

#include <vector>

class Actor;
class DrawCaixaComponent;
class Font;
class Game;
class Scene;

/// O que a optativa pede, item por item, cumprido (verde) ou nao (rosa), e o premio: o orientador novo.
/// O desafio ("prestando atencao", "sentar na frente") leva embaixo do nome o que ele e.
/// So aparece com o cursor numa optativa trancada.
class PainelDaOptativa {
public:
    PainelDaOptativa(Scene& cena, Font* fonte);

    void Mostrar(int materia);
    /// Se 'materia' e uma optativa (que nao a secreta) ainda fechada para alguem em jogo.
    [[nodiscard]] static bool Trancada(const Game& game, int materia);

private:
    static constexpr float kX = 700.0f;
    static constexpr float kY = 622.0f;
    static constexpr float kLargura = 400.0f;
    static constexpr float kAltura = 242.0f;
    static constexpr int kOrdem = 70;
    static constexpr int kItens = 5;
    /// As linhas, a partir do topo do painel: a do item, e a explicacao do desafio logo abaixo dela.
    static constexpr float kPrimeiroItem = 50.0f;
    static constexpr float kEntreItens = 25.0f;
    static constexpr float kAteAExplicacao = 19.0f;
    static constexpr float kAlturaDaExplicacao = 18.0f;

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    std::vector<Actor*> mAtores;
    Actor* mTitulo = nullptr;
    std::vector<DrawCaixaComponent*> mMarcas;
    std::vector<Actor*> mItens;
    std::vector<Actor*> mExplicacoes;
    Actor* mPremio = nullptr;
};
