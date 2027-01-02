//
// A loja dos cosmeticos de um aluno: o provador e a grade.
//

#include "ListaDeCosmeticos.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <string>

#include <SDL_scancode.h>

#include "CosmeticosDaTela.h"
#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Aluno/CosmeticosArquivo.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawFigurinhasComponent.h"
#include "../Components/DrawComponents/DrawRecorteComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Entrada/Painel.h"
#include "../Interface/BarraDaNota.h"
#include "../Interface/Conforto.h"
#include "../Interface/Destaque.h"
#include "../Interface/QuadroDasMelhorias.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"
#include "../Motor/Relogio.h"
#include "../Personagem/ComporPersonagem.h"
#include "../Personagem/PersonagensArquivo.h"
#include "../Regras/Nota.h"

namespace {
    using QuadroDosCosmeticos::Estado;

    // De cima para baixo (px da tela, que e a mesma sozinho e em dupla).
    constexpr float kSaldoEm = 106.0f;
    constexpr float kProvadorEm = 238.0f;
    constexpr int kAlturaDoProvador = 212;
    constexpr float kNomesEm = 361.0f;
    /// A janela da grade: tres linhas inteiras e um pedaco da seguinte.
    constexpr float kGradeEm = 376.0f;
    constexpr float kAlturaDaGrade = 237.0f;
    constexpr float kEspia = 30.0f;
    /// O foco de uma celula passa um pouco dela: o recorte tambem passa da janela, em cima e embaixo (px).
    constexpr int kFolgaDoRecorte = 4;
    /// Quao depressa a grade chega onde vai parar (por segundo).
    constexpr float kPressaDaRolagem = 14.0f;
    constexpr int kLarguraDaBarra = 6;
    /// Da borda da grade ao meio da barra (px).
    constexpr float kBarraAoLado = 10.0f;
    constexpr SDL_Color kTrilho{40, 48, 70, 200};
    constexpr SDL_Color kCorDaBarra{150, 176, 226, 255};
    constexpr int kFolgaDaCelula = 8;
    /// Entre uma linha da grade e a outra. Em dupla a coluna e estreita, e o texto da celula fica embaixo do icone.
    constexpr float kEntreLinhas = 69.0f;
    constexpr float kEntreLinhasDaMetade = 84.0f;
    constexpr float kEntreLinhasDe(const bool metade) { return metade ? kEntreLinhasDaMetade : kEntreLinhas; }
    constexpr float kNomeEm = 643.0f;
    constexpr float kPiadaEm = 675.0f;
    constexpr float kRecadoEm = 712.0f;

    constexpr float kLadoDoIcone = 48.0f;
    constexpr float kIconeNaTela = 2.0f;   ///< o icone e de 24 px

    constexpr int kOrdemDaCaixa = 100;
    constexpr int kOrdemDaTela = 101;   ///< a moldura e a barra, atras de quem anda
    constexpr int kOrdemDosTiros = 101;
    constexpr int kOrdemDosEnfeites = 102;
    constexpr int kOrdemDoAluno = 108;
    constexpr int kOrdemDoTexto = 120;
    // A grade fica depois do resto: o recorte dela so pode cortar a grade.
    constexpr int kOrdemDoRecorte = 129;
    constexpr int kOrdemDaCelula = 130;
    constexpr int kOrdemDoIcone = 135;
    constexpr int kOrdemDoTextoDaCelula = 140;
    constexpr int kOrdemDoFimDoRecorte = 149;

    // O botao das melhorias, na altura do saldo: da borda da lista ao meio dele, o tamanho e a letra.
    const Vector2 kBotaoInteiro(180.0f, 40.0f);
    const Vector2 kBotaoDaMetade(148.0f, 36.0f);

