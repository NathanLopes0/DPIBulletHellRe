//
// A escolha da dificuldade, antes da selecao de fases.
//

#include "EscolhaDaDificuldade.h"
#include "TextoDeCena.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "SonsDeMenu.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Entrada/Painel.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawCursorDeMenuComponent.h"
#include "../Components/DrawComponents/DrawFaiscasComponent.h"
#include "../Components/DrawComponents/DrawFiguraDoNivelComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawTrilhaDoSemestreComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Curso/SemestreArquivo.h"
#include "../Interface/Destaque.h"
#include "../Interface/QuadroDasMelhorias.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Regras/Variacao.h"

namespace {
    constexpr int kLarguraDoCartao = 420;
    constexpr int kAlturaDoCartao = 300;
    /// As figuras do nivel, dos dois lados do nome (px, a partir do meio do cartao).
    constexpr float kFiguraDeLado = 146.0f;
    constexpr float kFiguraEm = -98.0f;
    constexpr float kEntreCartoes = 250.0f;   ///< do meio da tela ao meio de cada cartao

    /// O meio de cada parte da tela, da altura dela. Com o Modo Semestre os cartoes sobem: a faixa dele e o
    /// botao das horas entram embaixo.
    struct Alturas {
        float titulo;
        float subtitulo;
        float cartoes;
    };
    constexpr Alturas kSoOsNiveis{0.15f, 0.24f, 0.50f};
    constexpr Alturas kComOSemestre{0.09f, 0.16f, 0.42f};

    /// A faixa do semestre, embaixo dos dois cartoes e da largura deles juntos.
    constexpr int kLarguraDaFaixa = 2 * static_cast<int>(kEntreCartoes) + kLarguraDoCartao;
    constexpr int kAlturaDaFaixa = 110;
    /// O que a faixa mostra, de cima para baixo, a partir do meio dela (px): o titulo e a trilha das
    /// provas (DrawTrilhaDoSemestreComponent).
    constexpr float kTituloDaFaixaEm = -31.0f;
    /// O azul do aluno (Hud::CorDoAluno): o semestre e um caminho dele.
    const DrawCartaoComponent::Cores kSemestre{{110, 190, 255, 170}, {24, 38, 58, 235}};
    const DrawCartaoComponent::Cores kSemestreEmFoco{{255, 214, 90, 255}, {30, 46, 68, 250}};
    /// Dos cartoes a faixa, e dela ao botao das horas complementares (px).
    constexpr float kFolgaDaFaixa = 20.0f;
    constexpr float kFolgaDoBotao = 24.0f;
    constexpr int kLarguraDoBotao = 500;
    constexpr int kAlturaDoBotao = 46;

    // As cores da linha escolhida das Opcoes e do menu: o mesmo dourado.
    const DrawCartaoComponent::Cores kParado{{235, 235, 235, 90}, {34, 38, 48, 170}};
    const DrawCartaoComponent::Cores kEmFoco{{255, 214, 90, 255}, {58, 52, 34, 210}};
    /// Quanto o resto da tela escurece com a faixa em foco.
    constexpr float kForcaDoVeu = 150.0f;

    /// O selo de novidade, no canto da faixa.
    constexpr int kLarguraDoSelo = 86;
    constexpr int kAlturaDoSelo = 30;
    constexpr int kFaiscasDaNovidade = 16;
    const DrawCartaoComponent::Cores kSelo{{255, 240, 190, 255}, {214, 150, 20, 255}};

    const Vector3 kNumeroApagado(0.55f, 0.57f, 0.62f);

    /// "1,2 s" - com virgula, que e texto para quem le, e nao dado.
    std::string Segundos(const float s) {
        char buffer[16];
        std::snprintf(buffer, sizeof(buffer), "%.1f s", static_cast<double>(s));
        std::string t = buffer;
        for (char& c : t) if (c == '.') c = ',';
        return t;
    }
}

