//
// As opcoes, por cima da tela em que se esta.
//

#pragma once

#include <memory>

#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;
class PainelDeOpcoes;

/// As configuracoes da maquina, abertas de qualquer tela: o veu, a placa e as linhas do PainelDeOpcoes, as
/// mesmas que a pausa da batalha abre. A tela de baixo continua viva, parada, e segue de onde estava
/// (Game::AbrirOpcoes).
class Opcoes : public Scene {
public:
    explicit Opcoes(Game* game);
    ~Opcoes() override;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

    /// Quem joga pediu para voltar: o Game a fecha.
    [[nodiscard]] bool Fechou() const { return mFechou; }

private:
    std::unique_ptr<Font> mFonte;
    std::unique_ptr<PainelDeOpcoes> mPainel;
    Borda mBordaEsc{true};
    bool mFechou = false;
};