    // O passeio do provador.
    constexpr float kVoltasPorSegundo = 0.11f;
    /// Da beirada do provador ao ponto em que ele volta: o aluno e o chapeu param antes da moldura.
    constexpr float kMargemDoPasseio = 132.0f;
    constexpr float kMargemDaMetade = 96.0f;
    /// Do meio do provador ao meio do aluno: o chapeu e a fala ficam em cima.
    constexpr float kAlunoAbaixoDoMeio = 62.0f;
    constexpr float kPrimeiraFala = 0.35f;
    constexpr float kEntreFalas = 3.0f;
    constexpr float kEntreDuvidas = 0.55f;
    constexpr float kRapidezDaDuvida = 260.0f;
    constexpr int kLadoDaDuvida = 24;
    constexpr int kQuadrosDaDuvida = 7;

    // A moldura e a barra do provador.
    constexpr int kColunasDaMoldura = 40;          ///< px da arte de cada lado
    constexpr int kColunasDaMetade = 22;
    constexpr int kEspessuraDaBarra = 28;
    constexpr float kBarraAcimaDoFim = 42.0f;      ///< do fim do provador ao topo dela
    constexpr float kAoLadoDaBarra = 18.0f;        ///< da moldura ao comeco dela
    /// Quanto o aluno sobe para ela caber embaixo dele (px), e quao depressa (por segundo).
    constexpr float kSobeComABarra = 34.0f;
    constexpr float kPressaDaSubida = 12.0f;
    /// A nota de mentira vai e volta neste tempo (s), e para um pouco nas pontas.
    constexpr float kVoltaDaNota = 11.0f;

    constexpr float kPiscaDoNegado = 0.45f;
    constexpr float kPiscadasPorSegundo = 9.0f;

    const DrawCartaoComponent::Cores kParada{{235, 235, 235, 70}, {34, 38, 48, 190}};
    const DrawCartaoComponent::Cores kEmUso{{120, 214, 140, 200}, {30, 58, 44, 215}};
    const DrawCartaoComponent::Cores kComCursor{{255, 214, 90, 255}, {58, 52, 34, 225}};
    const DrawCartaoComponent::Cores kProvador{{96, 118, 170, 160}, {20, 24, 36, 215}};
    const Vector3 kVerde(0.55f, 0.86f, 0.6f);
    const Vector3 kSemHoras(0.62f, 0.64f, 0.7f);
    const Vector3 kNegado(1.0f, 0.45f, 0.42f);
    const Vector3 kDaFrase(0.8f, 0.86f, 0.94f);
}

ListaDeCosmeticos::ListaDeCosmeticos(Scene& cena, Font* fonte, const std::size_t quem, const Lugar& lugar)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mQuem(quem), mLugar(lugar),
      mMelhorias(cena, fonte, "MELHORIAS",
                 Vector2(lugar.meio - lugar.largura / 2.0f + (lugar.metade ? kBotaoDaMetade : kBotaoInteiro).x / 2.0f, kSaldoEm),
                 lugar.metade ? kBotaoDaMetade : kBotaoInteiro, lugar.metade ? 18 : 21) {
    const auto texto = [&](const float y, const int tamanho, const int altura) {
        return CriarTexto(mCena, mFonte, " ", Vector2(mLugar.meio, y), tamanho, static_cast<int>(mLugar.largura), altura,
                          kOrdemDoTexto);
    };
    mSaldo = texto(kSaldoEm, mLugar.metade ? 26 : 30, 36);
    mSaldo->SetColor(mLugar.metade ? CorDoTextoDoAluno(mQuem) : Color::Gold);
    CriarOProvador();
    CriarAGrade();
    mNome = texto(kNomeEm, 26, 32);
    mPiada = texto(kPiadaEm, mLugar.metade ? 17 : 20, 44);
    mPiada->SetColor(kDaFrase);
    // Sempre numa linha so: a frase comprida demais para a metade da tela encolhe, em vez de quebrar.
    mPiada->SetLarguraDeQuebra(static_cast<unsigned>(mLugar.largura) * 2);
    mRecado = texto(kRecadoEm, mLugar.metade ? 17 : 19, 26);
    Provar();
    Escrever();
}