EscolhaDaDificuldade::EscolhaDaDificuldade(Game* game)
    : Scene(game, SceneType::EscolhaDaDificuldade),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void EscolhaDaDificuldade::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;
    const bool comSemestre = mGame->SemestreLiberado();
    const Alturas& em = comSemestre ? kComOSemestre : kSoOsNiveis;
    const float yDosCartoes = altura * em.cartoes;

    Texto("DIFICULDADE", meio, altura * em.titulo, 52, 760);
    Texto(mGame->QuantosJogadores() > 1 ? "Escolham juntos como vão encarar o semestre."
                                        : "Como você vai encarar o semestre?",
          meio, altura * em.subtitulo, 24, 900);

    for (int k = 0; k < Dificuldade::kQuantos; ++k) {
        CriarCartaoDoNivel(k, meio + (k == 0 ? -kEntreCartoes : kEntreCartoes), yDosCartoes);
    }

    // O Modo Semestre, para quem ja passou no TCC; em dupla, um dos dois (requisitos-semestre.md,
    // D1 e S11).
    if (comSemestre) {
        auto veu = std::make_unique<Actor>(this);
        veu->SetPosition(Vector2(meio, altura / 2.0f));
        constexpr SDL_Color kNada{0, 0, 0, 0};
        mVeu = veu->AddComponent<DrawCaixaComponent>(static_cast<int>(largura), static_cast<int>(altura), kNada,
                                                     kNada, 0, kOrdemDoVeu);
        AddActor(std::move(veu));
        const float yDaFaixa = yDosCartoes + (kAlturaDoCartao + kAlturaDaFaixa) / 2.0f + kFolgaDaFaixa;
        CriarFaixaDoSemestre(meio, yDaFaixa);
        if (!Semestre::Carregadas().horas.Vazia()) {
            CriarBotaoDasHoras(meio, yDaFaixa + (kAlturaDaFaixa + kAlturaDoBotao) / 2.0f + kFolgaDoBotao);
        }
    }

    mRodape = CriarRodape(*this, mFonte.get(),
                          {Painel::Manche(Painel::Jogador::Um, "escolher"),
                           {Painel::Jogador::Um, Painel::Botao::Um, "confirmar"},
                           {Painel::Jogador::Um, Painel::Botao::Dois, "trocar quem joga"},
                           {Painel::Jogador::Um, Painel::Botao::Tres, "personagem"}},
                          kOrdemDoTextoDaFaixa);

    // O cursor comeca onde a partida esta, ja em foco; quem volta do semestre, no semestre.
    mCursor.nivel = mGame->NivelDeDificuldade();
    if (mGame->TirarVoltaAoModoSemestre() && mFaixaDoSemestre) mCursor.onde = Semestre::Cursor::Em::Semestre;
    for (int k = 0; k < kLugares; ++k) mFocos[static_cast<size_t>(k)] = ComOCursor(k) ? 1.0f : 0.0f;
    mEntrada.Atualizar(0.0f);
    Mostrar();

    // O dia em que o modo abriu: ele aparece antes de a tela deixar escolher.
    if (mFaixaDoSemestre && mGame->SemestreParaRevelar()) {
        mRodape->SetIsVisible(false);
        MostrarBotaoDasHoras(false);
        RevelacaoDoSemestre::Faixa faixa;
        faixa.lugar = mTrilha->GetOwner()->GetPosition();
        faixa.largura = kLarguraDaFaixa;
        faixa.altura = kAlturaDaFaixa;
        faixa.caixa = mFaixaDoSemestre;
        faixa.trilha = mTrilha;
        faixa.numeros = mNumeros;
        faixa.textos = mTextosDaFaixa;
        faixa.novidade = mNovidade;
        mRevelacao = std::make_unique<RevelacaoDoSemestre>(*this, mFonte.get(), mVeu, kForcaDoVeu / 255.0f, std::move(faixa));
    }
}

