//
// A neve de dezembro nas telas de menu.
//

#pragma once

#include "../Regras/Natal.h"

class Scene;
class DrawLinhasComponent;

/// A neve (Natal::Neve) desenhada numa cena: por cima do fundo do corredor e por baixo do resto, para
/// nao cobrir texto. A seleção de fases, a atracao e o menu principal usam a mesma. Quem a cria chama
/// Atualizar a cada quadro.
class NeveDeCena {
public:
    /// Por cima da foto do corredor (40) e do veu (45), por baixo das ligacoes, cartoes e textos.
    static constexpr int kOrdem = 50;

    /// 'ordem': onde ela entra no desenho da cena - no menu, o fundo ja e 50.
    explicit NeveDeCena(Scene& cena, int ordem = kOrdem);

    void Atualizar(float deltaTime);

private:
    void Desenhar();

    Natal::Neve mNeve;
    DrawLinhasComponent* mDesenho = nullptr;
};
