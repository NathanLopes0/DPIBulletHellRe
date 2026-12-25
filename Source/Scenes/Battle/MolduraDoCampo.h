//
// A moldura do campo: o fundo quadriculado, os trilhos dos lados e o "prof" embaixo de cada corpo.
//

#pragma once

#include <vector>

#include <SDL.h>

#include "../../Interface/Hud.h"

class Actor;
class Boss;
namespace CenasDoFundo { struct Cena; }
class DrawFundoDoCampoComponent;
class DrawMolduraDoCampoComponent;
class Font;
class Player;
class Scene;

/// O fundo do campo (FundoDoCampo.h), que nao e preto liso, e a moldura em volta
/// (DrawMolduraDoCampoComponent): os trilhos que mostram onde estao os alunos e os professores.
/// Embaixo do brilho de cada corpo do professor, um "prof".
class MolduraDoCampo {
public:
    /// A area do aluno sai do desenho do primeiro de 'jogadores', o mesmo tamanho que o
    /// Player::PrenderNoCampo usa. 'desenho': o do fundo (CenasDoFundo::Da), ou nullptr.
    MolduraDoCampo(Scene& cena, const SDL_FRect& campo, int larguraDaTela, int alturaDaTela,
                   const std::vector<Player*>& jogadores, const CenasDoFundo::Cena* desenho);

    /// Um quadro: onde estao os alunos e os corpos do professor. 'fonte': a do "prof" (a do placar).
    void Atualizar(const std::vector<Player*>& jogadores, const std::vector<Boss*>& corpos, Font* fonte);

    /// O desenho da moldura, que tambem acende nos claroes (ClaroesDaMoldura).
    [[nodiscard]] DrawMolduraDoCampoComponent& Desenho() const { return *mDesenho; }
    /// O fundo, que muda com a luta (FundoDaBatalha).
    [[nodiscard]] DrawFundoDoCampoComponent& Fundo() const { return *mFundo; }
    /// Ate onde o desenho do aluno chega.
    [[nodiscard]] const Hud::Caixa& AreaDoAluno() const { return mAreaDoAluno; }
    /// A camera andou 'd' (DrawFundoDoCampoComponent::Deslocar): o caderno anda com ela.
    void DeslocarOFundo(Vector2 d);

private:
    Scene& mCena;
    DrawMolduraDoCampoComponent* mDesenho = nullptr;
    DrawFundoDoCampoComponent* mFundo = nullptr;
    Hud::Caixa mAreaDoAluno;
    std::vector<Actor*> mRotulos;

    /// A moldura e o fundo, atras de tudo - ate do quadro (60).
    static constexpr int kOrdemDaMoldura = 40;
    static constexpr int kOrdemDoFundo = 10;
};
