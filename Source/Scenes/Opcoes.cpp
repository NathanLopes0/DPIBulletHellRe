//
// A tela de opcoes.
//

#include "Opcoes.h"

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "PainelDeOpcoes.h"
#include "../Actors/Actor.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    /// Por cima do fundo do corredor.
    constexpr int kOrdem = 252;
}

Opcoes::Opcoes(Game* game)
    : Scene(game, SceneType::Opcoes),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

Opcoes::~Opcoes() = default;

void Opcoes::Load() {
    CriarFundoDoCorredor(*this);
    mPainel = std::make_unique<PainelDeOpcoes>(*this, mFonte.get(), PainelDeOpcoes::Lugar::Tela, kOrdem);
}

void Opcoes::OnProcessInput(const Uint8* keyState) {
    // O ESC, de quem desenvolve, tambem volta. A volta e para a tela de onde se veio.
    const bool esc = mBordaEsc.Bateu(keyState[SDL_SCANCODE_ESCAPE] != 0);
    if (mPainel->Processar(keyState) || esc) mGame->VoltarDasOpcoes();
}
