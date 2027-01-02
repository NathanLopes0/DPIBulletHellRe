//
// O chefe da INF 281 - Pesquisa Operacional 2.
//

#include "Mauro.h"

#include <algorithm>
#include <cmath>

#include "PainelDeCodigo.h"
#include "BossesProjectiles/BossProjectile.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "../../../Attacks/Caramelo.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Motor/Game.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../../Scenes/Scene.h"
#include "../../../Interface/Conforto.h"

namespace {
    /// O que protege e o que e do aluno, em azul-claro; o objetivo e o otimo, em caramelo; o que fecha, em
    /// vermelho. A forma tambem diz: a linha grossa e a borda, a seta e o objetivo, o X e a poda.
    constexpr SDL_Color kRegiao{110, 210, 255, 235};
    constexpr SDL_Color kDentro{70, 150, 200, 34};
    constexpr SDL_Color kCaramelo{255, 190, 90, 255};
    constexpr SDL_Color kPerigo{255, 96, 84, 235};
    constexpr SDL_Color kArcoLargo{120, 150, 200, 150};
    constexpr SDL_Color kArcoFino{255, 214, 90, 255};
    constexpr SDL_Color kCortado{130, 130, 140, 110};
    constexpr SDL_Color kBranco{240, 244, 250, 255};

    SDL_Color Alfa(const SDL_Color c, const float a) {
        return SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(std::clamp(static_cast<float>(c.a) * a, 0.0f, 255.0f))};
    }

    constexpr float kAberturaDoLeque = 24.0f;
    constexpr float kVelocidadeDoLeque = 215.0f;
    /// O raio do gargalo de um arco, em que a Duvida acerta (o dela conta a mais).
    constexpr float kRaioDoGargalo = 16.0f;
    /// Por quanto tempo a regra da prova fica escrita embaixo do professor (s).
    constexpr float kTempoDaRegra = 6.0f;
    /// O alto do campo em que nenhuma bala jogada cai (px): e do professor.
    constexpr float kAltoDasJogadas = 260.0f;
    /// Quantas balas arremessadas dizem "pegue!".
    constexpr int kJogadasComNome = 2;
    constexpr float kVidaDoPapel = 1.1f;
    /// O alto do campo fica para o professor: o problema dos ramos comeca abaixo dele.
    constexpr float kAltoDoProfessor = 130.0f;

    /// A quanto da borda do ramo o piloto da simulacao fica.
    constexpr float kFolgaDoPiloto = 60.0f;
    /// E a quanto da borda cai a bala jogada na fase dos ramos.
    constexpr float kFolgaDaBala = 40.0f;

    /// O que a fase poe de pe (o pivo, os X do ramo podado) e uma onda levou, ou se desfez em alguem, volta
    /// tanto tempo depois. O X, so com todo mundo a esta distancia dele (px).
    constexpr float kVoltaDoCenario = 1.2f;
    constexpr float kLongeDoX = 95.0f;

    /// O posto das origens do problema do transporte (fases-semestre.json).
    constexpr const char* kPostoDasOrigens = "quadro";
}

Mauro::Mauro(Scene* scene) : Boss(scene) {}

void Mauro::SortearALuta() {
    mLutaSorteada = true;
    mSorteio = SorteioDaFase(Simplex::kFase);
    const Dificuldade::Nivel n = NivelDeDificuldade();
    mDegrauDoSimplex = Simplex::DegrauDo(n);
    mDegrauDaRede = FluxoEmRede::DegrauDo(n);
    mDegrauDosRamos = BranchAndBound::DegrauDo(n);
    mDegrauDaDescida = Descida::DegrauDo(n);
    mEspelhada = mSorteio.Chance(0.5f);
}

// ---- O quadro ----

void Mauro::EsquecerOsMortos() {
    const auto limpar = [](std::vector<BossProjectile*>& ps) {
        ps.erase(std::remove_if(ps.begin(), ps.end(), [](const BossProjectile* p) { return !Vivo(p); }), ps.end());
    };
    if (mPivo && !Vivo(mPivo)) {
        mPivo = nullptr;
        mPivoVoltaEm = mRelogio + kVoltaDoCenario;
    }
    for (Podado& x : mPodados) {
        if (!x.p || Vivo(x.p)) continue;
        x.p = nullptr;
        x.voltaEm = mRelogio + kVoltaDoCenario;
    }
    limpar(mGotas);
    limpar(mBolinhas);
    mPacotes.erase(std::remove_if(mPacotes.begin(), mPacotes.end(), [](const Pacote& p) { return !Vivo(p.p); }), mPacotes.end());
    mBalas.erase(std::remove_if(mBalas.begin(), mBalas.end(), [](const Bala& b) { return !Vivo(b.p); }), mBalas.end());
}

void Mauro::OnUpdate(const float deltaTime) {
    if (!mLutaSorteada && !EhClone()) SortearALuta();
    EsquecerOsMortos();

    Boss::OnUpdate(deltaTime);
    if (EhClone()) return;
    mRelogio += deltaTime;

    const auto* fsm = GetComponent<FSMComponent>();
    const std::string fase = fsm ? fsm->GetStateName() : std::string();
    const float t = fsm ? fsm->GetStateTime() : 0.0f;
    if (fase != mFase) {
        Desmontar();
        mFase = fase;
        mTempoAntes = t;
    }
    // Quanto a fase andou neste quadro, e nao o quadro: o que o professor conduz para junto com ele quando o
    // congelam (o hlt), e vai devagar na camera lenta.
    const float passo = std::max(0.0f, t - mTempoAntes);
    mTempoAntes = t;
    ComecarLinhas(kOrdemDasLinhas);
    mRotulosUsados = 0;

    const Battle* b = Batalha();
    if (b && b->EmCombate()) {
        if (fase == Simplex::kFase) AtualizarSimplex(t, passo);
        else if (fase == FluxoEmRede::kFase) AtualizarRede(t, passo);
        else if (fase == BranchAndBound::kFase) AtualizarRamos(t);
        else if (fase == Descida::kFase) AtualizarDescida(t);
        else DeixarADaExtra(t);
        JogarAGuardada();
        AtualizarAsBalas();
        DesenharOAnel();
    }
    EsconderRotulosSobrando();
}

void Mauro::AoTerminarABatalha() {
    Desmontar();
    TirarAsBalas([](const Bala&) { return true; });
}

