//
// O Modo Semestre aparecendo na tela de dificuldade.
//

#include "RevelacaoDoSemestre.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include <SDL_log.h>
#include <SDL_scancode.h>

#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawFaiscasComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawTrilhaDoSemestreComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Entrada/Painel.h"
#include "../Interface/Conforto.h"
#include "../Interface/Destaque.h"
#include "../Interface/SemestreAparece.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/Game.h"

namespace {
    // Entre o veu (260) e a faixa (270 em diante) da tela, e por cima dela toda.
    constexpr int kOrdemDoFundo = 262;
    constexpr int kOrdemDasOndas = 265;
    constexpr int kOrdemDaFrente = 292;
    constexpr int kOrdemDosTextos = 295;

    const SDL_Color kOuro{255, 214, 90, 255};
    const SDL_Color kAzul{110, 190, 255, 255};
    const SDL_Color kBranco{255, 255, 255, 255};

    // ---- Os raios atras da faixa ----
    constexpr int kRaios = 10;
    constexpr float kAlcanceDosRaios = 900.0f;
    constexpr float kAberturaDoRaio = 0.13f;    ///< meio angulo (rad)
    constexpr float kGiroPorQuadro = 0.045f;
    constexpr float kQuadrosPorSegundo = 10.0f;
    constexpr Uint8 kForcaDosRaios = 30;
    constexpr int kLadoDosRaios = 8;

    // ---- A coluna de luz de cada prova que cai ----
    constexpr float kMeiaColuna = 16.0f;
    constexpr float kMeiaColunaDoCapelo = 32.0f;
    constexpr float kForcaDaColuna = 0.22f;
    constexpr int kDegrausDaColuna = 4;

    constexpr int kFaiscas = 18;
    constexpr int kConfetes = 70;

    /// Os sons das provas: uma nota acima da outra (Ferramentas/gerar_sons.py). Da oitava em diante, a ultima.
    constexpr int kNotas = 8;

    SDL_Color CorDe(const int k) { return k == 0 ? kOuro : k == 1 ? kAzul : kBranco; }

    SDL_Color ComAlfa(SDL_Color cor, const float alfa) {
        cor.a = static_cast<Uint8>(std::clamp(alfa, 0.0f, 1.0f) * 255.0f);
        return cor;
    }

    void Soltar(DrawLinhasComponent* onde, const std::vector<SemestreAparece::Pixel>& pixels) {
        for (const SemestreAparece::Pixel& p : pixels) {
            const auto meio = static_cast<float>(p.lado) / 2.0f;
            onde->Preencher(p.onde - Vector2(meio, meio), p.onde + Vector2(meio, meio), CorDe(p.cor));
        }
    }
}

