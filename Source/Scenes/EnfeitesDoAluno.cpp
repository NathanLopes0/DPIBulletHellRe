//
// Os cosmeticos que um aluno usa, desenhados em volta dele.
//

#include "EnfeitesDoAluno.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include <SDL_timer.h>

#include "Scene.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawFigurinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"
#include "../Regras/Natal.h"

namespace {
    using Cosmeticos::Lugar;

    /// Um pixel da arte vale dois da tela, como no desenho do aluno.
    constexpr int kEscala = 2;
    constexpr int kQuadrosDoMascote = 2;
    /// O chapeu tem 32 px de largura com o meio em 16, e a conta do gorro mede da aba dele.
    constexpr float kLarguraDaAba = (Natal::kAbaAte - Natal::kAbaDe) * kEscala;
    constexpr float kMeioDaAba = (Natal::kAbaDe + Natal::kAbaAte) / 2.0f * kEscala;

    // No desenho do aluno, a partir do meio dele (64 x 64 px).
    const Vector2 kPe(0.0f, 30.0f);
    const Vector2 kSapato(6.0f, 27.0f);
    const Vector2 kCabeca(16.0f, -24.0f);

    constexpr float kChapeuTranslucido = 0.3f;
    /// Do alto do desenho do aluno, de onde se mede o pe do chapeu, ao meio dele.
    constexpr float kMeioDoDesenho = 32.0f;

    constexpr int kLetraDaFala = 17;
    constexpr int kAlturaDoBalao = 28;
    constexpr int kMaiorFala = 420;
    /// Entre a frase e o emote dela.
    constexpr int kAntesDoEmote = 6;
    // Escuro e translucido: por baixo dos tiros, um balao branco os esconderia.
    constexpr SDL_Color kFundoDoBalao{18, 22, 38, 205};
    constexpr SDL_Color kBordaDoBalao{236, 240, 255, 170};

    Vector2 Girar(const Vector2 v, const float angulo) {
        const float c = std::cos(angulo), s = std::sin(angulo);
        return Vector2(v.x * c - v.y * s, v.x * s + v.y * c);
    }
}

void PorOChapeu(DrawSpriteComponent& desenho, const Cosmeticos::Item* chapeu) {
    if (!chapeu) {
        desenho.TirarGorro();
        return;
    }
    desenho.DefinirGorro(Natal::Gorro{kMeioDaAba, chapeu->pe, kLarguraDaAba, 0.0f}, Cosmeticos::Arte(*chapeu));
}

EnfeitesDoAluno::EnfeitesDoAluno(Scene& cena, Font* fonte, Actor& aluno, const int ordem) : mCena(cena), mAluno(aluno) {
    auto figurinhas = std::make_unique<Actor>(&mCena);
    mFigurinhas = figurinhas->AddComponent<DrawFigurinhasComponent>(ordem);
    mCena.AddActor(std::move(figurinhas));
    auto balao = std::make_unique<Actor>(&mCena);
    mBalao = balao->AddComponent<DrawCaixaComponent>(kAlturaDoBalao, kAlturaDoBalao, kBordaDoBalao, kFundoDoBalao, 2, ordem + 2);
    mBalao->SetIsVisible(false);
    mCena.AddActor(std::move(balao));
    mTexto = CriarTexto(mCena, fonte, " ", Vector2::Zero, kLetraDaFala, kMaiorFala, kAlturaDoBalao, ordem + 3);
    mTexto->SetIsVisible(false);
    auto emote = std::make_unique<Actor>(&mCena);
    mEmote = emote->AddComponent<DrawFigurinhasComponent>(ordem + 3);
    mCena.AddActor(std::move(emote));
}

SDL_Texture* EnfeitesDoAluno::Textura(const Cosmeticos::Item& item) const {
    return mCena.GetGame()->LoadTexture(Caminhos::Asset(Cosmeticos::Arte(item)));
}

