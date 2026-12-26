//
// A loja dos cosmeticos de um aluno: o provador e a grade.
//

#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include <SDL_stdinc.h>

#include "BotaoDasHoras.h"
#include "EnfeitesDoAluno.h"
#include "../Entrada/Borda.h"
#include "../Interface/QuadroDosCosmeticos.h"
#include "../Motor/Math.h"

class Actor;
class DrawBarraDaNotaComponent;
class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawFigurinhasComponent;
class DrawMolduraEnfeitadaComponent;
class DrawSpriteComponent;
class DrawTextComponent;
class Font;
class Game;
class Scene;

/// Em cima, o provador: a personagem do aluno andando de um lado para o outro e perguntando, com o que ele
/// usa e com o cosmetico do cursor - provar e de graca. A moldura fica nas beiradas dele, e a barra, com uma
/// nota de mentira, embaixo do aluno. Embaixo, uma coluna por lugar (Cosmeticos::kLugares),
/// que rola com o cursor, o nome e a piada do escolhido. O Botao 1 compra, e no que ele ja tem, poe ou tira. Sozinho, ela ocupa o
/// meio da tela; em dupla, cada um tem metade, com o proprio controle.
class ListaDeCosmeticos {
public:
    struct Lugar {
        float meio = 0.0f;
        float largura = 0.0f;
        bool metade = false;
    };

    ListaDeCosmeticos(Scene& cena, Font* fonte, std::size_t quem, const Lugar& lugar);

    void ProcessarInput(const Uint8* keyState);
    void Atualizar(float deltaTime);

private:
    /// Um cosmetico na grade.
    struct Celula {
        const Cosmeticos::Item* item = nullptr;
        QuadroDosCosmeticos::Cursor onde;
        DrawCartaoComponent* caixa = nullptr;
        DrawSpriteComponent* icone = nullptr;
        DrawTextComponent* texto = nullptr;
        Vector2 doIcone;   ///< do meio da celula ao meio do icone, e ao do texto (px)
        Vector2 doTexto;
        float foco = 0.0f;
    };

    void CriarOProvador();
    void CriarAGrade();
    /// A grade e a barra dela, na altura em que a rolagem esta.
    void Rolar(float deltaTime);
    [[nodiscard]] bool NoBotao() const { return mCursor.linha == QuadroDosCosmeticos::kNoBotao; }
    /// O aluno do provador com o que ele usa, e o do cursor por cima.
    void Provar();
    /// Os textos e as cores, como estao agora.
    void Escrever();
    void Confirmar();
    void AndarNoProvador(float deltaTime);
    /// A nota de mentira da barra, que sobe e desce para mostrar cada cor.
    void MoverANota(float deltaTime);
    [[nodiscard]] const Cosmeticos::Item* NoCursor() const;

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    std::size_t mQuem;
    Lugar mLugar;

    BotaoDasHoras mMelhorias;
    std::vector<Celula> mCelulas;
    float mRolagem = 0.0f;
    DrawCaixaComponent* mBarra = nullptr;
    QuadroDosCosmeticos::Cursor mCursor;
    DrawTextComponent* mSaldo = nullptr;
    DrawTextComponent* mNome = nullptr;
    DrawTextComponent* mPiada = nullptr;
    DrawTextComponent* mRecado = nullptr;
    float mTempo = 0.0f;
    /// Quanto falta do pisca do preco que as horas nao pagam (s).
    float mNegado = 0.0f;

    // ---- O provador ----
    Actor* mAluno = nullptr;
    std::unique_ptr<EnfeitesDoAluno> mEnfeites;
    /// O capelo sai quando ha um chapeu: as duas personagens, para trocar sem compor de novo.
    bool mDeCapelo = false;
    void PorACara(bool comCapelo);
    float mPasseio = 0.0f;
    float mProximaFala = 0.0f;
    /// As duvidas que ele solta: a altura de cada uma, e o x.
    std::vector<Vector2> mDuvidas;
    float mProximaDuvida = 0.0f;
    DrawFigurinhasComponent* mTiros = nullptr;
    DrawMolduraEnfeitadaComponent* mMoldura = nullptr;
    DrawBarraDaNotaComponent* mBarraDaNota = nullptr;
    float mTempoDaNota = 0.0f;
    /// Quanto o aluno ja subiu para a barra caber embaixo dele, de 0 a 1.
    float mSubiu = 0.0f;

    Borda mBordaCima{true};
    Borda mBordaBaixo{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaConfirmar{true};
};
