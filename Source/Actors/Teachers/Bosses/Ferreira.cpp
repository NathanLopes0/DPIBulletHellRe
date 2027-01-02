//
// O chefe da INF 216 - Projeto e Implementacao de Jogos Digitais, a optativa secreta. O que as
// provas dividem mora aqui; cada prova, no seu arquivo (FerreiraInterface: a barra e a camera;
// FerreiraFisica; FerreiraRegras: o fogo amigo, o FPS e o save; FerreiraPoderes; e FerreiraLancamento,
// os creditos).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawMotorDoJogoComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Regras/Nota.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/FaixaDaNota.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../../Scenes/PainelDeMenu.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"
#include "../../../Interface/Conforto.h"

using namespace FerreiraComum;

Ferreira::Ferreira(Scene* scene) : Boss(scene) {
}

Ferreira::~Ferreira() = default;

void Ferreira::SortearALuta() {
    mLutaSorteada = true;
    mSorteio = SorteioDaFase(HudHostil::kFase);
    const Dificuldade::Nivel n = NivelDeDificuldade();
    mDificil = n == Dificuldade::Nivel::Dificil;
    mDegrauDoHud = HudHostil::DegrauDo(n);
    mDegrauDaGravidade = Gravidade::DegrauDo(n);
    mDegrauDasRegras = RegrasTrocadas::DegrauDo(n);
    mDegrauDosPoderes = TresPoderes::DegrauDo(n);
    mDegrauDoLancamento = Lancamento::DegrauDo(n);
    // Um fases-final.json com problema deixa as fases de sempre (FasesDeAtaqueArquivo): ai a prova e a de sempre.
    const auto* fsm = GetComponent<FSMComponent>();
    mSuprema = Batalha() && Batalha()->EhAProvaFinal() && fsm && fsm->TemEstado(MotorDoJogo::kFaseDaQueda);
    if (mSuprema) {
        mDegrauDoHud = HudHostil::DegrauDaFinal();
        mDegrauDaGravidade = Gravidade::DegrauDaFinal();
        mDegrauDasRegras = RegrasTrocadas::DegrauDaFinal();
        mDegrauDosPoderes = TresPoderes::DegrauDaFinal();
        mDegrauDoLancamento = Lancamento::DegrauDaFinal();
    }

    // A ordem dos lados: o placar de cada etapa da fisica diz o lado que ela vai ter.
    mSorteioDaFisica = SorteioDaFase(Gravidade::kFase);
    mOrdem = Gravidade::Ordem(mSorteioDaFisica);
    auto etapas = EtapasDa(Gravidade::kFase);
    for (size_t k = 0; k < etapas.size() && k < mOrdem.size(); ++k) etapas[k].second = AnuncioDoLado(mOrdem[k]);
    if (!etapas.empty()) RegistrarEtapas(Gravidade::kFase, etapas);
}

// ---- O que as fases dividem ----

BossProjectile* Ferreira::Um(const char* gatilho, const Vector2 onde, const std::string& cara,
                             const std::optional<Vector2> velocidade) {
    BossProjectile* p = SoltarUm(gatilho, onde, velocidade, 0.0f);
    if (!p) return nullptr;
    Cara(p, cara);
    Andar(p, velocidade.value_or(Vector2::Zero));
    return p;
}

BossProjectile* Ferreira::Peca(const char* gatilho, const Vector2 onde, const std::string& cara) {
    BossProjectile* p = Um(gatilho, onde, cara);
    if (p) p->DefinirMargemDeSaida(2.0f, 1.0f);
    return p;
}

BossProjectile* Ferreira::PecaAndando(const char* gatilho, const Vector2 onde, const std::string& cara, const Vector2 velocidade) {
    BossProjectile* p = Um(gatilho, onde, cara, velocidade);
    if (p) p->DefinirMargemDeSaida(2.0f, 1.0f);
    return p;
}