void EnfeitesDoAluno::Vestir(const std::vector<const Cosmeticos::Item*>& itens) {
    for (const Lugar lugar : Cosmeticos::kLugares) {
        const auto e = std::find_if(itens.begin(), itens.end(), [&](const auto* i) { return i && i->lugar == lugar; });
        const Cosmeticos::Item* novo = e == itens.end() ? nullptr : *e;
        const Cosmeticos::Item*& atual = mUsa[static_cast<std::size_t>(lugar)];
        if (novo == atual) continue;
        atual = novo;
        switch (lugar) {
            case Lugar::Cabeca:
                if (auto* desenho = mAluno.GetComponent<DrawAnimatedComponent>()) PorOChapeu(*desenho, novo);
                MedirOChapeu();
                break;
            case Lugar::Mascote:
                // Trocar de mascote nao o tira do lugar.
                if (!novo) mMascote.reset();
                else if (!mMascote) mMascote.emplace().Por(NoAluno(kPe));
                break;
            case Lugar::Rastro:
                mRastro.reset();
                mBola.reset();
                if (novo && novo->rastro.bola) mBola.emplace();
                else if (novo) mRastro.emplace(novo->rastro, novo->quadros);
                break;
            case Lugar::Fala:
                mFala.reset();
                // O relogio, e nao o sorteio do jogo: a fala nao pode mudar a prova.
                if (novo) mFala.emplace(static_cast<int>(novo->frases.size()), novo->aoSerAcertado, SDL_GetTicks());
                break;
            case Lugar::Duvida:
            case Lugar::Moldura:
            case Lugar::Barra: break;
        }
    }
}

Vector2 EnfeitesDoAluno::NoAluno(const Vector2 desvio) const {
    // O giro do ator e anti-horario, e o y da tela desce (DrawAnimatedComponent).
    return mAluno.GetPosition() + Girar(desvio, -mAluno.GetRotation());
}

Vector2 EnfeitesDoAluno::DoAluno(const Vector2 onde) const {
    return Girar(onde - mAluno.GetPosition(), mAluno.GetRotation());
}

void EnfeitesDoAluno::Atualizar(const float deltaTime) {
    if (mMascote) mMascote->Andar(deltaTime, NoAluno(kPe));
    if (mRastro) {
        const Cosmeticos::Item* item = mUsa[static_cast<std::size_t>(Lugar::Rastro)];
        mRastro->Andar(deltaTime, NoAluno(item->rastro.naCabeca ? kCabeca : kSapato));
    }
    if (mBola) mBola->Andar(deltaTime, NoAluno(kPe));
    if (mFala) mFala->Andar(deltaTime);
    mFigurinhas->Limpar();
    DesenharORastro();
    DesenharABola();
    DesenharOMascote();
    MostrarAFala();
}

void EnfeitesDoAluno::FoiAcertado() {
    if (mFala) mFala->FoiAcertado();
}

void EnfeitesDoAluno::Falar() {
    if (mFala) mFala->Falar();
}

bool EnfeitesDoAluno::AtrasDoChapeu(const Vector2 onde) const {
    return mUsa[static_cast<std::size_t>(Lugar::Cabeca)] && Enfeites::AtrasDoChapeu(DoAluno(onde), mPeDoChapeu, mTopoDoChapeu);
}

void EnfeitesDoAluno::MostrarAtrasDoChapeu(const bool mostrar) {
    if (auto* desenho = mAluno.GetComponent<DrawAnimatedComponent>()) desenho->DefinirLuzDoGorro(mostrar ? kChapeuTranslucido : 1.0f);
}

void EnfeitesDoAluno::MedirOChapeu() {
    const Cosmeticos::Item* chapeu = mUsa[static_cast<std::size_t>(Lugar::Cabeca)];
    mPeDoChapeu = 0.0f;
    mTopoDoChapeu = 0.0f;
    if (!chapeu) return;
    int altura = 0;
    SDL_QueryTexture(Textura(*chapeu), nullptr, nullptr, nullptr, &altura);
    mPeDoChapeu = kMeioDoDesenho - chapeu->pe;
    mTopoDoChapeu = mPeDoChapeu + static_cast<float>(altura * kEscala);
}

void EnfeitesDoAluno::DesenharORastro() {
    if (!mRastro) return;
    const Cosmeticos::Item* item = mUsa[static_cast<std::size_t>(Lugar::Rastro)];
    SDL_Texture* textura = Textura(*item);
    int w = 0, h = 0;
    SDL_QueryTexture(textura, nullptr, nullptr, &w, &h);
    w /= item->quadros;
    for (const auto& p : mRastro->Pedacos()) {
        mFigurinhas->Acrescentar({textura, SDL_Rect{w * p.quadro, 0, w, h},
                                  SDL_Rect{static_cast<int>(p.onde.x) - w * kEscala / 2, static_cast<int>(p.onde.y) - h * kEscala / 2,
                                           w * kEscala, h * kEscala}, mRastro->Luz(p), false});
    }
}

