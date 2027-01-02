//
// A pausa da batalha, no computador.
//

#include "PausaDaBatalha.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>

#include "BarraDoVolume.h"
#include "../PainelDeMenu.h"
#include "../PainelDeOpcoes.h"
#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/Game.h"

namespace {
    /// O rodape de sempre, e o das linhas que se ajustam pelos lados do manche.
    std::vector<Painel::Acao> RodapeDaPausa(const bool ajusta) {
        std::vector<Painel::Acao> acoes{Painel::Manche(Painel::Jogador::Um, "escolher", Painel::kCimaEBaixo)};
        if (ajusta) acoes.push_back(Painel::Manche(Painel::Jogador::Um, "ajustar", Painel::kParaOsLados));
        acoes.emplace_back(Painel::Jogador::Um, Painel::Botao::Um, "confirmar");
        acoes.push_back(Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Start, "continuar"));
        return acoes;
    }

    const SDL_Color kBranco{235, 240, 255, 255};
    const SDL_Color kOuro{255, 214, 90, 255};
    const SDL_Color kVermelho{255, 70, 60, 255};
}

PausaDaBatalha::PausaDaBatalha(Scene& cena, Font* fonte, const SDL_FRect& campo,
                               const bool noSemestre, const bool naFinal)
    : mCena(cena), mFonte(fonte) {
    // No semestre, a prova nao se refaz: continuar, mexer nas opcoes ou trancar o semestre.
    if (noSemestre) {
        mOpcoes = {Pausa::Opcao::Continuar, Pausa::Opcao::Opcoes, Pausa::Opcao::Sair};
        // Na prova final, sair no meio e perder nela (Semestre::Andamento::PerdeuNaFinal).
        mTextoDoSair = naFinal ? "Desistir e perder a prova" : "Trancar o semestre";
    } else {
        mOpcoes.assign(std::begin(Pausa::kOpcoes), std::end(Pausa::kOpcoes));
    }
    // O painel de sempre, com as opcoes dele: o rodape sai do painel, como o de toda tela (Painel.h).
    mAberto = &PainelCom(0);

    // O numero da contagem, no meio do campo, sobre uma placa escura pequena.
    auto numero = std::make_unique<Actor>(&cena);
    numero->SetPosition(Vector2(campo.x + campo.w / 2.0f, campo.y + campo.h / 2.0f));
    numero->AddComponent<DrawCaixaComponent>(130, 130, SDL_Color{120, 140, 180, 230}, SDL_Color{12, 13, 17, 200},
                                             3, kOrdem)->SetIsVisible(false);
    auto* texto = numero->AddComponent<DrawTextComponent>(" ", fonte, 110, 110, 72, kOrdem + 1);
    texto->SetAjustarAoTexto(true);
    texto->SetIsVisible(false);
    mNumero = cena.AddActor(std::move(numero));

    // As barras e o cadeado das linhas do chefe, por cima dos textos do painel.
    auto desenho = std::make_unique<Actor>(&cena);
    mDesenho = desenho->AddComponent<DrawLinhasComponent>(kOrdem + 4);
    cena.AddActor(std::move(desenho));
}

PausaDaBatalha::~PausaDaBatalha() = default;

Pausa::Opcao PausaDaBatalha::Escolhida() const {
    if (mMenu.selecionada < 0 || mMenu.selecionada >= Quantas()) return Pausa::Opcao::Continuar;
    return mOpcoes[static_cast<size_t>(mMenu.selecionada)];
}

PainelDeMenu& PausaDaBatalha::PainelCom(const size_t extras) {
    auto& p = mPaineis[extras];
    if (!p) {
        std::vector<std::string> opcoes;
        for (const Pausa::Opcao o : mOpcoes) {
            opcoes.emplace_back(o == Pausa::Opcao::Sair && !mTextoDoSair.empty() ? mTextoDoSair : Pausa::Texto(o));
        }
        for (size_t k = 0; k < extras; ++k) opcoes.emplace_back(" ");
        PainelDeMenu::Medidas medidas;
        medidas.ordem = kOrdem;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaJustaParaOpcoes(static_cast<int>(opcoes.size()));
        p = std::make_unique<PainelDeMenu>(mCena, mFonte, "PAUSA", opcoes, RodapeDaPausa(extras > 0), 0, medidas);
    }
    return *p;
}

PainelDeMenu& PausaDaBatalha::SubmenuCom(const size_t linhas) {
    auto& p = mSubmenus[linhas];
    if (!p) {
        PainelDeMenu::Medidas medidas;
        medidas.ordem = kOrdem;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaParaOpcoes(static_cast<int>(linhas));
        p = std::make_unique<PainelDeMenu>(mCena, mFonte, " ", std::vector<std::string>(linhas, " "),
                                           RodapeDaPausa(true), 0, medidas);
    }
    return *p;
}