void Mauro::Desmontar() {
    TirarAsDaFase();
    mEtapaDaExtra = -1;
    mPapeis.clear();
    mProximoLeque = 1.4f;

    std::vector<BossProjectile*> origens = NoPosto(kPostoDasOrigens);
    MatarTodos(origens);

    mTemRegiao = false;
    Matar(mPivo);
    mPivoVoltaEm = 0.0f;
    MatarTodos(mGotas);
    mProximaGota = 1.5f;

    for (Pacote& p : mPacotes) Matar(p.p);
    mPacotes.clear();
    mArcos.clear();
    mCorte.clear();
    mVezDaRede = 0;
    mProximaRede = 0.6f;
    mDestinoAtiraEm = 0.0f;

    AbrirOsRamos();
    mArvore = BranchAndBound::Arvore{};
    mVezDaArvore = 0;
    mPodas = 0;
    mProximaPena = 2.0f;

    MatarTodos(mBolinhas);
    mVales.clear();
    mProximaBolinha = 0.8f;

    mAlvo.reset();
    mRotulosUsados = 0;
    EsconderRotulosSobrando();
    if (mLinhas) mLinhas->Limpar();
}

// ---- O que as fases dividem ----

BossProjectile* Mauro::Um(const char* gatilho, const Vector2 onde, const char* cara, const std::optional<Vector2> velocidade) {
    BossProjectile* p = SoltarUm(gatilho, onde, velocidade, 0.0f);
    if (!p) return nullptr;
    Cara(p, cara);
    Andar(p, velocidade.value_or(Vector2::Zero));
    return p;
}

void Mauro::Leque(const float t, const int quantos, const float cada) {
    if (t < mProximoLeque) return;
    mProximoLeque = t + cada;
    const Vector2 de = GetPosition() + Vector2(0.0f, 40.0f);
    const float centro = AnguloAteOAluno(de);
    AndarEmLeque(DispararEm(Simplex::kGatilhoDoLeque, de, quantos, centro, kAberturaDoLeque, kVelocidadeDoLeque), centro,
                 kAberturaDoLeque, kVelocidadeDoLeque);
}

void Mauro::Anel(const Vector2 onde, const int quantos, const float velocidade) {
    const float abertura = 360.0f * static_cast<float>(quantos - 1) / static_cast<float>(quantos);
    const float centro = mSorteio.Real(0.0f, 360.0f);
    AndarEmLeque(DispararEm(Simplex::kGatilhoDoAnel, onde, quantos, centro, abertura, velocidade), centro, abertura, velocidade);
}

void Mauro::Grossa(const Vector2 de, const Vector2 ate, const SDL_Color cor, const int grossura) {
    const Vector2 d = ate - de;
    const float l = d.Length();
    if (l < 1.0f) return;
    const Vector2 lado = Vector2(-d.y, d.x) * (1.0f / l);
    for (int k = 0; k < grossura; ++k) {
        const Vector2 e = lado * (static_cast<float>(k) - static_cast<float>(grossura - 1) / 2.0f);
        Linha(de + e, ate + e, cor);
    }
}

void Mauro::Seta(const Vector2 de, const Vector2 ate, const SDL_Color cor) {
    const Vector2 d = ate - de;
    const float l = d.Length();
    if (l < 1.0f) return;
    const Vector2 u = d * (1.0f / l), lado(-u.y, u.x);
    Grossa(de, ate, cor, 4);
    for (int k = 0; k < 14; ++k) {
        const float f = static_cast<float>(k);
        Linha(ate - u * f + lado * (f * 0.7f), ate - u * f - lado * (f * 0.7f), cor);
    }
}

void Mauro::Rotulo(const std::string& texto, const Vector2 onde, const SDL_Color tinta, const int largura, const int altura) {
    if (!mScene) return;
    if (mRotulos.size() <= mRotulosUsados) {
        auto novo = std::make_unique<EtiquetaDeCodigo>(mScene, " ", largura, altura, kOrdemDasLinhas + 2, 20);
        mRotulos.push_back(novo.get());
        mScene->AddActor(std::move(novo));
    }
    EtiquetaDeCodigo* e = mRotulos[mRotulosUsados++];
    e->Redimensionar(largura, altura);
    e->Pintar(SDL_Color{tinta.r, tinta.g, tinta.b, 150}, SDL_Color{10, 14, 26, 205}, tinta);
    e->Escrever(texto);
    e->SetPosition(onde);
    e->Mostrar(true);
}

void Mauro::EsconderRotulosSobrando() {
    for (std::size_t i = mRotulosUsados; i < mRotulos.size(); ++i) mRotulos[i]->Mostrar(false);
}

// ---- As balas de caramelo ----

const char* Mauro::FolhaDoPontoExtra() const { return "Teachers/Projectiles/DPIBHMauroPontoExtra"; }

void Mauro::AoPegaremOPontoExtra(const Vector2 onde) { Adocar(onde, Caramelo::kNotaDoPontoExtra); }

void Mauro::Adocar(const Vector2 onde, const float nota) {
    Battle* b = Batalha();
    if (!b) return;
    b->Conquistar(nota);
    b->SoltarOnda(onde, Caramelo::kOnda);
}

Vector2 Mauro::LugarDaJogada() {
    const SDL_FRect c = Campo();
    std::vector<Vector2> alunos, candidatos;
    for (const Player* aluno : Jogadores()) alunos.push_back(CentroDe(*aluno));
    for (int k = 0; k < 8; ++k) {
        Vector2 onde(mSorteio.Real(c.x + 60.0f, c.x + c.w - 60.0f), mSorteio.Real(c.y + kAltoDasJogadas, c.y + c.h - 60.0f));
        // Na programacao inteira, no que ainda esta aberto: no ramo podado ninguem a pega.
        if (mFase == BranchAndBound::kFase) onde = BranchAndBound::Sobra(Problema(), mArvore, mPodas).MaisPerto(onde, kFolgaDaBala);
        candidatos.push_back(onde);
    }
    return Caramelo::Lugar(candidatos, alunos);
}

void Mauro::JogarAGuardada() {
    Battle* b = Batalha();
    if (!b || mRelogio < mProximaJogada) return;
    const auto noCampo = std::count_if(mBalas.begin(), mBalas.end(), [](const Bala& x) { return !x.daFase; });
    if (noCampo >= Caramelo::kNoCampo ) return;
    const int vale = Caramelo::Vale(b->GanhoGuardado());
    if (vale < 1 || !b->ResgatarGanho(Caramelo::kCusto * static_cast<float>(vale))) return;
    mProximaJogada = mRelogio + Caramelo::kEntreJogadas;
    Jogar(GetPosition(), LugarDaJogada(), Caramelo::kEspera, vale);
}

