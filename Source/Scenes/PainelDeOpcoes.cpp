//
// As linhas das opcoes.
//

#include "PainelDeOpcoes.h"

#include <cstddef>
#include <initializer_list>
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
#include "../Interface/Idioma.h"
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

    // A placa atras das linhas.
    constexpr int kLarguraDaPlaca = 820;
    constexpr float kAlturaDaPlaca = 0.88f;   ///< em fracao da altura

    const SDL_Color kMolduraEscolhida{255, 214, 90, 255};
    const SDL_Color kFundoEscolhido{58, 52, 34, 190};
    const SDL_Color kMoldura{235, 235, 235, 110};
    const SDL_Color kFundo{34, 38, 48, 150};

    const char* const kNomes[] = {"Música", "Efeitos", "Tela cheia", "Acessibilidade", "Daltonismo", "Menos flashes e tremor", "Idioma / Language"};

    std::string Volume(const int v) {
        return v == 0 ? std::string("< mudo >") : "< " + std::to_string(v) + " >";
    }
    std::string SimOuNao(const bool b) { return b ? "< sim >" : "< não >"; }

    void MostrarTodos(const std::vector<Actor*>& atores, const bool visivel) {
        for (Actor* a : atores) {
            if (auto* c = a->GetComponent<DrawCaixaComponent>()) c->SetIsVisible(visivel);
            if (auto* t = a->GetComponent<DrawTextComponent>()) t->SetIsVisible(visivel);
            if (auto* r = a->GetComponent<DrawRodapeComponent>()) r->SetIsVisible(visivel);
        }
    }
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

    // O mesmo veu e a mesma placa do menu da pausa (PainelDeMenu).
    caixa(altura / 2.0f, static_cast<int>(largura), static_cast<int>(altura), SDL_Color{0, 0, 0, 0},
          SDL_Color{6, 8, 16, 165}, 0, 0);
    caixa(altura / 2.0f, kLarguraDaPlaca, static_cast<int>(altura * kAlturaDaPlaca), SDL_Color{120, 140, 180, 230},
          SDL_Color{12, 13, 17, 235}, 3, 1);

    // O que cada pagina tem de seu sai de mAtores e fica com ela.
    const auto montar = [&](const std::size_t qual, const char* titulo, const std::initializer_list<Item> itens) {
        const auto comeco = static_cast<std::ptrdiff_t>(mAtores.size());
        Pagina& pagina = mPaginas[qual];
        Texto(titulo, meio, altura * 0.15f, 52, 760);
        for (const Item item : itens) {
            if (item == Item::TelaCheia && mGame->NoGabinete()) continue;
            const float y = altura * (kPrimeiraLinha + kEntreLinhas * static_cast<float>(pagina.linhas.size()));
            Linha linha;
            linha.item = item;
            linha.caixa = caixa(y, kLarguraDaLinha, kAlturaDaLinha, kMoldura, kFundo, 3, 2);
            Texto(kNomes[static_cast<int>(item)], meio - kRecuoDoTexto, y, 30, 300);
            linha.valor = Texto("", meio + kRecuoDoTexto, y, 30, 300)->GetComponent<DrawTextComponent>();
            pagina.linhas.push_back(linha);
        }
        pagina.atores.assign(mAtores.begin() + comeco, mAtores.end());
        mAtores.erase(mAtores.begin() + comeco, mAtores.end());
    };
    montar(kOpcoes, "OPÇÕES", {Item::Musica, Item::Efeitos, Item::TelaCheia, Item::Idioma, Item::Acessibilidade});
    montar(kAcessibilidade, "ACESSIBILIDADE", {Item::Daltonismo, Item::MenosFlashes});
    mDescricao = Texto("", meio, altura * 0.76f, 22, 760)->GetComponent<DrawTextComponent>();

    // O botao 1 tambem troca, sem aparecer no rodape, como o enter. A faixa e a do pe da placa.
    std::vector<Painel::Acao> acoes{Painel::Manche(Painel::Jogador::Um, "escolher", Painel::kCimaEBaixo),
                                    Painel::Manche(Painel::Jogador::Um, "trocar", Painel::kParaOsLados),
                                    {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"},
                                    Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Select, "voltar")};
    DrawRodapeComponent* rodape =
        CriarRodapeDaPlaca(mCena, mFonte, std::move(acoes), Vector2(meio, altura * (0.5f + kAlturaDaPlaca / 2.0f)),
                           kLarguraDaPlaca, 3, mOrdem + 3);
    mAtores.push_back(rodape->GetOwner());

    Mostrar(mLugar == Lugar::Tela);
}

Actor* PainelDeOpcoes::Texto(const std::string& conteudo, const float x, const float y, const int tamanho,
                             const int larguraMaxima) {
    Actor* ator = CriarTexto(mCena, mFonte, conteudo, Vector2(x, y), tamanho, larguraMaxima, tamanho + 8, mOrdem + 3)
                      ->GetOwner();
    mAtores.push_back(ator);
    return ator;
}

