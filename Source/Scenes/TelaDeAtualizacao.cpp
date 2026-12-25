//
// A telinha que atualiza o jogo ao abrir.
//

#include "TelaDeAtualizacao.h"

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/ProgressBarComponent.h"
#include "../Entrada/Painel.h"
#include "../Motor/Atualizador.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    constexpr int kOrdem = 200;
    constexpr float kLargura = 760.0f;
    constexpr float kAltura = 320.0f;
    constexpr int kMargem = 40;
    constexpr int kMoldura = 3;
    constexpr int kAlturaDaBarra = 28;

    /// Sem nenhum byte novo por este tempo, a internet caiu.
    constexpr float kSegundosParado = 20.0f;
    /// Extrair leva poucos segundos; o limite e folgado para um disco lento com antivirus.
    constexpr float kSegundosPreparando = 120.0f;
    constexpr float kSegundosDoAviso = 2.5f;
    /// O "abrindo" aparece antes de a janela se fechar.
    constexpr float kSegundosAbrindo = 0.6f;

    const Vector3 kDourado(1.0f, 0.86f, 0.42f);
    const Vector3 kClaro(0.92f, 0.94f, 1.0f);
}

TelaDeAtualizacao::TelaDeAtualizacao(Game* game)
    : Scene(game, SceneType::Atualizacao),
      mAtualizador(*game->AtualizadorDoJogo()),
      mFonte(std::make_unique<Font>()),
      mParado(kSegundosParado),
      mPreparando(kSegundosPreparando),
      mAviso(kSegundosDoAviso)
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

TelaDeAtualizacao::~TelaDeAtualizacao() = default;

void TelaDeAtualizacao::Load() {

    CriarFundoDoCorredor(*this);
    const Vector2 meio(static_cast<float>(mGame->GetWindowWidth()) / 2.0f, static_cast<float>(mGame->GetWindowHeight()) / 2.0f);
    const int largura = static_cast<int>(kLargura) - 2 * kMargem;
    CriarCaixa(*this, meio, kLargura, kAltura, SDL_Color{120, 140, 180, 230}, SDL_Color{12, 13, 17, 235}, kMoldura, kOrdem);

    const auto texto = [&](const std::string& conteudo, const float dy, const int tamanho, const Vector3& cor) {
        Actor* ator = CriarTexto(*this, mFonte.get(), conteudo, meio + Vector2(0.0f, dy), tamanho, largura, 2 * tamanho,
                                 kOrdem + 2)->GetOwner();
        EscreverTexto(ator, conteudo, cor);
        return ator;
    };
    texto("ATUALIZANDO O JOGO", -108.0f, 36, kDourado);
    texto("Da versão " + mAtualizador.DaPasta().numero + " para a " + mAtualizador.Publicada().numero, -52.0f, 24, kClaro);

    auto barra = std::make_unique<Actor>(this);
    // A barra se posiciona pelo canto de cima, a esquerda.
    barra->SetPosition(meio + Vector2(-static_cast<float>(largura) / 2.0f, -10.0f));
    mBarra = barra->AddComponent<ProgressBarComponent>(kOrdem + 1);
    mBarra->SetSize(largura, kAlturaDaBarra);
    mBarra->SetGradientColors(SDL_Color{34, 38, 54, 255}, SDL_Color{70, 120, 220, 255}, SDL_Color{90, 200, 130, 255});
    AddActor(std::move(barra));

    mAndamento = texto("Procurando o download...", 52.0f, 22, kClaro);
    mRodape = CriarRodapeDaPlaca(*this, mFonte.get(),
                                 {{Painel::Jogador::Um, Painel::Botao::Dois, "jogar sem atualizar"}},
                                 meio + Vector2(0.0f, kAltura / 2.0f), static_cast<int>(kLargura), kMoldura, kOrdem + 2);

    if (!mAtualizador.Baixar()) Falhar();
}

void TelaDeAtualizacao::Dizer(const std::string& texto) { EscreverTexto(mAndamento, texto, kClaro); }

void TelaDeAtualizacao::OnProcessInput(const Uint8* keyState) {
    const bool pular = mBordaPular.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois) ||
                                         Painel::Apertado(keyState, Painel::Jogador::Dois, Painel::Botao::Dois) ||
                                         keyState[SDL_SCANCODE_ESCAPE] != 0);
    // Com a troca ja entregue ao atualizador, nao ha mais o que pular.
    if (pular && (mFase == Fase::Baixando || mFase == Fase::Falhou)) Seguir();
}

void TelaDeAtualizacao::OnUpdate(const float deltaTime) {
    switch (mFase) {
        case Fase::Baixando:
            Baixar(deltaTime);
            break;
        case Fase::Abrindo:
            if (!mAviso.Passou(deltaTime, true)) break;
            if (mAtualizador.Trocar()) {
                mFase = Fase::Saindo;
                mGame->Quit();
            } else {
                Falhar();
            }
            break;
        case Fase::Falhou:
            if (mAviso.Passou(deltaTime, true)) Seguir();
            break;
        case Fase::Saindo:
            break;
    }
}

void TelaDeAtualizacao::Baixar(const float deltaTime) {
    const Atualizador::Estado estado = mAtualizador.ComoEsta();
    if (estado == Atualizador::Estado::Falhou) {
        Falhar();
        return;
    }
    if (estado == Atualizador::Estado::Pronta) {
        mFase = Fase::Abrindo;
        mAviso = Gabinete::Contagem(kSegundosAbrindo);
        mBarra->SetFillPercent(1.0f);
        mBarra->SetColorPercent(1.0f);
        mRodape->SetIsVisible(false);
        Dizer("Pronto! Abrindo a versão " + mAtualizador.Publicada().numero + "...");
        return;
    }

    const long long total = mAtualizador.Publicada().download;
    const long long agora = mAtualizador.Baixados();
    const bool parado = agora == mBaixados;
    mBaixados = agora;
    const float fracao = Atualizacao::Fracao(agora, total);
    mBarra->SetFillPercent(fracao);
    mBarra->SetColorPercent(fracao);
    const bool chegou = agora >= total;
    if (chegou) Dizer("Preparando os arquivos...");
    else if (agora > 0) Dizer("Baixando: " + Atualizacao::Andamento(agora, total));

    const bool caiu = mParado.Passou(deltaTime, parado && !chegou);
    if (mPreparando.Passou(deltaTime, chegou) || caiu) {
        Falhar();
    }
}

void TelaDeAtualizacao::Falhar() {
    mAtualizador.Desistir();
    mFase = Fase::Falhou;
    mAviso = Gabinete::Contagem(kSegundosDoAviso);
    Dizer("Não deu para atualizar agora. Abrindo a versão " + mAtualizador.DaPasta().numero + "...");
}

void TelaDeAtualizacao::Seguir() {
    mFase = Fase::Saindo;
    mAtualizador.Desistir();
    mGame->SeguirSemAtualizar();
}
