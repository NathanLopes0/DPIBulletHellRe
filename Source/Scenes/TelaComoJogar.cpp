//
// A tela "Como Jogar", do menu principal.
//

#include "TelaComoJogar.h"
#include "TextoDeCena.h"

#include <cctype>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "../Entrada/Painel.h"
#include "../Interface/ManualArquivo.h"
#include "../Motor/EscalaDaTela.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Interface/IdiomaArquivo.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "../Actors/Actor.h"
#include "../Aluno/Mencoes.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"

namespace {
    /// A placa atras do texto: a foto do corredor e clara e cheia de detalhe, e texto branco solto
    /// sobre ela some (FundoDeCena.h).
    constexpr int kLarguraDaPlaca = 1000;
    constexpr int kAlturaDaPlaca = 560;

    /// Em fracao da altura da tela, como as outras telas de menu.
    constexpr float kTopoDaPlaca = 0.155f;

    /// A partir do topo da placa, em pixels.
    constexpr float kTituloNaPlaca = 52.0f;
    constexpr float kIndicadorNaPlaca = 520.0f;
    constexpr float kSetas = 90.0f;   ///< do meio do indicador ao meio de cada seta

    /// Larga, para nenhuma linha quebrar: a que nao cabe encolhe a letra
    /// (SetAjustarAoTexto) em vez de virar duas.
    constexpr unsigned kSemQuebra = 4000;

    /// Os topicos com imagem, lado a lado: a imagem (Assets/Manual), o titulo e o texto.
    constexpr float kLarguraDaImagem = 290.0f;
    constexpr float kAlturaDaImagem = 190.0f;
    constexpr float kEntreImagens = 25.0f;
    constexpr float kTopoDaImagem = 92.0f;
    constexpr float kTituloDoTopico = 294.0f;
    constexpr float kTextoDoTopico = 332.0f;
    constexpr int kLetraDoTopico = 25;
    constexpr int kLetraDoTexto = 20;
    constexpr float kQuadrosPorSegundo = 6.0f;

    /// Os topicos com botao, em duas colunas de quatro.
    constexpr int kBotoesPorColuna = Manual::kBotoesNoMaximo / 2;
    constexpr float kTopoDosBotoes = 94.0f;
    constexpr float kEntreBotoes = 98.0f;
    constexpr float kLarguraDoBotao = 180.0f;   ///< o lugar do desenho; o texto vem depois
    constexpr float kColunaDosBotoes = 480.0f;
    constexpr int kLetraDoDesenho = 26;
    constexpr int kLetraDoBotao = 24;
    constexpr int kLetraDoTextoDoBotao = 18;

    /// A grade das mencoes, a partir do topo da placa: a primeira linha, o passo, o selo em 3x
    /// (39 x 30) e o texto depois dele.
    constexpr float kPrimeiraMencao = 122.0f;
    constexpr float kEntreMencoes = 54.0f;
    constexpr float kEscalaDoSelo = 3.0f;
    constexpr float kTextoDepoisDoSelo = 34.0f;
    constexpr float kColuna = 470.0f;
    constexpr int kLetraDoNome = 21;
    constexpr int kLetraDoComo = 16;
    const Vector3 kCorDoComo(0.78f, 0.82f, 0.90f);

    const SDL_Color kMolduraDaPlaca{120, 140, 180, 230};
    const SDL_Color kFundoDaPlaca{12, 13, 17, 215};
}

TelaComoJogar::TelaComoJogar(Game* game)
    : Scene(game, SceneType::ComoJogar),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

DrawTextComponent* TelaComoJogar::Texto(const std::string& conteudo, const float x, const float y,
                                        const int tamanho, const int larguraMaxima) {
    auto* dc = CriarTexto(*this, mFonte.get(), conteudo, Vector2(x, y), tamanho, larguraMaxima, tamanho + 8);
    // Sem quebra: a linha que nao cabe encolhe, em vez de virar duas.
    dc->SetLarguraDeQuebra(kSemQuebra);
    return dc;
}

DrawTextComponent* TelaComoJogar::TextoAEsquerda(const std::string& conteudo, const float x, const float y,
                                                 const int tamanho, const int largura) {
    auto* dc = CriarTexto(*this, mFonte.get(), conteudo, Vector2(x + static_cast<float>(largura) / 2.0f, y),
                          tamanho, largura, tamanho + 8);
    dc->SetLarguraDeQuebra(kSemQuebra);
    dc->SetAEsquerda(true);
    return dc;
}