std::vector<BossProjectile*> Ferreira::Anel(const char* gatilho, const int quantos, const float velocidade,
                                            const std::string& cara) {
    const int n = std::max(1, quantos);
    const float centro = mSorteio.Real(0.0f, 360.0f), abertura = 360.0f - 360.0f / static_cast<float>(n);
    auto criados = DispararEm(gatilho, GetPosition() + Vector2(0.0f, 30.0f), n, centro, abertura, velocidade);
    AndarEmLeque(criados, centro, abertura, velocidade);
    for (BossProjectile* p : criados) Cara(p, cara);
    SomDoDisparo();
    return criados;
}

std::vector<BossProjectile*> Ferreira::Leque(const char* gatilho, const int quantos, const float abertura,
                                             const float velocidade, const std::string& cara) {
    const Vector2 de = GetPosition() + Vector2(0.0f, 40.0f);
    const float centro = AnguloAteOAluno(de);
    auto criados = DispararEm(gatilho, de, std::max(1, quantos), centro, abertura, velocidade);
    AndarEmLeque(criados, centro, abertura, velocidade);
    for (BossProjectile* p : criados) Cara(p, cara);
    SomDoDisparo();
    return criados;
}

Vector2 Ferreira::VelocidadeDe(const BossProjectile* p) {
    const auto* rb = p ? p->GetComponent<RigidBodyComponent>() : nullptr;
    return rb ? rb->GetVelocity() : Vector2::Zero;
}

float Ferreira::RaioDe(const Player* aluno) {
    const auto* colisor = aluno ? aluno->GetComponent<CircleColliderComponent>() : nullptr;
    return colisor ? colisor->GetRadius() : 6.0f;
}

float Ferreira::Nota() const {
    return Batalha() ? Batalha()->NotaAtual() : 50.0f;
}

JogosDigitais::Campo Ferreira::CampoPuro() const {
    const SDL_FRect c = Campo();
    return JogosDigitais::Campo{c.x, c.y, c.w, c.h};
}

FaixaDaNota* Ferreira::Faixa() const {
    const Battle* b = Batalha();
    return b ? b->Faixa() : nullptr;
}

Vector2 Ferreira::TamanhoDoAluno() const {
    for (const Player* a : Jogadores()) {
        if (const auto* d = a->GetComponent<DrawAnimatedComponent>()) {
            return Vector2(static_cast<float>(d->GetSpriteWidth()), static_cast<float>(d->GetSpriteHeight()));
        }
    }
    return Vector2(64.0f, 64.0f);
}

void Ferreira::Sanear(std::vector<BossProjectile*>& ps, const bool encolher) {
    for (BossProjectile*& p : ps) {
        if (!Vivo(p)) p = nullptr;
    }
    if (encolher) ps.erase(std::remove(ps.begin(), ps.end(), nullptr), ps.end());
}

