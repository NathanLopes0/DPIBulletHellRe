//
// A camera da selecao de fases: as paginas da grade e o que anda com elas.
//

#include "CameraDaGrade.h"

#include <algorithm>

#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

CameraDaGrade::CameraDaGrade(Scene& cena, Font* fonte) : mCena(cena), mGame(cena.GetGame()), mFonte(fonte) {}

void CameraDaGrade::DefinirColunas(std::vector<MapaDaGrade::Coluna> colunas) {
    mColunas = std::move(colunas);
    mPaginas = MapaDaGrade::Paginas(mColunas);
}

bool CameraDaGrade::EhDasOptativas(const int pagina) const {
    return std::any_of(mColunas.begin(), mColunas.end(), [pagina](const MapaDaGrade::Coluna& c) {
        return c.optativa && c.pagina == pagina && !c.lugares.empty();
    });
}

void CameraDaGrade::Levar(Actor* ator) {
    if (ator) mNos.push_back({ator, ator->GetPosition()});
}

Vector2 CameraDaGrade::LugarDe(const Actor& ator) const {
    for (const No& n : mNos) {
        if (n.ator == &ator) return n.base + Vector2(mDeslocamento, 0.0f);
    }
    return ator.GetPosition();
}

void CameraDaGrade::Reposicionar() {
    for (const No& n : mNos) n.ator->SetPosition(n.base + Vector2(mDeslocamento, 0.0f));
}

void CameraDaGrade::IrPara(const int pagina, const bool deUmaVez) {
    mPagina = pagina;
    if (deUmaVez) {
        mDeslocamento = MapaDaGrade::DeslocamentoDa(mPagina, static_cast<float>(mGame->GetWindowWidth()));
        Reposicionar();
    }
    AtualizarDicas();
}

void CameraDaGrade::Atualizar(const float deltaTime) {
    // Desliza ate a pagina do foco: as obrigatorias, ou a ala das optativas.
    const float alvo = MapaDaGrade::DeslocamentoDa(mPagina, static_cast<float>(mGame->GetWindowWidth()));
    if (mDeslocamento == alvo) return;
    mDeslocamento = MapaDaGrade::Aproximar(mDeslocamento, alvo, deltaTime);
    Reposicionar();
}

void CameraDaGrade::AtualizarDicas() {
    const auto w = static_cast<float>(mGame->GetWindowWidth());
    const auto h = static_cast<float>(mGame->GetWindowHeight());
    if (mPaginas > 1 && !mDicaDireita) {
        auto* d = CriarTexto(mCena, mFonte, " ", Vector2(w - 70.0f, h * 0.6f), 16, 140, 26);
        d->SetColor(Color::Gold);
        mDicaDireita = d->GetOwner();
        auto* e = CriarTexto(mCena, mFonte, "« OBRIGATÓRIAS", Vector2(96.0f, h * 0.48f), 16,
                             170, 26);
        e->SetColor(Color::Gold);
        mDicaEsquerda = e->GetOwner();
    }
    if (mDicaDireita) {
        auto* d = mDicaDireita->GetComponent<DrawTextComponent>();
        d->SetText(!NasOptativas() && EhDasOptativas(mPagina + 1) ? "OPTATIVAS »" : "MAIS »");
        d->SetIsVisible(mPagina + 1 < mPaginas);
    }
    if (mDicaEsquerda) {
        auto* e = mDicaEsquerda->GetComponent<DrawTextComponent>();
        e->SetText(NasOptativas() && !EhDasOptativas(mPagina - 1) ? "« OBRIGATÓRIAS" : "« MAIS");
        e->SetIsVisible(mPagina > 0);
        // Entre as obrigatorias ha linhas vindo da pagina de tras: a seta desce, para nao ficar em cima delas.
        mDicaEsquerda->SetPosition(Vector2(96.0f, h * (NasOptativas() ? 0.48f : 0.6f)));
    }
}
