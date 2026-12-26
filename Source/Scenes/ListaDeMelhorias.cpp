//
// As melhorias de um aluno na tela das horas complementares.
//

#include "ListaDeMelhorias.h"

#include <algorithm>
#include <memory>
#include <string>

#include <SDL_scancode.h>

#include "DesenhoDaFesta.h"
#include "EntradaEmFila.h"
#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawIconeDaMelhoriaComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Curso/FestaDaMatricula.h"
#include "../Curso/SemestreArquivo.h"
#include "../Entrada/Painel.h"
#include "../Interface/Destaque.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/Game.h"

namespace {
    using QuadroDasMelhorias::Estado;

    // De cima para baixo (px da tela, que e a mesma sozinho e em dupla).
    constexpr float kSaldoEm = 134.0f;
    constexpr float kPrimeiraLinhaEm = 204.0f;
    constexpr float kEntreLinhas = 85.0f;
    constexpr int kAlturaDaLinha = 78;
    constexpr float kRecadoEm = 694.0f;
    constexpr float kVitrineEm = 630.0f;
    const Vector2 kTamanhoDaVitrine(380.0f, 50.0f);

    /// Um texto: a altura do meio dele a partir do meio da linha, a letra e a altura da caixa (px).
    struct Letra {
        float y;
        int tamanho;
        int altura;
    };
    /// O que muda da tela inteira para a metade de cada um: as letras e a coluna do preco, com os niveis embaixo
    /// dele - do meio dela a borda da linha, e a largura (px).
    struct Medidas {
        Letra saldo;
        Letra nome;
        Letra oQueMuda;
        Letra antesEDepois;
        float larguraDoAntesEDepois;   ///< a coluna dele, antes da do preco; zero: embaixo do que ela muda
        Letra recado;
        int preco;
        float precoEm;
        float larguraDoPreco;
    };
    constexpr Medidas kTelaInteira{{0.0f, 34, 42}, {-17.0f, 26, 32}, {17.0f, 18, 28}, {0.0f, 23, 34}, 350.0f, {0.0f, 21, 30}, 26, 74.0f, 124.0f};
    constexpr Medidas kMetade{{0.0f, 28, 42}, {-23.0f, 20, 28}, {0.0f, 15, 22}, {22.0f, 18, 26}, 0.0f, {0.0f, 17, 48}, 22, 58.0f, 88.0f};
    const Medidas& MedidasDe(const ListaDeMelhorias::Lugar& lugar) { return lugar.metade ? kMetade : kTelaInteira; }

    // Dentro da linha, a partir da borda esquerda dela: o icone e os textos.
    constexpr float kIconeEm = 50.0f;
    constexpr float kTextoEm = 94.0f;
    constexpr int kLadoDoNivel = 16;
    constexpr float kEntreNiveis = 24.0f;

    constexpr int kOrdemDaCaixa = 100;
    constexpr int kOrdemDoIcone = 110;
    constexpr int kOrdemDoTexto = 120;
    constexpr int kOrdemDaFesta = 290;
    /// O anel da festa nasce em volta do icone (px).
    constexpr float kRaioDaFesta = 34.0f;
    /// O preco que as horas nao pagam pisca por este tempo (s), nesta frequencia (Hz).
    constexpr float kPiscaDoNegado = 0.45f;
    constexpr float kPiscadasPorSegundo = 9.0f;

    // As cores da escolha da dificuldade: a do cursor no mesmo dourado.
    const DrawCartaoComponent::Cores kParada{{235, 235, 235, 70}, {34, 38, 48, 190}};
    const DrawCartaoComponent::Cores kComCursor{{255, 214, 90, 255}, {58, 52, 34, 225}};
    constexpr SDL_Color kNivelVazio{70, 78, 98, 255};
    constexpr SDL_Color kNivelCheio{255, 214, 90, 255};
    constexpr SDL_Color kBordaDoNivel{150, 160, 184, 255};
    const Vector3 kVerde(0.55f, 0.86f, 0.6f);
    const Vector3 kSemHoras(0.62f, 0.64f, 0.7f);
    const Vector3 kNegado(1.0f, 0.45f, 0.42f);
    const Vector3 kDaFrase(0.8f, 0.86f, 0.94f);
}

