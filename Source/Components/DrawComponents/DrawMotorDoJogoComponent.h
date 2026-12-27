//
// O cenario da Fase Final da prova final do semestre: o campo vira o editor do motor do jogo.
//

#pragma once

#include <SDL.h>

#include "DrawComponent.h"
#include "../../Attacks/MotorDoJogo.h"

/// Cobre o caderno (FundoDoCampo.h) com a cena do motor: o chao em perspectiva, que corre para quem joga, os solidos so
/// na malha, os eixos do editor, e a cor de cada ato. Fica escuro e sem contraste onde se joga: so enfeite, nada aqui
/// muda um tiro. Quem diz o que mostrar, a cada quadro, e o Ferreira (FerreiraMotor.cpp).
class DrawMotorDoJogoComponent : public DrawComponent {
public:
    DrawMotorDoJogoComponent(class Actor* owner, SDL_FRect campo, int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    /// 'montado': quanto da cena ja apareceu, de baixo para cima (0 a 1; 0 nao desenha nada). 'ato': o de agora, que da
    /// a cor. 'tempo': o da luta, em segundos. 'batida': de 0 a 1, o clarao do passo do laco, que se apaga. 'corre': o
    /// quanto o chao corre, 1 no ritmo de sempre. 'dt': o quadro, para a cor e o chao andarem.
    void Mostrar(float montado, MotorDoJogo::Ato ato, float tempo, float batida, float corre, float dt);

private:
    struct Cor {
        float r = 0.0f, g = 0.0f, b = 0.0f;
    };
    static Cor CorDo(MotorDoJogo::Ato ato);

    SDL_FRect mCampo;
    float mMontado = 0.0f;
    float mTempo = 0.0f;
    float mBatida = 0.0f;
    float mAndou = 0.0f;   ///< o quanto o chao ja correu
    MotorDoJogo::Ato mAto = MotorDoJogo::Ato::Nenhum;
    Cor mCor{0.24f, 0.62f, 0.80f};   ///< a de agora, a caminho da do ato

    void Chao(SDL_Renderer* renderer, float horizonte) const;
    void Solidos(SDL_Renderer* renderer) const;
    void Eixos(SDL_Renderer* renderer) const;
    [[nodiscard]] SDL_Color Na(float luz, float alfa) const;
};