void Mauro::DeixarADaExtra(const float t) {
    const int etapa = static_cast<int>(t / Caramelo::kEtapaDaExtra);
    if (etapa == mEtapaDaExtra) return;
    mEtapaDaExtra = etapa;
    TirarAsDaFase();
    const SDL_FRect c = Campo();
    if (const auto onde = Caramelo::DaExtra(mFase, etapa)) Deixar(Vector2(c.x + c.w * onde->x, c.y + c.h * onde->y), true);
}

void Mauro::DesenharOAnel() {
    const Battle* b = Batalha();
    if (!b) return;
    constexpr int kLados = 40;
    constexpr float kRaio = 62.0f;
    const Vector2 centro = GetPosition();
    Circulo(centro, kRaio, Alfa(kCaramelo, 0.3f), kLados);
    const int cheios = static_cast<int>(std::floor(static_cast<float>(kLados) * Caramelo::Quanto(b->GanhoGuardado())));
    const auto ponto = [&centro](const int k) {
        const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados) - Math::Pi / 2.0f;
        return centro + Vector2(Math::Cos(a), Math::Sin(a)) * kRaio;
    };
    for (int k = 0; k < cheios; ++k) Grossa(ponto(k), ponto(k + 1), kCaramelo, 5);
    if (mRelogio < kTempoDaRegra) Rotulo("só bala de caramelo dá nota!", centro + Vector2(0.0f, 92.0f), kCaramelo, 270, 32);
}

void Mauro::Jogar(const Vector2 de, const Vector2 para, const float espera, const int vale) {
    BossProjectile* p = Um(Caramelo::kGatilhoDaBala, de, Caramelo::kCaraDaBala);
    if (!p) return;
    p->DefinirEnfeite(true);
    Bala b;
    b.p = p;
    b.de = de;
    b.para = para;
    b.nasceu = mRelogio;
    b.espera = espera;
    b.vale = vale;
    mBalas.push_back(b);
    ++mJogadas;
}

void Mauro::Deixar(const Vector2 onde, const bool deVerdade, const float espera) {
    BossProjectile* p = Um(Caramelo::kGatilhoDaBala, onde, Caramelo::kCaraDaBala);
    if (!p) return;
    p->DefinirEnfeite(true);
    Bala b;
    b.p = p;
    b.de = b.para = onde;
    b.nasceu = mRelogio - Caramelo::kVoo;
    b.espera = espera;
    b.deVerdade = deVerdade;
    b.daFase = true;
    mBalas.push_back(b);
}

template <typename Quais>
void Mauro::TirarAsBalas(const Quais quais) {
    for (Bala& b : mBalas) if (quais(b)) Matar(b.p);
    mBalas.erase(std::remove_if(mBalas.begin(), mBalas.end(), [](const Bala& b) { return !b.p; }), mBalas.end());
}

void Mauro::TirarAsDaFase() {
    TirarAsBalas([](const Bala& b) { return b.daFase; });
}

void Mauro::Recolher(const Vector2 onde) {
    TirarAsBalas([onde](const Bala& b) { return b.daFase && (b.para - onde).Length() < Caramelo::kAlcance; });
}

void Mauro::AtualizarAsBalas() {
    const std::vector<Player*> alunos = Jogadores();
    for (Bala& b : mBalas) {
        const float t = mRelogio - b.nasceu;
        const float noChao = t - Caramelo::kVoo;
        if (b.espera > 0.0f && noChao >= b.espera) {
            Matar(b.p);
            continue;
        }
        const Vector2 onde = Caramelo::NoAr(b.de, b.para, t) + Vector2(0.0f, noChao > 0.0f ? 4.0f * Math::Sin(mRelogio * 4.0f) : 0.0f);
        b.p->SetPosition(onde);
        b.p->RenovarTempoDeVida();
        if (auto* desenho = b.p->GetComponent<DrawAnimatedComponent>()) {
            desenho->SetIsVisible(b.espera <= 0.0f || noChao <= 0.0f || Caramelo::Aparece(noChao, b.espera));
        }
        if (noChao <= 0.0f) continue;
        // O anel que chama: abre e some, na cor da bala - ao contrario dos tiros, que nao tem nenhum.
        const float pulso = std::fmod(mRelogio, 1.1f) / 1.1f;
        Circulo(onde, 20.0f + 14.0f * pulso, Alfa(kCaramelo, 1.0f - pulso), 20);
        Circulo(onde, 20.0f, Alfa(kCaramelo, 0.55f), 20);
        // A recheada diz quanto vale.
        if (b.vale > 1) Rotulo("x" + std::to_string(b.vale), onde + Vector2(0.0f, 36.0f), kCaramelo, 40);
        if (!b.daFase && mJogadas <= kJogadasComNome) Rotulo("pegue!", onde + Vector2(0.0f, -38.0f), kCaramelo, 76);
        for (const Player* aluno : alunos) {
            const Vector2 centro = CentroDe(*aluno);
            if ((centro - onde).Length() > Caramelo::kAlcance) continue;
            if (b.deVerdade) {
                Adocar(centro, Caramelo::kNota * static_cast<float>(b.vale));
                if (Battle* bb = Batalha()) bb->Faiscar(onde, Hud::Faisca::Coleta);
                if (mScene && mScene->GetGame() && mScene->GetGame()->GetAudio()) {
                    mScene->GetGame()->GetAudio()->PlaySound("ponto_extra.wav", false);
                }
            } else {
                mPapeis.emplace_back(onde, mRelogio);
            }
            Matar(b.p);
            break;
        }
    }
    mBalas.erase(std::remove_if(mBalas.begin(), mBalas.end(), [](const Bala& b) { return !b.p; }), mBalas.end());

    mPapeis.erase(std::remove_if(mPapeis.begin(), mPapeis.end(),
                                 [this](const auto& p) { return mRelogio - p.second > kVidaDoPapel; }), mPapeis.end());
    for (const auto& [onde, desde] : mPapeis) {
        Rotulo("só o papel!", onde + Vector2(0.0f, -30.0f - 24.0f * (mRelogio - desde)), kBranco, 116);
    }
}

// ---- Fase 1: a programacao linear ----

Vector2 Mauro::CentroDaRegiao() const {
    const SDL_FRect c = Campo();
    return Vector2(c.x + c.w / 2.0f, c.y + c.h * 0.53f);
}