void EnfeitesDoAluno::DesenharABola() {
    if (!mBola) return;
    const Cosmeticos::Item* item = mUsa[static_cast<std::size_t>(Lugar::Rastro)];
    SDL_Texture* textura = Textura(*item);
    int w = 0, h = 0;
    SDL_QueryTexture(textura, nullptr, nullptr, &w, &h);
    w /= item->quadros;
    const Vector2 onde = mBola->Onde();
    mFigurinhas->Acrescentar({textura, SDL_Rect{w * mBola->Quadro(item->quadros), 0, w, h},
                              SDL_Rect{static_cast<int>(onde.x) - w * kEscala / 2, static_cast<int>(onde.y) - h * kEscala / 2,
                                       w * kEscala, h * kEscala}, 1.0f, false});
}

void EnfeitesDoAluno::DesenharOMascote() {
    if (!mMascote) return;
    SDL_Texture* textura = Textura(*mUsa[static_cast<std::size_t>(Lugar::Mascote)]);
    int w = 0, h = 0;
    SDL_QueryTexture(textura, nullptr, nullptr, &w, &h);
    w /= kQuadrosDoMascote;
    // O pe dele no lugar em que ele esta.
    const Vector2 onde = mMascote->Onde();
    mFigurinhas->Acrescentar({textura, SDL_Rect{w * mMascote->Quadro(), 0, w, h},
                              SDL_Rect{static_cast<int>(onde.x) - w * kEscala / 2, static_cast<int>(onde.y) - h * kEscala,
                                       w * kEscala, h * kEscala}, 1.0f, !mMascote->ParaADireita()});
}

void EnfeitesDoAluno::MostrarAFala() {
    const int frase = mFala ? mFala->Frase() : -1;
    mBalao->SetIsVisible(frase >= 0);
    mTexto->SetIsVisible(frase >= 0);
    mEmote->Limpar();
    if (frase < 0) return;
    const auto [texto, emote] =
        Enfeites::SepararOEmote(mUsa[static_cast<std::size_t>(Lugar::Fala)]->frases[static_cast<std::size_t>(frase)]);
    mTexto->SetText(texto);
    SDL_Texture* desenho = emote.empty() ? nullptr : mCena.GetGame()->LoadTexture(Caminhos::Asset(Cosmeticos::Emote(emote)));
    int w = 0, h = 0;
    if (desenho) SDL_QueryTexture(desenho, nullptr, nullptr, &w, &h);
    const float doEmote = desenho ? static_cast<float>(w * kEscala + kAntesDoEmote) : 0.0f;
    const float doTexto = std::min(static_cast<float>(kMaiorFala), mTexto->LarguraNatural());
    const float largura = doTexto + doEmote + 20.0f;
    mBalao->SetTamanho(static_cast<int>(largura), kAlturaDoBalao);

    // Sempre na vertical e dentro do campo, mesmo com o aluno na borda ou de cabeca para baixo.
    const float sobe = Enfeites::AlturaDaFala(mTopoDoChapeu, static_cast<float>(kAlturaDoBalao));
    const SDL_FRect campo = mCena.GetPlayfieldBounds();
    const float meia = largura / 2.0f + 4.0f;
    Vector2 onde = mAluno.GetPosition() - Vector2(0.0f, sobe);
    onde.x = std::clamp(onde.x, campo.x + meia, std::max(campo.x + meia, campo.x + campo.w - meia));
    onde.y = std::max(onde.y, campo.y + static_cast<float>(kAlturaDoBalao));
    mBalao->GetOwner()->SetPosition(onde);
    mTexto->GetOwner()->SetPosition(onde - Vector2(doEmote / 2.0f, 0.0f));
    if (!desenho) return;
    mEmote->Acrescentar({desenho, SDL_Rect{0, 0, w, h},
                         SDL_Rect{static_cast<int>(onde.x + (doTexto + doEmote) / 2.0f) - w * kEscala,
                                  static_cast<int>(onde.y) - h * kEscala / 2, w * kEscala, h * kEscala}, 1.0f, false});
}