const Cosmeticos::Item* ListaDeCosmeticos::NoCursor() const {
    return QuadroDosCosmeticos::NoCursor(Cosmeticos::Carregados(), mCursor);
}

void ListaDeCosmeticos::CriarOProvador() {
    auto caixa = std::make_unique<Actor>(&mCena);
    caixa->SetPosition(Vector2(mLugar.meio, kProvadorEm));
    caixa->AddComponent<DrawCartaoComponent>(static_cast<int>(mLugar.largura), kAlturaDoProvador, kProvador, kProvador,
                                             kOrdemDaCaixa);
    mCena.AddActor(std::move(caixa));

    // Um fio para dentro da caixa do provador.
    const int colunas = mLugar.metade ? kColunasDaMetade : kColunasDaMoldura;
    const SDL_Rect dentro{static_cast<int>(mLugar.meio - mLugar.largura / 2.0f) + 4,
                          static_cast<int>(kProvadorEm) - kAlturaDoProvador / 2 + 4, static_cast<int>(mLugar.largura) - 8,
                          kAlturaDoProvador - 8};
    auto moldura = std::make_unique<Actor>(&mCena);
    mMoldura = moldura->AddComponent<DrawMolduraEnfeitadaComponent>(kOrdemDaTela);
    mMoldura->NaVitrine(dentro, colunas);
    mCena.AddActor(std::move(moldura));
    auto barra = std::make_unique<Actor>(&mCena);
    const float margem = static_cast<float>(colunas * EnfeitesDaTela::kEscala) + kAoLadoDaBarra;
    barra->SetPosition(Vector2(static_cast<float>(dentro.x) + margem,
                               kProvadorEm + static_cast<float>(kAlturaDoProvador) / 2.0f - kBarraAcimaDoFim));
    mBarraDaNota = barra->AddComponent<DrawBarraDaNotaComponent>(dentro.w - static_cast<int>(2.0f * margem), kEspessuraDaBarra,
                                                                 kOrdemDaTela);
    mCena.AddActor(std::move(barra));

    auto tiros = std::make_unique<Actor>(&mCena);
    mTiros = tiros->AddComponent<DrawFigurinhasComponent>(kOrdemDosTiros);
    mCena.AddActor(std::move(tiros));

    auto aluno = std::make_unique<Actor>(&mCena);
    aluno->SetPosition(Vector2(mLugar.meio, kProvadorEm + kAlunoAbaixoDoMeio));
    mAluno = mCena.AddActor(std::move(aluno));
    PorACara(mGame->ComCapelo(mQuem));
    mEnfeites = std::make_unique<EnfeitesDoAluno>(mCena, mFonte, *mAluno, kOrdemDosEnfeites);
}

void ListaDeCosmeticos::PorACara(const bool comCapelo) {
    auto* desenho = mAluno->GetComponent<DrawAnimatedComponent>();
    if (desenho && comCapelo == mDeCapelo) return;
    const Personagens::Composta c =
        Personagens::Compor(mGame, Personagens::Carregado(), mGame->AparenciaDe(mQuem), comCapelo);
    if (!c.ok) return;
    mDeCapelo = comCapelo;
    if (desenho) {
        desenho->LoadSpriteSheet(c.chaveDaTextura, c.atlas);
        return;
    }
    desenho = mAluno->AddComponent<DrawAnimatedComponent>(c.chaveDaTextura, c.atlas, kOrdemDoAluno);
    desenho->AddAnimation("Andando", {0, 1, 2, 3});
    desenho->SetAnimFPS(8.0f);
    desenho->SetAnimation("Andando");
}

