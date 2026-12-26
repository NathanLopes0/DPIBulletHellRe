//
// A formatura nas Quatro Pilastras: quem poe em cena.
//

#include "FormaturaNasPilastras.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <string>
#include <utility>

#include <SDL_log.h>
#include <SDL_render.h>
#include <SDL_scancode.h>

#include "../EnfeitesDoAluno.h"
#include "../Scene.h"
#include "../SonsDeMenu.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Teachers/BossFactory/IBossFactory.h"
#include "../../Actors/Teachers/PosesDaFolha.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawFigurinhasComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawSpriteComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Components/DrawComponents/DrawRodapeComponent.h"
#include "../../Curso/Materias.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Entrada/Painel.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Game.h"
#include "../../Personagem/ComporPersonagem.h"
#include "../../Personagem/PersonagensArquivo.h"
#include "../../Regras/PoseDoProfessor.h"

namespace {
    // Por cima de tudo o que a luta desenha (a faixa da nota vai ate 304) e por baixo do resultado (900).
    constexpr int kOrdemDoCenario = 600;
    constexpr int kOrdemDasSombras = 601;
    constexpr int kOrdemDeTras = 602;
    constexpr int kOrdemDaFrente = 603;
    constexpr int kOrdemDosEnfeites = 604;     // e as tres seguintes (EnfeitesDoAluno)
    constexpr int kOrdemDosAlunos = 608;
    constexpr int kOrdemDasPilastras = 609;
    constexpr int kOrdemNoAr = 610;
    constexpr int kOrdemDoPapel = 611;
    constexpr int kOrdemDoAviso = 612;
    constexpr int kOrdemDosBlocos = 613;

    // ---- As folhas (Ferramentas/gerar_formatura.py) ----
    constexpr const char* kCenario = "Formatura/avenida.png";
    constexpr const char* kFolhaDasPilastras = "Formatura/pilastras.png";
    constexpr const char* kDiploma = "Formatura/diploma.png";

    // ---- Os desenhos ----
    /// Do meio do quadro do aluno (64 px) aos pes, ao meio do capelo e ao diploma erguido, no tamanho dele.
    constexpr float kEscalaDoAluno = 1.5f;
    constexpr float kPesDoAluno = 30.0f * kEscalaDoAluno;
    constexpr float kCapeloDoAluno = 23.0f * kEscalaDoAluno;
    constexpr float kDiplomaErguido = 72.0f;
    /// O mesmo, ate os pes, no tamanho da luta: o dos enfeites.
    constexpr float kPesNaLuta = 30.0f;
    /// Do meio do quadro do professor (128 px) aos pes, e as maos de quem joga, acima da cabeca.
    constexpr float kPesDoProfessor = 64.0f;
    constexpr float kMaosDoProfessor = 128.0f;
    /// O capelo no quadro da camada dele (Assets/Player/Camadas/capelo.png).
    constexpr SDL_Rect kQuadroDoCapelo{8, 0, 48, 18};
    /// O diploma cresce ate o pixel do aluno.
    constexpr float kEscalaDoDiploma = 3.0f;

    constexpr SDL_Color kSombra{16, 20, 44, 90};
    constexpr SDL_Color kCoresDosPapeis[NasPilastras::kCoresDoPapel] = {
        {255, 214, 90, 255}, {240, 84, 84, 255}, {110, 190, 255, 255}, {255, 255, 255, 255}, {124, 214, 120, 255}};

    PoseDoProfessor::Animacao AnimacaoDe(const NasPilastras::Gesto gesto) {
        switch (gesto) {
            case NasPilastras::Gesto::Acenando: return PoseDoProfessor::Animacao::Perguntado;
            case NasPilastras::Gesto::Comemorando: return PoseDoProfessor::Animacao::Atacando;
            case NasPilastras::Gesto::Esperando: break;
        }
        return PoseDoProfessor::Animacao::Parado;
    }

    /// Uma figurinha da folha inteira, ou de um quadro dela, com o meio em 'meio'.
    DrawFigurinhasComponent::Figurinha Figurinha(SDL_Texture* textura, const SDL_Rect& quadro, const Vector2& meio,
                                                 const float escala) {
        const auto w = static_cast<int>(std::lround(static_cast<float>(quadro.w) * escala));
        const auto h = static_cast<int>(std::lround(static_cast<float>(quadro.h) * escala));
        const int x = static_cast<int>(std::lround(meio.x)) - w / 2;
        const int y = static_cast<int>(std::lround(meio.y)) - h / 2;
        return {textura, quadro, SDL_Rect{x, y, w, h}};
    }

