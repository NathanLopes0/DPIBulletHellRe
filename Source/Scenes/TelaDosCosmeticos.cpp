//
// A loja dos cosmeticos.
//

#include "TelaDosCosmeticos.h"

#include <string>

#include <SDL_scancode.h>

#include "AbasDasHoras.h"
#include "FundoDeCena.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Entrada/Painel.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    constexpr int kOrdemDoTexto = 120;
    constexpr float kLarguraSozinho = 920.0f;
    /// Em dupla, a folga de cada loja ate o meio da tela e ate a borda (px).
    constexpr float kFolgaDaMetade = 22.0f;
    const SDL_Color kDivisoria{96, 118, 170, 120};
}

TelaDosCosmeticos::TelaDosCosmeticos(Game* game)
    : Scene(game, SceneType::Cosmeticos),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void TelaDosCosmeticos::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;

    bool semFicha = false;
    for (std::size_t quem = 0; quem < mGame->QuantosJogadores(); ++quem) semFicha = semFicha || !mGame->ProgressoEGravado(quem);
    CriarAbasDasHoras(*this, mFonte.get(), true,
                      std::string("Não servem para nada, e valem em todas as provas. ") +
                          (semFicha ? "Sem matrícula, duram só até sair." : "O que você compra é seu para sempre."),
                      kOrdemDoTexto);

    if (mGame->QuantosJogadores() < 2) {
        mListas.push_back(std::make_unique<ListaDeCosmeticos>(*this, mFonte.get(), 0,
                                                              ListaDeCosmeticos::Lugar{meio, kLarguraSozinho, false}));
    } else {
        for (std::size_t quem = 0; quem < 2; ++quem) {
            const ListaDeCosmeticos::Lugar lugar{meio * (static_cast<float>(quem) + 0.5f), meio - 2.0f * kFolgaDaMetade, true};
            mListas.push_back(std::make_unique<ListaDeCosmeticos>(*this, mFonte.get(), quem, lugar));
        }
        auto divisoria = std::make_unique<Actor>(this);
        divisoria->SetPosition(Vector2(meio, altura * 0.525f));
        divisoria->AddComponent<DrawCaixaComponent>(2, static_cast<int>(altura * 0.74f), kDivisoria, kDivisoria, 1, kOrdemDoTexto);
        AddActor(std::move(divisoria));
    }

    CriarTexto(*this, mFonte.get(),
               Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                               {Painel::Jogador::Um, Painel::Botao::Um, "comprar ou usar"},
                               {Painel::Jogador::Um, Painel::Botao::Tres, "melhorias"},
                               {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"}},
                              mGame->JeitoDoRodape()),
               Vector2(meio, altura * 0.945f), 22, static_cast<int>(largura * 0.96f), 30, kOrdemDoTexto);
}

void TelaDosCosmeticos::OnUpdate(const float deltaTime) {
    for (const auto& lista : mListas) lista->Atualizar(deltaTime);
}

void TelaDosCosmeticos::OnProcessInput(const Uint8* keyState) {
    // Em dupla qualquer um dos dois volta ou troca de aba, como na tela das melhorias.
    const auto apertou = [&](const Painel::Botao b) {
        return Painel::Apertado(keyState, Painel::Jogador::Um, b) ||
               (mListas.size() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, b));
    };
    if (mBordaVoltar.Bateu(keyState[SDL_SCANCODE_ESCAPE] || apertou(Painel::Botao::Dois))) {
        mGame->VoltarAoModoSemestre();
        return;
    }
    if (mBordaAba.Bateu(apertou(Painel::Botao::Tres))) {
        mGame->RequestSceneChange(SceneType::Melhorias);
        return;
    }
#ifndef DPI_GABINETE
    // F8 (desenvolvimento): as horas e o que elas compraram voltam ao zero, e a tela abre de novo.
    if (mBordaDesfazer.Bateu(keyState[SDL_SCANCODE_F8] != 0)) {
        if (mGame->DesfazerAsMelhorias()) mGame->RequestSceneChange(SceneType::Cosmeticos);
        return;
    }
#endif
    for (const auto& lista : mListas) lista->ProcessarInput(keyState);
}