void ListaDeCosmeticos::CriarAGrade() {
    const Cosmeticos::Catalogo& catalogo = Cosmeticos::Carregados();
    const float passo = mLugar.largura / static_cast<float>(Cosmeticos::kLugares.size());
    const float esquerda = mLugar.meio - mLugar.largura / 2.0f;
    const float entreLinhas = kEntreLinhasDe(mLugar.metade);
    for (std::size_t coluna = 0; coluna < Cosmeticos::kLugares.size(); ++coluna) {
        const float x = esquerda + passo * (static_cast<float>(coluna) + 0.5f);
        CriarTexto(mCena, mFonte, Cosmeticos::Nome(Cosmeticos::kLugares[coluna]), Vector2(x, kNomesEm),
                   mLugar.metade ? 17 : 20, static_cast<int>(passo), 26, kOrdemDoTexto)->SetColor(Color::LightBlue);
        const auto itens = catalogo.Do(Cosmeticos::kLugares[coluna]);
        for (int linha = 0; linha < static_cast<int>(itens.size()); ++linha) {
            Celula c;
            c.item = itens[static_cast<std::size_t>(linha)];
            c.onde = {static_cast<int>(coluna), linha};
            auto caixa = std::make_unique<Actor>(&mCena);
            caixa->SetPosition(Vector2(x, kGradeEm));
            c.caixa = caixa->AddComponent<DrawCartaoComponent>(static_cast<int>(passo) - kFolgaDaCelula,
                                                               static_cast<int>(entreLinhas) - kFolgaDaCelula, kParada, kComCursor,
                                                               kOrdemDaCelula);
            c.caixa->SetCantoneiras(false);
            mCena.AddActor(std::move(caixa));

            // O icone e o texto no meio da celula: lado a lado, ou, em dupla, um em cima do outro.
            const float larguraDoTexto = mLugar.metade ? passo - static_cast<float>(kFolgaDaCelula) : 66.0f;
            const float comeco = x - (kLadoDoIcone + larguraDoTexto) / 2.0f;
            c.doIcone = mLugar.metade ? Vector2(0.0f, -10.0f) : Vector2(comeco + kLadoDoIcone / 2.0f - x, 0.0f);
            c.doTexto = mLugar.metade ? Vector2(0.0f, 25.0f) : Vector2(comeco + kLadoDoIcone + larguraDoTexto / 2.0f + 2.0f - x, 0.0f);
            auto icone = std::make_unique<Actor>(&mCena);
            c.icone = icone->AddComponent<DrawSpriteComponent>(Caminhos::Asset(Cosmeticos::Icone(*c.item)), kOrdemDoIcone);
            c.icone->SetEscalaPropria(kIconeNaTela);
            mCena.AddActor(std::move(icone));
            c.texto = CriarTexto(mCena, mFonte, " ", Vector2(x, kGradeEm), mLugar.metade ? 15 : 20,
                                 static_cast<int>(larguraDoTexto), mLugar.metade ? 20 : 28, kOrdemDoTextoDaCelula);
            mCelulas.push_back(c);
        }
    }

    // De ponta a ponta da tela: em dupla as duas listas pedem o mesmo recorte.
    auto recorte = std::make_unique<Actor>(&mCena);
    recorte->AddComponent<DrawRecorteComponent>(
        SDL_Rect{0, static_cast<int>(kGradeEm) - kFolgaDoRecorte, mGame->GetWindowWidth(),
                 static_cast<int>(kAlturaDaGrade) + 2 * kFolgaDoRecorte}, kOrdemDoRecorte);
    recorte->AddComponent<DrawRecorteComponent>(std::nullopt, kOrdemDoFimDoRecorte);
    mCena.AddActor(std::move(recorte));

    const float tudo = entreLinhas * static_cast<float>(QuadroDosCosmeticos::Linhas(catalogo));
    if (tudo > kAlturaDaGrade) {
        const float x = mLugar.meio + mLugar.largura / 2.0f + kBarraAoLado;
        auto trilho = std::make_unique<Actor>(&mCena);
        trilho->SetPosition(Vector2(x, kGradeEm + kAlturaDaGrade / 2.0f));
        trilho->AddComponent<DrawCaixaComponent>(kLarguraDaBarra, static_cast<int>(kAlturaDaGrade), kTrilho, kTrilho, 1, kOrdemDaCaixa);
        mCena.AddActor(std::move(trilho));
        auto barra = std::make_unique<Actor>(&mCena);
        barra->SetPosition(Vector2(x, kGradeEm));
        mBarra = barra->AddComponent<DrawCaixaComponent>(kLarguraDaBarra, static_cast<int>(kAlturaDaGrade * kAlturaDaGrade / tudo),
                                                         kCorDaBarra, kCorDaBarra, 1, kOrdemDaCaixa + 1);
        mCena.AddActor(std::move(barra));
    }
    Rolar(0.0f);
}