    SDL_Rect QuadroInteiro(SDL_Texture* textura) {
        SDL_Rect q{0, 0, 0, 0};
        if (textura) SDL_QueryTexture(textura, nullptr, nullptr, &q.w, &q.h);
        return q;
    }
}

FormaturaNasPilastras::FormaturaNasPilastras(Scene& cena, Font* fonte, const int tcc,
                                             std::function<void()> aoTocarAMarcha)
    : mCena(cena), mJogo(*cena.GetGame()), mFonte(fonte), mTcc(tcc), mAoTocarAMarcha(std::move(aoTocarAMarcha)) {
    mBlocos = mCena.AddActor(std::make_unique<Actor>(&mCena))->AddComponent<DrawLinhasComponent>(kOrdemDosBlocos);
}

void FormaturaNasPilastras::Montar() {
    mMontada = true;
    const auto largura = static_cast<float>(mJogo.GetWindowWidth());
    const auto altura = static_cast<float>(mJogo.GetWindowHeight());

    auto cenario = std::make_unique<Actor>(&mCena);
    cenario->SetPosition(Vector2(largura / 2.0f, altura / 2.0f));
    cenario->SetScale(static_cast<float>(NasPilastras::kPixel));
    cenario->AddComponent<DrawSpriteComponent>(Caminhos::Asset(kCenario), kOrdemDoCenario);
    mCena.AddActor(std::move(cenario));

    // Os desenhos em coordenadas de tela, refeitos a cada quadro.
    Actor* papel = mCena.AddActor(std::make_unique<Actor>(&mCena));
    mSombras = papel->AddComponent<DrawLinhasComponent>(kOrdemDasSombras);
    mPilastras = papel->AddComponent<DrawFigurinhasComponent>(kOrdemDasPilastras);
    mNoAr = papel->AddComponent<DrawFigurinhasComponent>(kOrdemNoAr);
    mPapel = papel->AddComponent<DrawLinhasComponent>(kOrdemDoPapel);

    ReceberOsAlunos();
    std::vector<const Progresso*> fichas;
    for (const auto& sessao : mJogo.Sessoes()) fichas.push_back(&sessao.progresso);
    const NasPilastras::Convidados quem =
        NasPilastras::Convidar(Materias::Carregadas(), fichas, mTcc, mJogo.Orientador());
    mDoCapelo = Chamar(quem.capelo, NasPilastras::LugarDoCapelo());
    // Quem joga os dois e um so: o diploma sai da mesma mao.
    if (quem.diploma != quem.capelo) mDoDiploma = Chamar(quem.diploma, NasPilastras::LugarDoDiploma());
    else mDoDiploma.pes = mDoCapelo.pes;
    for (std::size_t k = 0; k < quem.outros.size() && k < static_cast<std::size_t>(NasPilastras::kOutros); ++k) {
        mConvidados.push_back(Chamar(quem.outros[k], NasPilastras::LugarDoConvidado(static_cast<int>(k))));
    }

    mAviso = CriarDica(mCena, mFonte, {{Painel::Jogador::Um, Painel::Botao::Um, "pular"}}, Vector2(largura / 2.0f, altura - 24.0f),
                       Rodape::kLetra, 400, kOrdemDoAviso);
    SDL_Log("FORMATURA: %zu aluno(s) nas Quatro Pilastras, com %zu professor(es).", mAlunos.size(),
            mConvidados.size() + (mDoDiploma.ator ? 2 : 1));
}

