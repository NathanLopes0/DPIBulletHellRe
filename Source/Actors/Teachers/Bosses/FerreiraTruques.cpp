//
// A Fase Final da INF 216 na prova final do semestre: o motor mexe no proprio jogo (TruquesDoMotor.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTelaInclinadaComponent.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Regras/Nota.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    constexpr float kAlturaDoGigante = 236.0f;    ///< o meio dele, no horizonte da tela tombada
    constexpr float kEscalaNoHorizonte = 1.75f;
    constexpr float kEscalaSegurando = 2.55f;
    constexpr float kEscalaDaMao = 2.3f;

    void Mostrar(Actor* a, const bool mostrar) {
        if (auto* d = a ? a->GetComponent<DrawAnimatedComponent>() : nullptr) d->SetIsVisible(mostrar);
    }

    DrawAnimatedComponent* DesenhoDe(Actor* a) { return a ? a->GetComponent<DrawAnimatedComponent>() : nullptr; }

    /// 'valor' a caminho de 1 ou de 0, em 'leva' segundos.
    float Rumo(const float valor, const bool sobe, const float leva, const float dt) {
        return std::clamp(valor + (sobe ? dt : -dt) / leva, 0.0f, 1.0f);
    }
}

// ---- Os corpos ----

void Ferreira::CriarOsTruques(Actor& palco) {
    mTela = palco.AddComponent<DrawTelaInclinadaComponent>(kOrdemDaTela);
    palco.AddComponent<DrawFimDaTelaInclinadaComponent>(mTela, true, kOrdemDoFimDoCampo);
    palco.AddComponent<DrawFimDaTelaInclinadaComponent>(mTela, false, kOrdemDoFimDaTela);
    const auto criar = [this](const char* folha) {
        auto ator = std::make_unique<Actor>(mScene);
        const std::string caminho = Caminhos::Asset(std::string("Teachers/") + folha);
        auto* d = ator->AddComponent<DrawAnimatedComponent>(caminho + ".png", caminho + ".json", kOrdemDoFimDaTela);
        d->SetIsVisible(false);
        Actor* cru = ator.get();
        mScene->AddActor(std::move(ator));
        return cru;
    };
    // Fora da tela, quem a segura e o mesmo motor, em tamanho grande.
    mGigante = criar("DPIBHFerreiraMotor");
    if (auto* d = DesenhoDe(mGigante)) {
        d->AddAnimation("Parado", {0, 1, 2, 3, 4, 5});
        d->AddAnimation("Atacando", {6, 7, 8});
        d->SetAnimFPS(8.0f);
        d->SetAnimation("Parado");
    }
    for (size_t k = 0; k < mMaosDoGigante.size(); ++k) {
        mMaosDoGigante[k] = criar("DPIBHFerreiraMotorMaos");
        mMaosDoGigante[k]->SetScale(kEscalaDaMao);
        if (auto* d = DesenhoDe(mMaosDoGigante[k])) {
            d->AddAnimation("Mao", {k == 0 ? 2 : 1});
            d->SetAnimation("Mao");
        }
    }
}

void Ferreira::DesmontarOsTruques() {
    for (CopiaViva& c : mTruques.copias) Matar(c.p);
    for (BossProjectile*& p : mTruques.naFila) Matar(p);
    RecolherAsCopias();
    for (ProfessorVivo& p : mTruques.professores) Matar(p.p);
    MatarTodos(mTruques.cubos);
    MatarTodos(mTruques.gotas);
    for (CaixaSolta& c : mTruques.caixas) Matar(c.p);
    for (FormacaoViva& f : mTruques.palco.formacoes) {
        for (NaveViva& n : f.naves) Matar(n.p);
    }
    for (Actor* a : mCorposDasCopias) Mostrar(a, false);
    for (const auto& [prova, corpo] : mCorposDosProfessores) Mostrar(corpo, false);
    for (auto* grupo : {&mEtiquetasDosTruques, &mEtiquetasDosProfessores, &mEtiquetaDoJogando}) Esconder(*grupo);
    if (mTela) mTela->Soltar();
    mTruques = EstadoDosTruques{};
}