ListaDeMelhorias::ListaDeMelhorias(Scene& cena, Font* fonte, const std::size_t quem, const Lugar& lugar,
                                   EntradaEmFila& entrada)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mQuem(quem), mLugar(lugar),
      mVitrine(cena, fonte, "VITRINE DE COSMÉTICOS", Vector2(lugar.meio, kVitrineEm), kTamanhoDaVitrine, 24) {
    const Medidas& medidas = MedidasDe(mLugar);
    mSaldo = CriarTexto(mCena, mFonte, " ", Vector2(mLugar.meio, kSaldoEm), medidas.saldo.tamanho,
                        static_cast<int>(mLugar.largura), medidas.saldo.altura, kOrdemDoTexto);
    mSaldo->SetColor(mLugar.metade ? CorDoTextoDoAluno(mQuem) : Color::Gold);
    for (std::size_t k = 0; k < HorasDoSemestre::kTodas.size(); ++k) CriarLinha(k, entrada);
    mRecado = CriarTexto(mCena, mFonte, " ", Vector2(mLugar.meio, kRecadoEm), medidas.recado.tamanho,
                         static_cast<int>(mLugar.largura), medidas.recado.altura, kOrdemDoTexto);

    auto festa = std::make_unique<Actor>(&mCena);
    mFesta = festa->AddComponent<DrawLinhasComponent>(kOrdemDaFesta);
    mCena.AddActor(std::move(festa));

    // O cursor comeca na primeira que as horas ja pagam.
    const auto linhas = QuadroDasMelhorias::Linhas(Semestre::Carregadas().horas, Carteira());
    for (std::size_t k = linhas.size(); k-- > 0;) {
        if (linhas[k].estado == Estado::Compravel) mCursor = static_cast<int>(k);
    }
    mLinhas[static_cast<std::size_t>(mCursor)].foco = 1.0f;
    Escrever();
    Mostrar(0.0f);
}

const HorasDoSemestre::Carteira& ListaDeMelhorias::Carteira() const { return mGame->HorasDe(mQuem); }