void FormaturaNasPilastras::ReceberOsAlunos() {
    for (std::size_t i = 0; i < mJogo.QuantosJogadores(); ++i) {
        // Sem capelo, mesmo quem ja se formou antes: ele o recebe aqui.
        const Personagens::Composta c =
            Personagens::Compor(&mJogo, Personagens::Carregado(), mJogo.AparenciaDe(i), false);
        auto ator = std::make_unique<Actor>(&mCena);
        ator->SetScale(kEscalaDoAluno);
        auto* desenho = ator->AddComponent<DrawAnimatedComponent>(
            c.ok ? c.chaveDaTextura : Caminhos::Asset("Player/DPIBHPlayer.png"),
            c.ok ? c.atlas : Caminhos::Asset("Player/DPIBHPlayer.json"), kOrdemDosAlunos);
        desenho->AddAnimation("Andando", {0, 1, 2, 3});
        desenho->AddAnimation("Parado", {1});
        desenho->SetAnimFPS(1.0f / NasPilastras::kBatida * 2.0f);
        desenho->SetAnimation("Andando");
        PorOChapeu(*desenho, mJogo.CosmeticoDe(i, Cosmeticos::Lugar::Cabeca));

        Aluno a;
        a.ator = mCena.AddActor(std::move(ator));
        a.desenho = desenho;
        const auto quantos = static_cast<int>(mJogo.QuantosJogadores());
        Acompanhar(a, i, NasPilastras::PesDoAluno(static_cast<int>(i), quantos, mTempo));
        mAlunos.push_back(std::move(a));
    }
}

void FormaturaNasPilastras::Acompanhar(Aluno& a, const std::size_t quem, const Vector2& pes) {
    // So o mascote e o rastro: a fala ficaria por cima do diploma.
    const std::vector<const Cosmeticos::Item*> itens{mJogo.CosmeticoDe(quem, Cosmeticos::Lugar::Mascote),
                                                     mJogo.CosmeticoDe(quem, Cosmeticos::Lugar::Rastro)};
    if (!itens[0] && !itens[1]) return;
    a.guia = mCena.AddActor(std::make_unique<Actor>(&mCena));
    a.guia->SetPosition(pes - Vector2(0.0f, kPesNaLuta));
    a.enfeites = std::make_unique<EnfeitesDoAluno>(mCena, mFonte, *a.guia, kOrdemDosEnfeites);
    a.enfeites->Vestir(itens);
}

FormaturaNasPilastras::Professor FormaturaNasPilastras::Chamar(const int materia, const NasPilastras::Lugar& lugar) {
    Professor p;
    p.pes = lugar.pes;
    IBossFactory* fabrica = materia >= 0 ? mJogo.GetFactory(static_cast<std::size_t>(materia)) : nullptr;
    if (!fabrica) return p;

    // A folha animada, como na luta (IBossFactory); sem ela, o retrato parado.
    const std::string retrato = Caminhos::Asset(fabrica->Retrato());
    const bool animada = std::ifstream(retrato + "Animado.json").good();
    auto ator = std::make_unique<Actor>(&mCena);
    ator->SetPosition(p.pes - Vector2(0.0f, kPesDoProfessor));
    p.desenho = ator->AddComponent<DrawAnimatedComponent>(retrato + (animada ? "Animado.png" : ".png"),
                                                          retrato + (animada ? "Animado.json" : ".json"),
                                                          lugar.atras ? kOrdemDeTras : kOrdemDaFrente);
    if (animada) {
        PosesDaFolha::Registrar(*p.desenho, retrato + "Animado.json");
    } else {
        for (const auto a : {PoseDoProfessor::Animacao::Parado, PoseDoProfessor::Animacao::Atacando,
                             PoseDoProfessor::Animacao::Perguntado}) {
            p.desenho->AddAnimation(PoseDoProfessor::Nome(a), {0});
        }
    }
    p.desenho->SetAnimation(PoseDoProfessor::Nome(PoseDoProfessor::Animacao::Parado));
    p.ator = mCena.AddActor(std::move(ator));
    return p;
}

void FormaturaNasPilastras::Processar(const Uint8* keyState) {
    // As bordas andam sempre: o tiro que veio apertado da luta nao pula nada. E sao separadas, para o tiro que
    // um ainda segura nao prender o botao do outro.
    bool pular = mStart.Bateu(keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER] ||
                              Painel::AlgumApertado(keyState, Painel::Sistema::Start));
    for (std::size_t i = 0; i < mBotoes.size(); ++i) {
        pular = mBotoes[i].Bateu(Painel::Apertado(keyState, Painel::kJogadores[i], Painel::Botao::Um)) || pular;
    }
    if (!pular || mTempo < NasPilastras::kPodePular || Terminou()) return;
    SonsDeMenu::Confirmar(&mJogo);
    if (auto* audio = mJogo.GetAudio()) audio->SetSoundVolume(mMarcha, 0);
    mTempo = NasPilastras::kFim;
}