void Ferreira::EscreverOTruque(const std::string& texto, const Vector2 onde, const SDL_Color moldura) {
    EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDosTruques, 0, 190, 42, kOrdemDoContador + 2, 27);
    if (!e) return;
    e->Pintar(moldura, SDL_Color{10, 6, 24, 225}, SDL_Color{255, 245, 255, 255});
    Escrever(e, texto, onde);
}

int Ferreira::GastarPerguntasEm(const Vector2 centro, const float raio) {
    const Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    if (!gerente) return 0;
    int quantas = 0;
    for (const auto& p : gerente->GetPlayerProjectiles()) {
        if (!p || p->GetState() != ActorState::Active || !p->AlcancaCirculo(centro, raio)) continue;
        p->Gastar();
        ++quantas;
    }
    return quantas;
}

int Ferreira::PerguntasEm(const Vector2 centro, const float raio) {
    const int quantas = GastarPerguntasEm(centro, raio);
    // Acertar o que e dele vale o mesmo que acerta-lo: ninguem perde nota por limpar o campo.
    if (quantas > 0) Batalha()->Conquistar(Nota::kGanhoPorAcerto * FatorDoGanho() * static_cast<float>(quantas));
    return quantas;
}

void Ferreira::AtualizarOsTruques(const float te, const float deltaTime) {
    const std::vector<Player*> alunos = Jogadores();
    for (size_t i = 0; i < alunos.size() && i < mTrilhas.size(); ++i) mTrilhas[i].Pisar(alunos[i]->GetPosition(), mRelogio);
    mTruques.mouse.reset();
    AtualizarAsCopias(te, deltaTime);
    AtualizarOsProfessores(te, deltaTime);
}

// ---- desenhar(): a camera em perspectiva ----

void Ferreira::AtualizarAGravidade(const float te, const float deltaTime, const float comeca, const float acaba) {
    using namespace TruquesDoMotor;
    const bool nascem = te >= comeca && te < acaba;
    const JogosDigitais::Campo campo = CampoPuro();
    const float gira = mTruques.gira;
    if (nascem && te >= mTruques.proximaGota) {
        mTruques.proximaGota = te + kEntreGotas;
        if (BossProjectile* p = Peca(MotorDoJogo::kGatilhoDoFoton, NasceAGota(mSorteio, gira, campo), "Foton")) mTruques.gotas.push_back(p);
    }
    for (BossProjectile*& p : mTruques.gotas) {
        if (!p) continue;
        const Vector2 onde = p->GetPosition();
        if (!DentroDoCampo(onde, 12.0f)) Matar(p);
        else Andar(p, CaindoPor(VelocidadeDe(p), gira, deltaTime));
    }
    Sanear(mTruques.gotas, true);
    // As caixas soltas caem junto, mais devagar, e as perguntas as quebram.
    if (nascem && te >= mTruques.proximaCaixa) {
        mTruques.proximaCaixa = te + kEntreCaixas;
        if (BossProjectile* p = Peca(kGatilhoDoCubo, NasceAGota(mSorteio, gira, campo), "Quadro")) {
            p->SetScale(p->GetScale() * kEscalaDaCaixa);
            const float vida = static_cast<float>(kVidaDaCaixa) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
            mTruques.caixas.push_back(CaixaSolta{p, static_cast<int>(std::lround(vida))});
        }
    }
    for (CaixaSolta& c : mTruques.caixas) {
        const Vector2 onde = c.p->GetPosition(), meia(kRaioDaCaixa * 0.86f, kRaioDaCaixa * 0.86f);
        const int levou = PerguntasEm(onde, kRaioDaCaixa);
        c.vida -= levou;
        mMotor.levados += static_cast<float>(levou);
        if (DentroDoCampo(onde, 20.0f) && c.vida > 0) {
            Andar(c.p, CaindoPor(VelocidadeDe(c.p), gira, deltaTime, kMaximaDaCaixa));
            c.p->RenovarTempoDeVida();
            Retangulo(onde - meia, onde + meia, levou > 0 ? SDL_Color{255, 255, 255, 255} : kOuro);
            continue;
        }
        if (Battle* b = c.vida <= 0 ? Batalha() : nullptr) {
            for (int k = 0; k < 3; ++k) b->Faiscar(onde + Vector2(40.0f * (Sorte(k * 5) - 0.5f), 40.0f * (Sorte(k * 5 + 2) - 0.5f)), Hud::Faisca::Derrubada);
            b->Conquistar(kPremioDaCaixa);
            TocarSom("gamer_quebra1.wav");
        }
        Matar(c.p);
    }
    mTruques.caixas.erase(std::remove_if(mTruques.caixas.begin(), mTruques.caixas.end(), [](const CaixaSolta& c) { return !c.p; }), mTruques.caixas.end());
    AtualizarOClique(te, comeca, acaba);
    // Quem joga escorrega junto.
    const Vector2 puxa = Escorregao(gira) * deltaTime;
    for (Player* a : Jogadores()) {
        const Vector2 corpo = TamanhoDoAluno(), onde = a->GetPosition() + puxa;
        a->SetPosition(Vector2(std::clamp(onde.x, campo.x + corpo.x, campo.x + campo.w - corpo.x),
                               std::clamp(onde.y, campo.y + corpo.y, campo.y + campo.h - corpo.y)));
    }
}

