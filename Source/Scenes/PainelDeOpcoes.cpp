//
// As linhas das opcoes.
//

#include "PainelDeOpcoes.h"

#include <memory>

#include <SDL_scancode.h>

#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Entrada/Painel.h"
#include "../Motor/Configuracao.h"
#include "../Motor/Game.h"

namespace {
    // A linha da opcao: uma moldura com o nome a esquerda e o valor a direita, como as linhas do
    // menu principal.
    constexpr int kLarguraDaLinha = 640;
    constexpr int kAlturaDaLinha = 56;
    constexpr float kRecuoDoTexto = 150.0f;   ///< do meio da linha ao meio de cada texto
    constexpr float kPrimeiraLinha = 0.30f;   ///< em fracao da altura
    constexpr float kEntreLinhas = 0.085f;

    // A placa atras das linhas, por cima da batalha.
    constexpr int kLarguraDaPlaca = 820;
    constexpr float kAlturaDaPlaca = 0.88f;   ///< em fracao da altura

    const SDL_Color kMolduraEscolhida{255, 214, 90, 255};
    const SDL_Color kFundoEscolhido{58, 52, 34, 190};
    const SDL_Color kMoldura{235, 235, 235, 110};
    const SDL_Color kFundo{34, 38, 48, 150};

    const char* const kNomes[] = {"Música", "Efeitos", "Tela cheia", "Hitbox", "Daltonismo"};

    std::string Volume(const int v) {
        return v == 0 ? std::string("< mudo >") : "< " + std::to_string(v) + " >";
    }
    std::string SimOuNao(const bool b) { return b ? "< sim >" : "< não >"; }
}

PainelDeOpcoes::PainelDeOpcoes(Scene& cena, Font* fonte, const Lugar lugar, const int ordem)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mLugar(lugar), mOrdem(ordem)
{
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;

    const auto caixa = [&](const float y, const int l, const int a, const SDL_Color moldura, const SDL_Color fundo,
                           const int espessura, const int camada) {
        auto ator = std::make_unique<Actor>(&mCena);
        ator->SetPosition(Vector2(meio, y));
        auto* desenho = ator->AddComponent<DrawCaixaComponent>(l, a, moldura, fundo, espessura, mOrdem + camada);
        mAtores.push_back(mCena.AddActor(std::move(ator)));
        return desenho;
    };

    // Por cima da batalha, o mesmo veu e a mesma placa do menu da pausa (PainelDeMenu).
    if (mLugar == Lugar::Pausa) {
        caixa(altura / 2.0f, static_cast<int>(largura), static_cast<int>(altura), SDL_Color{0, 0, 0, 0},
              SDL_Color{6, 8, 16, 165}, 0, 0);
        caixa(altura / 2.0f, kLarguraDaPlaca, static_cast<int>(altura * kAlturaDaPlaca), SDL_Color{120, 140, 180, 230},
              SDL_Color{12, 13, 17, 235}, 3, 1);
    }

    Texto("OPÇÕES", meio, altura * 0.15f, 52, 760);

    for (const Item item : {Item::Musica, Item::Efeitos, Item::TelaCheia, Item::Hitbox, Item::Daltonismo}) {
        if (item == Item::TelaCheia && mGame->NoGabinete()) continue;
        const float y = altura * (kPrimeiraLinha + kEntreLinhas * static_cast<float>(Quantos()));
        Linha linha;
        linha.item = item;
        linha.caixa = caixa(y, kLarguraDaLinha, kAlturaDaLinha, kMoldura, kFundo, 3, 2);
        Texto(kNomes[static_cast<int>(item)], meio - kRecuoDoTexto, y, 30, 300);
        linha.valor = Texto("", meio + kRecuoDoTexto, y, 30, 300)->GetComponent<DrawTextComponent>();
        mLinhas.push_back(linha);
    }
    mDescricao = Texto("", meio, altura * 0.76f, 22, 760)->GetComponent<DrawTextComponent>();
    Escrever();

    // O botao 1 tambem troca, sem aparecer no rodape, como o enter. Por cima da batalha, a faixa e a do pe
    // da placa.
    std::vector<Painel::Acao> acoes{Painel::Manche(Painel::Jogador::Um, "escolher", Painel::kCimaEBaixo),
                                    Painel::Manche(Painel::Jogador::Um, "trocar", Painel::kParaOsLados),
                                    {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"},
                                    Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Select, "voltar")};
    DrawRodapeComponent* rodape =
        mLugar == Lugar::Pausa
            ? CriarRodapeDaPlaca(mCena, mFonte, std::move(acoes), Vector2(meio, altura * (0.5f + kAlturaDaPlaca / 2.0f)),
                                 kLarguraDaPlaca, 3, mOrdem + 3)
            : CriarRodape(mCena, mFonte, std::move(acoes), mOrdem + 3);
    mAtores.push_back(rodape->GetOwner());

    if (mLugar == Lugar::Pausa) Mostrar(false);
}

Actor* PainelDeOpcoes::Texto(const std::string& conteudo, const float x, const float y, const int tamanho,
                             const int larguraMaxima) {
    Actor* ator = CriarTexto(mCena, mFonte, conteudo, Vector2(x, y), tamanho, larguraMaxima, tamanho + 8, mOrdem + 3)
                      ->GetOwner();
    mAtores.push_back(ator);
    return ator;
}