void Ferreira::Sanear() {
    // As listas soltas encolhem; as que tem lugar marcado (a barra, as pilhas, as letras) so esquecem.
    Sanear(mTiros, true);
    // Quem tira um segmento da barra e o proprio professor (Matar ja o esquece); morto e ainda
    // guardado, so a onda do Ponto Extra o levou.
    const Battle* batalha = Batalha();
    // Na prova final do semestre a brincadeira nao vale: a barra se refaz, e a nota fica.
    if (mQuebrada < 0.0f && batalha && !mSuprema) {
        for (const BossProjectile* p : mBarra) {
            if (p && !Vivo(p) && batalha->DissolvidoPelaOnda(p)) mBarraAcertada = true;
        }
    }
    Sanear(mBarra, false);
    if (!Vivo(mSave)) mSave = nullptr;
    if (!Vivo(mCorrompido)) mCorrompido = nullptr;
    Sanear(mLinhaDoBug, false);
    for (LetraQueCai& l : mLetrasQueCaem) {
        if (!Vivo(l.p)) l.p = nullptr;
    }
    mLetrasQueCaem.erase(std::remove_if(mLetrasQueCaem.begin(), mLetrasQueCaem.end(), [](const LetraQueCai& l) { return !l.p; }),
                         mLetrasQueCaem.end());
    mMotor.blocos.erase(std::remove_if(mMotor.blocos.begin(), mMotor.blocos.end(),
                                       [](const BlocoVivo& b) { return b.nasceu && !Vivo(b.p); }), mMotor.blocos.end());
    for (CopiaViva& c : mTruques.copias) {
        if (!Vivo(c.p)) c.p = nullptr;
    }
    for (BossProjectile*& p : mTruques.naFila) {
        if (!Vivo(p)) p = nullptr;
    }
    for (EstrelaNoAr& e : mTruques.estrelas) {
        if (!Vivo(e.p)) e.p = nullptr;
    }
    for (DuvidaNoAr& d : mTruques.duvidas) {
        if (!Vivo(d.p)) d.p = nullptr;
    }
    for (ProfessorVivo& p : mTruques.professores) {
        if (!Vivo(p.p)) p.p = nullptr;
    }
    Sanear(mTruques.cubos, true);
    Sanear(mTruques.gotas, true);
    auto& ouro = mTruques.palco.ouro;
    ouro.erase(std::remove_if(ouro.begin(), ouro.end(), [](const CuboDeOuro& c) { return !Vivo(c.p); }), ouro.end());
    auto& caixas = mTruques.caixas;
    caixas.erase(std::remove_if(caixas.begin(), caixas.end(), [](const CaixaSolta& c) { return !Vivo(c.p); }), caixas.end());
    for (FormacaoViva& f : mTruques.palco.formacoes) {
        for (NaveViva& n : f.naves) {
            if (!Vivo(n.p)) n.p = nullptr;
        }
    }
    for (PilhaViva& p : mPilhas) Sanear(p.caixas, false);
    for (LancaViva& l : mLancas) {
        if (!Vivo(l.p)) l.p = nullptr;
    }
    for (QuedaViva& q : mQuedas) {
        if (!Vivo(q.p)) q.p = nullptr;
    }
    for (FagulhaViva& f : mFagulhas) {
        if (!Vivo(f.p)) f.p = nullptr;
    }
    for (BuracoVivo& b : mBuracos) Sanear(b.espinhos, false);
    Sanear(mMoedor, false);
    mQueDaoAVolta.erase(std::remove_if(mQueDaoAVolta.begin(), mQueDaoAVolta.end(),
                                       [](const QueDaAVolta& q) { return !Vivo(q.p); }), mQueDaoAVolta.end());
    // A cobrinha que a onda do Ponto Extra levou se desfaz inteira (e volta pela borda); o bloco que
    // o escudo levou volta no lugar.
    for (CobraViva& c : mCobras) {
        for (const BossProjectile* p : c.blocos) {
            if (p && !Vivo(p) && batalha && batalha->DissolvidoPelaOnda(p)) c.dissolvida = true;
        }
        Sanear(c.blocos, false);
    }
    mVermelhos.erase(std::remove_if(mVermelhos.begin(), mVermelhos.end(), [](const Vermelho& v) { return !Vivo(v.p); }),
                     mVermelhos.end());
    mCongelados.erase(std::remove_if(mCongelados.begin(), mCongelados.end(), [](const Congelado& c) { return !Vivo(c.p); }),
                      mCongelados.end());
    for (Capsula& c : mCapsulas) {
        if (!Vivo(c.p)) c.p = nullptr;
    }
    mTirosComPoder.erase(std::remove_if(mTirosComPoder.begin(), mTirosComPoder.end(),
                                        [](const TiroComPoder& t) { return !Vivo(t.p); }), mTirosComPoder.end());
    for (LinhaDeCredito& l : mCreditos) Sanear(l.letras, false);
    for (ParedeDaCamera& p : mParedesDaCamera) Sanear(p.caixas, true);
    mParedesDaCamera.erase(std::remove_if(mParedesDaCamera.begin(), mParedesDaCamera.end(),
                                          [](const ParedeDaCamera& p) { return p.caixas.empty(); }),
                           mParedesDaCamera.end());
}

bool Ferreira::TrocouDeEtapa(const int etapa) {
    if (etapa == mEtapaAnterior) return false;
    DesmontarEtapa();
    mEtapaAnterior = etapa;
    return true;
}