void Ferreira::AtualizarOClique(const float te, const float comeca, const float acaba) {
    using namespace TruquesDoMotor;
    std::optional<Vector2>& clique = mTruques.clique;
    const float em = mTruques.proximoClique;
    if (te < comeca || te >= acaba || !CabeOClique(em, acaba)) {
        clique.reset();
        return;
    }
    if (!clique && te >= em - kMiraOClique) {
        std::vector<Vector2> alunos;
        for (const Player* a : Jogadores()) alunos.push_back(a->GetPosition());
        clique = OndeClica(mSorteio, alunos, CampoPuro());
        TocarSom("toque.wav");
    }
    if (!clique) return;
    // A mira, que se fecha no ponto ate ele clicar.
    const float falta = std::clamp((em - te) / kMiraOClique, 0.0f, 1.0f);
    Circulo(*clique, 14.0f + 84.0f * falta, Aceso(te, 0.08f) ? kPerigo : kCiano, 28);
    Circulo(*clique, 12.0f, kPerigo, 14);
    if (te < em) return;
    const float centro = mSorteio.Real(0.0f, 360.0f), abertura = 360.0f - 360.0f / static_cast<float>(kTirosDoClique);
    auto anel = DispararEm(MotorDoJogo::kGatilhoDoFoton, *clique, kTirosDoClique, centro, abertura, kVelocidadeDoClique);
    AndarEmLeque(anel, centro, abertura, kVelocidadeDoClique);
    for (BossProjectile* p : anel) Cara(p, "Lixo");
    if (Battle* b = Batalha()) b->Faiscar(*clique, Hud::Faisca::Coleta);
    TocarSom("gamer_tecla.wav");
    mTruques.clicou = 0.25f;
    mTruques.proximoClique = em + kEntreCliques;
    clique.reset();
}

