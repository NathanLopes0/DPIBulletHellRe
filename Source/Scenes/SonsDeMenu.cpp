//
// Os sons dos menus.
//

#include "SonsDeMenu.h"

#include "../Motor/AudioSystem.h"
#include "../Motor/Game.h"

namespace {
    void Tocar(Game* jogo, const char* som) {
        if (auto* audio = jogo ? jogo->GetAudio() : nullptr) audio->PlaySound(som, false);
    }
}

void SonsDeMenu::Mudar(Game* jogo) { Tocar(jogo, "menu_mudar.wav"); }
void SonsDeMenu::Confirmar(Game* jogo) { Tocar(jogo, "menu_confirmar.wav"); }
void SonsDeMenu::Carimbar(Game* jogo) { Tocar(jogo, "carimbo.wav"); }