void Ferreira::DesmontarEtapa() {
    // Os tiros soltos seguem o caminho deles; o que a etapa montou sai com ela.
    mTiros.clear();
    if (FaixaDaNota* faixa = Faixa()) {
        faixa->EsconderNumero(false);
        // O 100 da abertura atravessa a troca de etapa: ele espera a barra bater.
        if (!mCemNaPlaca) faixa->MostrarNoLugar(std::nullopt);
    }
    mNotaAntesDaEdicao = -1.0f;
    DevolverABarra();
    for (PilhaViva& p : mPilhas) MatarTodos(p.caixas);
    mPilhas.clear();
    mPilhasPorVir.clear();
    mProximaPilha = 0;
    for (LancaViva& l : mLancas) Matar(l.p);
    mLancas.clear();
    mLancasPorVir.clear();
    mProximaLanca = 0;
    for (QuedaViva& q : mQuedas) Matar(q.p);
    mQuedas.clear();
    mQuedasPorVir.clear();
    mProximaDaChuva = 0;
    for (FagulhaViva& f : mFagulhas) Matar(f.p);
    mFagulhas.clear();
    for (BuracoVivo& b : mBuracos) MatarTodos(b.espinhos);
    mBuracos.clear();
    mBuracosPorVir.clear();
    mProximoBuraco = 0;
    MatarTodos(mMoedor);
    mProximoAnel = 0.0f;
    mProximoLeque = 0.0f;
}

void Ferreira::Desmontar() {
    // A troca de prova leva tudo - e o 100 da placa, se a barra nao chegou a bater.
    mCemNaPlaca = false;
    mFolgaDoPrimeiroAcerto = 0.0f;
    DesmontarEtapa();
    // A gravidade e da prova inteira: so a troca de prova (ou o fim da luta) a desliga.
    SoltarAGravidade();
    mVirada = -1;

    // A camera: o fundo volta ao lugar, o menu fecha, e o aluno, que ninguem mais segura, e solto.
    for (CaixaDaCamera& cx : mCaixasDaCamera) Matar(cx.p);
    mCaixasDaCamera.clear();
    mProximaCaixa = 0.0f;
    for (ParedeDaCamera& p : mParedesDaCamera) MatarTodos(p.caixas);
    mParedesDaCamera.clear();
    mProximaParedeDaCamera = 0.0f;
    mVaoAnteriorDaCamera.reset();
    mCamera = Vector2::Zero;
    mCameraNoMundo = Vector2::Zero;
    mDeslizaDe.clear();
    mEnquadrado = Vector2::Zero;
    mVoltaDe.reset();
    mCameraAvisada = false;
    mCameraLigada = false;
    FecharOMenuDaCamera();
    mOpcoesDaCamera = HudHostil::OpcoesDaCamera{};
    mGrausDaCamera = HudHostil::GrausDaCamera{};
    mVelocidadeDaCamera = Vector2::Zero;
    mTremorAntes = Vector2::Zero;
    mTremorDesde = -1.0f;
    mUltimoTremor = -1.0f;
    if (Battle* b = Batalha()) b->DeslocarOFundo(Vector2::Zero);

    // As regras: o fogo amigo e a cobrinha, o FPS e o save.
    mVoltaram.clear();
    mQueDaoAVolta.clear();
    for (CobraViva& c : mCobras) MatarTodos(c.blocos);
    mCobras.clear();
    mFinalDasCobras = CobrasDaProvaFinal{};
    for (Vermelho& v : mVermelhos) {
        // Fora do FPS, o vermelho volta a andar o que foi escrito nele.
        if (Vivo(v.p)) Andar(v.p, v.v);
    }
    mVermelhos.clear();
    mFps = RegrasTrocadas::kFpsDeReferencia;
    mFolgaDoFoco = RegrasTrocadas::Folga{};
    mArranques = {};
    mHistoricoDoFps.clear();
    mProximaAmostra = 0.0f;
    mRelogioSemDt = 0.0f;
    mProximaEspiral = 0.0f;
    mGiroDaEspiral = 0.0f;
    mProximaParede = 0.0f;
    mVaoDaParede = -1.0f;
    mSalvo = Salvo{};
    Matar(mSave);
    mFuga = RegrasTrocadas::Fuga{};
    mUltimoLoad = -1.0f;
    Matar(mCorrompido);
    mCorrompidoVolta = RegrasTrocadas::kPrimeiroCorrompido;
    Esconder(mEtiquetasDoSave);

    // Os poderes sao da setima prova: acabam com ela, no aluno e no professor.
    for (Capsula& c : mCapsulas) Matar(c.p);
    mCapsulas = {};
    mCapsulasMontadas = false;
    mEscolhaAcabou = -1.0f;
    mPoderesDeleDesde = -1.0f;
    mPoderDoAluno = {};
    mPoderesDoProfessor.clear();
    mTirosVistos.clear();
    mQuiquesDoAluno.clear();
    mTirosComPoder.clear();
    mSegundoLeque = -1.0f;
    mProximoTiroDoDrone = {};
    mProximoTiroDoDroneDele = 0.0f;
    mComprouEm = -1.0f;
    Esconder(mEtiquetasDosPoderes);

    // Os creditos.
    mSemLevarTiro = false;
    for (LinhaDeCredito& l : mCreditos) MatarTodos(l.letras);
    mCreditos.clear();
    mCreditosParados = false;
    mLetrasAcesas = 0;
    mConfete.clear();
    mProximoConfete = 0.0f;
    for (LetraQueCai& l : mLetrasQueCaem) Matar(l.p);
    mLetrasQueCaem.clear();
    mProximaQueda = 0.0f;
    mBugDesde = -1.0f;
    mBugCorrigido = false;
    MatarTodos(mLinhaDoBug);
    DesmontarOMotor();

    if (mLinhas) mLinhas->Limpar();
    if (mLinhasDoChao) mLinhasDoChao->Limpar();
    if (mLinhasDoContador) mLinhasDoContador->Limpar();
    if (mLinhasDoMenu) mLinhasDoMenu->Limpar();
    mAlvo.reset();
    mEtapaAnterior = -1;
    mClarao = 0.0f;
}

