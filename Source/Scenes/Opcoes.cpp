//
// As opcoes, por cima da tela em que se esta.
//

#include "Opcoes.h"

#include <SDL_scancode.h>

#include "PainelDeOpcoes.h"
#include "../Actors/Actor.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

Opcoes::Opcoes(Game* game)
    : Scene(game, SceneType::Opcoes),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

Opcoes::~Opcoes() = default;

void Opcoes::Load() {
    mPainel = std::make_unique<PainelDeOpcoes>(*this, mFonte.get(), PainelDeOpcoes::Lugar::Tela, 0);
}

void Opcoes::OnProcessInput(const Uint8* keyState) {
    // O ESC, de quem desenvolve, tambem volta.
    const bool esc = mBordaEsc.Bateu(keyState[SDL_SCANCODE_ESCAPE] != 0);
    if (mPainel->Processar(keyState) || (esc && mPainel->Voltar())) mFechou = true;
}