RevelacaoDoSemestre::RevelacaoDoSemestre(Scene& cena, Font* fonte, DrawCaixaComponent* veu, const float veuDaFaixa,
                                         Faixa faixa)
    : mCena(cena), mVeu(veu), mVeuDaFaixa(veuDaFaixa), mFaixa(std::move(faixa))
{
    const Game* jogo = cena.GetGame();
    const auto largura = static_cast<float>(jogo->GetWindowWidth());
    const auto altura = static_cast<float>(jogo->GetWindowHeight());
    mMeio = Vector2(largura / 2.0f, altura / 2.0f);

    const auto acrescentar = [this](Actor* a) { mPecas.push_back({a, a->GetPosition()}); };
    acrescentar(mFaixa.caixa->GetOwner());
    acrescentar(mFaixa.trilha->GetOwner());
    for (const DrawTextComponent* t : mFaixa.textos) acrescentar(t->GetOwner());
    for (DrawTextComponent* n : mFaixa.numeros) {
        n->SetColor(Color::White);
        mLugarDosNumeros.push_back(n->GetOwner()->GetPosition());
    }

    const auto linhas = [&cena](const int ordem, const int lado) {
        auto* desenho = cena.AddActor(std::make_unique<Actor>(&cena))->AddComponent<DrawLinhasComponent>(ordem);
        desenho->DefinirPixels(lado, 0.0f);
        return desenho;
    };
    mFundo = linhas(kOrdemDoFundo, kLadoDosRaios);
    mFrente = linhas(kOrdemDaFrente, Destaque::kPixel);
    mOndas = cena.AddActor(std::make_unique<Actor>(&cena))
                 ->AddComponent<DrawFaiscasComponent>(mFaixa.largura, mFaixa.altura, kOuro, kFaiscas, kOrdemDasOndas);

    const auto texto = [&](const std::string& conteudo, const float y, const int tamanho, const Vector3& cor) {
        auto* t = CriarTexto(cena, fonte, conteudo, Vector2(mMeio.x, y), tamanho, 1100, tamanho + 10, kOrdemDosTextos);
        t->SetColor(cor);
        t->SetIsVisible(false);
        return t;
    };
    mTitulo = texto("NOVO MODO LIBERADO!", altura * 0.24f, 60, Color::Gold);
    mLugarDoTitulo = mTitulo->GetOwner()->GetPosition();
    mFrase = texto("Achou que o TCC era o fim? Falta um semestre inteiro, uma prova atrás da outra.",
                   altura * 0.665f, 24, Color::White);
    mAviso = CriarDica(cena, fonte, {{Painel::Jogador::Um, Painel::Botao::Um, "continuar"}}, Vector2(mMeio.x, altura * 0.80f), 24,
                       600, kOrdemDosTextos);
    mAviso->SetIsVisible(false);
    SDL_Log("DIFICULDADE: a revelacao do Modo Semestre.");
    Atualizar(0.0f);
}

bool RevelacaoDoSemestre::Terminou() const {
    return mDesdeOBotao >= SemestreAparece::kIda + SemestreAparece::kAssenta;
}

void RevelacaoDoSemestre::Processar(const Uint8* keyState) {
    bool apertou = keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    for (const Painel::Jogador quem : Painel::kJogadores) {
        apertou = apertou || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    }
    // A borda anda sempre: o botao que veio apertado do resultado da luta nao conta.
    const bool bateu = mBorda.Bateu(apertou);
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    if (bateu && !Indo() && mTempo >= SemestreAparece::Abre(quantas) + SemestreAparece::kPodeSeguir) {
        SonsDeMenu::Confirmar(mCena.GetGame());
        Seguir();
    }
}

void RevelacaoDoSemestre::Seguir() {
    mDesdeOBotao = 0.0f;
    for (DrawComponent* t : std::initializer_list<DrawComponent*>{mTitulo, mFrase, mAviso}) t->SetIsVisible(false);
}

void RevelacaoDoSemestre::Atualizar(const float deltaTime) {
    if (Terminou()) return;
    const float antes = mTempo;
    mTempo += deltaTime;
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    if (Indo()) {
        const float idaAntes = mDesdeOBotao;
        mDesdeOBotao += deltaTime;
        if (idaAntes < SemestreAparece::kIda && mDesdeOBotao >= SemestreAparece::kIda) SonsDeMenu::Mudar(mCena.GetGame());
    }
    else if (mTempo >= SemestreAparece::Abre(quantas) + SemestreAparece::kSegueSozinha) Seguir();

    TocarOsSons(antes, mTempo);
    MoverAFaixa(mTempo);
    DesenharOFundo(mTempo);
    DesenharAFrente(mTempo);
    if (!Terminou()) return;

    // A faixa ja e a da tela: so o que era da revelacao sai de cena.
    mFaixa.trilha->SetChegadas({});
    for (const DrawComponent* d : std::initializer_list<const DrawComponent*>{mFundo, mFrente, mOndas, mTitulo, mFrase, mAviso}) {
        d->GetOwner()->SetState(ActorState::Destroy);
    }
}

