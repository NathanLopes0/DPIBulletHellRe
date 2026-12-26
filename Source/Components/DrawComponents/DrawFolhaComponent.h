//
// Um pedaco da cena levado a tela como uma folha so: vira, encolhe, voa e se desfaz.
//

#pragma once

#include <memory>
#include <optional>

#include <SDL_rect.h>
#include <SDL_render.h>

#include "DrawComponent.h"
#include "../../Motor/Math.h"

/// Uma carta e feita de muitos desenhos - a caixa, os textos, a previa -, e cada um so sabe se desenhar
/// parado no lugar dele. Para a carta inteira virar ou voar, ela e desenhada numa textura, e a textura
/// vai para a tela na pose pedida. Este componente abre a folha: o que a cena desenhar depois dele, ate
/// o DrawFimDaFolhaComponent, sai nela. Sem pose, os dois nao fazem nada, e a carta e desenhada direto
/// na tela, nitida; sem textura de destino no renderizador, tambem.
class DrawFolhaComponent : public DrawComponent {

public:
    /// A textura, do tamanho da tela: as cartas de uma cena usam a mesma, uma de cada vez.
    class Textura {
    public:
        Textura() = default;
        ~Textura();
        Textura(const Textura&) = delete;
        Textura& operator=(const Textura&) = delete;
        /// A textura para a tela de 'largura' x 'altura' pixels do jogo, na escala de agora; nula se nao
        /// da para desenhar numa.
        SDL_Texture* Para(SDL_Renderer* renderer, int largura, int altura, float escala);

    private:
        SDL_Texture* mTextura = nullptr;
        int mLargura = 0;
        int mAltura = 0;
    };

    /// Como a folha vai para a tela.
    struct Pose {
        Vector2 centro;            ///< onde fica o meio dela
        float escalaX = 1.0f;
        float escalaY = 1.0f;
        float angulo = 0.0f;       ///< graus, no sentido do relogio
        float opacidade = 1.0f;    ///< com 0, nada dela aparece
        float desfeita = 0.0f;     ///< quanto ja se desfez, em blocos (Transicao::Coberto)
    };

    /// 'area': o pedaco da tela que e da folha, com a carta no lugar.
    DrawFolhaComponent(class Actor* owner, const SDL_FRect& area, std::shared_ptr<Textura> textura, int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    void SetPose(const Pose& pose) { mPose = pose; }
    void SemPose() { mPose.reset(); }
    /// O pedaco da tela que e da folha: muda quando a carta anda.
    void SetArea(const SDL_FRect& area) { mArea = area; }

private:
    friend class DrawFimDaFolhaComponent;
    /// Leva a textura a tela, na pose.
    void Fechar(SDL_Renderer* renderer);

    SDL_FRect mArea;
    std::shared_ptr<Textura> mTextura;
    std::optional<Pose> mPose;

    // Entre abrir e fechar, no mesmo quadro.
    SDL_Texture* mAberta = nullptr;
    SDL_Texture* mAntes = nullptr;
    float mEscala = 1.0f;
};

/// O fim da folha: a ordem dele e a ultima da carta.
class DrawFimDaFolhaComponent : public DrawComponent {

public:
    DrawFimDaFolhaComponent(class Actor* owner, DrawFolhaComponent* folha, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

private:
    DrawFolhaComponent* mFolha;
};