void Mauro::NovoObjetivo(const float t) {
    TirarAsDaFase();
    const int de = Simplex::MaisPerto(mVertices, mPivoOnde);
    if (de < 0) return;
    mObjetivo = Simplex::Objetivo(mVertices[static_cast<std::size_t>(de)], mSorteio);
    mCaminho = Simplex::Caminho(mVertices, de, mObjetivo);
    mPasso = 0;
    mNoOtimo = false;
    // O tempo de ler a seta antes de o Simplex sair.
    mPivoEsperaAte = t + 1.1f;
    if (mCaminho.empty()) return;
    // A bala, um pouco para dentro do vertice: no comeco so a do otimo; na sensibilidade ha uma em cada, e
    // as outras sao papel.
    const auto noVertice = [this](const int i) { return CentroDaRegiao() + mVertices[static_cast<std::size_t>(i)] * 0.88f; };
    const int otimo = mCaminho.back();
    if (t >= Simplex::kSensibilidadeDesde) {
        for (int i = 0; i < static_cast<int>(mVertices.size()); ++i) if (i != de) Deixar(noVertice(i), i == otimo);
    } else {
        Deixar(noVertice(otimo), true);
    }
}

void Mauro::AndarComOPivo(const float t, const float deltaTime, const bool parado) {
    const Vector2 centro = CentroDaRegiao();
    if (!mPivo && mRelogio < mPivoVoltaEm) {
        // Uma onda o levou: o Simplex espera, e ele volta no lugar em que estava, que pisca.
        if (Conforto::Pisca(mRelogio, 0.2f, 0.12f)) Circulo(centro + mPivoOnde, 22.0f, kPerigo, 20);
        return;
    }
    if (!parado && !mCaminho.empty() && t >= mPivoEsperaAte) {
        const Simplex::Degrau& g = mDegrauDoSimplex;
        if (mNoOtimo) {
            NovoObjetivo(t);
        } else if (mPasso + 1 < mCaminho.size()) {
            const Vector2 alvo = mVertices[static_cast<std::size_t>(mCaminho[mPasso + 1])];
            const Vector2 falta = alvo - mPivoOnde;
            const float anda = g.rapidezDoPivo * deltaTime;
            if (falta.Length() > anda) {
                mPivoOnde += falta * (anda / falta.Length());
            } else {
                // Chegou num vertice: o anel, e no otimo um maior.
                mPivoOnde = alvo;
                ++mPasso;
                mNoOtimo = mPasso + 1 == mCaminho.size();
                mPivoEsperaAte = t + (mNoOtimo ? 1.3f : g.paradaNoVertice);
                Recolher(centro + alvo * 0.88f);
                Anel(centro + alvo, mNoOtimo ? g.tirosDoOtimo : g.tirosDoAnel, g.velocidadeDoAnel);
            }
        } else {
            NovoObjetivo(t);
        }
    }
    if (!mPivo) {
        mPivo = Um(Simplex::kGatilhoDoPivo, centro + mPivoOnde, "Pivo");
        if (mPivo) mPivo->DefinirCenario(true);
    }
    if (mPivo) {
        mPivo->SetPosition(centro + mPivoOnde);
        mPivo->RenovarTempoDeVida();
    }
    if (mNoOtimo) Rotulo("ótimo!", centro + mPivoOnde + Vector2(0.0f, -40.0f), kCaramelo, 80);
}

void Mauro::ChoverForaDaRegiao(const float t) {
    const SDL_FRect c = Campo();
    if (t >= mProximaGota) {
        mProximaGota = t + mDegrauDoSimplex.entreGotas;
        const float v = mDegrauDoSimplex.velocidadeDaGota;
        const int lado = mSorteio.Inteiro(0, 3);
        BossProjectile* p = nullptr;
        if (lado >= 2) {
            p = Um(Simplex::kGatilhoDaGota, Vector2(mSorteio.Real(c.x + 14.0f, c.x + c.w - 14.0f), c.y + 8.0f), "Menor", Vector2(0.0f, v));
        } else {
            const bool daEsquerda = lado == 0;
            p = Um(Simplex::kGatilhoDaGota, Vector2(daEsquerda ? c.x + 8.0f : c.x + c.w - 8.0f, mSorteio.Real(c.y + 170.0f, c.y + c.h - 14.0f)),
                   daEsquerda ? "Menor" : "Maior", Vector2(daEsquerda ? v : -v, 0.0f));
        }
        if (p) mGotas.push_back(p);
    }
    // A restricao segura: a gota que chega na regiao se desfaz na borda.
    const Vector2 centro = CentroDaRegiao();
    for (BossProjectile*& p : mGotas) {
        if (!Vivo(p) || !Simplex::Viavel(mRestricoes, p->GetPosition() - centro)) continue;
        const Vector2 onde = p->GetPosition();
        for (int k = 0; k < 4; ++k) {
            const float a = Math::TwoPi * (static_cast<float>(k) + 0.5f) / 4.0f;
            Linha(onde, onde + Vector2(Math::Cos(a), Math::Sin(a)) * 12.0f, kRegiao);
        }
        Matar(p);
    }
}