void ListaDeMelhorias::CriarLinha(const std::size_t k, EntradaEmFila& entrada) {
    const Medidas& medidas = MedidasDe(mLugar);
    const HorasDoSemestre::Melhoria m = HorasDoSemestre::kTodas[k];
    const float y = kPrimeiraLinhaEm + kEntreLinhas * static_cast<float>(k);
    const float esquerda = mLugar.meio - mLugar.largura / 2.0f;
    const float direita = mLugar.meio + mLugar.largura / 2.0f;
    const int fila = static_cast<int>(k);
    NaTela linha;

    const auto noLugar = [&](std::unique_ptr<Actor> ator, const Vector2& onde) {
        ator->SetPosition(onde);
        Actor* posto = mCena.AddActor(std::move(ator));
        entrada.Acrescentar(posto, fila);
    };
    auto caixa = std::make_unique<Actor>(&mCena);
    linha.caixa = caixa->AddComponent<DrawCartaoComponent>(static_cast<int>(mLugar.largura), kAlturaDaLinha, kParada,
                                                           kComCursor, kOrdemDaCaixa);
    noLugar(std::move(caixa), Vector2(mLugar.meio, y));

    linha.icone = Vector2(esquerda + kIconeEm, y);
    auto icone = std::make_unique<Actor>(&mCena);
    icone->AddComponent<DrawIconeDaMelhoriaComponent>(m, kOrdemDoIcone);
    noLugar(std::move(icone), linha.icone);

    // Os textos encostam na mesma margem; a caixa deles vai ate o preco.
    const float larguraDoTexto = mLugar.largura - kTextoEm - medidas.precoEm - medidas.larguraDoPreco / 2.0f;
    const auto texto = [&](const std::string& conteudo, const Letra& letra, const float recuo, const float largura) {
        DrawTextComponent* t = CriarTexto(mCena, mFonte, conteudo,
                                          Vector2(esquerda + kTextoEm + recuo + largura / 2.0f, y + letra.y), letra.tamanho,
                                          static_cast<int>(largura), letra.altura, kOrdemDoTexto);
        t->SetAEsquerda(recuo <= 0.0f);
        entrada.Acrescentar(t->GetOwner(), fila);
        return t;
    };
    // Na tela inteira, o antes e depois tem uma coluna so dele, centrado nela.
    const float larguraDoNome = larguraDoTexto - medidas.larguraDoAntesEDepois;
    const bool naColuna = medidas.larguraDoAntesEDepois > 0.0f;
    texto(HorasDoSemestre::Nome(m), medidas.nome, 0.0f, larguraDoNome);
    texto(HorasDoSemestre::OQueMuda(m), medidas.oQueMuda, 0.0f, larguraDoNome)->SetColor(kDaFrase);
    linha.antesEDepois = texto(" ", medidas.antesEDepois, naColuna ? larguraDoNome : 0.0f,
                               naColuna ? medidas.larguraDoAntesEDepois : larguraDoTexto);

    const float meioDoPreco = direita - medidas.precoEm;
    linha.preco = CriarTexto(mCena, mFonte, " ", Vector2(meioDoPreco, y - 14.0f), medidas.preco,
                             static_cast<int>(medidas.larguraDoPreco), 32, kOrdemDoTexto);
    entrada.Acrescentar(linha.preco->GetOwner(), fila);
    for (int n = 0; n < HorasDoSemestre::kNiveis; ++n) {
        auto nivel = std::make_unique<Actor>(&mCena);
        linha.niveis[static_cast<std::size_t>(n)] =
            nivel->AddComponent<DrawCaixaComponent>(kLadoDoNivel, kLadoDoNivel, kBordaDoNivel, kNivelVazio, 2, kOrdemDoIcone);
        noLugar(std::move(nivel), Vector2(meioDoPreco + kEntreNiveis * (static_cast<float>(n) - 1.0f), y + 22.0f));
    }
    mLinhas.push_back(linha);
}

void ListaDeMelhorias::Escrever() {
    const HorasDoSemestre::Tabela& tabela = Semestre::Carregadas().horas;
    const std::string saldo = QuadroDasMelhorias::Saldo(Carteira().horas);
    mSaldo->SetText(mLugar.metade ? "J" + std::to_string(mQuem + 1) + ": " + saldo : saldo);
    const auto linhas = QuadroDasMelhorias::Linhas(tabela, Carteira());
    for (std::size_t k = 0; k < mLinhas.size(); ++k) {
        const QuadroDasMelhorias::Linha& l = linhas[k];
        NaTela& naTela = mLinhas[k];
        naTela.antesEDepois->SetText(l.antesEDepois);
        naTela.antesEDepois->SetColor(l.estado == Estado::Completa ? kVerde : Color::Gold);
        naTela.preco->SetText(l.preco);
        naTela.preco->SetColor(l.estado == Estado::Compravel ? Color::Gold : l.estado == Estado::Completa ? kVerde : kSemHoras);
        for (int n = 0; n < HorasDoSemestre::kNiveis; ++n) {
            naTela.niveis[static_cast<std::size_t>(n)]->SetFundo(n < l.nivel ? kNivelCheio : kNivelVazio);
        }
    }
    if (NaVitrine()) {
        mRecado->SetText("Chapéus, mascotes e outras coisas que não mudam a prova.");
        mRecado->SetColor(Color::LightBlue);
        return;
    }
    const HorasDoSemestre::Melhoria m = HorasDoSemestre::kTodas[static_cast<std::size_t>(mCursor)];
    const bool festejando = mTempoDaFesta >= 0.0f && static_cast<std::size_t>(mCursor) == mNaFesta;
    const std::string recado = festejando ? QuadroDasMelhorias::Comprou(m, Carteira().niveis.De(m))
                                          : QuadroDasMelhorias::Recado(tabela, Carteira(), m);
    mRecado->SetText(recado.empty() ? " " : recado);
    mRecado->SetColor(festejando ? Color::Gold : Color::LightBlue);
}