void RevelacaoDoSemestre::TocarOsSons(const float antes, const float agora) {
    auto* audio = mCena.GetGame()->GetAudio();
    if (!audio) return;
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    const auto passou = [&](const float quando) { return antes < quando && agora >= quando; };
    for (int k = 0; k < quantas; ++k) {
        if (passou(SemestreAparece::Pousa(k, quantas))) {
            audio->PlaySound("prova" + std::to_string(std::min(k + 1, kNotas)) + ".wav", false);
        }
    }
    if (passou(SemestreAparece::Abre(quantas))) audio->PlaySound("semestre.wav", false);
}

void RevelacaoDoSemestre::MoverAFaixa(const float t) {
    using namespace SemestreAparece;
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    const float ida = Ida(mDesdeOBotao);
    // Do meio da tela ao lugar dela, em pixels inteiros, mais o tranco de cada pouso.
    const float subida = std::round((mMeio.y - mFaixa.lugar.y) * (1.0f - ida) / static_cast<float>(Destaque::kPixel)) *
                         static_cast<float>(Destaque::kPixel);
    const Vector2 desvio(0.0f, subida + Tranco(t, quantas));

    for (const Peca& p : mPecas) p.ator->SetPosition(p.lugar + desvio);
    mOndas->GetOwner()->SetPosition(mFaixa.lugar + desvio);

    std::vector<Chegada> chegadas;
    for (int k = 0; k <= quantas; ++k) chegadas.push_back(ChegadaDe(k, t, quantas));
    for (int k = 0; k < quantas; ++k) {
        const auto i = static_cast<size_t>(k);
        mFaixa.numeros[i]->SetIsVisible(chegadas[i].entrou);
        mFaixa.numeros[i]->GetOwner()->SetPosition(mLugarDosNumeros[i] + desvio - Vector2(0.0f, chegadas[i].altura));
    }

    // A janela cresce dos dois lados: larguras e alturas pares de pixels.
    const auto par = [](const float x) {
        constexpr int kDois = 2 * Destaque::kPixel;
        return std::max(kDois, static_cast<int>(std::lround(x / static_cast<float>(kDois))) * kDois);
    };
    const Janela janela = JanelaEm(t, quantas);
    const bool aberta = Aberta(t, quantas);
    mFaixa.caixa->SetIsVisible(janela.largura > 0.0f);
    mFaixa.caixa->SetTamanho(aberta ? mFaixa.largura : par(janela.largura * static_cast<float>(mFaixa.largura)),
                             aberta ? mFaixa.altura : par(janela.altura * static_cast<float>(mFaixa.altura)));
    mFaixa.caixa->SetFoco(aberta ? 1.0f : 0.0f, Destaque::Pulso(t));
    for (DrawTextComponent* texto : mFaixa.textos) texto->SetIsVisible(aberta);

    const float desdeQueAbriu = t - Abre(quantas);
    mFaixa.trilha->SetFoco(1.0f);
    mFaixa.trilha->SetTempo(std::max(0.0f, desdeQueAbriu - 0.5f));
    mFaixa.trilha->SetChegadas(std::move(chegadas));
    mOndas->SetIsVisible(desdeQueAbriu >= 0.0f);
    mOndas->SetOndas(desdeQueAbriu);
    mOndas->SetTempo(t);
    mOndas->SetForca(aberta ? 1.0f : 0.0f);
    // O selo e as faiscas de novidade sao da faixa no lugar dela.
    for (Actor* a : mFaixa.novidade) {
        if (auto* desenho = a->GetComponent<DrawComponent>()) desenho->SetIsVisible(ida >= 1.0f);
    }

    mVeu->SetFundo({0, 0, 0, static_cast<Uint8>(255.0f * Veu(t, ida, mVeuDaFaixa))});

    if (Indo()) return;
    const float alto = AlturaDoTitulo(t, quantas);
    mTitulo->SetIsVisible(alto >= 0.0f);
    mTitulo->GetOwner()->SetPosition(mLugarDoTitulo - Vector2(0.0f, std::max(0.0f, alto)));
    mFrase->SetIsVisible(alto == 0.0f);
    mAviso->SetIsVisible(Aviso(t, quantas));
}