void Mauro::DesenharARegiao(const float t) {
    const Vector2 centro = CentroDaRegiao();
    const std::size_t n = mVertices.size();
    if (n < 3) return;
    // O lado de dentro, em faixas deitadas de um pixel sim, um nao.
    float cima = mVertices[0].y, baixo = mVertices[0].y;
    for (const Vector2& v : mVertices) {
        cima = std::min(cima, v.y);
        baixo = std::max(baixo, v.y);
    }
    for (float y = cima; y < baixo; y += 2.0f) {
        float de = 1.0e6f, ate = -1.0e6f;
        for (std::size_t i = 0; i < n; ++i) {
            const Vector2 a = mVertices[i], b = mVertices[(i + 1) % n];
            if ((a.y <= y) == (b.y <= y)) continue;
            const float x = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
            de = std::min(de, x);
            ate = std::max(ate, x);
        }
        if (de < ate) Linha(centro + Vector2(de, y), centro + Vector2(ate, y), kDentro);
    }
    // A borda, em vermelho a restricao que vai apertar ou esta apertando.
    int aperta = -1;
    const std::array<float, 2> quando = {Simplex::kSensibilidadeDesde, Simplex::kSegundoAperto};
    for (std::size_t k = 0; k < quando.size(); ++k) {
        if (t >= quando[k] - Simplex::kAvisoDoAperto && t < quando[k] + Simplex::kDuracaoDoAperto) aperta = mQuemAperta[k];
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Vector2 a = mVertices[i], b = mVertices[(i + 1) % n];
        bool daQueAperta = false;
        if (aperta >= 0) {
            const Simplex::Restricao& r = mRestricoes[static_cast<std::size_t>(aperta)];
            daQueAperta = std::fabs(Vector2::Dot(r.normal, (a + b) * 0.5f) - r.b) < 1.0f;
        }
        const bool acesa = daQueAperta && Conforto::Firme(std::fmod(t, 0.25f) < 0.16f);
        Grossa(centro + a, centro + b, acesa ? kPerigo : kRegiao, daQueAperta ? 5 : 3);
        if (daQueAperta) {
            const Vector2 meio = centro + (a + b) * 0.5f;
            const Vector2 para = mRestricoes[static_cast<std::size_t>(aperta)].normal * -34.0f;
            Seta(meio, meio + para, kPerigo);
        }
    }
    for (const Vector2& v : mVertices) Disco(centro + v, 5.0f, kBranco);
    // O objetivo: a seta c, do meio da regiao.
    if (mObjetivo.LengthSq() > 0.0f && aperta < 0) {
        Seta(centro, centro + mObjetivo * 74.0f, kCaramelo);
        Rotulo("max c", centro - mObjetivo * 30.0f, kCaramelo, 72);
    }
}

void Mauro::AtualizarSimplex(const float t, const float deltaTime) {
    if (!mTemRegiao) {
        mTemRegiao = true;
        mDaLuta = Simplex::Regiao(mSorteio);
        mRestricoes = mDaLuta;
        mQuemAperta[0] = mSorteio.Inteiro(0, Simplex::kRestricoes - 1);
        // A segunda e a do outro lado: a regiao nao vira um palito.
        mQuemAperta[1] = (mQuemAperta[0] + 2 + mSorteio.Inteiro(0, 2)) % Simplex::kRestricoes;
        mVertices = Simplex::Vertices(mRestricoes);
        mPivoOnde = mVertices.empty() ? Vector2::Zero : mVertices[static_cast<std::size_t>(mSorteio.Inteiro(0, static_cast<int>(mVertices.size()) - 1))];
        mApertava = false;
        NovoObjetivo(t);
    }
    VarrerOAlto(t, 0.26f, 9.0f);

    // A sensibilidade: a primeira aperta; depois ela volta, e a segunda aperta no lugar dela.
    const float primeiro = Simplex::Apertado(t, Simplex::kSensibilidadeDesde), segundo = Simplex::Apertado(t, Simplex::kSegundoAperto);
    mRestricoes = mDaLuta;
    mRestricoes[static_cast<std::size_t>(mQuemAperta[0])].b -= primeiro - segundo;
    mRestricoes[static_cast<std::size_t>(mQuemAperta[1])].b -= segundo;
    const auto apertando = [t](const float quando) { return t >= quando && t < quando + Simplex::kDuracaoDoAperto; };
    const bool aperta = apertando(Simplex::kSensibilidadeDesde) || apertando(Simplex::kSegundoAperto);
    if (aperta || mApertava) {
        mVertices = Simplex::Vertices(mRestricoes);
        // O pivo fica num vertice enquanto a regiao anda, e as balas de antes ja nao valem.
        if (const int perto = Simplex::MaisPerto(mVertices, mPivoOnde); perto >= 0) mPivoOnde = mVertices[static_cast<std::size_t>(perto)];
        TirarAsDaFase();
        // A pos-otimizacao: o Simplex recomeca de onde estava.
        if (!aperta) NovoObjetivo(t);
    }
    mApertava = aperta;

    DesenharARegiao(t);
    ChoverForaDaRegiao(t);
    AndarComOPivo(t, deltaTime, aperta);
    Leque(t, mDegrauDoSimplex.tirosDoLeque, mDegrauDoSimplex.entreLeques);
}

// ---- Fase 2: as redes ----

Vector2 Mauro::LugarDoNo(const int no) const {
    const SDL_FRect c = Campo();
    const Vector2 l = FluxoEmRede::Lugar(no);
    return Vector2(c.x + c.w * l.x, c.y + c.h * l.y);
}

Vector2 Mauro::MeioDoArco(const std::size_t arco) const {
    return (LugarDoNo(mArcos[arco].de) + LugarDoNo(mArcos[arco].para)) * 0.5f;
}

void Mauro::NovaRede(const float t) {
    mArcos = FluxoEmRede::DaVez(mVezDaRede, mEspelhada != (mVezDaRede % 2 == 1));
    ++mVezDaRede;
    mFluxo = FluxoEmRede::Maximo(mArcos).porArco;
    mCorte = FluxoEmRede::CorteMinimo(mArcos);
    mVidaDoArco.assign(mArcos.size(), 0.0f);
    for (const std::size_t i : mCorte) mVidaDoArco[i] = mDegrauDaRede.vidaDoGargalo;
    mApanhouEm.assign(mArcos.size(), -10.0f);
    mVezDoNo.fill(0);
    mEntregues = 0;
    mDestinoAtiraEm = 0.0f;
    mProximoPacote = t + 0.5f;
}

int Mauro::ArcoDaVez(const int no) {
    std::vector<int> saidas;
    for (std::size_t i = 0; i < mArcos.size(); ++i) {
        if (mArcos[i].de != no) continue;
        for (int k = 0; k < mFluxo[i]; ++k) saidas.push_back(static_cast<int>(i));
    }
    if (saidas.empty()) return -1;
    return saidas[static_cast<std::size_t>(mVezDoNo[static_cast<std::size_t>(no)]++) % saidas.size()];
}

