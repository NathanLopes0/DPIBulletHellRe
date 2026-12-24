//
// O botao que leva de uma tela das horas complementares a outra.
//

#pragma once

#include <string>

#include "../Motor/Math.h"

class DrawCartaoComponent;
class DrawTextComponent;
class Font;
class Scene;

/// Um botao com o nome da outra tela - das melhorias para a vitrine dos cosmeticos, e de volta -, em que o
/// cursor da lista tambem para, como o da troca das cartas. Quem o confirma e a lista.
class BotaoDasHoras {
public:
    BotaoDasHoras(Scene& cena, Font* fonte, const std::string& nome, Vector2 onde, Vector2 tamanho, int letra);

    void Atualizar(float deltaTime, bool noCursor, float pulso);

private:
    DrawCartaoComponent* mCaixa = nullptr;
    DrawTextComponent* mTexto = nullptr;
    float mFoco = 0.0f;
};