void PainelDeOpcoes::Mostrar(const bool visivel) {
    for (Actor* a : mAtores) {
        if (auto* c = a->GetComponent<DrawCaixaComponent>()) c->SetIsVisible(visivel);
        if (auto* t = a->GetComponent<DrawTextComponent>()) t->SetIsVisible(visivel);
        if (auto* r = a->GetComponent<DrawRodapeComponent>()) r->SetIsVisible(visivel);
    }
    if (!visivel) return;
    for (Borda* b : {&mBordaVoltar, &mBordaTrocar, &mBordaEsquerda, &mBordaDireita, &mBordaCima, &mBordaBaixo}) b->Segurar();
    Escrever();
}

void PainelDeOpcoes::Escrever() {
    for (int k = 0; k < Quantos(); ++k) {
        const Linha& linha = mLinhas[static_cast<size_t>(k)];
        linha.caixa->SetMoldura(k == mEscolhida ? kMolduraEscolhida : kMoldura);
        linha.caixa->SetFundo(k == mEscolhida ? kFundoEscolhido : kFundo);
        DrawTextComponent* valor = linha.valor;
        switch (linha.item) {
            case Item::Musica:    valor->SetText(Volume(mGame->VolumeDaMusica())); break;
            case Item::Efeitos:   valor->SetText(Volume(mGame->VolumeDosEfeitos())); break;
            case Item::TelaCheia: valor->SetText(SimOuNao(mGame->TelaCheia())); break;
            case Item::Hitbox:    valor->SetText(SimOuNao(mGame->MostrarHitbox())); break;
            case Item::Daltonismo:
                valor->SetText(std::string("< ") + Daltonismo::Nome(mGame->ModoDeDaltonismo()) + " >");
                break;
        }
    }

    switch (mLinhas[static_cast<size_t>(mEscolhida)].item) {
        case Item::Musica:
            mDescricao->SetText("O volume da música da batalha, de mudo a 10.");
            break;
        case Item::Efeitos:
            mDescricao->SetText("O volume do tiro, do Ponto Extra e dos ataques.");
            break;
        case Item::TelaCheia:
            mDescricao->SetText("O jogo ocupa a tela inteira (no gabinete, sempre).");
            break;
        case Item::Hitbox:
            mDescricao->SetText("Mostra na batalha onde um tiro acerta você.");
            break;
        case Item::Daltonismo:
            mDescricao->SetText(mGame->ModoDeDaltonismo() == Daltonismo::Modo::Desligado
                ? "Ajusta as cores do jogo para cada tipo de daltonismo."
                : std::string("Cores ajustadas para ") + Daltonismo::Nome(mGame->ModoDeDaltonismo()) +
                  (mLugar == Lugar::Pausa ? ". As imagens mudam ao sair da batalha."
                                          : ". As imagens mudam ao sair desta tela."));
            break;
    }
}

void PainelDeOpcoes::Trocar(const int passo, const bool peloBotao) {
    const Item item = mLinhas[static_cast<size_t>(mEscolhida)].item;
    switch (item) {
        case Item::Musica:
        case Item::Efeitos: {
            const bool musica = item == Item::Musica;
            const int antes = musica ? mGame->VolumeDaMusica() : mGame->VolumeDosEfeitos();
            int depois = Configuracao::MoverVolume(antes, passo);
            if (peloBotao && antes == Configuracao::kVolumeMaximo) depois = 0;
            if (musica) mGame->DefinirVolumeDaMusica(depois);
            else mGame->DefinirVolumeDosEfeitos(depois);
            break;
        }
        case Item::TelaCheia: mGame->DefinirTelaCheia(!mGame->TelaCheia()); break;
        case Item::Hitbox:    mGame->DefinirHitbox(!mGame->MostrarHitbox()); break;
        case Item::Daltonismo: mGame->DefinirDaltonismo(Daltonismo::Mover(mGame->ModoDeDaltonismo(), passo)); break;
    }
    Escrever();
}

bool PainelDeOpcoes::Processar(const Uint8* keyState) {

    // O SELECT que abriu as opcoes tambem as fecha.
    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || Painel::AlgumApertado(keyState, Painel::Sistema::Select);
    if (mBordaVoltar.Bateu(voltar)) return true;

    // Qualquer um dos dois troca, como na pausa: a opcao e da maquina, e nao de um jogador.
    bool esquerda = false, direita = false, cima = false, baixo = false, trocar = false;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        esquerda = esquerda || Painel::Apertado(keyState, quem, Painel::Direcao::Esquerda);
        direita = direita || Painel::Apertado(keyState, quem, Painel::Direcao::Direita);
        cima = cima || Painel::Apertado(keyState, quem, Painel::Direcao::Cima);
        baixo = baixo || Painel::Apertado(keyState, quem, Painel::Direcao::Baixo);
        trocar = trocar || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    }
    trocar = trocar || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];

    // Escolher: para cima e para baixo, dando a volta, como no menu.
    int linha = 0;
    if (mBordaCima.Bateu(cima)) linha -= 1;
    if (mBordaBaixo.Bateu(baixo)) linha += 1;
    if (linha != 0) {
        mEscolhida = (mEscolhida + linha + Quantos()) % Quantos();
        Escrever();
        SonsDeMenu::Mudar(mGame);
    }

    // Trocar o valor da linha escolhida.
    const bool peloBotao = mBordaTrocar.Bateu(trocar);
    int passo = 0;
    if (mBordaEsquerda.Bateu(esquerda)) passo -= 1;
    if (mBordaDireita.Bateu(direita)) passo += 1;
    if (peloBotao) passo += 1;

    if (passo != 0) {
        Trocar(passo, peloBotao);
        // Depois da troca: no volume dos efeitos, ja se ouve o novo.
        SonsDeMenu::Mudar(mGame);
    }
    return false;
}
