//
// As festas de hoje numa tela de menu.
//

#pragma once

#include <memory>
#include <vector>

#include "EnfeiteDeFesta.h"
#include "Palco.h"

class Font;
class NeveDeCena;
class Scene;

/// O que o menu, a selecao de fases e a atracao criam para se enfeitar: um enfeite por festa do dia
/// (Game::Festas), no mesmo palco, e a neve no Natal. Num dia comum nao cria nada. Quem a cria chama Atualizar
/// a cada quadro.
class FestasNaCena {
public:
    /// Por cima da foto do corredor (40) e do veu (45), por baixo das ligacoes, cartoes e textos.
    static constexpr int kOrdem = 50;

    /// 'ordem': onde elas entram no desenho da cena - no menu, o fundo ja e 50. 'fonte' e a da cena.
    FestasNaCena(Scene& cena, Font* fonte, Palco::Tela tela, int ordem = kOrdem);
    ~FestasNaCena();

    void Atualizar(float deltaTime);

private:
    void Desenhar();

    std::unique_ptr<Palco> mPalco;
    std::vector<std::unique_ptr<EnfeiteDeFesta>> mEnfeites;
    std::unique_ptr<NeveDeCena> mNeve;
    /// Em double: o gabinete deixa a atracao aberta por dias.
    double mTempo = 0.0;
};
