//
// A trilha da faixa do Modo Semestre: as provas em miniatura, do Normal ao Dificil, e o capelo.
//

#pragma once

#include <utility>
#include <vector>

#include "DrawComponent.h"
#include "../../Interface/SemestreAparece.h"
#include "../../Motor/Math.h"
#include "../../Regras/Dificuldade.h"

/// O miolo vivo da faixa do Modo Semestre, na tela de dificuldade: um reflexo atravessa a faixa, e as
/// provas em miniatura acendem uma a uma - cada uma maior e mais vermelha que a anterior -, ate o
/// capelo dourado de quem conclui (Interface/Destaque.h). O tamanho diz a dificuldade junto com a
/// cor. O ator fica no meio da faixa.
class DrawTrilhaDoSemestreComponent : public DrawComponent {

public:
    /// 'niveis': o nivel de cada prova, na ordem. 'largura' e 'altura': as da faixa.
    DrawTrilhaDoSemestreComponent(class Actor* owner, std::vector<Dificuldade::Nivel> niveis, int largura, int altura,
                                  int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    void SetTempo(const float t) { mTempo = t; }
    /// O foco da faixa (0 a 1): sem ele, a trilha fica mais apagada, e nao disputa com os cartoes.
    void SetFoco(const float foco) { mFoco = foco; }
    /// No dia em que o modo aparece (Interface/SemestreAparece.h): cada prova chegando, e o capelo por
    /// ultimo. Quem pousou fica aceso. Vazio, a trilha de sempre.
    void SetChegadas(std::vector<SemestreAparece::Chegada> chegadas) { mChegadas = std::move(chegadas); }

    /// Onde fica o meio da miniatura 'k' de 'quantas', a partir do meio da faixa: o numero da prova
    /// vai nela.
    static Vector2 LugarDaProva(int k, int quantas);
    /// A cor da prova 'k'; a de numero quantas e a do capelo.
    [[nodiscard]] SDL_Color CorDe(int k) const;

private:
    /// Se a prova 'k' (o capelo e a de numero quantas) aparece agora, e como.
    [[nodiscard]] SemestreAparece::Chegada ChegadaDe(int k) const;
    void DesenharReflexo(SDL_Renderer* r, int x, int y) const;
    void DesenharProvas(SDL_Renderer* r, const Vector2& meio) const;
    void DesenharCapelo(SDL_Renderer* r, const Vector2& onde, float aceso) const;

    std::vector<Dificuldade::Nivel> mNiveis;
    std::vector<SemestreAparece::Chegada> mChegadas;
    int mLargura;
    int mAltura;
    float mTempo = 0.0f;
    float mFoco = 0.0f;
};