void ListaDeCosmeticos::Rolar(const float deltaTime) {
    const int linhas = QuadroDosCosmeticos::Linhas(Cosmeticos::Carregados());
    const float entreLinhas = kEntreLinhasDe(mLugar.metade);
    const float ate = QuadroDosCosmeticos::Rolagem(mRolagem, mCursor.linha, linhas, entreLinhas, kAlturaDaGrade, kEspia);
    mRolagem += (ate - mRolagem) * (1.0f - std::exp(-kPressaDaRolagem * deltaTime));
    for (const Celula& c : mCelulas) {
        Actor* caixa = c.caixa->GetOwner();
        const Vector2 meio(caixa->GetPosition().x, kGradeEm + entreLinhas * (static_cast<float>(c.onde.linha) + 0.5f) - mRolagem);
        caixa->SetPosition(meio);
        c.icone->GetOwner()->SetPosition(meio + c.doIcone);
        c.texto->GetOwner()->SetPosition(meio + c.doTexto);
    }
    if (!mBarra) return;
    const float tudo = entreLinhas * static_cast<float>(linhas);
    Actor* barra = mBarra->GetOwner();
    barra->SetPosition(Vector2(barra->GetPosition().x, kGradeEm + kAlturaDaGrade * (mRolagem + kAlturaDaGrade / 2.0f) / tudo));
}

void ListaDeCosmeticos::Provar() {
    std::vector<const Cosmeticos::Item*> veste = Cosmeticos::Usando(Cosmeticos::Carregados(), mGame->ArmarioDe(mQuem));
    if (const Cosmeticos::Item* provando = NoCursor()) {
        veste.erase(std::remove_if(veste.begin(), veste.end(), [&](const auto* i) { return i->lugar == provando->lugar; }),
                    veste.end());
        veste.push_back(provando);
        if (provando->lugar == Cosmeticos::Lugar::Fala) mProximaFala = kPrimeiraFala;
    }
    const bool deChapeu = std::any_of(veste.begin(), veste.end(),
                                      [](const auto* i) { return i->lugar == Cosmeticos::Lugar::Cabeca; });
    PorACara(mGame->Formado(mQuem) && !deChapeu);
    mEnfeites->Vestir(veste);
    const auto daTela = [&](const Cosmeticos::Lugar lugar) {
        const auto e = std::find_if(veste.begin(), veste.end(), [&](const auto* i) { return i->lugar == lugar; });
        return e == veste.end() ? nullptr : *e;
    };
    const auto moldura = CosmeticosDaTela::Moldura(*mGame, daTela(Cosmeticos::Lugar::Moldura));
    mMoldura->Vestir(moldura, moldura);
    const Cosmeticos::Item* barra = daTela(Cosmeticos::Lugar::Barra);
    const auto roupa = CosmeticosDaTela::Barra(*mGame, barra);
    mBarraDaNota->Vestir(roupa, roupa);
    mBarraDaNota->SetIsVisible(barra != nullptr);
}

