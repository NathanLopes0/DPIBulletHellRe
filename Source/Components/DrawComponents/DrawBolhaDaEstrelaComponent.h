//
// O desenho da bolha do Ponto Extra que cai (BolhaDaEstrela.h).
//

#pragma once

#include <optional>

#include "DrawLinhasComponent.h"

/// A bolha em volta do dono, montada na hora de desenhar: quem move a estrela depois do quadro dela (o DMA, a camera do
/// Lucas Ferreira) nao a deixa para tras.
class DrawBolhaDaEstrelaComponent : public DrawLinhasComponent {
public:
    /// Embaixo da estrela e dos tiros mais altos: a luz nao cobre o perigo.
    explicit DrawBolhaDaEstrelaComponent(class Actor* owner, int drawOrder = 85);

    void Update(float deltaTime) override;
    void Draw(SDL_Renderer* renderer) override;

    /// O centro do aluno que pode pega-la, o mais perto; sem nenhum, ela nao chama ninguem.
    void Chamar(const std::optional<Vector2>& aluno) { mAluno = aluno; }
    /// O jogo pausado por dentro (ExtraPointItem::Congelar): a bolha para junto.
    void Parar(const bool parada) { mParada = parada; }

private:
    void Montar();

    float mTempo = 0.0f;
    bool mParada = false;
    std::optional<Vector2> mAluno;
};