void Mauro::AndarComOsPacotes(const float t, const float deltaTime) {
    const FluxoEmRede::Degrau& g = mDegrauDaRede;
    if (t >= mProximoPacote) {
        mProximoPacote = t + g.entrePacotes;
        if (const int arco = ArcoDaVez(FluxoEmRede::kFonte); arco >= 0) {
            Pacote novo;
            novo.arco = static_cast<std::size_t>(arco);
            novo.p = Um(FluxoEmRede::kGatilhoDoPacote, LugarDoNo(FluxoEmRede::kFonte), "Pacote");
            if (novo.p) mPacotes.push_back(novo);
        }
    }
    for (Pacote& k : mPacotes) {
        if (!Vivo(k.p)) continue;
        Vector2 de = LugarDoNo(mArcos[k.arco].de), ate = LugarDoNo(mArcos[k.arco].para);
        k.andado += g.rapidezDoPacote * deltaTime;
        if (k.andado >= (ate - de).Length()) {
            const int no = mArcos[k.arco].para;
            if (no == FluxoEmRede::kDestino) {
                Matar(k.p);
                // O destino devolve: a cada tantos entregues ele pisca, e depois solta um leque para cima.
                if (++mEntregues % g.entreguesPorAnel == 0) mDestinoAtiraEm = t + FluxoEmRede::kAvisoDoDestino;
                continue;
            }
            const int proximo = ArcoDaVez(no);
            if (proximo < 0) {
                // Sem por onde seguir: o arco dali foi cortado.
                Matar(k.p);
                continue;
            }
            k.andado -= (ate - de).Length();
            k.arco = static_cast<std::size_t>(proximo);
            de = LugarDoNo(mArcos[k.arco].de);
            ate = LugarDoNo(mArcos[k.arco].para);
        }
        const Vector2 u = (ate - de) * (1.0f / std::max(1.0f, (ate - de).Length()));
        Mover(k.p, de + u * k.andado, u * g.rapidezDoPacote);
        k.p->RenovarTempoDeVida();
    }
    if (mDestinoAtiraEm > 0.0f && t >= mDestinoAtiraEm) {
        mDestinoAtiraEm = 0.0f;
        AndarEmLeque(DispararEm(Simplex::kGatilhoDoAnel, LugarDoNo(FluxoEmRede::kDestino), g.tirosDoDestino, -90.0f, 150.0f,
                                g.velocidadeDoDestino), -90.0f, 150.0f, g.velocidadeDoDestino);
    }
}

void Mauro::RomperOGargalo(const float t) {
    Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    if (!gerente) return;
    for (const std::size_t i : mCorte) {
        if (mVidaDoArco[i] <= 0.0f) continue;
        const Vector2 meio = MeioDoArco(i);
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (mVidaDoArco[i] <= 0.0f) break;
            // O caminho do quadro inteiro: num quadro lento, a Duvida anda mais que o gargalo.
            if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando() || !tiro->AlcancaCirculo(meio, kRaioDoGargalo)) continue;
            b->Faiscar(tiro->GetPosition(), Hud::Faisca::Acerto);
            tiro->Gastar();
            mVidaDoArco[i] -= 1.0f;
            mApanhouEm[i] = t;
        }
        if (mVidaDoArco[i] > 0.0f) continue;
        // Rompeu: o que ia por ele cai, e o fluxo que sobra e outro.
        b->Faiscar(meio, Hud::Faisca::Derrubada);
        mArcos[i].capacidade = 0;
        mFluxo = FluxoEmRede::Maximo(mArcos).porArco;
        // Os pacotes que iam por ele transbordam: saem da rede, no rumo do aluno.
        for (Pacote& k : mPacotes) {
            if (k.arco != i || !Vivo(k.p)) continue;
            Vector2 rumo(0.0f, 1.0f);
            ApontarParaOAluno(k.p->GetPosition(), rumo);
            Andar(k.p, rumo * mDegrauDaRede.velocidadeDoDestino);
            k.p = nullptr;
        }
        mPacotes.erase(std::remove_if(mPacotes.begin(), mPacotes.end(), [](const Pacote& k) { return !k.p; }), mPacotes.end());
    }
    const bool cortada = std::all_of(mCorte.begin(), mCorte.end(), [this](const std::size_t i) { return mVidaDoArco[i] <= 0.0f; });
    if (!cortada) return;
    // O corte minimo: nada mais passa, e de cada arco cortado cai uma bala.
    for (Pacote& k : mPacotes) {
        if (Vivo(k.p)) b->Faiscar(k.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(k.p);
    }
    const SDL_FRect c = Campo();
    for (const std::size_t i : mCorte) {
        const Vector2 meio = MeioDoArco(i);
        Jogar(meio, Vector2(meio.x, std::min(meio.y + 150.0f, c.y + c.h - 80.0f)), Caramelo::kEspera);
    }
    mDestinoAtiraEm = 0.0f;
    mProximaRede = t + mDegrauDaRede.descanso;
}

void Mauro::DesenharARede(const float t) {
    const bool cortada = t < mProximaRede;
    for (std::size_t i = 0; i < mArcos.size(); ++i) {
        const Vector2 de = LugarDoNo(mArcos[i].de), ate = LugarDoNo(mArcos[i].para);
        const bool doCorte = std::find(mCorte.begin(), mCorte.end(), i) != mCorte.end();
        if (cortada || (doCorte && mVidaDoArco[i] <= 0.0f)) {
            Tracejada(de, ate, kCortado, 12.0f);
            continue;
        }
        if (!doCorte) {
            Grossa(de, ate, kArcoLargo, 8);
            continue;
        }
        // O gargalo: a linha fina, e no meio o ponto a romper, com o que falta em volta dele.
        Linha(de, ate, kArcoFino);
        const Vector2 meio = MeioDoArco(i);
        const bool apanhou = t - mApanhouEm[i] < 0.08f;
        Disco(meio, 9.0f, apanhou ? kBranco : kArcoFino);
        Circulo(meio, 26.0f + 2.0f * Math::Sin(mRelogio * 7.0f), kArcoFino, 24);
        const float resta = mVidaDoArco[i] / mDegrauDaRede.vidaDoGargalo;
        for (int k = 0; k < static_cast<int>(std::ceil(24.0f * resta)); ++k) {
            const float a0 = Math::TwoPi * static_cast<float>(k) / 24.0f, a1 = Math::TwoPi * static_cast<float>(k + 1) / 24.0f;
            Grossa(meio + Vector2(Math::Cos(a0), Math::Sin(a0)) * 19.0f, meio + Vector2(Math::Cos(a1), Math::Sin(a1)) * 19.0f, kPerigo, 4);
        }
    }
    for (int no = 0; no < FluxoEmRede::kNos; ++no) {
        const Vector2 onde = LugarDoNo(no);
        // O destino cheio pisca, grande e em vermelho: vai atirar.
        const bool avisa = no == FluxoEmRede::kDestino && mDestinoAtiraEm > 0.0f;
        if (avisa) Circulo(onde, 26.0f, kPerigo, 24);
        Disco(onde, avisa ? 18.0f : 13.0f, avisa && Conforto::Firme(std::fmod(t, 0.2f) < 0.12f) ? kPerigo : SDL_Color{24, 34, 56, 255});
        Circulo(onde, avisa ? 18.0f : 13.0f, cortada ? kCortado : kRegiao, 20);
    }
    Rotulo("s", LugarDoNo(FluxoEmRede::kFonte), kBranco, 24, 22);
    Rotulo("t", LugarDoNo(FluxoEmRede::kDestino), kBranco, 24, 22);
    if (cortada) {
        Rotulo("fluxo = 0", LugarDoNo(FluxoEmRede::kDestino) + Vector2(0.0f, -34.0f), kCaramelo, 100);
        return;
    }
    int total = 0;
    for (std::size_t i = 0; i < mArcos.size(); ++i) if (mArcos[i].de == FluxoEmRede::kFonte) total += mFluxo[i];
    Rotulo("fluxo = " + std::to_string(total), LugarDoNo(FluxoEmRede::kDestino) + Vector2(0.0f, -34.0f), kBranco, 100);
}