void Ferreira::AoTerminarABatalha() {
    // Ninguem mais atualiza o cenario: o do break some de vez, e o de quem nao passou fica, com o motor inteiro.
    if (mCenarioDoMotor && mMotor.estourou) mCenarioDoMotor->Mostrar(0.0f, MotorDoJogo::Ato::Nenhum, mRelogio, 0.0f, 0.0f, 0.0f);
    Desmontar();
}

// ---- O desenho e o texto ----

void Ferreira::Preencher(const Vector2 de, const Vector2 ate, const SDL_Color cor) {
    if (mLinhas) mLinhas->Preencher(Vector2(std::min(de.x, ate.x), std::min(de.y, ate.y)),
                                    Vector2(std::max(de.x, ate.x), std::max(de.y, ate.y)), cor);
}

void Ferreira::Seta(const Vector2 de, const Vector2 ate, const SDL_Color cor) {
    const Vector2 d = ate - de;
    const float comprimento = d.Length();
    if (comprimento < 1.0f) return;
    const Vector2 u = d * (1.0f / comprimento), lado(-u.y, u.x);
    Linha(de, ate, cor);
    Linha(ate, ate - u * 8.0f + lado * 5.0f, cor);
    Linha(ate, ate - u * 8.0f - lado * 5.0f, cor);
}

void Ferreira::SetaGrande(const Vector2 centro, const Vector2 d, const float tamanho, const SDL_Color cor) {
    const Vector2 lado(-d.y, d.x);
    const Vector2 de = centro - d * (tamanho / 2.0f), ate = centro + d * (tamanho / 2.0f);
    // A haste, grossa, e a ponta, cheia: linhas paralelas que se estreitam.
    for (int k = -4; k <= 4; ++k) Linha(de + lado * (1.5f * static_cast<float>(k)), ate - d * 30.0f + lado * (1.5f * static_cast<float>(k)), cor);
    for (int k = 0; k < 18; ++k) {
        const float largura = 36.0f * (1.0f - static_cast<float>(k) / 18.0f);
        const Vector2 base = ate - d * (40.0f - 2.2f * static_cast<float>(k));
        Linha(base - lado * largura, base + lado * largura, cor);
    }
}