void EscolhaDaDificuldade::CriarCartaoDoNivel(const int k, const float x, const float y) {
    const Dificuldade::Nivel n = Dificuldade::kNiveis[k];

    auto cartao = std::make_unique<Actor>(this);
    cartao->SetPosition(Vector2(x, y));
    mCartoes[static_cast<size_t>(k)] = cartao->AddComponent<DrawCartaoComponent>(kLarguraDoCartao, kAlturaDoCartao,
                                                                                 kParado, kEmFoco, 100);
    mEntrada.Acrescentar(AddActor(std::move(cartao)), k);
    mEstouros[static_cast<size_t>(k)] = Estouro(Vector2(x, y), kLarguraDoCartao, kAlturaDoCartao);
    for (int lado = 0; lado < 2; ++lado) {
        auto figura = std::make_unique<Actor>(this);
        figura->SetPosition(Vector2(x + (lado == 0 ? -kFiguraDeLado : kFiguraDeLado), y + kFiguraEm));
        mFiguras[static_cast<size_t>(k)][static_cast<size_t>(lado)] =
            figura->AddComponent<DrawFiguraDoNivelComponent>(n, kOrdemDoTexto);
        mEntrada.Acrescentar(AddActor(std::move(figura)), k);
    }
    auto texto = [&](const std::string& conteudo, const float dy, const int tamanho, const int larguraMaxima,
                     const int linhas = 1) {
        Actor* ator = Texto(conteudo, x, y + dy, tamanho, larguraMaxima, linhas);
        mEntrada.Acrescentar(ator, k);
        return ator->GetComponent<DrawTextComponent>();
    };

    // O nome na cor do nivel: o vermelho do Dificil e o do selo da batalha.
    auto* nome = texto(Dificuldade::Nome(n), -95.0f, 44, 380);
    if (n == Dificuldade::Nivel::Dificil) {
        const float* c = Dificuldade::kCorDoDificil;
        nome->SetColor(Vector3(c[0], c[1], c[2]));
    }
    texto(Dificuldade::Descricao(n), -28.0f, 22, 360, 3);
    // O que o nivel da a mais, dourado: no Dificil, o caminho para as optativas.
    if (const std::string vantagem = Dificuldade::Vantagem(n); !vantagem.empty()) {
        texto(vantagem, 46.0f, 20, 360, 2)->SetColor(Color::Gold);
    }
    texto("Depois de um acerto, " + Segundos(Dificuldade::Invencibilidade(n)) + " piscando.", 95.0f, 20, 360);
}

void EscolhaDaDificuldade::CriarFaixaDoSemestre(const float x, const float y) {
    std::vector<Dificuldade::Nivel> niveis;
    for (const Semestre::Etapa& e : Semestre::Carregadas().etapas) niveis.push_back(e.nivel);
    const int quantas = static_cast<int>(niveis.size());
    const bool novidade = mGame->SemestreENovidade();
    const auto guardado = mGame->SemestreParaContinuar();
    // Na revelacao quem poe a faixa em cena e ela, e nao a fila dos cartoes.
    const bool naFila = !mGame->SemestreParaRevelar();
    const auto acrescentar = [&](Actor* ator, const int fila) {
        if (naFila) mEntrada.Acrescentar(ator, fila);
        return ator;
    };

    auto faixa = std::make_unique<Actor>(this);
    faixa->SetPosition(Vector2(x, y));
    mFaixaDoSemestre = faixa->AddComponent<DrawCartaoComponent>(kLarguraDaFaixa, kAlturaDaFaixa, kSemestre,
                                                               kSemestreEmFoco, kOrdemDaFaixa);
    acrescentar(AddActor(std::move(faixa)), kFaixa);
    mEstouros[kFaixa] = Estouro(Vector2(x, y), kLarguraDaFaixa, kAlturaDaFaixa);

    auto trilha = std::make_unique<Actor>(this);
    trilha->SetPosition(Vector2(x, y));
    mTrilha = trilha->AddComponent<DrawTrilhaDoSemestreComponent>(std::move(niveis), kLarguraDaFaixa, kAlturaDaFaixa,
                                                                 kOrdemDaTrilha);
    acrescentar(AddActor(std::move(trilha)), kFaixa);

    auto texto = [&](const std::string& conteudo, const Vector2& onde, const int tamanho, const int larguraMaxima) {
        return acrescentar(Texto(conteudo, x + onde.x, y + onde.y, tamanho, larguraMaxima, 1, kOrdemDoTextoDaFaixa), kFaixa)
            ->GetComponent<DrawTextComponent>();
    };
    mTextosDaFaixa.push_back(texto(QuadroDoSemestre::DaFaixa(guardado ? guardado->prova : 0, guardado ? guardado->quantas : 0,
                                                             guardado && guardado->aFinal, guardado && guardado->perdida),
                                   Vector2(0.0f, kTituloDaFaixaEm), 34, 700));
    mTextosDaFaixa.back()->SetColor(Vector3(110.0f / 255.0f, 190.0f / 255.0f, 1.0f));
    for (int k = 0; k < quantas; ++k) {
        const Vector2 lugar = DrawTrilhaDoSemestreComponent::LugarDaProva(k, quantas);
        mNumeros.push_back(texto(std::to_string(k + 1), lugar, 18, 40));
        mNumeros.back()->SetColor(kNumeroApagado);
    }
    mNumerosAcesos.assign(mNumeros.size(), false);

    if (novidade) {
        auto faiscas = std::make_unique<Actor>(this);
        faiscas->SetPosition(Vector2(x, y));
        mFaiscas = faiscas->AddComponent<DrawFaiscasComponent>(kLarguraDaFaixa, kAlturaDaFaixa, kSemestreEmFoco.moldura,
                                                              kFaiscasDaNovidade, kOrdemDaTrilha);
        mNovidade.push_back(acrescentar(AddActor(std::move(faiscas)), kFaixa));
        const Vector2 canto(static_cast<float>(kLarguraDaFaixa) / 2.0f - 66.0f, -static_cast<float>(kAlturaDaFaixa) / 2.0f);
        auto selo = std::make_unique<Actor>(this);
        selo->SetPosition(Vector2(x, y) + canto);
        selo->AddComponent<DrawCartaoComponent>(kLarguraDoSelo, kAlturaDoSelo, kSelo, kSelo, kOrdemDoSelo);
        mNovidade.push_back(acrescentar(AddActor(std::move(selo)), kFaixa + 1));
        mNovidade.push_back(acrescentar(Texto("NOVO!", x + canto.x, y + canto.y, 19, kLarguraDoSelo, 1, kOrdemDoSelo + 1),
                                        kFaixa + 1));
    }
}