void FormaturaNasPilastras::Atualizar(const float deltaTime) {
    mTempo += deltaTime;
    if (!mTocou && mTempo >= NasPilastras::kMarcha) {
        mTocou = true;
        mAoTocarAMarcha();
        if (auto* audio = mJogo.GetAudio()) mMarcha = audio->PlaySound("formatura.wav", false);
    }
    DesenharOsBlocos();
    if (!NasPilastras::NaAvenida(mTempo)) return;

    if (!mMontada) Montar();
    mSombras->Limpar();
    MoverOsProfessores();
    MoverOsAlunos(deltaTime);
    DesenharAsPilastras();
    DesenharOQueVoa();
    DesenharOPapelPicado();
    mAviso->SetIsVisible(mTempo >= NasPilastras::kPodePular && !Terminou());
}

void FormaturaNasPilastras::MoverOsAlunos(const float deltaTime) {
    const auto quantos = static_cast<int>(mAlunos.size());
    for (std::size_t i = 0; i < mAlunos.size(); ++i) {
        Aluno& a = mAlunos[i];
        const Vector2 pes = NasPilastras::PesDoAluno(static_cast<int>(i), quantos, mTempo);
        const float pulo = NasPilastras::PuloDoAluno(mTempo);
        a.ator->SetPosition(pes - Vector2(0.0f, kPesDoAluno + pulo));
        a.desenho->SetAnimation(NasPilastras::Andando(mTempo) ? "Andando" : "Parado");
        DesenharASombra(pes, pulo, 26.0f);
        if (a.enfeites) {
            a.guia->SetPosition(pes - Vector2(0.0f, kPesNaLuta));
            a.enfeites->Atualizar(deltaTime);
        }
        if (mTempo >= NasPilastras::kCapelo && !a.comCapelo) PorOCapelo(i);
    }
}

void FormaturaNasPilastras::PorOCapelo(const std::size_t quem) {
    Aluno& a = mAlunos[quem];
    a.comCapelo = true;
    // O chapeu dos cosmeticos sai: e a hora do capelo.
    PorOChapeu(*a.desenho, nullptr);
    const Personagens::Composta c =
        Personagens::Compor(&mJogo, Personagens::Carregado(), mJogo.AparenciaDe(quem), true);
    if (c.ok) a.desenho->LoadSpriteSheet(c.chaveDaTextura, c.atlas);
}

void FormaturaNasPilastras::MoverOsProfessores() {
    const auto mover = [this](const Professor& p, const int k, const NasPilastras::Gesto gesto) {
        if (!p.ator) return;
        const float pulo = NasPilastras::PuloDoProfessor(k, mTempo);
        p.ator->SetPosition(p.pes - Vector2(0.0f, kPesDoProfessor + pulo));
        const PoseDoProfessor::Animacao a = AnimacaoDe(gesto);
        p.desenho->SetAnimation(PoseDoProfessor::Nome(a));
        p.desenho->SetAnimFPS(PoseDoProfessor::Ritmo(a, p.desenho->QuadrosDe(PoseDoProfessor::Nome(a))));
        DesenharASombra(p.pes, pulo, 30.0f);
    };
    for (std::size_t k = 0; k < mConvidados.size(); ++k) {
        const auto i = static_cast<int>(k);
        mover(mConvidados[k], i, NasPilastras::GestoDoConvidado(i, mTempo));
    }
    mover(mDoCapelo, NasPilastras::kOutros, NasPilastras::GestoDoCapelo(mTempo, !mDoDiploma.ator));
    mover(mDoDiploma, NasPilastras::kOutros + 1, NasPilastras::GestoDoDiploma(mTempo));
}

void FormaturaNasPilastras::DesenharASombra(const Vector2& pes, const float altura, const float meiaLargura) {
    // Encolhe com o pulo; tres faixas, sem uma por cima da outra.
    constexpr auto kLado = static_cast<float>(NasPilastras::kPixel);
    const float meia = std::round((meiaLargura - 0.4f * altura) / kLado) * kLado, ponta = meia - 3.0f * kLado;
    mSombras->Preencher(pes + Vector2(-ponta, -2.0f * kLado), pes + Vector2(ponta, -kLado), kSombra);
    mSombras->Preencher(pes + Vector2(-meia, -kLado), pes + Vector2(meia, kLado), kSombra);
    mSombras->Preencher(pes + Vector2(-ponta, kLado), pes + Vector2(ponta, 2.0f * kLado), kSombra);
}