void Ferreira::AtualizarATela(const float deltaTime) {
    using namespace TruquesDoMotor;
    if (!mTela || !mScene || !mScene->GetGame()) return;
    EstadoDosTruques& t = mTruques;
    // Uma coisa de cada vez: ela so vai para as maos dele depois de voltar ao lugar.
    t.tombada = Rumo(t.tombada, t.querTombar && t.pega <= 0.0f, kLevaParaTombar, deltaTime);
    t.pega = Rumo(t.pega, t.querPegar && t.tombada <= 0.0f, t.querPegar ? kLevaParaPegar : kLevaParaDevolver, deltaTime);
    const bool fora = t.tombada > 0.0f || t.pega > 0.0f;
    for (Actor* a : {mCorpoDoMotor, mMouse, mDirecional}) Mostrar(a, mVestido && !fora);
    if (!fora) {
        mTela->Soltar();
        return;
    }
    const float largura = static_cast<float>(mScene->GetGame()->GetWindowWidth());
    const float altura = static_cast<float>(mScene->GetGame()->GetWindowHeight());
    DrawTelaInclinadaComponent::Quadro q;
    auto* rosto = DesenhoDe(mGigante);
    if (rosto) {
        const char* cara = mMotor.atacou > 0.0f ? "Atacando" : "Parado";
        if (rosto->GetAnimation() != cara) rosto->SetAnimation(cara);
        q.atras.push_back(rosto);
    }
    const float boia = 8.0f * Math::Sin(mRelogio * 1.7f);
    if (t.tombada > 0.0f) {
        const SDL_FRect c = Campo();
        const auto* fsm = GetComponent<FSMComponent>();
        const bool noAto = MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Desenho && fsm;
        q.pose = PoseTombada(t.tombada, CampoPuro(), noAto ? TomboEm(fsm->GetStateTime()) : kGrausDoTombo);
        q.area = c;
        q.neblina = t.tombada;
        q.horizonte = SDL_Color{150, 60, 130, 255};
        PorOsSolidos(q.solidos, fsm ? fsm->GetStateTime() : 0.0f);
        for (const Player* a : Jogadores()) q.aVista.push_back(a->GetPosition());
        // O que bate no chao sacode a camera.
        if (t.palco.tremor > 0.0f) {
            const float forca = 60.0f * t.palco.tremor;
            q.pose.leva = Vector2((Ruido(5, mRelogio) - 0.5f) * forca, (Ruido(6, mRelogio) - 0.5f) * forca);
        }
        // Do tamanho de sempre, no lugar de sempre, ate o horizonte.
        const float u = t.tombada * t.tombada * (3.0f - 2.0f * t.tombada);
        const Vector2 longe(c.x + c.w / 2.0f + (GetPosition().x - c.x - c.w / 2.0f) * 1.2f, c.y + kAlturaDoGigante + boia);
        mGigante->SetPosition(GetPosition() + (longe - GetPosition()) * u);
        mGigante->SetScale(1.0f + (kEscalaNoHorizonte - 1.0f) * u);
    } else {
        q.pose = PoseNasMaos(t.pega, t.gira, largura, altura);
        q.moldura = kMolduraNasMaos * t.pega;
        q.horizonte = SDL_Color{52, 24, 78, 255};
        mGigante->SetPosition(Vector2(largura / 2.0f, 176.0f + 60.0f * (1.0f - t.pega) + boia));
        mGigante->SetScale(kEscalaSegurando * (0.75f + 0.25f * t.pega));
        // Cada mao num lado da moldura; na volta inteira, elas ficam, e a tela passa por elas.
        const float vira = std::clamp(t.gira, -30.0f, 30.0f) * (t.gira > 40.0f ? std::max(0.0f, 1.0f - (t.gira - 40.0f) / 40.0f) : 1.0f);
        TelaInclinada::Pose daMao = q.pose;
        daMao.gira = vira;
        for (size_t k = 0; k < mMaosDoGigante.size(); ++k) {
            const float x = k == 0 ? -kMolduraNasMaos * 2.4f : largura + kMolduraNasMaos * 2.4f;
            Vector2 onde = TelaInclinada::NaTela(Vector2(x, altura * 0.60f), daMao).onde + Vector2(0.0f, 260.0f * (1.0f - t.pega) + boia);
            if (k == 1) {
                // A do mouse vai ate onde clica, com a ponta da seta no ponto, e volta para a beirada.
                const Vector2 ponta(16.0f * kEscalaDaMao, 16.0f * kEscalaDaMao);
                t.clicou = std::max(0.0f, t.clicou - deltaTime);
                if (t.clique) t.ondeClica = TelaInclinada::NaTela(*t.clique, q.pose).onde + ponta;
                t.mira = Rumo(t.mira, t.clique || t.clicou > 0.0f, 0.35f, deltaTime);
                const float u = t.mira * t.mira * (3.0f - 2.0f * t.mira);
                onde += (t.ondeClica - onde) * u;
                mMaosDoGigante[k]->SetScale(kEscalaDaMao * (t.clicou > 0.13f ? 0.86f : 1.0f));
            }
            mMaosDoGigante[k]->SetPosition(onde);
            if (auto* d = DesenhoDe(mMaosDoGigante[k])) q.naFrente.push_back(d);
        }
    }
    mTela->Mostrar(std::move(q));
}

