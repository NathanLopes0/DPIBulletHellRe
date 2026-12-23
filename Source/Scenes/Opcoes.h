//
// A tela de opcoes.
//

#pragma once

#include <memory>

#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;
class PainelDeOpcoes;

/// A tela das configuracoes da maquina: o fundo e as linhas do PainelDeOpcoes, as mesmas que a pausa
/// da batalha abre.
class Opcoes : public Scene {
public:
    explicit Opcoes(Game* game);
    ~Opcoes() override;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

private:
    std::unique_ptr<Font> mFonte;
    std::unique_ptr<PainelDeOpcoes> mPainel;
    Borda mBordaEsc{true};
};