void FormaturaNasPilastras::DesenharAsPilastras() {
    mPilastras->Limpar();
    SDL_Texture* folha = mJogo.LoadTexture(Caminhos::Asset(kFolhaDasPilastras));
    // Uma coluna por pilastra e uma linha por jeito da luminaria.
    const SDL_Rect inteira = QuadroInteiro(folha);
    const int w = inteira.w / NasPilastras::kPilastras, h = inteira.h / NasPilastras::kLuminarias;
    for (int k = 0; k < NasPilastras::kPilastras; ++k) {
        const SDL_Rect quadro{k * w, static_cast<int>(NasPilastras::LuminariaDe(k, mTempo)) * h, w, h};
        const auto alto = static_cast<float>(h * NasPilastras::kPixel);
        const Vector2 meio(NasPilastras::XDaPilastra(k), NasPilastras::kChaoDasPilastras - alto / 2.0f);
        mPilastras->Acrescentar(Figurinha(folha, quadro, meio, static_cast<float>(NasPilastras::kPixel)));
    }
}

void FormaturaNasPilastras::DesenharOQueVoa() {
    mNoAr->Limpar();
    SDL_Texture* capelo = mJogo.LoadTexture(Caminhos::Asset("Player/Camadas/capelo.png"));
    SDL_Texture* diploma = mJogo.LoadTexture(Caminhos::Asset(kDiploma));
    const Vector2 maos(0.0f, -kMaosDoProfessor);
    for (const Aluno& a : mAlunos) {
        const Vector2 aluno = a.ator->GetPosition();
        const NasPilastras::Arremesso c =
            NasPilastras::CapeloEm(mTempo, mDoCapelo.pes + maos, aluno - Vector2(0.0f, kCapeloDoAluno));
        if (c.voando) mNoAr->Acrescentar(Figurinha(capelo, kQuadroDoCapelo, c.onde, kEscalaDoAluno));
        const Vector2 erguido = aluno - Vector2(0.0f, kDiplomaErguido);
        const NasPilastras::Arremesso d = NasPilastras::DiplomaEm(mTempo, mDoDiploma.pes + maos, erguido);
        if (d.voando || d.chegou) {
            mNoAr->Acrescentar(Figurinha(diploma, QuadroInteiro(diploma), d.chegou ? erguido : d.onde, kEscalaDoDiploma));
        }
    }
}

void FormaturaNasPilastras::DesenharOPapelPicado() {
    mPapel->Limpar();
    const auto largura = static_cast<float>(mJogo.GetWindowWidth());
    const auto altura = static_cast<float>(mJogo.GetWindowHeight());
    for (const NasPilastras::Papel& p : NasPilastras::PapelPicado(mTempo, largura, altura)) {
        const Vector2 meio(p.deLado ? 2.0f : 4.0f, 4.0f);
        mPapel->Preencher(p.onde - meio, p.onde + meio, kCoresDosPapeis[p.cor]);
    }
}

void FormaturaNasPilastras::DesenharOsBlocos() {
    mBlocos->Limpar();
    const float cobertura = NasPilastras::Cobertura(mTempo);
    if (cobertura <= 0.0f) return;
    // Os mesmos da troca de tela (Game::DesenharTransicao).
    constexpr SDL_Color kEscuro{16, 24, 48, 255};
    constexpr int kLado = Transicao::kLadoDoBloco;
    const int colunas = (mJogo.GetWindowWidth() + kLado - 1) / kLado;
    const int linhas = (mJogo.GetWindowHeight() + kLado - 1) / kLado;
    for (int l = 0; l < linhas; ++l) {
        for (int c = 0; c < colunas; ++c) {
            if (!Transicao::Coberto(c, l, colunas, linhas, cobertura)) continue;
            const Vector2 canto(static_cast<float>(c * kLado), static_cast<float>(l * kLado));
            mBlocos->Preencher(canto, canto + Vector2(static_cast<float>(kLado), static_cast<float>(kLado)), kEscuro);
        }
    }
}
