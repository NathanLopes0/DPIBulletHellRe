//
// Onde o aluno gasta as horas complementares do Modo Semestre.
//

#include "TelaDasMelhorias.h"

#include <string>

#include <SDL_scancode.h>

#include "AbasDasHoras.h"
#include "FundoDeCena.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Entrada/Painel.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    constexpr int kOrdemDoTexto = 120;
    constexpr float kLarguraSozinho = 920.0f;
    /// Em dupla, a folga de cada lista ate o meio da tela e ate a borda (px).
    constexpr float kFolgaDaMetade = 22.0f;
    /// O traco entre as duas metades, o da escolha do aprendizado.
    const SDL_Color kDivisoria{96, 118, 170, 120};
}

TelaDasMelhorias::TelaDasMelhorias(Game* game)
    : Scene(game, SceneType::Melhorias),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void TelaDasMelhorias::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;
    const bool emDupla = mGame->QuantosJogadores() > 1;

    // Quem nao tem ficha perde as melhorias ao sair: melhor saber antes de gastar.
    bool semFicha = false;
    for (std::size_t quem = 0; quem < mGame->QuantosJogadores(); ++quem) semFicha = semFicha || !mGame->ProgressoEGravado(quem);
    CriarAbasDasHoras(*this, mFonte.get(), false,
                      std::string("Toda prova rende horas, menos a de nota zerada. ") +
                          (semFicha ? "Sem matrícula, as melhorias valem só até sair." : "As melhorias ficam para sempre."),
                      kOrdemDoTexto);

    if (!emDupla) {
        mListas.push_back(std::make_unique<ListaDeMelhorias>(*this, mFonte.get(), 0,
                                                             ListaDeMelhorias::Lugar{meio, kLarguraSozinho, false}, mEntrada));
    } else {
        for (std::size_t quem = 0; quem < 2; ++quem) {
            const ListaDeMelhorias::Lugar lugar{meio * (static_cast<float>(quem) + 0.5f), meio - 2.0f * kFolgaDaMetade, true};
            mListas.push_back(std::make_unique<ListaDeMelhorias>(*this, mFonte.get(), quem, lugar, mEntrada));
        }
        auto divisoria = std::make_unique<Actor>(this);
        divisoria->SetPosition(Vector2(meio, altura * 0.525f));
        divisoria->AddComponent<DrawCaixaComponent>(2, static_cast<int>(altura * 0.74f), kDivisoria, kDivisoria, 1, kOrdemDoTexto);
        AddActor(std::move(divisoria));
    }

    CriarTexto(*this, mFonte.get(),
               Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                               {Painel::Jogador::Um, Painel::Botao::Um, "comprar"},
                               {Painel::Jogador::Um, Painel::Botao::Tres, "cosméticos"},
                               {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"}},
                              mGame->JeitoDoRodape()),
               Vector2(meio, altura * 0.945f), 22, static_cast<int>(largura * 0.96f), 30, kOrdemDoTexto);
    mEntrada.Atualizar(0.0f);
}

void TelaDasMelhorias::OnUpdate(const float deltaTime) {
    mTempo += deltaTime;
    mEntrada.Atualizar(mTempo);
    for (const auto& lista : mListas) lista->Atualizar(deltaTime);
}

void TelaDasMelhorias::OnProcessInput(const Uint8* keyState) {
    // Em dupla qualquer um dos dois volta, como nas outras telas do semestre.
    const bool voltar = keyState[SDL_SCANCODE_ESCAPE] ||
                        Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois) ||
                        (mListas.size() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, Painel::Botao::Dois));
    if (mBordaVoltar.Bateu(voltar)) {
        mGame->VoltarAoModoSemestre();
        return;
    }
    if (mBordaCosmeticos.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres) ||
                               (mListas.size() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, Painel::Botao::Tres)))) {
        mGame->RequestSceneChange(SceneType::Cosmeticos);
        return;
    }
#ifndef DPI_GABINETE
    // F8 (desenvolvimento): as horas e o que elas compraram voltam ao zero, e a tela abre de novo.
    if (mBordaDesfazer.Bateu(keyState[SDL_SCANCODE_F8] != 0)) {
        if (mGame->DesfazerAsMelhorias()) mGame->RequestSceneChange(SceneType::Melhorias);
        return;
    }
#endif
    for (const auto& lista : mListas) lista->ProcessarInput(keyState);
}
