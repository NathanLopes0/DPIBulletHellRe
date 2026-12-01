//
// O medidor da dupla na tela.
//

#include "MedidorDaDupla.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "FaixaDaNota.h"
#include "../Scene.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Player/Player.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Hud.h"
#include "../../Regras/PontoExtra.h"

namespace {

    SDL_Color CorDe(const std::size_t quem, const Uint8 alfa) {
        const Hud::Rgb c = Hud::CorDoAluno(quem);
        return SDL_Color{c.r, c.g, c.b, alfa};
    }

    Vector2 CentroDe(const Player* p) {
        const auto* c = p->GetComponent<CircleColliderComponent>();
        return c ? c->GetCenter() : p->GetPosition();
    }
}

MedidorDaDupla::MedidorDaDupla(Scene& cena, const int larguraDaTela, const int alturaDaTela)
    : mCena(cena),
      mEsquerda((static_cast<float>(larguraDaTela) - kLargura) / 2.0f),
      mTopo(static_cast<float>(alturaDaTela - FaixaDaNota::kDoFundo) - kAcimaDaFaixa - kAltura) {}

void MedidorDaDupla::Voar(const std::size_t quem, const Vector2 onde, const bool miuda) {
    const std::size_t lado = std::min<std::size_t>(quem, 1);
    if (miuda) {
        if (mDesdeAMiuda[lado] < kEntreMiudas) return;
        mDesdeAMiuda[lado] = 0.0f;
    }
    mVoos.push_back(Voo{lado, onde, 0.0f});
}

Vector2 MedidorDaDupla::Ponta(const std::size_t quem, const float fracao) const {
    const float f = std::clamp(fracao, 0.0f, 1.0f);
    const float x = quem == 0 ? mEsquerda + kLargura * f : mEsquerda + kLargura * (1.0f - f);
    return Vector2(x, mTopo + kAltura / 2.0f);
}

void MedidorDaDupla::Atualizar(const float deltaTime, const float ladoDo1, const float ladoDo2,
                               const float restoDoEstudo, const std::vector<Player*>& alunos) {
    if (alunos.size() < 2) return;
    if (!mLinhas) {
        auto ator = std::make_unique<Actor>(&mCena);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdem);
        mCena.AddActor(std::move(ator));
    }
    mLinhas->Limpar();
    mPulso += deltaTime;
    for (float& d : mDesdeAMiuda) d += deltaTime;
    mLados[0] = std::clamp(ladoDo1, 0.0f, 1.0f);
    mLados[1] = std::clamp(ladoDo2, 0.0f, 1.0f);

    // O fundo e a borda: uma linha fina, sempre la na dupla - o lugar onde a ajuda vai parar.
    const Vector2 de(mEsquerda, mTopo), ate(mEsquerda + kLargura, mTopo + kAltura);
    mLinhas->Preencher(de - Vector2(1.0f, 1.0f), ate + Vector2(1.0f, 1.0f), SDL_Color{10, 12, 24, 200});
    mLinhas->Acrescentar(Vector2(de.x - 2.0f, de.y - 2.0f), Vector2(ate.x + 2.0f, de.y - 2.0f), SDL_Color{150, 156, 176, 150});
    mLinhas->Acrescentar(Vector2(de.x - 2.0f, ate.y + 1.0f), Vector2(ate.x + 2.0f, ate.y + 1.0f), SDL_Color{150, 156, 176, 150});

    if (restoDoEstudo > 0.0f) {
        // O estudo em grupo: a barra dourada, que encolhe para o meio no tempo que falta, e pulsa.
        const float meia = kLargura / 2.0f * std::clamp(restoDoEstudo, 0.0f, 1.0f);
        const float meio = mEsquerda + kLargura / 2.0f;
        const auto alfa = static_cast<Uint8>(200.0f + 55.0f * (0.5f + 0.5f * std::sin(mPulso * 10.0f)));
        mLinhas->Preencher(Vector2(meio - meia, mTopo), Vector2(meio + meia, mTopo + kAltura),
                           SDL_Color{255, 214, 90, alfa});
        // E o anel dourado nos dois: quem estuda junto pergunta em dobro.
        for (const Player* p : alunos) {
            if (!p) continue;
            for (const auto& [a, b] : PontoExtra::Anel(CentroDe(p), 50.0f + 2.0f * std::sin(mPulso * 8.0f), 28)) {
                mLinhas->Acrescentar(a, b, SDL_Color{255, 214, 90, alfa});
            }
        }
    } else {
        // Os dois lados, cada um na cor do dono, crescendo das pontas para o meio.
        const float esq = kLargura * mLados[0], dir = kLargura * mLados[1];
        if (esq > 0.5f) mLinhas->Preencher(de, Vector2(mEsquerda + esq, ate.y), CorDe(0, 235));
        if (dir > 0.5f) mLinhas->Preencher(Vector2(ate.x - dir, mTopo), ate, CorDe(1, 235));
        // A marca do meio: onde os dois se encontram, se cada um fizer a parte dele.
        const float meio = mEsquerda + kLargura / 2.0f;
        mLinhas->Acrescentar(Vector2(meio, mTopo - 3.0f), Vector2(meio, mTopo + kAltura + 2.0f), SDL_Color{235, 240, 255, 170});
    }

    // Os "+": voam do lugar da ajuda ate a ponta do lado de quem ajudou, e somem ao chegar.
    for (Voo& v : mVoos) v.t += deltaTime;
    mVoos.erase(std::remove_if(mVoos.begin(), mVoos.end(), [](const Voo& v) { return v.t >= kVoo; }), mVoos.end());
    for (const Voo& v : mVoos) {
        const float u = std::clamp(v.t / kVoo, 0.0f, 1.0f);
        const float suave = 1.0f - (1.0f - u) * (1.0f - u);
        const Vector2 alvo = Ponta(v.quem, mLados[v.quem]);
        const Vector2 p = v.de + (alvo - v.de) * suave;
        const SDL_Color cor = CorDe(v.quem, 255);
        for (float s = -1.0f; s <= 1.0f; s += 1.0f) {
            mLinhas->Acrescentar(p + Vector2(-6.0f, s), p + Vector2(6.0f, s), cor);
            mLinhas->Acrescentar(p + Vector2(s, -6.0f), p + Vector2(s, 6.0f), cor);
        }
    }
}