void EscolhaDaDificuldade::CriarBotaoDasHoras(const float x, const float y) {
    std::vector<int> saldos;
    bool compra = false;
    for (std::size_t quem = 0; quem < mGame->QuantosJogadores(); ++quem) {
        const HorasDoSemestre::Carteira& dele = mGame->HorasDe(quem);
        saldos.push_back(dele.horas);
        compra = compra || HorasDoSemestre::PodeComprarAlguma(Semestre::Carregadas().horas, dele);
    }

    auto botao = std::make_unique<Actor>(this);
    botao->SetPosition(Vector2(x, y));
    mBotaoDasHoras = botao->AddComponent<DrawCartaoComponent>(kLarguraDoBotao, kAlturaDoBotao, kSemestre, kSemestreEmFoco,
                                                              kOrdemDaFaixa);
    mEntrada.Acrescentar(AddActor(std::move(botao)), kHoras);
    mEstouros[kHoras] = Estouro(Vector2(x, y), kLarguraDoBotao, kAlturaDoBotao);
    Actor* texto = Texto(QuadroDasMelhorias::Botao(saldos), x, y, 21, kLarguraDoBotao - 24, 1, kOrdemDoTextoDaFaixa);
    mEntrada.Acrescentar(texto, kHoras);
    mTextoDasHoras = texto->GetComponent<DrawTextComponent>();
    if (compra) mTextoDasHoras->SetColor(Color::Gold);
}

void EscolhaDaDificuldade::MostrarBotaoDasHoras(const bool mostrar) {
    if (!mBotaoDasHoras) return;
    mBotaoDasHoras->SetIsVisible(mostrar);
    mTextoDasHoras->SetIsVisible(mostrar);
}

DrawCursorDeMenuComponent* EscolhaDaDificuldade::Estouro(const Vector2& onde, const int largura, const int altura) {
    auto ator = std::make_unique<Actor>(this);
    ator->SetPosition(onde);
    return AddActor(std::move(ator))
        ->AddComponent<DrawCursorDeMenuComponent>(DrawCursorDeMenuComponent::Forma::Nenhuma, largura, altura,
                                                  kEmFoco.moldura, kOrdemDoSelo + 2);
}

void EscolhaDaDificuldade::Confirmar(std::function<void()> noFim) {
    SonsDeMenu::Confirmar(mGame);
    mConfirmacao.Comecar(std::move(noFim));
}

Actor* EscolhaDaDificuldade::Texto(const std::string& conteudo, const float x, const float y,
                                   const int tamanho, const int larguraMaxima, const int linhas, const int ordem) {
    return CriarTexto(*this, mFonte.get(), conteudo, Vector2(x, y), tamanho, larguraMaxima,
                      (tamanho + 8) * linhas, ordem)->GetOwner();
}