void ListaDeMelhorias::Comprar() {
    const HorasDoSemestre::Melhoria m = HorasDoSemestre::kTodas[static_cast<std::size_t>(mCursor)];
    const int preco = mGame->ComprarMelhoria(m, mQuem);
    if (preco <= 0) {
        // A completa nao tem o que negar: o preco dela e a palavra.
        if (Carteira().niveis.De(m) < HorasDoSemestre::kNiveis) mNegado = kPiscaDoNegado;
        return;
    }
    if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    mTempoDaFesta = 0.0f;
    mNaFesta = static_cast<std::size_t>(mCursor);
    mMoedas = FestaDaMatricula::Fichas(preco);
    Escrever();
}

void ListaDeMelhorias::ProcessarInput(const Uint8* keyState) {
    const Painel::Jogador eu = mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    const bool teclado = mQuem == 0 && (keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER]);
    int passo = 0;
    if (mBordaCima.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Cima))) passo -= 1;
    if (mBordaBaixo.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Baixo))) passo += 1;
    if (passo != 0) {
        mCursor = QuadroDasMelhorias::Mover(mCursor, passo);
        mNegado = 0.0f;
        SonsDeMenu::Mudar(mGame);
        Escrever();
    }
    if (mBordaComprar.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Um) || teclado)) {
        if (NaVitrine()) mGame->RequestSceneChange(Scene::SceneType::Cosmeticos);
        else Comprar();
    }
}

void ListaDeMelhorias::Atualizar(const float deltaTime) {
    mTempo += deltaTime;
    for (std::size_t k = 0; k < mLinhas.size(); ++k) {
        mLinhas[k].foco = Destaque::Andar(mLinhas[k].foco, static_cast<int>(k) == mCursor, deltaTime);
    }
    if (mNegado > 0.0f) {
        mNegado = std::max(0.0f, mNegado - deltaTime);
        if (mNegado <= 0.0f) Escrever();
    }
    if (mTempoDaFesta >= 0.0f) {
        mTempoDaFesta += deltaTime;
        if (mTempoDaFesta >= FestaDaMatricula::Duracao(mMoedas)) {
            mTempoDaFesta = -1.0f;
            Escrever();
        }
    }
    Mostrar(deltaTime);
}

void ListaDeMelhorias::Mostrar(const float deltaTime) {
    const float pulso = Destaque::Pulso(mTempo);
    mVitrine.Atualizar(deltaTime, NaVitrine(), pulso);
    const bool carimbou = mTempoDaFesta >= FestaDaMatricula::Carimbo(mMoedas);
    for (std::size_t k = 0; k < mLinhas.size(); ++k) {
        mLinhas[k].caixa->SetFoco(mLinhas[k].foco, pulso);
        // A linha inteira clareia no instante em que a ultima moeda chega.
        mLinhas[k].caixa->SetClarao(k == mNaFesta && carimbou && mTempoDaFesta < FestaDaMatricula::Carimbo(mMoedas) + 0.1f);
    }
    if (mNegado > 0.0f) {
        const bool aceso = Destaque::QuadroEm(kPiscaDoNegado - mNegado, kPiscadasPorSegundo, 2) == 0;
        mLinhas[static_cast<std::size_t>(mCursor)].preco->SetColor(aceso ? kNegado : kSemHoras);
    }
    mFesta->Limpar();
    if (mTempoDaFesta < 0.0f) return;
    // O pulo da festa e do losango do mapa: aqui a linha fica no lugar.
    DesenharAFesta(*mFesta, mLinhas[mNaFesta].icone, Vector2(mLugar.meio, kSaldoEm + 16.0f), mMoedas, mTempoDaFesta, kRaioDaFesta);
}