void PausaDaBatalha::Abrir(ExtrasDaPausa* extras) {
    Pausa::Abrir(mMenu);
    mRetomada = 0.0f;
    MostrarNumero(false);
    mExtras = extras;
    mSubmenu = -1;
    mTremor = 0.0f;
    if (mSubAberto) mSubAberto->Mostrar(false);
    mSubAberto = nullptr;

    // Quem estava segurando o manche ou o tiro quando pausou nao anda no menu por isso.
    mLeitor.Segurar();

    LerAsLinhas();
    mAberto->Selecionar(mMenu.selecionada);
    mAberto->Mostrar(true);
    Desenhar();
}

void PausaDaBatalha::LerAsLinhas() {
    mLinhas = mExtras ? mExtras->LinhasDaPausa() : std::vector<ExtrasDaPausa::Linha>{};
    PainelDeMenu& painel = PainelCom(mLinhas.size());
    if (&painel != mAberto) {
        // As linhas mudaram de quantidade (outra etapa): o painel e outro.
        const bool visivel = mMenu.aberto && mSubmenu < 0;
        if (mAberto) mAberto->Mostrar(false);
        mAberto = &painel;
        mAberto->Mostrar(visivel);
    }
    const float meia = PainelDeMenu::MeiaLarguraDaSelecao();
    for (size_t k = 0; k < mLinhas.size(); ++k) {
        const int i = Quantas() + static_cast<int>(k);
        painel.SetOpcao(i, mLinhas[k].texto);
        painel.DeslocarOpcao(i, mLinhas[k].volume >= 0 ? BarraDoVolume::Arrumar(painel.OndeDaOpcao(i), meia).dxDoTexto : 0.0f);
    }
    const int quantas = Quantas() + static_cast<int>(mLinhas.size());
    if (mMenu.selecionada >= quantas) mMenu.selecionada = 0;

    if (mSubmenu < 0 || !mExtras) return;
    mOpcoesDoSub = mExtras->OpcoesDe(mSubmenu);
    PainelDeMenu& sub = SubmenuCom(mOpcoesDoSub.size() + 1);
    if (&sub != mSubAberto) {
        if (mSubAberto) mSubAberto->Mostrar(false);
        mSubAberto = &sub;
        mSubAberto->Mostrar(mMenu.aberto);
    }
    sub.SetTitulo(mExtras->TituloDe(mSubmenu), Vector3(1.0f, 1.0f, 1.0f));
    for (size_t k = 0; k < mOpcoesDoSub.size(); ++k) sub.SetOpcao(static_cast<int>(k), mOpcoesDoSub[k].texto);
    sub.SetOpcao(static_cast<int>(mOpcoesDoSub.size()), "Voltar");
    mFocoNoSub = std::clamp(mFocoNoSub, 0, static_cast<int>(mOpcoesDoSub.size()));
}

PausaDaBatalha::Pedido PausaDaBatalha::Processar(const Uint8* keyState, const bool escNovo,
                                                 const bool selectNovo) {
    if (mNasOpcoes) {
        if (mOpcoesDaMaquina->Processar(keyState) || (escNovo && mOpcoesDaMaquina->Voltar())) FecharAsOpcoes();
        return Pedido::Nada;
    }
    const LeitorDoMenu::Batidas b = mLeitor.Ler(keyState);
    if (escNovo) {
        Fechar();
        return Pedido::Nada;
    }
    if (selectNovo) {
        AbrirAsOpcoes();
        return Pedido::Nada;
    }
    if (mSubmenu >= 0) {
        ProcessarOSubmenu(b);
        return Pedido::Nada;
    }
    const int quantas = Quantas() + static_cast<int>(mLinhas.size());
    if (b.cima) Pausa::Mover(mMenu, -1, quantas);
    if (b.baixo) Pausa::Mover(mMenu, 1, quantas);
    if (b.cima || b.baixo) Tocar("toque.wav");
    mAberto->Selecionar(mMenu.selecionada);

    // Uma linha do chefe: os lados ajustam, e o confirmar abaixa um passo (ou abre o submenu).
    const int extra = mMenu.selecionada - Quantas();
    if (extra >= 0 && extra < static_cast<int>(mLinhas.size())) {
        const ExtrasDaPausa::Linha& l = mLinhas[static_cast<size_t>(extra)];
        if (l.ajustavel && (b.esquerda || b.direita)) Ajustar(extra, -1, b.esquerda ? -1 : 1);
        else if (b.confirmar && l.abre) AbrirOSubmenu(extra);
        else if (b.confirmar && l.ajustavel) Ajustar(extra, -1, -1);
        return Pedido::Nada;
    }
    if (!b.confirmar) return Pedido::Nada;

    switch (Escolhida()) {
        case Pausa::Opcao::Continuar:
            Fechar();
            break;
        case Pausa::Opcao::Opcoes:
            AbrirAsOpcoes();
            break;
        case Pausa::Opcao::Recomecar:
            return Pedido::Recomecar;
        case Pausa::Opcao::Sair:
            return Pedido::Sair;
    }
    return Pedido::Nada;
}

