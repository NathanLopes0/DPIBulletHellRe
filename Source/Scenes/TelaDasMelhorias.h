//
// Onde o aluno gasta as horas complementares do Modo Semestre.
//

#pragma once

#include <memory>
#include <vector>

#include "EntradaEmFila.h"
#include "ListaDeMelhorias.h"
#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;

/// As melhorias permanentes do Modo Semestre (Aluno/HorasDoSemestre.h), compradas com as horas que cada
/// semestre rende. Abre da tela de dificuldade, da tela do semestre e do fim dele; volta para o semestre em
/// curso, ou, sem nenhum, para a de dificuldade, com o cursor no Modo Semestre. O que se compra vai para a ficha na hora, e
/// vale ja no semestre que ainda nao fez a primeira prova; depois dela, do proximo em diante.
/// O botao embaixo da lista leva a vitrine dos cosmeticos (TelaDosCosmeticos). Em dupla cada aluno tem a lista dele, na metade dele (ListaDeMelhorias).
class TelaDasMelhorias : public Scene {
public:
    explicit TelaDasMelhorias(Game* game);
    ~TelaDasMelhorias() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    std::unique_ptr<Font> mFonte;
    std::vector<std::unique_ptr<ListaDeMelhorias>> mListas;
    EntradaEmFila mEntrada;
    float mTempo = 0.0f;
    Borda mBordaVoltar{true};
    /// F8, para quem desenvolve: as horas e as melhorias voltam ao zero (Game::DesfazerAsMelhorias).
    Borda mBordaDesfazer{true};
};