void Mauro::AtualizarRede(const float t, const float deltaTime) {
    VarrerOAlto(t, 0.30f, 8.0f);
    if (mArcos.empty() || (mProximaRede > 0.0f && t >= mProximaRede)) {
        if (mArcos.empty() && t < mProximaRede) return;
        mProximaRede = 0.0f;
        NovaRede(t);
    }
    if (mProximaRede <= 0.0f) {
        AndarComOsPacotes(t, deltaTime);
        RomperOGargalo(t);
    }
    DesenharARede(t);
    Leque(t, mDegrauDaRede.tirosDoLeque, mDegrauDaRede.entreLeques);
}

// ---- Fase 3: a programacao inteira ----

BranchAndBound::Ret Mauro::Problema() const {
    const SDL_FRect c = Campo();
    return BranchAndBound::Ret{c.x, c.y + kAltoDoProfessor, c.w, c.h - kAltoDoProfessor};
}

std::optional<Vector2> Mauro::LugarDoPiloto(Vector2 quer, const Vector2 eu) const {
    std::optional<Vector2> bala;
    for (const Bala& b : mBalas) {
        if (b.deVerdade && (!bala || (b.para - eu).Length() < (*bala - eu).Length())) bala = b.para;
    }
    if (mFase != BranchAndBound::kFase || mArvore.divisoes.empty()) return bala;
    quer = bala.value_or(quer);
    const int divisoes = static_cast<int>(mArvore.divisoes.size());
    // Com folga: o ladrilho da poda passa um pouco da borda do ramo.
    return BranchAndBound::Sobra(Problema(), mArvore, std::min(mPodas + 1, divisoes)).MaisPerto(quer, kFolgaDoPiloto);
}

void Mauro::AbrirOsRamos() {
    for (Podado& x : mPodados) Matar(x.p);
    mPodados.clear();
}

void Mauro::NovaArvore(const float t) {
    AbrirOsRamos();
    TirarAsDaFase();
    // A primeira e de maximo, a segunda de minimo; dali em diante, a sorte.
    const bool maximizar = mVezDaArvore == 0 || (mVezDaArvore > 1 && mSorteio.Chance(0.5f));
    mArvore = BranchAndBound::Sortear(maximizar, BranchAndBound::DivisoesDaVez(mVezDaArvore), mSorteio);
    ++mVezDaArvore;
    mPodas = 0;
    mDividiuEm = t;
}

BossProjectile* Mauro::PorOX(const Vector2 onde) {
    BossProjectile* p = Um(BranchAndBound::kGatilhoDaPoda, onde, "Poda");
    if (p) p->DefinirCenario(true);
    return p;
}

void Mauro::Podar(const BranchAndBound::Ret& r) {
    using namespace BranchAndBound;
    // A bala que ele jogou ali pula para o que fica aberto; a da fase se perde com o ramo.
    TirarAsBalas([&r](const Bala& b) { return b.daFase && r.Contem(b.para); });
    const Ret aberto = Sobra(Problema(), mArvore, mPodas + 1);
    for (Bala& b : mBalas) {
        if (!r.Contem(b.para)) continue;
        b.de = b.p->GetPosition();
        b.para = aberto.MaisPerto(b.para, kFolgaDaBala);
        b.nasceu = mRelogio;
    }
    for (const Vector2& onde : Grade(r)) mPodados.push_back(Podado{PorOX(onde), onde, mRelogio});
    // E do meio do que se fechou sai um anel, que atravessa para o lado aberto.
    Anel(r.Centro(), mDegrauDosRamos.tirosDaPoda, mDegrauDosRamos.velocidadeDaPoda);
    SomDoDisparo();
}

void Mauro::ManterOsRamosFechados() {
    const std::vector<Player*> alunos = Jogadores();
    for (Podado& x : mPodados) {
        if (Vivo(x.p)) {
            x.p->RenovarTempoDeVida();
            continue;
        }
        const bool perto = std::any_of(alunos.begin(), alunos.end(), [&x](const Player* aluno) {
            return (CentroDe(*aluno) - x.onde).Length() < kLongeDoX;
        });
        if (!perto && mRelogio >= x.voltaEm) {
            x.p = PorOX(x.onde);
            continue;
        }
        // O X apagado: a onda abriu o caminho, mas o ramo continua podado.
        constexpr float kBraco = 10.0f;
        Linha(x.onde + Vector2(-kBraco, -kBraco), x.onde + Vector2(kBraco, kBraco), kCortado);
        Linha(x.onde + Vector2(-kBraco, kBraco), x.onde + Vector2(kBraco, -kBraco), kCortado);
    }
}