void PausaDaBatalha::AbrirAsOpcoes() {
    if (!mMenu.aberto || mNasOpcoes) return;
    if (!mOpcoesDaMaquina) {
        mOpcoesDaMaquina = std::make_unique<PainelDeOpcoes>(mCena, mFonte, PainelDeOpcoes::Lugar::Pausa, kOrdem);
    }
    mNasOpcoes = true;
    mAberto->Mostrar(false);
    if (mSubAberto) mSubAberto->Mostrar(false);
    mOpcoesDaMaquina->Mostrar(true);
    Desenhar();
    Tocar("toque.wav");
}

void PausaDaBatalha::FecharAsOpcoes() {
    mNasOpcoes = false;
    mOpcoesDaMaquina->Mostrar(false);
    // De volta ao que estava aberto; o botao que fechou as opcoes nao escolhe nada nele.
    mLeitor.Segurar();
    (mSubAberto ? mSubAberto : mAberto)->Mostrar(true);
    Desenhar();
    Tocar("toque.wav");
}

void PausaDaBatalha::AbrirOSubmenu(const int linha) {
    if (!mExtras) return;
    mSubmenu = linha;
    mFocoNoSub = 0;
    LerAsLinhas();
    mAberto->Mostrar(false);
    if (mSubAberto) {
        mSubAberto->Selecionar(mFocoNoSub);
        mSubAberto->Mostrar(true);
    }
    Tocar("toque.wav");
}

void PausaDaBatalha::FecharOSubmenu() {
    if (mSubAberto) mSubAberto->Mostrar(false);
    mSubAberto = nullptr;
    // De volta a pausa, na linha que abriu o submenu.
    mMenu.selecionada = Quantas() + mSubmenu;
    mSubmenu = -1;
    LerAsLinhas();
    mAberto->Selecionar(mMenu.selecionada);
    mAberto->Mostrar(true);
    Tocar("toque.wav");
}

void PausaDaBatalha::ProcessarOSubmenu(const LeitorDoMenu::Batidas& b) {
    const int quantas = static_cast<int>(mOpcoesDoSub.size()) + 1;
    if (b.cima) mFocoNoSub = (mFocoNoSub + quantas - 1) % quantas;
    if (b.baixo) mFocoNoSub = (mFocoNoSub + 1) % quantas;
    if (b.cima || b.baixo) Tocar("toque.wav");
    if (mSubAberto) mSubAberto->Selecionar(mFocoNoSub);
    if (mFocoNoSub == quantas - 1) {
        if (b.confirmar) FecharOSubmenu();
        return;
    }
    const ExtrasDaPausa::Linha& l = mOpcoesDoSub[static_cast<size_t>(mFocoNoSub)];
    if (!l.ajustavel) return;
    if (b.esquerda || b.direita) Ajustar(mSubmenu, mFocoNoSub, b.esquerda ? -1 : 1);
    else if (b.confirmar) Ajustar(mSubmenu, mFocoNoSub, -1);
}

void PausaDaBatalha::Ajustar(const int linha, const int sub, const int passo) {
    if (!mExtras) return;
    const ExtrasDaPausa::Resposta r = mExtras->Ajustar(linha, sub, passo);
    if (r.travou) {
        // O cadeado: ele treme, fica vermelho e faz o som da tranca.
        mTremor = kTremorDoCadeado;
        mTremeEm = sub >= 0 ? sub : linha;
        mTremeNoSub = sub >= 0;
        Tocar("cadeado.wav");
    } else if (r.mudou) {
        Tocar("toque.wav");
    }
    LerAsLinhas();
    Desenhar();
}

bool PausaDaBatalha::Avancar(const float deltaTime) {
    if (mMenu.aberto) {
        mBrilho += deltaTime;
        mTremor = std::max(0.0f, mTremor - deltaTime);
        Desenhar();
    }
    if (!Retomando()) return false;
    mRetomada -= deltaTime;
    if (Retomando()) {
        mNumero->GetComponent<DrawTextComponent>()->SetText(std::to_string(Pausa::Contagem(mRetomada)));
        return false;
    }
    mRetomada = 0.0f;
    MostrarNumero(false);
    return true;
}

Actor* PausaDaBatalha::NumeroDaBarra(const size_t k) {
    while (mNumerosDasBarras.size() <= k) {
        mNumerosDasBarras.push_back(CriarTexto(mCena, mFonte, " ", Vector2::Zero, 34, 60, 42, kOrdem + 4)->GetOwner());
    }
    return mNumerosDasBarras[k];
}

