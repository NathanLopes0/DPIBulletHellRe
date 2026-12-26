//
// A Prova Substitutiva chegando no lugar da prova reprovada, na tela do semestre.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"

class Actor;
class DrawCartaoComponent;
class DrawFaiscasComponent;
class DrawLinhasComponent;
class Scene;

/// Desenha o que Interface/SubstitutivaChega.h conta. Os dois cartoes sao da tela, no mesmo lugar: o velho sai de cena
/// quando se quebra, e o novo termina parado nele.
class ChegadaDaSubstitutiva {
public:
    // As camadas, por cima de toda a tela: o veu, o cartao velho, os cacos, o novo e o clarao.
    static constexpr int kOrdemDoVeu = 290;
    static constexpr int kOrdemDoVelho = 300;
    static constexpr int kOrdemDosCacos = 310;
    static constexpr int kOrdemDoNovo = 315;
    static constexpr int kOrdemDoClarao = 330;

    /// Um cartao da tela: a caixa, e tudo o que anda com ela.
    struct Cartao {
        DrawCartaoComponent* caixa = nullptr;
        std::vector<Actor*> atores;
    };

    ChegadaDaSubstitutiva(Scene& cena, Vector2 lugar, int largura, int altura, Cartao velho, Cartao novo);

    void Atualizar(float deltaTime);
    /// O botao: vai direto ao fim, se ja der para pular.
    void Pular();
    /// Ate o cartao novo pousar, os botoes da tela esperam; dali em diante, ela ja e do aluno.
    [[nodiscard]] bool Segura() const;
    [[nodiscard]] bool Terminou() const;

private:
    struct Peca {
        Actor* ator = nullptr;
        Vector2 lugar;
    };
    static std::vector<Peca> PecasDe(const Cartao& c);
    void TocarOsSons(float antes, float agora) const;
    void Desenhar();
    void Terminar();

    Scene& mCena;
    Vector2 mLugar;
    float mLargura;
    float mAltura;
    DrawCartaoComponent* mVelho;
    DrawCartaoComponent* mNovo;
    std::vector<Peca> mPecasDoVelho;
    std::vector<Peca> mPecasDoNovo;
    DrawLinhasComponent* mVeu;
    DrawLinhasComponent* mCacos;
    DrawFaiscasComponent* mOndas;
    DrawLinhasComponent* mClarao;
    float mTempo = 0.0f;
};