void PainelDeOpcoes::Mostrar(const bool visivel) {
    MostrarTodos(mAtores, visivel);
    if (visivel) {
        Abrir(kOpcoes);
        return;
    }
    for (const Pagina& p : mPaginas) MostrarTodos(p.atores, false);
}

void PainelDeOpcoes::Abrir(const std::size_t qual) {
    mPagina = qual;
    for (std::size_t k = 0; k < mPaginas.size(); ++k) MostrarTodos(mPaginas[k].atores, k == qual);
    for (Borda* b : {&mBordaVoltar, &mBordaTrocar, &mBordaEsquerda, &mBordaDireita, &mBordaCima, &mBordaBaixo}) b->Segurar();
    Escrever();
}

bool PainelDeOpcoes::Voltar() {
    if (mPagina == kOpcoes) return true;
    Abrir(kOpcoes);
    SonsDeMenu::Mudar(mGame);
    return false;
}

void PainelDeOpcoes::Escrever() {
    const int escolhida = Aberta().escolhida;
    for (int k = 0; k < Quantos(); ++k) {
        const Linha& linha = Aberta().linhas[static_cast<size_t>(k)];
        linha.caixa->SetMoldura(k == escolhida ? kMolduraEscolhida : kMoldura);
        linha.caixa->SetFundo(k == escolhida ? kFundoEscolhido : kFundo);
        DrawTextComponent* valor = linha.valor;
        switch (linha.item) {
            case Item::Musica:    valor->SetText(Volume(mGame->VolumeDaMusica())); break;
            case Item::Efeitos:   valor->SetText(Volume(mGame->VolumeDosEfeitos())); break;
            case Item::TelaCheia: valor->SetText(SimOuNao(mGame->TelaCheia())); break;
            case Item::Idioma:    valor->SetText(std::string("< ") + Idioma::Nome(Idioma::Atual()) + " >"); break;
            case Item::Acessibilidade: valor->SetText("abrir"); break;
            case Item::Daltonismo:
                valor->SetText(std::string("< ") + Daltonismo::Nome(mGame->ModoDeDaltonismo()) + " >");
                break;
            case Item::MenosFlashes: valor->SetText(SimOuNao(mGame->MenosFlashes())); break;
        }
    }

    switch (Aberta().linhas[static_cast<size_t>(escolhida)].item) {
        case Item::Musica:
            mDescricao->SetText("O volume da música, de mudo a 10.");
            break;
        case Item::Efeitos:
            mDescricao->SetText("O volume do tiro, do Ponto Extra e dos ataques.");
            break;
        case Item::TelaCheia:
            mDescricao->SetText("O jogo ocupa a tela inteira (no gabinete, sempre).");
            break;
        case Item::Idioma:
            mDescricao->SetText("O idioma do jogo. / The game's language.");
            break;
        case Item::Acessibilidade:
            mDescricao->SetText("Daltonismo, e menos flashes e tremor.");
            break;
        case Item::Daltonismo:
            mDescricao->SetText(mGame->ModoDeDaltonismo() == Daltonismo::Modo::Desligado
                ? "Ajusta as cores do jogo para cada tipo de daltonismo."
                : std::string("Cores ajustadas para ") + Daltonismo::Nome(mGame->ModoDeDaltonismo()) +
                  (mLugar == Lugar::Pausa ? ". As imagens mudam ao sair da batalha."
                                          : ". As imagens mudam na próxima tela."));
            break;
        case Item::MenosFlashes:
            mDescricao->SetText("Sem tremor de tela, e com clarões e luzes piscando mais fracos.");
            break;
    }
}

void PainelDeOpcoes::Trocar(const int passo, const bool peloBotao) {
    const Item item = Aberta().linhas[static_cast<size_t>(Aberta().escolhida)].item;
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
        case Item::Idioma: mGame->DefinirIdioma(Idioma::Mover(Idioma::Atual(), passo)); break;
        case Item::Acessibilidade:
            // Uma porta, e nao um valor: a esquerda nao a abre.
            if (passo > 0) Abrir(kAcessibilidade);
            return;
        case Item::Daltonismo: mGame->DefinirDaltonismo(Daltonismo::Mover(mGame->ModoDeDaltonismo(), passo)); break;
        case Item::MenosFlashes: mGame->DefinirMenosFlashes(!mGame->MenosFlashes()); break;
    }
    Escrever();
}

bool PainelDeOpcoes::Processar(const Uint8* keyState) {

    // O SELECT que abriu as opcoes tambem as fecha.
    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || Painel::AlgumApertado(keyState, Painel::Sistema::Select);
    if (mBordaVoltar.Bateu(voltar)) return Voltar();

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
        int& escolhida = mPaginas[mPagina].escolhida;
        escolhida = (escolhida + linha + Quantos()) % Quantos();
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