void PausaDaBatalha::Desenhar() {
    if (!mDesenho) return;
    mDesenho->Limpar();
    for (Actor* n : mNumerosDasBarras) n->GetComponent<DrawTextComponent>()->SetIsVisible(false);
    if (!mMenu.aberto || mNasOpcoes) return;
    const float meia = PainelDeMenu::MeiaLarguraDaSelecao();

    if (mSubmenu >= 0 && mSubAberto) {
        // O submenu: as setas na linha em foco, e o cadeado de quem esta no piso.
        for (size_t k = 0; k < mOpcoesDoSub.size(); ++k) {
            const ExtrasDaPausa::Linha& l = mOpcoesDoSub[k];
            const Vector2 meio = mSubAberto->OndeDaOpcao(static_cast<int>(k));
            const BarraDoVolume::NaLinha onde = BarraDoVolume::Arrumar(meio, meia);
            const bool treme = mTremor > 0.0f && mTremeNoSub && mTremeEm == static_cast<int>(k);
            if (l.ajustavel && static_cast<int>(k) == mFocoNoSub) {
                BarraDoVolume::Setas(*mDesenho, onde.setaEsquerda, onde.setaDireita, kBranco, !l.desce, !l.sobe);
            }
            if (l.travada || treme) {
                const float sacode = treme ? 3.0f * std::sin(mTremor * 70.0f) : 0.0f;
                BarraDoVolume::Cadeado(*mDesenho, meio + Vector2(meia - 22.0f + sacode, -3.0f), treme ? kVermelho : kOuro);
            }
        }
        return;
    }
    if (!mAberto) return;
    size_t barras = 0;
    for (size_t k = 0; k < mLinhas.size(); ++k) {
        const ExtrasDaPausa::Linha& l = mLinhas[k];
        const int i = Quantas() + static_cast<int>(k);
        const Vector2 meio = mAberto->OndeDaOpcao(i);
        const BarraDoVolume::NaLinha onde = BarraDoVolume::Arrumar(meio, meia);
        const bool treme = mTremor > 0.0f && !mTremeNoSub && mTremeEm == static_cast<int>(k);
        if (l.volume >= 0) {
            BarraDoVolume::Desenhar(*mDesenho, onde.barra, l.volume, l.maximo, l.piso, l.travada, mBrilho, treme ? mTremor : 0.0f);
            Actor* numero = NumeroDaBarra(barras++);
            numero->SetPosition(onde.numero);
            auto* t = numero->GetComponent<DrawTextComponent>();
            t->SetText(std::to_string(l.volume));
            t->SetColor(l.volume >= l.maximo ? Vector3(1.0f, 0.45f, 0.4f) : Vector3(1.0f, 1.0f, 1.0f));
            t->SetIsVisible(true);
        }
        if (i != mMenu.selecionada) continue;
        if (l.ajustavel) BarraDoVolume::Setas(*mDesenho, onde.setaEsquerda, onde.setaDireita, kBranco, !l.desce, !l.sobe);
        if (l.abre) {
            // O submenu: a seta para dentro, no fim da moldura.
            const Vector2 p = meio + Vector2(meia - 26.0f, 0.0f);
            for (int e = 0; e < 3; ++e) {
                const float o = static_cast<float>(e);
                mDesenho->Acrescentar(p + Vector2(-6.0f + o, -9.0f), p + Vector2(3.0f + o, 0.0f), kOuro);
                mDesenho->Acrescentar(p + Vector2(3.0f + o, 0.0f), p + Vector2(-6.0f + o, 9.0f), kOuro);
            }
        }
    }
}

void PausaDaBatalha::Tocar(const char* som) const {
    if (mCena.GetGame() && mCena.GetGame()->GetAudio()) mCena.GetGame()->GetAudio()->PlaySound(som, false);
}

void PausaDaBatalha::Fechar() {
    Pausa::Fechar(mMenu);
    if (mAberto) mAberto->Mostrar(false);
    if (mSubAberto) mSubAberto->Mostrar(false);
    mSubAberto = nullptr;
    mSubmenu = -1;
    Desenhar();
    // Fechada, a pausa nao guarda o chefe: ele pode sair de cena antes da proxima (Abrir o recebe de novo).
    mExtras = nullptr;
    mLinhas.clear();
    mOpcoesDoSub.clear();

    // A luta nao volta ainda.
    mRetomada = Pausa::kRetomada;
    mNumero->GetComponent<DrawTextComponent>()->SetText(std::to_string(Pausa::Contagem(mRetomada)));
    MostrarNumero(true);
}

void PausaDaBatalha::MostrarNumero(const bool visivel) {
    mNumero->GetComponent<DrawCaixaComponent>()->SetIsVisible(visivel);
    mNumero->GetComponent<DrawTextComponent>()->SetIsVisible(visivel);
}
