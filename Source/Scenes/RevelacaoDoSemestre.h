//
// O Modo Semestre aparecendo na tela de dificuldade: quem poe em cena.
//

#pragma once

#include <memory>
#include <vector>

#include <SDL_stdinc.h>

#include "../Entrada/Borda.h"
#include "../Motor/Math.h"

class Actor;
class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawFaiscasComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class DrawTrilhaDoSemestreComponent;
class Font;
class Scene;

/// A revelacao do modo, uma vez por aluno (Game::SemestreParaRevelar): enquanto ela anda, a tela de
/// dificuldade nao le os botoes nem mexe na faixa. Os tempos e as posicoes sao do
/// Interface/SemestreAparece.h; as pecas da faixa sao da tela, e terminam no lugar delas.
class RevelacaoDoSemestre {
public:
    /// As pecas da faixa do semestre, ja na cena e no lugar.
    struct Faixa {
        Vector2 lugar;
        int largura = 0;
        int altura = 0;
        DrawCartaoComponent* caixa = nullptr;
        DrawTrilhaDoSemestreComponent* trilha = nullptr;
        std::vector<DrawTextComponent*> numeros;   ///< um por prova
        std::vector<DrawTextComponent*> textos;    ///< o titulo e a frase: so com a faixa aberta
        std::vector<Actor*> novidade;              ///< o selo e as faiscas: so com ela no lugar
    };

    /// 'veu': o da tela. 'veuDaFaixa': a opacidade dele (0 a 1) com a faixa em foco, como a tela a deixa.
    RevelacaoDoSemestre(Scene& cena, Font* fonte, DrawCaixaComponent* veu, float veuDaFaixa, Faixa faixa);

    /// O Botao 1 de qualquer painel, ou Enter: a faixa vai para o lugar dela.
    void Processar(const Uint8* keyState);
    void Atualizar(float deltaTime);

    /// A faixa ja vai para o lugar dela: o cursor da tela vai junto.
    [[nodiscard]] bool Indo() const { return mDesdeOBotao >= 0.0f; }
    [[nodiscard]] bool Terminou() const;

private:
    /// Uma peca da faixa e o lugar dela.
    struct Peca {
        Actor* ator = nullptr;
        Vector2 lugar;
    };

    void Seguir();
    void TocarOsSons(float antes, float agora);
    void MoverAFaixa(float t);
    void DesenharOFundo(float t);
    void DesenharAFrente(float t);

    Scene& mCena;
    DrawCaixaComponent* mVeu;
    float mVeuDaFaixa;
    Faixa mFaixa;
    Vector2 mMeio;                  ///< onde a faixa aparece: o meio da tela
    std::vector<Peca> mPecas;       ///< tudo o que anda com a faixa, menos os numeros
    std::vector<Vector2> mLugarDosNumeros;

    /// Os raios e a poeira, atras da faixa; o confete e o clarao, na frente.
    DrawLinhasComponent* mFundo = nullptr;
    DrawLinhasComponent* mFrente = nullptr;
    DrawFaiscasComponent* mOndas = nullptr;
    DrawTextComponent* mTitulo = nullptr;
    DrawTextComponent* mFrase = nullptr;
    DrawTextComponent* mAviso = nullptr;
    Vector2 mLugarDoTitulo;

    float mTempo = 0.0f;
    float mDesdeOBotao = -1.0f;
    Borda mBorda{true};
};