bool EscolhaDaDificuldade::ComOCursor(const int k) const {
    using Em = Semestre::Cursor::Em;
    if (k == kFaixa) return mCursor.onde == Em::Semestre;
    if (k == kHoras) return mCursor.onde == Em::Horas;
    return mCursor.onde == Em::Niveis && Dificuldade::kNiveis[k] == mCursor.nivel;
}

void EscolhaDaDificuldade::Mostrar() {
    const float pulso = Destaque::Pulso(mTempo);
    for (int k = 0; k < Dificuldade::kQuantos; ++k) {
        const auto i = static_cast<size_t>(k);
        if (auto* c = mCartoes[i]) {
            c->SetFoco(mFocos[i], pulso);
            c->SetClarao(ComOCursor(k) && mConfirmacao.Clarao());
        }
        for (auto* figura : mFiguras[i]) {
            if (figura) figura->SetFoco(mFocos[i], mTempo);
        }
    }
    for (int k = 0; k < kLugares; ++k) {
        if (auto* e = mEstouros[static_cast<size_t>(k)]) e->SetEscolha(ComOCursor(k) ? mConfirmacao.Tempo() : -1.0f);
    }
    // Enquanto ele aparece, a faixa e o veu sao da revelacao.
    if (!mFaixaDoSemestre || mRevelacao) return;

    const float foco = Destaque::EmPassos(mFocos[kFaixa], Destaque::kPassosDoFoco);
    mFaixaDoSemestre->SetFoco(foco, pulso);
    mFaixaDoSemestre->SetClarao(ComOCursor(kFaixa) && mConfirmacao.Clarao());
    const float focoDasHoras = Destaque::EmPassos(mFocos[kHoras], Destaque::kPassosDoFoco);
    if (mBotaoDasHoras) {
        mBotaoDasHoras->SetFoco(focoDasHoras, pulso);
        mBotaoDasHoras->SetClarao(ComOCursor(kHoras) && mConfirmacao.Clarao());
    }
    // De um para o outro o veu fica: so os niveis o tiram.
    mVeu->SetFundo({0, 0, 0, static_cast<Uint8>(kForcaDoVeu * std::min(1.0f, foco + focoDasHoras))});
    mTrilha->SetFoco(foco);
    mTrilha->SetTempo(mTempo);
    if (mFaiscas) mFaiscas->SetTempo(mTempo);
    const int quantas = static_cast<int>(mNumeros.size());
    for (int k = 0; k < quantas; ++k) {
        const auto i = static_cast<size_t>(k);
        const bool aceso = Destaque::PassoDaTrilha(mTempo, k, quantas).aceso > 0.5f;
        if (aceso == mNumerosAcesos[i]) continue;
        mNumerosAcesos[i] = aceso;
        mNumeros[i]->SetColor(aceso ? Color::White : kNumeroApagado);
    }
}

void EscolhaDaDificuldade::OnUpdate(const float deltaTime) {
    mTempo += deltaTime;
    for (int k = 0; k < kLugares; ++k) {
        float& foco = mFocos[static_cast<size_t>(k)];
        foco = Destaque::Andar(foco, ComOCursor(k), deltaTime);
    }
    mEntrada.Atualizar(mTempo);
    // A fila mostra tudo o que e dela: na revelacao, o botao das horas continua fora.
    if (mRevelacao) MostrarBotaoDasHoras(false);
    mConfirmacao.Atualizar(deltaTime);
    Mostrar();
    if (!mRevelacao) return;
    mRevelacao->Atualizar(deltaTime);
    if (mRevelacao->Indo()) mCursor.onde = Semestre::Cursor::Em::Semestre;
    if (mRevelacao->Terminou()) TerminarARevelacao();
}

void EscolhaDaDificuldade::TerminarARevelacao() {
    mRevelacao.reset();
    mGame->MarcarSemestreRevelado();
    mRodape->SetIsVisible(true);
    MostrarBotaoDasHoras(true);
    // A trilha continua toda acesa, como a revelacao a deixou, e dali segue a volta dela.
    const int quantas = static_cast<int>(mNumeros.size());
    mTempo = Destaque::VoltaDaTrilha(quantas) + Destaque::kEntrePassos * static_cast<float>(quantas);
    mNumerosAcesos.assign(mNumeros.size(), true);
    // O botao que seguiu a revelacao, ainda apertado, nao escolhe nada.
    for (Borda* b : {&mBordaConfirmar, &mBordaVoltar, &mBordaEsquerda, &mBordaDireita, &mBordaCima, &mBordaBaixo,
                     &mBordaPersonagemUm, &mBordaPersonagemDois}) {
        b->Segurar();
    }
    Mostrar();
}

