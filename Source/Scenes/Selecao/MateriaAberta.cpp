//
// A materia que acabou de abrir, na selecao de fases: a faixa e a festa.
//

#include "MateriaAberta.h"

#include <memory>

#include "CameraDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/FestaDaMatricula.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/Game.h"
#include "../DesenhoDaFesta.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

MateriaAberta::MateriaAberta(Scene& cena, Font* fonte, const CameraDaGrade& camera)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mCamera(camera) {}

void MateriaAberta::Comemorar(const int materia, StageSelectButton* botao, const std::string& antes,
                              const std::string& depois) {
    const Materias::Materia* m = Materias::Carregadas().Por(materia);
    auto* faixa = CriarTexto(mCena, mFonte, antes + (m ? m->nome : std::string("a matéria")) + depois,
                             Vector2(static_cast<float>(mGame->GetWindowWidth()) / 2.0f, 104.0f), 26, 760, 40, 250);
    faixa->SetColor(Color::Gold);
    mFaixa = faixa->GetOwner();
    mFaixaAte = kDuracaoDaFaixa;

    mBotao = botao;
    if (!mBotao) return;
    auto ator = std::make_unique<Actor>(&mCena);
    mDesenho = ator->AddComponent<DrawLinhasComponent>(kOrdem);
    mCena.AddActor(std::move(ator));
    mTempo = 0.0f;
    mCarimbou = false;
}

void MateriaAberta::Atualizar(const float deltaTime) {
    AtualizarAFaixa(deltaTime);
    AtualizarAFesta(deltaTime);
}

void MateriaAberta::AtualizarAFaixa(const float deltaTime) {
    if (!mFaixa || mFaixaAte < 0.0f) return;
    mFaixaAte -= deltaTime;
    if (mFaixaAte >= 0.0f) return;
    if (auto* dc = mFaixa->GetComponent<DrawTextComponent>()) dc->SetIsVisible(false);
}

void MateriaAberta::AtualizarAFesta(const float deltaTime) {
    using namespace FestaDaMatricula;
    if (!mDesenho || !mBotao || mTempo < 0.0f) return;
    mTempo += deltaTime;
    mDesenho->Limpar();
    const Vector2 base = mCamera.LugarDe(*mBotao);
    if (mTempo >= Duracao(0)) {
        mBotao->SetPosition(base);
        mTempo = -1.0f;
        return;
    }
    const float pulo = DesenharAFesta(*mDesenho, base, base, 0, mTempo, StageSelectButton::kMetade);
    if (!mCarimbou && mTempo >= Carimbo(0)) {
        mCarimbou = true;
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    }
    mBotao->SetPosition(base - Vector2(0.0f, pulo));
}
