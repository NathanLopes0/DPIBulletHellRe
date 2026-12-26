//
// A revelacao da materia secreta, na selecao de fases (Curso/Revelacao.h).
//

#pragma once

#include <vector>

#include <SDL_stdinc.h>

#include "../../Entrada/Borda.h"

class Actor;
class DrawLinhasComponent;
class Font;
class Game;
class Scene;
class StageSelectButton;

/// No dia em que a secreta aparece, a tela para tudo: escurece, a carga gira ate o meio, estoura, e o
/// losango dela nasce grande, com os parabens; o botao 1 o manda para o lugar dele na grade. Existe so
/// enquanto ela acontece: quem a criou a desfaz quando ela acaba.
class RevelacaoDaSecreta {
public:
    /// 'botao' e o da materia na grade: some ate o losango grande chegar no lugar dele.
    RevelacaoDaSecreta(Scene& cena, Font* fonte, int materia, StageSelectButton& botao);

    [[nodiscard]] int Materia() const { return mMateria; }
    /// O losango ja chegou no lugar dele, e o que era dela saiu da cena.
    [[nodiscard]] bool Acabou() const { return mAcabou; }
    /// Le o botao; o resto da tela nao anda.
    void Ler(const Uint8* keyState);
    void Atualizar(float deltaTime);

private:
    static constexpr int kOrdem = 400;

    void Terminar();

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    int mMateria;
    StageSelectButton& mBotao;
    float mTempo = 0.0f;
    float mDesdeOBotao = -1.0f;
    bool mAcabou = false;
    bool mSoouACarga = false;
    bool mSoouOEstouro = false;
    Actor* mLosangoGrande = nullptr;
    DrawLinhasComponent* mFundo = nullptr;    ///< o veu, a carga e as ondas
    DrawLinhasComponent* mFrente = nullptr;   ///< o halo, as faiscas e o clarao
    Actor* mTitulo = nullptr;
    class DrawRodapeComponent* mAviso = nullptr;
    std::vector<Actor*> mNomes;               ///< o nome, o professor e os parabens
    Borda mBorda{true};
};