DrawTextComponent* TelaComoJogar::Paragrafo(const std::string& conteudo, const float x, const float topo,
                                            const int tamanho, const int largura) {
    const float altura = mFonte->AlturaDe(conteudo, tamanho, static_cast<unsigned>(largura),
                                          EscalaDaTela(mGame->GetRenderer()));
    auto* dc = CriarTexto(*this, mFonte.get(), conteudo,
                          Vector2(x + static_cast<float>(largura) / 2.0f, topo + altura / 2.0f), tamanho, largura,
                          static_cast<int>(altura) + tamanho);
    dc->SetAEsquerda(true);
    return dc;
}

void TelaComoJogar::CriarOsTopicos(const Manual::Pagina& pagina, const float topo, const float meio) {
    std::vector<DrawComponent*> pecas;
    const bool deBotoes = pagina.DeBotoes();
    const auto quantos = static_cast<float>(pagina.topicos.size());
    const float esquerda = meio - (quantos * kLarguraDaImagem + (quantos - 1.0f) * kEntreImagens) / 2.0f;

    for (size_t i = 0; i < pagina.topicos.size(); ++i) {
        const Manual::Topico& t = pagina.topicos[i];
        float x = 0.0f, yTitulo = 0.0f, yTexto = 0.0f, largura = kLarguraDaImagem;
        if (deBotoes) {
            const int coluna = static_cast<int>(i) / kBotoesPorColuna, linha = static_cast<int>(i) % kBotoesPorColuna;
            const float daColuna = meio + (static_cast<float>(coluna) - 1.0f) * kColunaDosBotoes;
            yTitulo = topo + kTopoDosBotoes + kEntreBotoes * static_cast<float>(linha);
            yTexto = yTitulo + 34.0f;
            x = daColuna + kLarguraDoBotao;
            largura = kColunaDosBotoes - kLarguraDoBotao - 10.0f;
            // No computador, as duas pessoas tem botoes diferentes; no gabinete, os mesmos.
            std::vector<Painel::Acao> acoes;
            if (mGame->NoGabinete()) {
                acoes.push_back(Manual::AcaoDe(t.botao, Painel::Jogador::Um, ""));
            } else {
                acoes.push_back(Manual::AcaoDe(t.botao, Painel::Jogador::Um, "J1"));
                acoes.push_back(Manual::AcaoDe(t.botao, Painel::Jogador::Dois, "J2"));
            }
            pecas.push_back(CriarDica(*this, mFonte.get(), std::move(acoes),
                                      Vector2(daColuna + kLarguraDoBotao / 2.0f - 8.0f, yTitulo + 36.0f), kLetraDoDesenho,
                                      static_cast<int>(kLarguraDoBotao) - 16));
        } else {
            x = esquerda + static_cast<float>(i) * (kLarguraDaImagem + kEntreImagens);
            yTitulo = topo + kTituloDoTopico;
            yTexto = topo + kTextoDoTopico;
            auto ator = std::make_unique<Actor>(this);
            ator->SetPosition(Vector2(x + kLarguraDaImagem / 2.0f, topo + kTopoDaImagem + kAlturaDaImagem / 2.0f));
            const std::string folha = "Manual/" + t.imagem;
            auto* imagem = ator->AddComponent<DrawAnimatedComponent>(IdiomaArquivo::Imagem(folha + ".png"),
                                                                     Caminhos::Asset(folha + ".json"), 200);
            std::vector<int> quadros;
            for (int k = 0; k < Manual::kQuadrosDaImagem; ++k) quadros.push_back(k);
            imagem->AddAnimation("cena", quadros);
            imagem->SetAnimation("cena");
            imagem->SetAnimFPS(kQuadrosPorSegundo);
            pecas.push_back(imagem);
            AddActor(std::move(ator));
        }

        auto* titulo = Paragrafo(t.titulo, x, yTitulo, deBotoes ? kLetraDoBotao : kLetraDoTopico, static_cast<int>(largura));
        titulo->SetColor(Color::Gold);
        auto* texto = Paragrafo(Manual::Texto(t.texto, mJeito), x, yTexto, deBotoes ? kLetraDoTextoDoBotao : kLetraDoTexto,
                                static_cast<int>(largura));
        if (t.texto.find('{') != std::string::npos) mComBotao.push_back({texto, t.texto});
        pecas.push_back(titulo);
        pecas.push_back(texto);
    }
    mPecas.push_back(std::move(pecas));
}