void ListaDeCosmeticos::Escrever() {
    const int horas = mGame->HorasDe(mQuem).horas;
    const std::string saldo = QuadroDasMelhorias::Saldo(horas);
    mSaldo->SetText(mLugar.metade ? "J" + std::to_string(mQuem + 1) + ": " + saldo : saldo);
    for (const Celula& c : mCelulas) {
        const Estado estado = QuadroDosCosmeticos::EstadoDe(*c.item, horas, mGame->ArmarioDe(mQuem));
        c.texto->SetText(QuadroDosCosmeticos::NaCelula(*c.item, estado));
        c.texto->SetColor(estado == Estado::EmUso ? kVerde : estado == Estado::Guardado ? Color::White
                          : estado == Estado::Compravel ? Color::Gold : kSemHoras);
        c.caixa->SetCores(estado == Estado::EmUso ? kEmUso : kParada, kComCursor);
    }
    const Cosmeticos::Item* item = NoCursor();
    if (!item) {
        mNome->SetText(" ");
        mPiada->SetText(" ");
        mRecado->SetText(NoBotao() ? "Voltar para as melhorias do Modo Semestre." : " ");
        mRecado->SetColor(Color::LightBlue);
        return;
    }
    const Estado estado = QuadroDosCosmeticos::EstadoDe(*item, horas, mGame->ArmarioDe(mQuem));
    mNome->SetText(item->nome);
    mPiada->SetText(Cosmeticos::PiadaEm(*item, Relogio::Ano(std::time(nullptr))));
    mRecado->SetText(QuadroDosCosmeticos::Recado(*item, estado, horas));
    mRecado->SetColor(estado == Estado::EmUso ? kVerde : estado == Estado::FaltamHoras ? kSemHoras : Color::Gold);
}

void ListaDeCosmeticos::Confirmar() {
    if (NoBotao()) {
        mGame->RequestSceneChange(Scene::SceneType::Melhorias);
        return;
    }
    const Cosmeticos::Item* item = NoCursor();
    if (!item) return;
    if (mGame->AlternarCosmetico(*item, mQuem)) {
        SonsDeMenu::Confirmar(mGame);
    } else if (mGame->ComprarCosmetico(*item, mQuem) > 0) {
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    } else {
        mNegado = kPiscaDoNegado;
        return;
    }
    Provar();
    Escrever();
}

void ListaDeCosmeticos::ProcessarInput(const Uint8* keyState) {
    const Painel::Jogador eu = mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    const bool teclado = mQuem == 0 && (keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER]);
    int lado = 0, altura = 0;
    if (mBordaCima.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Cima))) altura -= 1;
    if (mBordaBaixo.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Baixo))) altura += 1;
    if (mBordaEsquerda.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Esquerda))) lado -= 1;
    if (mBordaDireita.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Direita))) lado += 1;
    if (lado != 0 || altura != 0) {
        mCursor = QuadroDosCosmeticos::Mover(Cosmeticos::Carregados(), mCursor, lado, altura);
        mNegado = 0.0f;
        SonsDeMenu::Mudar(mGame);
        Provar();
        Escrever();
    }
    if (mBordaConfirmar.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Um) || teclado)) Confirmar();
}

void ListaDeCosmeticos::Atualizar(const float deltaTime) {
    mTempo += deltaTime;
    AndarNoProvador(deltaTime);
    if (mNegado > 0.0f) {
        mNegado = std::max(0.0f, mNegado - deltaTime);
        if (mNegado <= 0.0f) Escrever();
    }
    Rolar(deltaTime);
    const float pulso = Destaque::Pulso(mTempo);
    mMelhorias.Atualizar(deltaTime, NoBotao(), pulso);
    for (Celula& c : mCelulas) {
        const bool noCursor = c.onde.coluna == mCursor.coluna && c.onde.linha == mCursor.linha;
        c.foco = Destaque::Andar(c.foco, noCursor, deltaTime);
        c.caixa->SetFoco(c.foco, pulso);
        if (noCursor && mNegado > 0.0f) {
            const bool aceso = Destaque::QuadroEm(kPiscaDoNegado - mNegado, Conforto::TrocasPorSegundo(kPiscadasPorSegundo), 2) == 0;
            c.texto->SetColor(aceso ? kNegado : kSemHoras);
        }
    }
}