void RevelacaoDoSemestre::DesenharOFundo(const float t) {
    using namespace SemestreAparece;
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    mFundo->Limpar();

    // Os raios: saem do meio com a faixa aberta, giram aos trancos e somem na ida.
    if (Aberta(t, quantas) && !Indo()) {
        const float giro = kGiroPorQuadro * std::floor(t * kQuadrosPorSegundo);
        SDL_Color cor = kAzul;
        cor.a = kForcaDosRaios;
        for (int k = 0; k < kRaios; ++k) {
            const float angulo = giro + Math::TwoPi * static_cast<float>(k) / static_cast<float>(kRaios);
            const auto ponta = [&](const float a) { return mMeio + Vector2(std::cos(a), std::sin(a)) * kAlcanceDosRaios; };
            mFundo->Triangulo(mMeio, ponta(angulo - kAberturaDoRaio), ponta(angulo + kAberturaDoRaio), cor);
        }
    }

    // Cada prova desce por uma coluna de luz, da cor dela, que afina em degraus depois do pouso.
    const Vector2 trilha = mFaixa.trilha->GetOwner()->GetPosition();
    for (int k = 0; k <= quantas; ++k) {
        const Chegada c = ChegadaDe(k, t, quantas);
        const float forca = !c.entrou ? 0.0f : c.pousou ? Destaque::EmPassos(c.estalo, kDegrausDaColuna) : 1.0f;
        if (forca <= 0.0f) continue;
        const float meia = std::round((k == quantas ? kMeiaColunaDoCapelo : kMeiaColuna) * forca /
                                      static_cast<float>(Destaque::kPixel)) * static_cast<float>(Destaque::kPixel);
        const Vector2 pe = trilha + DrawTrilhaDoSemestreComponent::LugarDaProva(k, quantas) - Vector2(0.0f, c.altura);
        const SDL_Color cor = mFaixa.trilha->CorDe(k);
        mFundo->Preencher(Vector2(pe.x - meia, 0.0f), Vector2(pe.x + meia, pe.y), ComAlfa(cor, kForcaDaColuna));
        mFundo->Preencher(Vector2(pe.x - meia / 2.0f, 0.0f), Vector2(pe.x + meia / 2.0f, pe.y), ComAlfa(cor, kForcaDaColuna));
    }

    // A poeira de cada pouso, no pe da prova; e a da faixa, nas duas pontas, quando chega ao lugar.
    for (int k = 0; k <= quantas; ++k) {
        const Vector2 lugar = DrawTrilhaDoSemestreComponent::LugarDaProva(k, quantas);
        Soltar(mFundo, Poeira(trilha + Vector2(lugar.x, 26.0f), t - Pousa(k, quantas)));
    }
    const float desdeQueChegou = mDesdeOBotao - kIda;
    for (const float lado : {-0.5f, 0.5f}) {
        Soltar(mFundo, Poeira(mFaixa.lugar + Vector2(lado * static_cast<float>(mFaixa.largura),
                                                     static_cast<float>(mFaixa.altura) / 2.0f), desdeQueChegou));
    }
}

void RevelacaoDoSemestre::DesenharAFrente(const float t) {
    using namespace SemestreAparece;
    const int quantas = static_cast<int>(mFaixa.numeros.size());
    mFrente->Limpar();
    Soltar(mFrente, Confete(mMeio, static_cast<float>(mFaixa.largura), t - Abre(quantas), kConfetes));
    if (const float clarao = Clarao(t, quantas); clarao > 0.0f) {
        mFrente->Preencher(Vector2::Zero, mMeio * 2.0f, ComAlfa(kBranco, Conforto::Clarao(clarao)));
    }
}