// ---- while (jogando): a variavel do laco ----

bool Ferreira::AtualizarOJogando(const float te, const float deltaTime) {
    using namespace TruquesDoMotor;
    EstadoDosTruques& t = mTruques;
    const SDL_FRect c = Campo();
    const Vector2 meio(c.x + c.w / 2.0f, c.y + 372.0f);
    const float total = kVidaDoJogando * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    if (!t.jogando) {
        t.jogando = true;
        LimparOCampo();
        for (CopiaViva& k : t.copias) k.ate = te;
        DispensarOsProfessores();
        DissolverAFila();
        DissolverOPalco();
        mMotor.selecoes.clear();
        mMotor.selecoesPorVir.clear();
        mMotor.raios.clear();
        mMotor.blocos.clear();
        mMotor.travado = false;
        t.querTombar = t.querPegar = false;
        mProximoLeque = te + 0.8f;
        mProximoAnel = te + 1.3f;
        mClarao = 0.2f;
        mCorDoClarao = kCiano;
        TocarSom("destrancou.wav");
    }
    t.gira = 0.0f;
    // Ela inteira e alvo: circulos lado a lado, da largura dela.
    int levou = 0;
    for (float x = -kMeiaLarguraDoJogando; x <= kMeiaLarguraDoJogando; x += kMeiaAlturaDoJogando) {
        levou += PerguntasEm(meio + Vector2(x, 0.0f), kMeiaAlturaDoJogando);
    }
    const std::string antes = ValorDoJogando(t.levou / total);
    t.levou += static_cast<float>(levou);
    if (levou > 0) t.tremeu = 0.1f;
    t.tremeu = std::max(0.0f, t.tremeu - deltaTime);
    const std::string agora = ValorDoJogando(t.levou / total);
    if (agora != antes) {
        TocarSom("gamer_quebra1.wav");
        if (Battle* b = Batalha()) b->Faiscar(meio + Vector2(150.0f, 0.0f), Hud::Faisca::Derrubada);
        mGlitch = JogosDigitais::kGlitch * 0.6f;
    }
    const Vector2 treme = t.tremeu > 0.0f ? Vector2((Ruido(3, mRelogio) - 0.5f) * 14.0f, (Ruido(4, mRelogio) - 0.5f) * 10.0f) : Vector2::Zero;
    if (EtiquetaDeCodigo* e = Etiqueta(mEtiquetaDoJogando, 0, 680, 80, kOrdemDoContador + 2, 54)) {
        e->Pintar(t.tremeu > 0.0f ? SDL_Color{255, 255, 255, 255} : kCiano, SDL_Color{10, 6, 24, 235},
                  agora == "true" ? SDL_Color{150, 240, 255, 255} : SDL_Color{255, 170, 150, 255});
        Escrever(e, "bool jogando = " + agora + ";", meio + treme);
    }
    // Uma seta para ela, enquanto ninguem a acertou.
    if (t.levou <= 0.0f && Aceso(te, 0.18f)) {
        for (const float x : {-240.0f, 0.0f, 240.0f}) SetaGrande(meio + Vector2(x, 86.0f), Vector2(0.0f, -1.0f), 26.0f, kOuro);
    }
    // Ela nao se defende sozinha: um leque, um anel, um leque.
    if (te >= mProximoAnel) {
        mProximoAnel = te + 2.0f;
        AnelDeFotons(MotorDoJogo::kTirosDoAnel);
    }
    if (te >= mProximoLeque) {
        mProximoLeque = te + 1.0f;
        Leque(MotorDoJogo::kGatilhoDoLixo, MotorDoJogo::kTirosDoLeque, MotorDoJogo::kAberturaDoLeque, MotorDoJogo::kVelocidadeDoLeque, "Lixo");
        mMotor.atacou = 0.3f;
    }
    return t.levou >= total || te >= kMaisTardar;
}