EtiquetaDeCodigo* Ferreira::Etiqueta(std::vector<EtiquetaDeCodigo*>& grupo, const size_t k, const int largura, const int altura,
                                     const int ordem, const int letra) {
    if (!mScene) return nullptr;
    while (grupo.size() <= k) {
        auto nova = std::make_unique<EtiquetaDeCodigo>(mScene, " ", largura, altura, ordem, letra);
        nova->Pintar(SDL_Color{235, 240, 255, 120}, SDL_Color{10, 12, 24, 215}, SDL_Color{240, 244, 255, 255});
        nova->Mostrar(false);
        grupo.push_back(nova.get());
        mScene->AddActor(std::move(nova));
    }
    return grupo[k];
}

void Ferreira::Escrever(EtiquetaDeCodigo* e, const std::string& texto, const Vector2 onde) {
    if (!e) return;
    e->Escrever(texto);
    e->SetPosition(onde);
    e->Mostrar(true);
}

void Ferreira::Esconder(std::vector<EtiquetaDeCodigo*>& grupo) {
    for (EtiquetaDeCodigo* e : grupo) {
        if (e) e->Mostrar(false);
    }
}

std::string Ferreira::ComandoDaEtapa(const std::string& fase, const float t) const {
    using PoseDoFerreira::Prova;
    if (fase == HudHostil::kFase) return PoseDoFerreira::Comando(Prova::Barra, JogosDigitais::Etapa(HudHostil::kDuracoes, t));
    if (fase == HudHostil::kFaseDaCamera) return PoseDoFerreira::Comando(Prova::Camera);
    if (fase == Gravidade::kFase) {
        const int etapa = JogosDigitais::Etapa(Gravidade::kDuracoes, t);
        if (etapa < 0 || etapa >= static_cast<int>(mOrdem.size())) return {};
        return PoseDoFerreira::Comando(Prova::Fisica, etapa, mOrdem[static_cast<size_t>(etapa)]);
    }
    if (fase == RegrasTrocadas::kFaseDoFogoAmigo) return PoseDoFerreira::Comando(Prova::FogoAmigo);
    if (fase == RegrasTrocadas::kFaseDoFps) return PoseDoFerreira::Comando(Prova::Fps);
    if (fase == RegrasTrocadas::kFaseDoSave) return PoseDoFerreira::Comando(Prova::Save);
    if (fase == TresPoderes::kFase) return PoseDoFerreira::Comando(Prova::Poderes);
    if (fase == FaseDosCreditos()) return PoseDoFerreira::Comando(Prova::Creditos);
    return {};
}

bool Ferreira::AceitaDano() const {
    return !mSemLevarTiro && mMenuDaCamera < 0 && !EscudoDoProfessor();
}