void ListaDeCosmeticos::AndarNoProvador(const float deltaTime) {
    // De um lado ao outro, freando nas pontas: o rastro e o mascote precisam de caminho.
    mPasseio += deltaTime * kVoltasPorSegundo;
    const float ate = mLugar.largura / 2.0f - (mLugar.metade ? kMargemDaMetade : kMargemDoPasseio);
    const float sobe = mBarraDaNota->IsVisible() ? 1.0f : 0.0f;
    mSubiu += (sobe - mSubiu) * (1.0f - std::exp(-kPressaDaSubida * deltaTime));
    mAluno->SetPosition(Vector2(mLugar.meio + ate * Math::Sin(mPasseio * Math::TwoPi),
                                kProvadorEm + kAlunoAbaixoDoMeio - kSobeComABarra * mSubiu));
    MoverANota(deltaTime);
    mProximaFala -= deltaTime;
    if (mProximaFala <= 0.0f) {
        mProximaFala = kEntreFalas;
        mEnfeites->Falar();
    }
    mEnfeites->Atualizar(deltaTime);

    mProximaDuvida -= deltaTime;
    if (mProximaDuvida <= 0.0f) {
        mProximaDuvida = kEntreDuvidas;
        mDuvidas.push_back(mAluno->GetPosition());
    }
    const float alto = kProvadorEm - static_cast<float>(kAlturaDoProvador) / 2.0f + static_cast<float>(kLadoDaDuvida);
    for (Vector2& d : mDuvidas) d.y -= kRapidezDaDuvida * deltaTime;
    mDuvidas.erase(std::remove_if(mDuvidas.begin(), mDuvidas.end(), [&](const Vector2& d) { return d.y < alto; }), mDuvidas.end());

    // A folha da duvida: a do cursor, a que ele usa, ou a de sempre.
    const Cosmeticos::Item* provando = NoCursor();
    const Cosmeticos::Item* cara = provando && provando->lugar == Cosmeticos::Lugar::Duvida
                                       ? provando : mGame->CosmeticoDe(mQuem, Cosmeticos::Lugar::Duvida);
    SDL_Texture* folha = mGame->LoadTexture(Caminhos::Asset(
        cara ? Cosmeticos::Arte(*cara) : mQuem == 1 ? "Player/PlayerProjectile2.png" : "Player/PlayerProjectile1.png"));
    const int quadro = Destaque::QuadroEm(mTempo, 10.0f, kQuadrosDaDuvida);
    mTiros->Limpar();
    for (const Vector2& d : mDuvidas) {
        mTiros->Acrescentar({folha, SDL_Rect{(quadro % 3) * kLadoDaDuvida, (quadro / 3) * kLadoDaDuvida, kLadoDaDuvida, kLadoDaDuvida},
                             SDL_Rect{static_cast<int>(d.x) - kLadoDaDuvida / 2, static_cast<int>(d.y) - kLadoDaDuvida / 2,
                                      kLadoDaDuvida, kLadoDaDuvida}, 1.0f, false});
    }
}

void ListaDeCosmeticos::MoverANota(const float deltaTime) {
    mTempoDaNota += deltaTime;
    // Passa das pontas, e para nelas: sobra tempo para ver o 100.
    const float vai = 0.5f - 0.7f * std::cos(Math::TwoPi * mTempoDaNota / kVoltaDaNota);
    const float nota = std::clamp(vai, 0.0f, 1.0f) * 100.0f;
    const BarraDaNota::Tom tom = BarraDaNota::Cor(nota);
    mBarraDaNota->SetNota(nota, {tom.r, tom.g, tom.b, 255}, nota < BarraDaNota::kMarcaDoExame, Nota::ECheia(nota));
}