void TelaComoJogar::CriarAsMencoes(const float topo, const float meio) {
    // As notas e os modos (os sete primeiros) a esquerda; os desafios a direita, com um titulo.
    const float esquerda = meio - static_cast<float>(kLarguraDaPlaca) / 2.0f + 30.0f;
    const float direita = meio + 20.0f;
    auto* desafios = TextoAEsquerda("Os desafios: passe jogando de outro jeito", direita, topo + kPrimeiraMencao,
                                    kLetraDoNome, static_cast<int>(kColuna));
    desafios->SetColor(Color::Gold);
    mTextosDasMencoes.push_back(desafios);

    int naEsquerda = 0, naDireita = 0;
    for (int i = 0; i < Mencoes::kQuantas; ++i) {
        const Mencoes::Mencao m = Mencoes::kTodas[static_cast<size_t>(i)];
        const bool desafio = m >= Mencoes::kDesafios.front();
        const float x = desafio ? direita : esquerda;
        const int linha = desafio ? 1 + naDireita++ : naEsquerda++;
        const float y = topo + kPrimeiraMencao + kEntreMencoes * static_cast<float>(linha);

        auto ator = std::make_unique<Actor>(this);
        ator->SetPosition(Vector2(x + 20.0f, y));
        auto* selo = ator->AddComponent<DrawAnimatedComponent>(IdiomaArquivo::Imagem("Icons/DPIBHSelos.png"),
                                                               Caminhos::Asset("Icons/DPIBHSelos.json"), 200);
        selo->AddAnimation("aceso", {2 * i});   // o aceso da mencao i
        selo->SetAnimation("aceso");
        selo->SetEscalaPropria(kEscalaDoSelo);
        mSelos.push_back(selo);
        AddActor(std::move(ator));

        const Mencoes::Cor c = Mencoes::CorDa(m);
        std::string nome = Mencoes::Nome(m);
        nome[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(nome[0])));
        const float xTexto = x + 20.0f + kTextoDepoisDoSelo;
        const int largura = static_cast<int>(kColuna - 20.0f - kTextoDepoisDoSelo);
        auto* dcNome = TextoAEsquerda(nome, xTexto, y - 11.0f, kLetraDoNome, largura);
        dcNome->SetColor(Vector3(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f));
        auto* dcComo = TextoAEsquerda(Mencoes::ComoGanhar(m), xTexto, y + 12.0f, kLetraDoComo, largura);
        dcComo->SetColor(kCorDoComo);
        mTextosDasMencoes.push_back(dcNome);
        mTextosDasMencoes.push_back(dcComo);
    }

    // No pe da coluna dos desafios, onde sobra lugar: onde ver as que ja tem.
    auto* nota = TextoAEsquerda("Cada matéria tem as suas: o boletim mostra quais você já tem.",
                                direita, topo + kPrimeiraMencao + kEntreMencoes * 6.0f, kLetraDoComo,
                                static_cast<int>(kColuna));
    nota->SetColor(kCorDoComo);
    mTextosDasMencoes.push_back(nota);
}

void TelaComoJogar::MostrarAsMencoes(const bool mostrar) {
    for (DrawAnimatedComponent* s : mSelos) s->SetIsVisible(mostrar);
    for (DrawTextComponent* t : mTextosDasMencoes) t->SetIsVisible(mostrar);
}

void TelaComoJogar::Load() {

    // Na entrada de uma matricula nova, so as mencoes; depois do tutorial da dupla, so as paginas da
    // dupla. Sem elas, direto para as fases.
    mDaEntrada = mGame->TirarManualDaEntrada();
    const bool daDupla = mGame->TirarManualDaDupla();
    const auto& paginas = Manual::Carregado().paginas;
    mJeito = mGame->JeitoDosBotoes(Painel::Jogador::Um);
    mUltima = static_cast<int>(paginas.size()) - 1;
    if (mDaEntrada) {
        const int dupla = daDupla ? Manual::PaginaDaDupla(paginas) : -1;
        const int pagina = dupla >= 0 ? dupla : Manual::PaginaDasMencoes(paginas);
        if (pagina < 0) {
            mGame->RequestSceneChange(SceneType::StageSelect);
            return;
        }
        mEntradaDaDupla = dupla >= 0;
        mPagina = mPrimeira = pagina;
        mUltima = mEntradaDaDupla ? Manual::UltimaDaDupla(paginas, pagina) : pagina;
    }

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;
    const float topo = altura * kTopoDaPlaca;

    Texto(!mDaEntrada ? "COMO JOGAR" : mEntradaDaDupla ? "ANTES DE COMEÇAR: EM DUPLA" : "ANTES DE COMEÇAR: AS MENÇÕES",
          meio, topo / 2.0f, 52, 1000);

    auto placa = std::make_unique<Actor>(this);
    placa->SetPosition(Vector2(meio, topo + kAlturaDaPlaca / 2.0f));
    placa->AddComponent<DrawCaixaComponent>(kLarguraDaPlaca, kAlturaDaPlaca, kMolduraDaPlaca, kFundoDaPlaca, 3, 100);
    AddActor(std::move(placa));

    mTitulo = Texto("", meio, topo + kTituloNaPlaca, 40, kLarguraDaPlaca - 60);
    mTitulo->SetColor(Color::Gold);
    for (const Manual::Pagina& p : paginas) CriarOsTopicos(p, topo, meio);

    const float yIndicador = topo + kIndicadorNaPlaca;
    mIndicador = Texto("", meio, yIndicador, 24, 200);
    mSetaAnterior = Texto("<", meio - kSetas, yIndicador, 24, 40);
    mSetaProxima = Texto(">", meio + kSetas, yIndicador, 24, 40);

    mRodape = CriarRodape(*this, mFonte.get(), {});

    CriarAsMencoes(topo, meio);

    Mostrar();
}

