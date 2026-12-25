//
// O que falta para abrir a optativa: o painel ao lado do cartao, na selecao de fases.
//

#include "PainelDaOptativa.h"

#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

PainelDaOptativa::PainelDaOptativa(Scene& cena, Font* fonte) : mCena(cena), mGame(cena.GetGame()), mFonte(fonte) {
    const float topo = kY - kAltura / 2.0f;
    const float esquerda = kX - kLargura / 2.0f;
    const auto caixa = [&](const Vector2& onde, const float w, const float h, const SDL_Color& moldura,
                           const SDL_Color& fundo, const int espessura, const int ordem) {
        auto* c = CriarCaixa(mCena, onde, w, h, moldura, fundo, espessura, ordem);
        mAtores.push_back(c->GetOwner());
        return c;
    };
    const auto texto = [&](const Vector2& onde, const int tamanho, const int largura, const Vector3& cor,
                           const bool aEsquerda) {
        auto* dc = CriarTexto(mCena, mFonte, " ", onde, tamanho, largura, tamanho + 8, kOrdem + 3);
        dc->SetColor(cor);
        dc->SetAEsquerda(aEsquerda);
        mAtores.push_back(dc->GetOwner());
        return dc->GetOwner();
    };

    const SDL_Color ouro{255, 214, 72, 235};
    caixa(Vector2(kX, kY), kLargura, kAltura, ouro, SDL_Color{16, 18, 32, 230}, 2, kOrdem);
    caixa(Vector2(kX, topo + 14.0f), kLargura, 28.0f, ouro, ouro, 0, kOrdem + 1);
    mTitulo = texto(Vector2(kX, topo + 14.0f), 17, static_cast<int>(kLargura) - 20,
                    Vector3(0.12f, 0.09f, 0.02f), false);

    // O que a optativa pede: uma marca e uma linha por item, e a do que e o desafio. A altura de cada
    // uma sai em Mostrar, porque so alguns itens tem explicacao.
    const int larguraDoItem = static_cast<int>(kLargura) - 60;
    for (int k = 0; k < kItens; ++k) {
        const float y = topo + kPrimeiroItem + kEntreItens * static_cast<float>(k);
        mMarcas.push_back(caixa(Vector2(esquerda + 24.0f, y), 14.0f, 14.0f, SDL_Color{0, 0, 0, 0}, SDL_Color{0, 0, 0, 0}, 2,
                                kOrdem + 2));
        mItens.push_back(texto(Vector2(esquerda + 40.0f + static_cast<float>(larguraDoItem) / 2.0f, y), 16, larguraDoItem,
                               Color::White, true));
        mExplicacoes.push_back(texto(Vector2(mItens.back()->GetPosition().x, y), 14, larguraDoItem,
                                     Color::LightYellow, true));
    }
    mPremio = texto(Vector2(kX, topo + kAltura - 20.0f), 14, static_cast<int>(kLargura) - 24,
                    Color::LightGreen, false);
    MostrarAtores(mAtores, false);
}

bool PainelDaOptativa::Trancada(const Game& game, const int materia) {
    const Materias::Materia* m = Materias::Carregadas().Por(materia);
    return m && m->optativa && !m->secreta && !game.FechadaPara(materia).empty();
}

void PainelDaOptativa::Mostrar(const int materia) {
    const bool vale = Trancada(*mGame, materia);
    MostrarAtores(mAtores, vale);
    if (!vale) return;

    // A lista e a de quem ainda nao abriu a optativa (na dupla, o primeiro deles).
    const Materias::Lista& materias = Materias::Carregadas();
    const size_t aluno = mGame->FechadaPara(materia).front();
    EscreverTexto(mTitulo, std::string("PARA ABRIR A OPTATIVA") +
                               (mGame->QuantosJogadores() > 1 ? "  ·  J" + std::to_string(aluno + 1) : std::string()),
                  Vector3(0.12f, 0.09f, 0.02f));
    const std::vector<Materias::ItemDaExigencia> itens = materias.Itens(materia, mGame->Sessoes()[aluno].progresso);
    float y = kY - kAltura / 2.0f + kPrimeiroItem;
    for (size_t k = 0; k < mItens.size(); ++k) {
        const bool tem = k < itens.size();
        if (auto* dc = mItens[k]->GetComponent<DrawTextComponent>()) dc->SetIsVisible(tem);
        mMarcas[k]->SetIsVisible(tem);
        const bool explica = tem && !itens[k].explicacao.empty();
        if (auto* dc = mExplicacoes[k]->GetComponent<DrawTextComponent>()) dc->SetIsVisible(explica);
        if (!tem) continue;
        mMarcas[k]->GetOwner()->SetPosition(Vector2(mMarcas[k]->GetOwner()->GetPosition().x, y));
        mItens[k]->SetPosition(Vector2(mItens[k]->GetPosition().x, y));
        if (explica) {
            mExplicacoes[k]->SetPosition(Vector2(mExplicacoes[k]->GetPosition().x, y + kAteAExplicacao));
            EscreverTexto(mExplicacoes[k], itens[k].explicacao, Color::LightYellow);
        }
        y += kEntreItens + (explica ? kAlturaDaExplicacao : 0.0f);
        const bool ok = itens[k].cumprido;
        EscreverTexto(mItens[k], itens[k].texto, ok ? Color::LightGreen : Color::LightPink);
        // Cumprido: o quadrado cheio, verde. Faltando: so a borda, rosa.
        mMarcas[k]->SetMoldura(ok ? SDL_Color{60, 170, 90, 255} : SDL_Color{255, 150, 170, 255});
        mMarcas[k]->SetFundo(ok ? SDL_Color{110, 230, 140, 255} : SDL_Color{20, 18, 30, 255});
    }

    // O premio: o professor dela vira orientador do TCC.
    const Materias::Materia* m = materias.Por(materia);
    EscreverTexto(mPremio,
                  "Prêmio: o Prof. " + (m ? m->professor : std::string()) + " vira seu orientador no TCC",
                  Color::LightGreen);
}
