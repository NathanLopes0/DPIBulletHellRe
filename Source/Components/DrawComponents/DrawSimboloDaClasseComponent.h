//
// O simbolo da classe na carta do aprendizado: ao lado da etiqueta, e grande no verso dela.
//

#pragma once

#include "DrawComponent.h"
#include "../../Curso/Aprendizados/Catalogo.h"

/// O simbolo da classe (SimboloDaClasse.h) centrado no ator, na cor dela.
class DrawSimboloDaClasseComponent : public DrawComponent {

public:
    DrawSimboloDaClasseComponent(class Actor* owner, Aprendizados::Tipo tipo, float raio, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

private:
    Aprendizados::Tipo mTipo;
    float mRaio;
};

/// O verso da carta, que se ve enquanto ela vira (Destaque::ViradaEm): uma caixa escura com a moldura e
/// o simbolo da classe. So aparece com a largura maior que zero.
class DrawVersoDaCartaComponent : public DrawComponent {

public:
    DrawVersoDaCartaComponent(class Actor* owner, Aprendizados::Tipo tipo, int largura, int altura, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

    /// A largura de agora, de 0 (de lado) a 1.
    void SetLargura(const float largura) { mEstreita = largura; }
    /// O tamanho da carta inteira na tela: 1, ou menos com ela encolhida.
    void SetEscala(const float escala) { mEscala = escala; }

private:
    Aprendizados::Tipo mTipo;
    int mLargura;
    int mAltura;
    float mEstreita = 0.0f;
    float mEscala = 1.0f;
};