void EscolhaDaDificuldade::OnProcessInput(const Uint8* keyState) {

    if (mRevelacao) {
        mRevelacao->Processar(keyState);
        return;
    }

    // Escolhido: so o botao de confirmar ainda faz algo, que e pular o pisca.
    if (mConfirmacao.Andando()) {
        bool confirmar = keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
        for (const Painel::Jogador quem : Painel::kJogadores) {
            confirmar = confirmar || Painel::Apertado(keyState, quem, Painel::Botao::Um);
        }
        if (mBordaConfirmar.Bateu(confirmar)) mConfirmacao.Pular();
        return;
    }

    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];
    if (mBordaVoltar.Bateu(voltar)) {
        mGame->RequestSceneChange(SceneType::Identificacao);
        return;
    }

    // O Botao 3 de cada painel troca a personagem daquele aluno - a de um perfil que ja existia
    // tambem, que de outro jeito nunca veria as pecas novas.
    if (mBordaPersonagemUm.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres))) {
        mGame->EditarPersonagem(0);
        return;
    }
    if (mBordaPersonagemDois.Bateu(Painel::Apertado(keyState, Painel::Jogador::Dois, Painel::Botao::Tres)) &&
        mGame->QuantosJogadores() > 1) {
        mGame->EditarPersonagem(1);
        return;
    }

#ifndef DPI_GABINETE
    // F8 (desenvolvimento): as horas e as melhorias do Modo Semestre voltam ao zero.
    if (mBordaDesfazer.Bateu(keyState[SDL_SCANCODE_F8] != 0)) {
        if (mGame->DesfazerAsMelhorias()) mGame->VoltarAoModoSemestre();
        return;
    }
#endif

    // Qualquer um dos dois escolhe: os dois jogam no mesmo nivel.
    bool esquerda = false, direita = false, cima = false, baixo = false, confirmar = false;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        esquerda = esquerda || Painel::Apertado(keyState, quem, Painel::Direcao::Esquerda);
        direita = direita || Painel::Apertado(keyState, quem, Painel::Direcao::Direita);
        cima = cima || Painel::Apertado(keyState, quem, Painel::Direcao::Cima);
        baixo = baixo || Painel::Apertado(keyState, quem, Painel::Direcao::Baixo);
        confirmar = confirmar || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    }
    confirmar = confirmar || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];

    // Sem o semestre nao ha nada embaixo: cima e baixo trocam o nivel, como os lados.
    if (!mFaixaDoSemestre) {
        esquerda = esquerda || cima;
        direita = direita || baixo;
        cima = baixo = false;
    }

    int lado = 0, altura = 0;
    if (mBordaEsquerda.Bateu(esquerda)) lado -= 1;
    if (mBordaDireita.Bateu(direita)) lado += 1;
    if (mBordaCima.Bateu(cima)) altura -= 1;
    if (mBordaBaixo.Bateu(baixo)) altura += 1;
    if (lado != 0 || altura != 0) {
        const Semestre::Cursor antes = mCursor;
        mCursor = Semestre::Mover(mCursor, lado, altura, mBotaoDasHoras != nullptr);
        if (mCursor.onde != antes.onde || mCursor.nivel != antes.nivel) SonsDeMenu::Mudar(mGame);
    }

    if (mBordaConfirmar.Bateu(confirmar)) {
        if (mCursor.onde == Semestre::Cursor::Em::Semestre) {
            // O que ficou no meio continua; para comecar outro, tranca-se esse na tela dele.
            // Cada semestre com a sua semente: o plano sorteado sai no log (Game::ComecarSemestre). Quem tem o
            // Veterano escolhe um poder antes da primeira prova.
            Confirmar([this] {
                if (mGame->ContinuarSemestre() || mGame->ComecarSemestre(Variacao::SementeNova())) mGame->SeguirNoSemestre();
            });
            return;
        }
        if (mCursor.onde == Semestre::Cursor::Em::Horas) {
            Confirmar([this] { mGame->RequestSceneChange(SceneType::Melhorias); });
            return;
        }
        Confirmar([this] {
            mGame->DefinirDificuldade(mCursor.nivel);
            mGame->IrParaASelecao();
        });
        return;
    }
}