void Ferreira::OnUpdate(const float deltaTime) {
    if (!mLutaSorteada && !EhClone()) SortearALuta();
    // Antes de qualquer disparo deste quadro: o que morreu no quadro passado e esquecido.
    Sanear();
    Boss::OnUpdate(deltaTime);
    if (EhClone()) return;
    mRelogio += deltaTime;

    const auto* fsm = GetComponent<FSMComponent>();
    const std::string fase = fsm ? fsm->GetStateName() : std::string();
    const float t = fsm ? fsm->GetStateTime() : 0.0f;
    if (fase != mFase) {
        // Cada prova abre com o glitch, e sorteia do seu: o que muda numa nao muda as outras.
        Desmontar();
        mFase = fase;
        if (!fase.empty()) {
            mGlitch = JogosDigitais::kGlitch;
            mSorteio = SorteioDaFase(fase);
        }
    }
    mComando = ComandoDaEtapa(fase, t);
    if (!mLinhas && mScene) {
        auto ator = std::make_unique<Actor>(mScene);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdemDasLinhas);
        mLinhasDoChao = ator->AddComponent<DrawLinhasComponent>(kOrdemDoChao);
        mLinhasDoContador = ator->AddComponent<DrawLinhasComponent>(kOrdemDoContador);
        mLinhasDoMenu = ator->AddComponent<DrawLinhasComponent>(kOrdemDoMenu + 5);
        mScene->AddActor(std::move(ator));
    }
    if (mLinhas) mLinhas->Limpar();
    if (mLinhasDoChao) mLinhasDoChao->Limpar();
    if (mLinhasDoContador) mLinhasDoContador->Limpar();
    if (mLinhasDoMenu) mLinhasDoMenu->Limpar();
    if (mLinhasDoMotor) mLinhasDoMotor->Limpar();

    if (mBarraAcertada && mQuebrada < 0.0f) QuebrarABarra();
    if (mQuebrada >= 0.0f) AtualizarQuebra(deltaTime);
    else if (fase == HudHostil::kFase) AtualizarABarraDaNota(t, deltaTime);
    else if (fase == HudHostil::kFaseDaCamera) AtualizarCamera(t, deltaTime);
    else if (fase == Gravidade::kFase) AtualizarFisica(t, deltaTime);
    else if (fase == RegrasTrocadas::kFaseDoFogoAmigo) AtualizarFogoAmigo(t, deltaTime);
    else if (fase == RegrasTrocadas::kFaseDoFps) AtualizarFps(t, deltaTime);
    else if (fase == RegrasTrocadas::kFaseDoSave) AtualizarSaveLoad(t, deltaTime);
    else if (fase == TresPoderes::kFase) AtualizarPoderes(t, deltaTime);
    else if (fase == FaseDosCreditos()) AtualizarCreditos(t, deltaTime);
    else if (mSuprema && fase == MotorDoJogo::kFaseDaQueda) AtualizarAQueda(t, deltaTime);
    else if (mSuprema && MotorDoJogo::AtoDa(fase) != MotorDoJogo::Ato::Nenhum) AtualizarOMotor(t, deltaTime);

    // O clarao de um instante, por cima do campo.
    if (mClarao > 0.0f) {
        const SDL_FRect c = Campo();
        SDL_Color cor = mCorDoClarao;
        cor.a = static_cast<Uint8>(Conforto::Clarao(150.0f * std::clamp(mClarao / 0.25f, 0.0f, 1.0f)));
        Preencher(Vector2(c.x, c.y), Vector2(c.x + c.w, c.y + c.h), cor);
        mClarao -= deltaTime;
    }
    DesenharOGlitch(deltaTime);
}

void Ferreira::DesenharOGlitch(const float deltaTime) {
    if (mGlitch <= 0.0f) return;
    const float forca = Conforto::Clarao(std::clamp(mGlitch / JogosDigitais::kGlitch, 0.0f, 1.0f));
    mGlitch -= deltaTime;
    // Com o conforto ligado, as faixas trocam de lugar devagar.
    const float relogio = Conforto::Reduzido() ? std::floor(mRelogio / Conforto::kCicloMinimo) : mRelogio;
    const SDL_FRect c = Campo();
    // Por cima de tudo, como o contador: a tela inteira falha.
    DrawLinhasComponent* doCampo = mLinhas;
    if (mLinhasDoContador) mLinhas = mLinhasDoContador;
    // Faixas da tela que saem do lugar, em magenta e ciano, e uns blocos de pixel morto.
    for (int k = 0; k < 9; ++k) {
        const float y = c.y + c.h * Ruido(k, relogio);
        const float h = 4.0f + 22.0f * Ruido(k + 40, relogio);
        const float dx = (Ruido(k + 80, relogio) - 0.5f) * 90.0f;
        const SDL_Color cor = k % 3 == 0 ? SDL_Color{255, 60, 230, static_cast<Uint8>(110.0f * forca)}
                            : k % 3 == 1 ? SDL_Color{60, 240, 255, static_cast<Uint8>(90.0f * forca)}
                                         : SDL_Color{240, 244, 255, static_cast<Uint8>(60.0f * forca)};
        Preencher(Vector2(c.x + std::max(0.0f, dx), y), Vector2(c.x + c.w + std::min(0.0f, dx), y + h), cor);
    }
    for (int k = 0; k < 14; ++k) {
        const Vector2 p(c.x + c.w * Ruido(k + 120, relogio), c.y + c.h * Ruido(k + 160, relogio));
        const float lado = 6.0f + 18.0f * Ruido(k + 200, relogio);
        Preencher(p, p + Vector2(lado, lado * 0.6f), SDL_Color{10, 10, 18, static_cast<Uint8>(200.0f * forca)});
    }
    mLinhas = doCampo;
}
