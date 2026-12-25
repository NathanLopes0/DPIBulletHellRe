//
// Os broches das mencoes do Modo Semestre: a fileira do boletim, e o que vai ao lado do nome.
//

#include "FileiraDeBroches.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

#include <SDL_pixels.h>

#include "Scene.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Motor/CaminhosArquivo.h"

using RecordeDoSemestre::Mencao;

namespace {
    constexpr float kEscala = 2.0f;
    const SDL_Color kCorDoCursor{255, 214, 90, 255};
    const SDL_Color kNada{0, 0, 0, 0};

    /// Na folha, o aceso da mencao i e o quadro 2i, e a silhueta o 2i + 1 (gerar_interface.py).
    DrawAnimatedComponent* Criar(Scene& cena, const Vector2& onde, const int ordem) {
        auto ator = std::make_unique<Actor>(&cena);
        ator->SetPosition(onde);
        auto* broche = ator->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Icons/DPIBHBroches.png"),
                                                                 Caminhos::Asset("Icons/DPIBHBroches.json"), ordem);
        for (std::size_t i = 0; i < RecordeDoSemestre::kTodas.size(); ++i) {
            const std::string chave = RecordeDoSemestre::Chave(RecordeDoSemestre::kTodas[i]);
            broche->AddAnimation(chave, {static_cast<int>(2 * i)});
            broche->AddAnimation("sem " + chave, {static_cast<int>(2 * i + 1)});
        }
        broche->SetAnimation(RecordeDoSemestre::Chave(Mencao::Concluido));
        broche->SetEscalaPropria(kEscala);
        broche->SetIsVisible(false);
        cena.AddActor(std::move(ator));
        return broche;
    }

    /// Com a dourada, a turma fechada aparece nela.
    std::string ComoAparece(const Progresso& progresso, const Mencao m) {
        if (m == Mencao::TurmaFechada && progresso.TemMencaoDoSemestre(Mencao::TurmaDourada)) {
            return RecordeDoSemestre::Chave(Mencao::TurmaDourada);
        }
        return RecordeDoSemestre::Chave(m);
    }
}

float FileiraDeBroches::DeLado(const std::size_t qual) {
    return (static_cast<float>(qual) - static_cast<float>(RecordeDoSemestre::kBroches - 1) / 2.0f) * (kLado + kEntre);
}

FileiraDeBroches::FileiraDeBroches(Scene& cena, const Vector2& meio, const int ordem) : mMeio(meio) {
    for (std::size_t i = 0; i < mBroches.size(); ++i) mBroches[i] = Criar(cena, meio + Vector2(DeLado(i), 0.0f), ordem);
    mCursor = CriarCaixa(cena, meio, kLado + 8.0f, kLado + 8.0f, kCorDoCursor, kNada, 2, ordem + 1);
    mCursor->SetIsVisible(false);
}

void FileiraDeBroches::Mostrar(const Progresso& progresso) {
    for (std::size_t i = 0; i < mBroches.size(); ++i) {
        const Mencao m = RecordeDoSemestre::kTodas[i];
        mBroches[i]->SetAnimation((progresso.TemMencaoDoSemestre(m) ? "" : "sem ") + ComoAparece(progresso, m));
        mBroches[i]->SetIsVisible(true);
    }
}

void FileiraDeBroches::Esconder() {
    for (DrawAnimatedComponent* broche : mBroches) broche->SetIsVisible(false);
    Apontar(-1);
}

void FileiraDeBroches::Apontar(const int qual) {
    mCursor->SetIsVisible(qual >= 0);
    if (qual >= 0) mCursor->GetOwner()->SetPosition(mMeio + Vector2(DeLado(static_cast<std::size_t>(qual)), 0.0f));
}

DrawAnimatedComponent* FileiraDeBroches::CriarODoNome(Scene& cena, const Vector2& onde, const int ordem) {
    return Criar(cena, onde, ordem);
}

Vector2 FileiraDeBroches::AoLadoDe(const Vector2& nome, const float largura) {
    // Num pixel inteiro, para o desenho nao borrar, e sem sair da tela.
    const float x = nome.x - largura / 2.0f - kLado / 2.0f - 8.0f;
    return Vector2(std::max(kLado / 2.0f + 4.0f, std::floor(x)), std::floor(nome.y));
}

bool FileiraDeBroches::MostrarODoNome(DrawAnimatedComponent* broche, const Progresso& progresso) {
    const std::optional<Mencao> m = RecordeDoSemestre::PelaChave(progresso.Broche());
    broche->SetIsVisible(m.has_value());
    if (m) broche->SetAnimation(ComoAparece(progresso, *m));
    return m.has_value();
}