void Mauro::DesenharOsRamos(const float t) {
    using namespace BranchAndBound;
    const Ret tudo = Problema();
    const int divisoes = static_cast<int>(mArvore.divisoes.size());
    Rotulo(mArvore.maximizar ? "max z" : "min z", Vector2(tudo.x + tudo.w / 2.0f, tudo.y - 6.0f), kCaramelo, 110, 34);
    const Ret agora = Sobra(tudo, mArvore, mPodas);
    if (mPodas >= divisoes) {
        // Sobrou a solucao inteira.
        Retangulo(Vector2(agora.x + 3.0f, agora.y + 3.0f), Vector2(agora.x + agora.w - 3.0f, agora.y + agora.h - 3.0f), kCaramelo);
        Rotulo("solução inteira", agora.Centro() + Vector2(0.0f, -46.0f), kCaramelo, 150);
        return;
    }
    const Divisao& d = mArvore.divisoes[static_cast<std::size_t>(mPodas)];
    const float falta = 1.0f - std::clamp((t - mDividiuEm) / mDegrauDosRamos.aviso, 0.0f, 1.0f);
    for (int lado = 0; lado < 2; ++lado) {
        const Ret r = Lado(agora, d, lado);
        const Vector2 centro = r.Centro();
        Rotulo(Texto(d, lado), centro + Vector2(0.0f, -20.0f), kRegiao, 84, 28);
        Rotulo("z = " + std::to_string(d.z[lado]), centro + Vector2(0.0f, 16.0f), kBranco, 112, 38);
    }
    // A reta que divide, e o tempo ate a poda: ela encolhe das pontas para o meio.
    const Ret a = Lado(agora, d, 0);
    const Vector2 de = d.emPe ? Vector2(a.x + a.w, a.y) : Vector2(a.x, a.y + a.h);
    const Vector2 ate = d.emPe ? Vector2(a.x + a.w, a.y + a.h) : Vector2(a.x + a.w, a.y + a.h);
    const Vector2 meio = (de + ate) * 0.5f;
    Tracejada(de, ate, kRegiao);
    Grossa(meio + (de - meio) * falta, meio + (ate - meio) * falta, kArcoFino, 5);
}

void Mauro::AtualizarRamos(const float t) {
    using namespace BranchAndBound;
    VarrerOAlto(t, 0.30f, 8.0f);
    if (mArvore.divisoes.empty()) NovaArvore(t);
    const int divisoes = static_cast<int>(mArvore.divisoes.size());
    if (mPodas < divisoes) {
        if (t - mDividiuEm >= mDegrauDosRamos.aviso) {
            const Divisao& d = mArvore.divisoes[static_cast<std::size_t>(mPodas)];
            Podar(Lado(Sobra(Problema(), mArvore, mPodas), d, d.podado));
            ++mPodas;
            mDividiuEm = t;
            if (mPodas == divisoes) Deixar(Sobra(Problema(), mArvore, mPodas).Centro(), true, kSolucao);
        }
    } else if (t - mDividiuEm >= kSolucao) {
        NovaArvore(t);
    }
    ManterOsRamosFechados();

    // Os numeros quebrados que caem no que ainda esta aberto: ninguem fica parado no ramo certo.
    if (t >= mProximaPena) {
        mProximaPena = t + mDegrauDosRamos.entrePenas;
        const Ret aberto = Sobra(Problema(), mArvore, mPodas);
        Um(BranchAndBound::kGatilhoDaPena, Vector2(mSorteio.Real(aberto.x + 20.0f, aberto.x + aberto.w - 20.0f), Campo().y + 10.0f), "Quebrado",
           Vector2(0.0f, mDegrauDosRamos.velocidadeDaPena));
    }
    DesenharOsRamos(t);
    Leque(t, mDegrauDosRamos.tirosDoLeque, mDegrauDosRamos.entreLeques);
}

// ---- Final: a programacao nao linear ----

void Mauro::NovoTerreno(const float t) {
    TirarAsDaFase();
    const SDL_FRect c = Campo();
    mVales = Descida::Terreno(Vector2(c.x, c.y), c.w, c.h, mSorteio);
    mTerrenoDesde = t;
    mProximoAnel = t + mDegrauDaDescida.entreAneis;
    mValeDaVez = mSorteio.Inteiro(0, Descida::kVales - 1);
    const int global = Descida::Global(mVales);
    for (int i = 0; i < static_cast<int>(mVales.size()); ++i) Deixar(mVales[static_cast<std::size_t>(i)].onde, i == global);
}

void Mauro::DesenharOTerreno(const float t) {
    // As curvas de nivel: mais delas onde e mais fundo. O vale que vai soltar o anel pisca.
    for (std::size_t i = 0; i < mVales.size(); ++i) {
        const Descida::Vale& v = mVales[i];
        const bool global = static_cast<int>(i) == Descida::Global(mVales);
        const int curvas = global ? Descida::kCurvasDoGlobal : Descida::kCurvasDoLocal;
        const bool avisa = static_cast<int>(i) == mValeDaVez && mProximoAnel - t < 0.7f && Conforto::Firme(std::fmod(t, 0.2f) < 0.12f);
        for (int k = 1; k <= curvas; ++k) {
            const float raio = v.raio * 1.25f * static_cast<float>(k) / static_cast<float>(curvas);
            Circulo(v.onde, raio, avisa ? kPerigo : Alfa(kRegiao, 0.95f - 0.12f * static_cast<float>(k)), 40);
        }
    }
}

void Mauro::AtualizarDescida(const float t) {
    const Descida::Degrau& g = mDegrauDaDescida;
    VarrerOAlto(t, 0.28f, 8.0f);
    if (mVales.empty() || t - mTerrenoDesde >= g.duracaoDoTerreno) NovoTerreno(t);
    DesenharOTerreno(t);

    // As bolinhas nascem no alto e nos lados.
    const SDL_FRect c = Campo();
    if (t >= mProximaBolinha) {
        mProximaBolinha = t + g.entreBolinhas;
        const int lado = mSorteio.Inteiro(0, 3);
        const Vector2 onde = lado >= 2 ? Vector2(mSorteio.Real(c.x + 20.0f, c.x + c.w - 20.0f), c.y + 12.0f)
                                       : Vector2(lado == 0 ? c.x + 12.0f : c.x + c.w - 12.0f, mSorteio.Real(c.y + 60.0f, c.y + c.h - 30.0f));
        if (BossProjectile* p = Um(Descida::kGatilhoDaBolinha, onde, "Bolinha", Descida::Rumo(mVales, onde) * g.rapidez)) mBolinhas.push_back(p);
    }
    for (BossProjectile*& p : mBolinhas) {
        if (!Vivo(p)) continue;
        if (Descida::NoFundoDe(mVales, p->GetPosition()) >= 0) {
            Matar(p);
            continue;
        }
        Andar(p, Descida::Rumo(mVales, p->GetPosition()) * g.rapidez);
        p->RenovarTempoDeVida();
    }
    // Um vale por vez transborda.
    if (t >= mProximoAnel) {
        mProximoAnel = t + g.entreAneis;
        Anel(mVales[static_cast<std::size_t>(mValeDaVez)].onde, g.tirosDoAnel, g.velocidadeDoAnel);
        mValeDaVez = (mValeDaVez + 1) % Descida::kVales;
    }
    Leque(t, g.tirosDoLeque, g.entreLeques);
}
