//
// A loja dos cosmeticos.
//

#pragma once

#include <memory>
#include <vector>

#include "ListaDeCosmeticos.h"
#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;

/// Onde as horas complementares compram so aparencia (Aluno/Cosmeticos.h). Abre da tela das melhorias, com o
/// Botao 3, e volta para ela do mesmo jeito; o Botao 2 leva a de dificuldade. Em dupla cada aluno tem a loja
/// dele, na metade dele (ListaDeCosmeticos).
class TelaDosCosmeticos : public Scene {
public:
    explicit TelaDosCosmeticos(Game* game);
    ~TelaDosCosmeticos() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    std::unique_ptr<Font> mFonte;
    std::vector<std::unique_ptr<ListaDeCosmeticos>> mListas;
    Borda mBordaVoltar{true};
    Borda mBordaAba{true};
    /// F8, para quem desenvolve: as horas e o que elas compraram voltam ao zero (Game::DesfazerAsMelhorias).
    Borda mBordaDesfazer{true};
};
