//
// O que a cena desenha, levado a tela como um plano que tomba e gira no espaco.
//

#pragma once

#include <optional>
#include <vector>

#include <SDL.h>

#include "DrawComponent.h"
#include "../../Interface/Malhas.h"
#include "../../Interface/TelaInclinada.h"

/// A luta desenhada numa textura, e a textura na tela com a perspectiva de TelaInclinada: e assim que o motor do jogo
/// (Ferreira, a Fase Final) vira a tela em 3D e depois a segura nas maos. Como na DrawFolhaComponent, este abre: o que a
/// cena desenhar depois dele, ate um dos DrawFimDaTelaInclinadaComponent, sai na textura. Sem pose, ou num renderizador
/// sem textura de destino, nada muda.
class DrawTelaInclinadaComponent : public DrawComponent {
public:
    /// Um solido em pe sobre o plano, de uma cor so: a luz de cada face vem da conta dele.
    struct Solido {
        Malhas::Malha malha;
        SDL_Color cor{255, 255, 255, 255};
        SDL_Color fio{255, 240, 220, 200};
        /// Quanto da neblina do plano pega nele, de 0 a 1.
        float neblina = 1.0f;
    };
    /// Como a tela aparece neste quadro.
    struct Quadro {
        TelaInclinada::Pose pose;
        /// So esta parte da tela tomba, e o resto fica no lugar; sem ela, tudo.
        std::optional<SDL_FRect> area;
        std::vector<Solido> solidos;
        /// Os pontos do plano que nenhum solido esconde - quem joga: o que ficar na frente deles sai quase transparente.
        std::vector<Vector2> aVista;
        /// O ceu atras do plano: a cor junto do horizonte. Sem 'area', o escuro de fora do jogo.
        SDL_Color horizonte{40, 20, 60, 255};
        /// Quanto o fundo do plano se apaga na distancia, de 0 a 1.
        float neblina = 0.0f;
        /// A moldura de monitor em volta do plano (px); zero, nenhuma.
        float moldura = 0.0f;
        /// Desenhos de outros atores, escondidos da cena, que vao atras e na frente do plano.
        std::vector<DrawComponent*> atras;
        std::vector<DrawComponent*> naFrente;
    };

    DrawTelaInclinadaComponent(class Actor* owner, int drawOrder);
    ~DrawTelaInclinadaComponent() override;
    DrawTelaInclinadaComponent(const DrawTelaInclinadaComponent&) = delete;
    DrawTelaInclinadaComponent& operator=(const DrawTelaInclinadaComponent&) = delete;

    void Draw(SDL_Renderer* renderer) override;

    void Mostrar(Quadro quadro) { mQuadro = std::move(quadro); }
    void Soltar() { mQuadro.reset(); }

private:
    friend class DrawFimDaTelaInclinadaComponent;
    void Fechar(SDL_Renderer* renderer);
    void Fundo(SDL_Renderer* renderer, const SDL_FRect& area) const;
    void Plano(SDL_Renderer* renderer, const SDL_FRect& area) const;
    void Moldura(SDL_Renderer* renderer, const SDL_FRect& area) const;
    void Solidos(SDL_Renderer* renderer) const;

    std::optional<Quadro> mQuadro;
    SDL_Texture* mTextura = nullptr;
    int mLargura = 0, mAltura = 0;

    // Entre abrir e fechar, no mesmo quadro.
    bool mAberta = false;
    SDL_Texture* mAntes = nullptr;
    float mTelaW = 0.0f, mTelaH = 0.0f;
};

/// Onde a textura fecha: o que vem depois dele sai direto na tela. 'daArea': fecha so quando ha uma area - o que tomba e
/// o campo, e a HUD fica -; senao, so quando a tela inteira vai junto.
class DrawFimDaTelaInclinadaComponent : public DrawComponent {
public:
    DrawFimDaTelaInclinadaComponent(class Actor* owner, DrawTelaInclinadaComponent* tela, bool daArea, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

private:
    DrawTelaInclinadaComponent* mTela;
    bool mDaArea;
};
