//
// O fundo do campo da batalha (FundoDoCampo.h), desenhado na resolucao da tela.
//

#pragma once

#include <array>
#include <SDL_rect.h>

#include "DrawComponent.h"
#include "../../Interface/FundoDoCampo.h"
#include "../../Motor/Math.h"

namespace CenasDoFundo { struct Cena; }

/// Pinta o fundo uma vez numa textura do tamanho real da tela, e de novo so quando a tela muda. Por cima
/// dele, quando a batalha pede (FundoDaBatalha), o desenho da materia, sem foco, e a cor da prova final.
class DrawFundoDoCampoComponent : public DrawComponent {
public:
    /// 'cena': a da materia (CenasDoFundo::Da), ou nullptr para o caderno de sempre.
    DrawFundoDoCampoComponent(class Actor* owner, SDL_FRect campo, const CenasDoFundo::Cena* cena, int drawOrder);
    ~DrawFundoDoCampoComponent() override;

    void Draw(SDL_Renderer* renderer) override;

    /// A camera andou 'd' pixels do jogo (a do Lucas Ferreira): a grade do caderno anda com ela, ao
    /// contrario na tela. Zero, o fundo de sempre.
    void Deslocar(Vector2 d) { mDeslocamento = d; }

    /// 'desenho': quanto o desenho da materia se ve, de 0 a 1; 'perigo': quanto o fundo esta com a cor
    /// da prova final, de 0 a 1; 'tempo': o da luta, em segundos, que move o desenho.
    void Mostrar(float desenho, float perigo, float tempo);

private:
    SDL_FRect mCampo;
    struct SDL_Texture* mTextura = nullptr;
    /// Com a camera andando: o fundo sem a grade e a grade sozinha, um periodo maior que o campo.
    struct SDL_Texture* mSemGrade = nullptr;
    struct SDL_Texture* mGrade = nullptr;
    float mEscala = 0.0f;
    Vector2 mDeslocamento = Vector2::Zero;
    void Soltar();

    FundoDoCampo::Tom mTom;
    const CenasDoFundo::Cena* mCena;
    float mDesenho = 0.0f;
    float mPerigo = 0.0f;
    float mTempo = 0.0f;
    /// O desenho sem foco: cada passo e uma textura menor ou maior que a de antes, e o SDL alisa.
    static constexpr std::array<int, 5> kReducoes{4, 8, 16, 8, 4};
    std::array<struct SDL_Texture*, kReducoes.size()> mSemFoco{};
    void DesenharCaderno(SDL_Renderer* renderer);
    /// Falso se o SDL nao desenha em textura: fica o caderno.
    bool PrepararSemFoco(SDL_Renderer* renderer);
    /// A cena e repintada umas 30 vezes por segundo: e a parte cara do fundo num PC sem aceleracao de video.
    static constexpr float kEntrePinturas = 0.031f;
    static constexpr float kNunca = -1.0f;
    float mPintadaEm = kNunca;   ///< O mTempo da ultima pintura.
    void PintarACena(SDL_Renderer* renderer);
    void DesenharCena(SDL_Renderer* renderer);
    void DesenharPerigo(SDL_Renderer* renderer) const;
};
