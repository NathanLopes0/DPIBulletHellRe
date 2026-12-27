//
// O botao que leva de uma tela das horas complementares a outra.
//

#pragma once

#include <string>

#include "../Motor/Math.h"

class DrawCartaoComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class Font;
class Scene;

/// Um botao com o nome da outra tela - das melhorias para a vitrine dos cosmeticos, e de volta -, em que o
/// cursor da lista tambem para, como o da troca das cartas. Quem o confirma e a lista.
class BotaoDasHoras {
public:
    /// A cor com o cursor nele: o dourado das listas, ou o vermelho de quem desiste. O da prova final do semestre e
    /// gamer, com o cursor ou sem ele (QuadroGamer): o neon, a tela de tubo e o glitch.
    enum class Tom { Normal, Desistir, Gamer };

    BotaoDasHoras(Scene& cena, Font* fonte, const std::string& nome, Vector2 onde, Vector2 tamanho, int letra,
                  Tom tom = Tom::Normal);

    void Atualizar(float deltaTime, bool noCursor, float pulso);
    /// Aceso, no pisca de quem o escolheu (Interface/Confirmacao.h).
    void Piscar(bool aceso);

private:
    void DesenharONeon(bool noCursor);

    DrawCartaoComponent* mCaixa = nullptr;
    DrawTextComponent* mTexto = nullptr;
    Tom mTom = Tom::Normal;
    float mFoco = 0.0f;
    // So no gamer.
    DrawLinhasComponent* mNeon = nullptr;
    DrawLinhasComponent* mTubo = nullptr;
    DrawTextComponent* mSombras[2] = {nullptr, nullptr};
    Vector2 mOnde;
    Vector2 mTamanho;
    float mTempo = 0.0f;
};