void TelaComoJogar::Mostrar() {
    const auto& paginas = Manual::Carregado().paginas;
    if (const Painel::Jeito agora = mGame->JeitoDosBotoes(Painel::Jogador::Um); agora != mJeito) {
        mJeito = agora;
        for (const TextoComBotao& t : mComBotao) t.desenho->SetText(Manual::Texto(t.original, mJeito));
    }

    bool mencoes = false;
    if (paginas.empty()) {
        // Sem o arquivo, a tela diz o que houve em vez de ficar em branco.
        mTitulo->SetText("Manual indisponível: falta o arquivo Assets/como-jogar.json");
    } else {
        const Manual::Pagina& p = paginas[static_cast<size_t>(mPagina)];
        mTitulo->SetText(p.titulo);
        mencoes = p.mencoes;
        mIndicador->SetText(Manual::Indicador(mPagina - mPrimeira, mUltima - mPrimeira + 1));
    }
    mIndicador->SetIsVisible(mUltima > mPrimeira);
    for (size_t i = 0; i < mPecas.size(); ++i) {
        const bool mostrar = !mencoes && static_cast<int>(i) == mPagina;
        for (DrawComponent* peca : mPecas[i]) peca->SetIsVisible(mostrar);
    }

    MostrarAsMencoes(mencoes);

    const bool temAnterior = mPagina > mPrimeira;
    const bool temProxima = mPagina < mUltima;
    mSetaAnterior->SetIsVisible(temAnterior);
    mSetaProxima->SetIsVisible(temProxima);

    std::vector<Painel::Acao> acoes;
    if (mUltima > mPrimeira) acoes.push_back(Painel::Manche(Painel::Jogador::Um, "páginas", Painel::kParaOsLados));
    acoes.emplace_back(Painel::Jogador::Um, Painel::Botao::Um,
                       temProxima ? "próxima" : mDaEntrada ? "escolher a matéria" : "terminar");
    if (!mDaEntrada) acoes.emplace_back(Painel::Jogador::Um, Painel::Botao::Dois, "voltar");
    mRodape->SetAcoes(std::move(acoes));
}

void TelaComoJogar::Sair() {
    mGame->RequestSceneChange(mDaEntrada ? SceneType::StageSelect : SceneType::MainMenu);
}

void TelaComoJogar::OnProcessInput(const Uint8* keyState) {

    if (mJeito != mGame->JeitoDosBotoes(Painel::Jogador::Um)) Mostrar();

    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];
    if (mBordaVoltar.Bateu(voltar)) {
        Sair();
        return;
    }

    // Qualquer um dos dois vira a pagina: a dupla le junta.
    bool esquerda = false, direita = false, avancar = false;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        esquerda = esquerda || Painel::Apertado(keyState, quem, Painel::Direcao::Esquerda);
        direita = direita || Painel::Apertado(keyState, quem, Painel::Direcao::Direita);
        avancar = avancar || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    }
    avancar = avancar || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];

    int passo = 0;
    if (mBordaEsquerda.Bateu(esquerda)) passo -= 1;
    if (mBordaDireita.Bateu(direita)) passo += 1;
    if (mBordaAvancar.Bateu(avancar)) {
        // Na ultima (ou sem manual), o botao 1 termina: o leitor chegou ao fim.
        if (mPagina >= mUltima) {
            Sair();
            return;
        }
        passo += 1;
    }

    const int nova = mPrimeira + Manual::Virar(mPagina - mPrimeira, passo, mUltima - mPrimeira + 1);
    if (nova != mPagina) {
        mPagina = nova;
        Mostrar();
    }
}
