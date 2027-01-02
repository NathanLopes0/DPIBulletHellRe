//
// A INF 216, provas 1 e 2: a interface - a nota editada e a barra (StateOne), e a camera
// (StateTwo), com a pausa de verdade, por onde o aluno desfaz o que ele mexeu nela.
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Interface/Conforto.h"
#include "../../../Interface/Pausa.h"
#include "../../../Regras/Nota.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/FaixaDaNota.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../../Scenes/PainelDeMenu.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

// ---- Prova 1: a barra da nota ----

void Ferreira::AtualizarABarraDaNota(const float t, const float deltaTime) {
    using namespace HudHostil;
    const Degrau& g = mDegrauDoHud;
    const int etapa = JogosDigitais::Etapa(kDuracoes, t);
    const float te = JogosDigitais::NaEtapa(kDuracoes, t);
    TrocouDeEtapa(etapa);
    VarrerOAlto(t, 0.3f, 9.0f);

    if (etapa == kEtapaDaAbertura) {
        AtualizarAbertura(te);
        return;
    }
    AtualizarBarra(etapa, te);
    AtualizarOPrimeiroAcerto(etapa, deltaTime);
    // Os leques so comecam com a barra no campo, e depois do primeiro acerto dela: o susto do rodape e
    // o 100 que cai sao so dela.
    const bool arrancada = etapa == kEtapaDaBarraDeitada && te < kTremorDaBarra + kArrancadaDaBarra;
    if (mCemNaPlaca) mProximoLeque = te + 0.8f;
    if (!arrancada && !mCemNaPlaca && te >= mProximoLeque) {
        mProximoLeque = te + g.entreLeques;
        Leque(kGatilhoDoLeque, g.tirosDoLeque, 36.0f, g.velocidade, "Tiro");
    }
}

void Ferreira::TocarSom(const char* som) {
    if (mScene && mScene->GetGame() && mScene->GetGame()->GetAudio()) mScene->GetGame()->GetAudio()->PlaySound(som, false);
}

// ---- Prova 2: a camera ----

void Ferreira::AtualizarCamera(const float te, const float deltaTime) {
    using namespace HudHostil;
    const Camera momento = CameraEm(te);
    VarrerOAlto(te, 0.3f, 9.0f);
    if (!mCameraAvisada) {
        // O aviso tem som: ninguem pode ser pego de surpresa.
        mCameraAvisada = true;
        TocarSom("sinal.wav");
    }
    const OpcoesDaCamera novas = OpcoesDaCameraEm(te, mDificil);
    if (novas.inverter != mOpcoesDaCamera.inverter || novas.suavizacao != mOpcoesDaCamera.suavizacao ||
        novas.tremor != mOpcoesDaCamera.tremor) {
        // O menu dele fechou (ou a camera voltou): o que ele mexeu vale por cima do que o aluno tinha
        // desfeito na pausa; o que ele nao tocou fica como o aluno deixou.
        mGrausDaCamera = GrausDepoisDoMenu(mGrausDaCamera, GrausDe(mOpcoesDaCamera), GrausDe(novas));
        mOpcoesDaCamera = novas;
    }

    // O menu dele pausa o jogo. Fora dele, a camera enquadra o aluno e o prende, o manche a move (e o
    // mundo anda o contrario), e ela atira e poe as caixas. Nada se escreve nem se desenha para
    // explicar: o fundo quadriculado da batalha anda com a camera, e e ele que diz o que o manche faz.
    AtualizarOMenuDaCamera(te, deltaTime);
    EnquadrarOAluno(te);
    if (CameraAnda(momento)) {
        MoverOMundo(te, deltaTime);
    } else {
        mVelocidadeDaCamera = Vector2::Zero;
        if (momento == Camera::Volta) VoltarACamera(te);
    }
    if (Battle* b = Batalha()) b->DeslocarOFundo(mCamera);
    // O professor varre o alto da tela, levado pela camera - e parado, com o jogo pausado.
    if (momento != Camera::Menu && mAlvo) mAlvo = ProfessorNaTela(*mAlvo - mCamera, CampoPuro(), 48.0f, kFundoDoProfessor);
    if (momento != Camera::Menu) AtirarNaCamera(te, momento);
    if (mSuprema) DesenharAsTarjas(te);
}

void Ferreira::DesenharAsTarjas(const float te) {
    using namespace HudHostil;
    if (!mLinhasDoContador) return;
    // O corte do cinema: descem juntas no aviso, e saem quando a camera volta para casa.
    const float resta = JogosDigitais::DuracaoDa(kFaseDaCamera) - te;
    const float u = Math::Suave(std::clamp(std::min(te, resta) / kTarjaDesce, 0.0f, 1.0f));
    const float altura = kTarja * u;
    if (altura < 1.0f) return;
    const SDL_FRect c = Campo();
    const SDL_Color preto{4, 4, 8, 255}, fio{235, 240, 255, 70};
    mLinhasDoContador->Preencher(Vector2(c.x, c.y), Vector2(c.x + c.w, c.y + altura), preto);
    mLinhasDoContador->Preencher(Vector2(c.x, c.y + c.h - altura), Vector2(c.x + c.w, c.y + c.h), preto);
    mLinhasDoContador->Acrescentar(Vector2(c.x, c.y + altura), Vector2(c.x + c.w, c.y + altura), fio);
    mLinhasDoContador->Acrescentar(Vector2(c.x, c.y + c.h - altura - 1.0f), Vector2(c.x + c.w, c.y + c.h - altura - 1.0f), fio);
}

void Ferreira::PausarOCampo() {
    // O jogo pausa: cada tiro do campo para onde esta, e guarda a velocidade que tinha.
    mCongelados.clear();
    Battle* b = Batalha();
    // A estrela do Ponto Extra para junto com o resto do campo.
    if (b) b->CongelarPontosExtras(true);
    ProjectileManager* tiros = b ? b->GerenteDeProjeteis() : nullptr;
    if (!tiros) return;
    for (const auto& p : tiros->GetBossProjectiles()) {
        if (!p || p->GetState() != ActorState::Active) continue;
        mCongelados.push_back(Congelado{p.get(), VelocidadeDe(p.get())});
        Parar(p.get());
    }
}

void Ferreira::RetomarOCampo() {
    for (const Congelado& c : mCongelados) {
        if (Vivo(c.p)) Andar(c.p, c.v);
    }
    mCongelados.clear();
    if (Battle* b = Batalha()) b->CongelarPontosExtras(false);
}

void Ferreira::FecharOMenuDaCamera() {
    if (mPausaDoProfessor) mPausaDoProfessor->Mostrar(false);
    if (mOpcoesDoProfessor) mOpcoesDoProfessor->Mostrar(false);
    if (mMenuDaCamera >= 0) RetomarOCampo();
    mMenuDaCamera = -1;
    mCliquesOuvidos = 0;
    mClique = 0.0f;
}

void Ferreira::DesenharOPonteiro(const Vector2 ponta, const bool clicando) {
    if (!mLinhasDoMenu) return;
    // A seta do mouse: o contorno, cheio de branco, e o anel do clique.
    const SDL_Color branco{245, 245, 250, 255}, contorno{10, 12, 24, 255};
    const Vector2 p[7] = {ponta, ponta + Vector2(0.0f, 30.0f), ponta + Vector2(7.0f, 23.0f), ponta + Vector2(13.0f, 35.0f),
                          ponta + Vector2(18.0f, 33.0f), ponta + Vector2(12.0f, 21.0f), ponta + Vector2(21.0f, 21.0f)};
    for (int y = 2; y < 29; ++y) {
        const float fy = static_cast<float>(y);
        mLinhasDoMenu->Acrescentar(ponta + Vector2(1.0f, fy), ponta + Vector2(std::min(fy * 0.72f, 18.0f), fy), branco);
    }
    for (int k = 0; k < 7; ++k) mLinhasDoMenu->Acrescentar(p[k], p[(k + 1) % 7], contorno);
    if (clicando) {
        for (int k = 0; k < 24; ++k) {
            const float a0 = Math::TwoPi * static_cast<float>(k) / 24.0f, a1 = Math::TwoPi * static_cast<float>(k + 1) / 24.0f;
            for (float r = 16.0f; r <= 19.0f; r += 1.0f) {
                mLinhasDoMenu->Acrescentar(ponta + Vector2(Math::Cos(a0), Math::Sin(a0)) * r,
                                           ponta + Vector2(Math::Cos(a1), Math::Sin(a1)) * r, kOuro);
            }
        }
    }
}

void Ferreira::AtualizarOMenuDaCamera(const float te, const float deltaTime) {
    using namespace HudHostil;
    const int menu = MenuDaCameraEm(te);
    if (menu < 0) {
        if (mMenuDaCamera >= 0) {
            // Despausou: um respiro antes do primeiro tiro novo - o campo congelado ja volta andando.
            FecharOMenuDaCamera();
            mProximoAnel = std::max(mProximoAnel, te + 0.35f);
            mProximoLeque = std::max(mProximoLeque, te + 0.6f);
        }
        return;
    }
    Battle* b = Batalha();
    if (!mPausaDoProfessor && b && mScene) {
        // A pausa da batalha, a de verdade (PausaDaBatalha), com a linha dele no fim - e as opcoes da
        // camera, no mesmo painel. Por baixo da pausa de verdade, se o aluno a abrir junto.
        PainelDeMenu::Medidas medidas;
        medidas.ordem = kOrdemDoMenu;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaParaOpcoes(Pausa::kQuantas + 1);
        std::vector<std::string> pausa;
        for (const Pausa::Opcao o : Pausa::kOpcoes) pausa.emplace_back(Pausa::Texto(o));
        pausa.emplace_back(kOpcaoDoProfessor);
        const auto linhas = LinhasDasOpcoes(OpcoesDaCamera{});
        const std::vector<Painel::Acao> rodape{{std::vector<Painel::Acao::Peca>{}, "o professor está com o controle"}};
        mPausaDoProfessor = std::make_unique<PainelDeMenu>(*mScene, b->FonteDaNota(), "PAUSA", pausa, rodape, 0, medidas);
        mOpcoesDoProfessor = std::make_unique<PainelDeMenu>(*mScene, b->FonteDaNota(), "OPÇÕES DA CÂMERA",
                                                            std::vector<std::string>(linhas.begin(), linhas.end()), rodape, 0,
                                                            medidas);
    }
    if (mMenuDaCamera != menu) {
        // Abriu: o jogo pausa, e o ponteiro sai de onde ele esta.
        mMenuDaCamera = menu;
        mCliquesOuvidos = 0;
        PausarOCampo();
        mPonteiro = GetPosition() + Vector2(30.0f, 20.0f);
    }
    // Pausado: nada anda (os tiros, o professor), e as caixas nao envelhecem.
    for (const Congelado& c : mCongelados) {
        Parar(c.p);
        c.p->RenovarTempoDeVida();
    }
    mAlvo = GetPosition();
    for (CaixaDaCamera& cx : mCaixasDaCamera) cx.nasceu += deltaTime;
    for (ParedeDaCamera& parede : mParedesDaCamera) parede.nasceu += deltaTime;

    const QuadroDoMenu q = MenuDaCamera(menu, te - kMenusDaCamera[static_cast<size_t>(menu)], mDificil);
    PainelDeMenu* pausa = mPausaDoProfessor.get();
    PainelDeMenu* opcoes = mOpcoesDoProfessor.get();
    if (opcoes) {
        const auto linhas = LinhasDasOpcoes(q.mostradas);
        for (int k = 0; k < static_cast<int>(linhas.size()); ++k) opcoes->SetOpcao(k, linhas[static_cast<size_t>(k)]);
        opcoes->Mostrar(q.tela == TelaDoMenu::Opcoes);
    }
    if (pausa) pausa->Mostrar(q.tela == TelaDoMenu::Pausa);
    PainelDeMenu* aberto = q.tela == TelaDoMenu::Pausa ? pausa : (q.tela == TelaDoMenu::Opcoes ? opcoes : nullptr);
    if (q.cliques > mCliquesOuvidos) {
        mCliquesOuvidos = q.cliques;
        mClique = 0.16f;
        TocarSom("toque.wav");
    }
    mClique = std::max(0.0f, mClique - deltaTime);
    if (!aberto) return;
    aberto->Selecionar(q.foco);
    const Vector2 alvo = aberto->OndeDaOpcao(q.foco) + Vector2(PainelDeMenu::MeiaLarguraDaSelecao() - 34.0f, 4.0f);
    mPonteiro = mPonteiro + (alvo - mPonteiro) * std::clamp(deltaTime * 16.0f, 0.0f, 1.0f);
    DesenharOPonteiro(mPonteiro, mClique > 0.0f);
}

void Ferreira::EnquadrarOAluno(const float te) {
    using namespace HudHostil;
    const JogosDigitais::Campo cp = CampoPuro();
    const std::vector<Player*> alunos = Jogadores();
    if (alunos.empty()) return;
    if (mDeslizaDe.size() != alunos.size()) {
        mDeslizaDe.clear();
        for (const Player* a : alunos) mDeslizaDe.push_back(a ? a->GetPosition() : Vector2::Zero);
    }
    // No aviso o aluno ainda anda; de onde ele estiver, a camera vai busca-lo.
    const float desliza = kAvisoDaCamera - kDeslizaAteAAncora;
    if (te < desliza) {
        for (size_t i = 0; i < alunos.size(); ++i) {
            if (alunos[i]) mDeslizaDe[i] = alunos[i]->GetPosition();
        }
        return;
    }
    const float v = std::clamp((te - desliza) / kDeslizaAteAAncora, 0.0f, 1.0f);
    const float u = Math::Suave(v);
    // O aluno desliza ate a ancora e fica; o mundo desliza o mesmo (na dupla, a media dos dois): e a
    // camera que vai ate ele, e nao ele que anda.
    Vector2 total = Vector2::Zero;
    for (size_t i = 0; i < alunos.size(); ++i) {
        if (!alunos[i]) continue;
        const Vector2 ancora = AncoraDaCamera(cp, i, alunos.size());
        alunos[i]->SegurarNaCamera(mDeslizaDe[i] + (ancora - mDeslizaDe[i]) * u);
        total += ancora - mDeslizaDe[i];
    }
    // A camera nao sai do mundo, nem para enquadrar.
    total = CameraNoMundo(total * (-1.0f / static_cast<float>(alunos.size()))) * -1.0f;
    const Vector2 passo = total * u - mEnquadrado;
    if (passo.Length() < 1e-4f) return;
    mEnquadrado += passo;
    mCameraNoMundo -= passo;
    DeslocarOMundo(passo);
}

void Ferreira::MoverOMundo(const float te, const float deltaTime) {
    using namespace HudHostil;
    const std::vector<Player*> alunos = Jogadores();
    // A camera: o manche (na dupla, a media dos dois) a move, e o mundo anda o contrario na tela.
    if (!mCameraLigada) {
        mCameraLigada = true;
        TocarSom("toque.wav");
    }
    Vector2 intencao = Vector2::Zero;
    int presos = 0;
    for (const Player* a : alunos) {
        if (a && a->NaCamera()) {
            intencao += a->IntencaoDaCamera();
            ++presos;
        }
    }
    if (presos > 0) intencao = intencao * (1.0f / static_cast<float>(presos));
    // As opcoes do menu, nos graus que valem (o aluno desfaz parte pela pausa): os eixos invertidos,
    // a suavizacao (a camera escorrega) e o tremor - a tela treme, e o mundo inteiro treme com ela.
    mVelocidadeDaCamera = VelocidadeDaCamera(mVelocidadeDaCamera, intencao, mGrausDaCamera, deltaTime);
    // A camera nao sai do mundo: na borda ela para - e a inercia para junto -, e o fundo para com ela.
    const Vector2 querida = mCameraNoMundo - PassoDoMundo(mVelocidadeDaCamera, deltaTime);
    const Vector2 presa = CameraNoMundo(querida);
    if (presa.x != querida.x) mVelocidadeDaCamera.x = 0.0f;
    if (presa.y != querida.y) mVelocidadeDaCamera.y = 0.0f;
    Vector2 passo = mCameraNoMundo - presa;
    mCameraNoMundo = presa;
    if (mGrausDaCamera.tremor > 0) {
        if (mTremorDesde < 0.0f) mTremorDesde = te;
        const float amplitude = Conforto::Tremor(AmplitudeDoTremor(mGrausDaCamera.tremor, mDegrauDoHud.tremorDaCamera));
        const Vector2 agora = Tremor(te - mTremorDesde, amplitude);
        passo += mTremorAntes - agora;
        mTremorAntes = agora;
    }
    DeslocarOMundo(passo);
}

void Ferreira::VoltarACamera(const float te) {
    using namespace HudHostil;
    // O manche ja nao move nada: a camera volta sozinha para onde comecou, e o tremor se apaga.
    if (!mVoltaDe) mVoltaDe = mCameraNoMundo;
    const Vector2 casa = CameraNaVolta(*mVoltaDe, te - kDevolveACamera);
    const Vector2 passo = mCameraNoMundo - casa + mTremorAntes;
    mCameraNoMundo = casa;
    mTremorAntes = Vector2::Zero;
    DeslocarOMundo(passo);
}

void Ferreira::DeslocarOMundo(const Vector2 passo) {
    using namespace HudHostil;
    mCamera -= passo;
    if (passo.Length() < 1e-4f) return;
    if (Battle* b = Batalha()) {
        if (ProjectileManager* tiros = b->GerenteDeProjeteis()) {
            for (const auto& p : tiros->GetBossProjectiles()) {
                if (p && p->GetState() == ActorState::Active) p->SetPosition(p->GetPosition() + passo);
            }
            // Os tiros do aluno sao do mundo tambem.
            for (const auto& p : tiros->GetPlayerProjectiles()) {
                if (p && p->GetState() == ActorState::Active) p->SetPosition(p->GetPosition() + passo);
            }
        }
        // A estrela do Ponto Extra e do mundo tambem: sem andar com ele, o aluno preso na camera so
        // a pegava se ela nascesse em cima dele.
        b->MoverPontosExtras(passo);
    }
    // O professor anda com o mundo, sem sair da tela.
    SetPosition(ProfessorNaTela(GetPosition() + passo, CampoPuro(), 48.0f, kFundoDoProfessor));
}

void Ferreira::AtirarNaCamera(const float te, const HudHostil::Camera momento) {
    using namespace HudHostil;
    const Degrau& g = mDegrauDoHud;
    const SDL_FRect c = Campo();
    const std::vector<Player*> alunos = Jogadores();
    const bool pisca = Conforto::Pisca(mRelogio, 0.3f, 0.18f);
    // Os tiros: o anel do professor e o leque mirado; e as caixas paradas do mundo, que so a camera move.
    // Com o tremor, o anel sai no pisao dele: a tela da o tranco, e o anel vem junto.
    if (te >= kAvisoDaCamera + 0.3f) {
        if (mGrausDaCamera.tremor > 0 && mTremorDesde >= 0.0f) {
            const float s = te - mTremorDesde;
            if (Pisou(mUltimoTremor, s)) {
                Anel(kGatilhoDoAnelDaCamera, g.tirosDoAnelDaCamera, g.velocidadeDaCamera, "Tiro");
                mClarao = 0.06f;
                mCorDoClarao = SDL_Color{90, 230, 255, 255};
            }
            mUltimoTremor = s;
        } else if (te >= mProximoAnel) {
            mProximoAnel = te + g.entreAneisDaCamera;
            Anel(kGatilhoDoAnelDaCamera, g.tirosDoAnelDaCamera, g.velocidadeDaCamera, "Tiro");
        }
        if (te >= mProximoLeque) {
            mProximoLeque = te + g.entreLequesDaCamera;
            Leque(kGatilhoDoLeque, g.tirosDoLequeDaCamera, 30.0f, g.velocidade, "Tiro");
        }
        if (momento != Camera::Volta && te >= mProximaCaixa) {
            mProximaCaixa = te + g.entreCaixas;
            for (int tentativa = 0; tentativa < 14; ++tentativa) {
                const Vector2 onde(mSorteio.Real(c.x + 60.0f, c.x + c.w - 60.0f), mSorteio.Real(c.y + 140.0f, c.y + c.h - 60.0f));
                bool longe = true;
                for (const Player* a : alunos) longe = longe && (!a || (a->GetPosition() - onde).Length() >= kLongeDaCaixa);
                if (!longe) continue;
                if (BossProjectile* p = Peca(kGatilhoDaCaixa, onde, "Caixa")) {
                    p->DefinirEnfeite(true);
                    mCaixasDaCamera.push_back(CaixaDaCamera{p, te});
                }
                break;
            }
        }
    }
    for (CaixaDaCamera& cx : mCaixasDaCamera) {
        if (!Vivo(cx.p)) {
            cx.p = nullptr;
            continue;
        }
        const float idade = te - cx.nasceu;
        if (idade >= g.vidaDaCaixa) {
            Matar(cx.p);
            continue;
        }
        if (idade < kCaixaAcende) {
            // Ainda nao machuca: so o contorno, piscando.
            const Vector2 p = cx.p->GetPosition();
            if (pisca) Retangulo(p - Vector2(20.0f, 20.0f), p + Vector2(20.0f, 20.0f), kPerigo);
        } else {
            cx.p->DefinirEnfeite(false);
        }
    }
    mCaixasDaCamera.erase(std::remove_if(mCaixasDaCamera.begin(), mCaixasDaCamera.end(),
                                         [](const CaixaDaCamera& cx) { return !cx.p; }),
                          mCaixasDaCamera.end());

    // O cenario rola: a parede desce do alto, presa no mundo, com um vao. Nasce contorno e acende.
    const JogosDigitais::Campo cp = CampoPuro();
    const bool rola = momento == Camera::Livre || momento == Camera::Invertida || momento == Camera::Suave;
    const float ondeNasce = c.y + kAlturaDaParede;
    // Nunca colada na de antes: a pausa do professor e a camera que desce as juntariam (CabeOutraParede).
    bool cabe = true;
    for (const ParedeDaCamera& parede : mParedesDaCamera) {
        for (const BossProjectile* p : parede.caixas) {
            if (p) cabe = cabe && CabeOutraParede(p->GetPosition().y, ondeNasce, g.entreParedes, g.velocidadeDaParede);
        }
    }
    if (rola && cabe && te >= kAvisoDaCamera + g.primeiraParede && te >= mProximaParedeDaCamera) {
        mProximaParedeDaCamera = te + g.entreParedes;
        // O vao nasce onde a camera, presa no mundo, ainda o leva ate o aluno. Na dupla sao dois, um
        // para cada um - e a camera e uma so.
        const bool dupla = alunos.size() > 1;
        const float ancora = AncoraDaCamera(cp, 0, 1).x;
        float deX = ancora - kLimiteDaCameraX - mCameraNoMundo.x + 40.0f;
        float ateX = ancora + kLimiteDaCameraX - mCameraNoMundo.x - 40.0f;
        // E perto do vao da parede anterior: o que a camera anda entre as duas (no mundo; na tela de
        // agora, ele esta onde a camera o deixou).
        if (mVaoAnteriorDaCamera) PertoDoVaoAnterior(deX, ateX, *mVaoAnteriorDaCamera - mCameraNoMundo.x, g.entreParedes);
        const int primeira = ComecoDoVao(mSorteio, cp, g.vaoDaParede, dupla, deX, ateX);
        mVaoAnteriorDaCamera = MeioDoVao(cp, primeira, g.vaoDaParede, dupla) + mCameraNoMundo.x;
        ParedeDaCamera parede;
        parede.nasceu = te;
        for (const Vector2& onde : CaixasDaParede(cp, ondeNasce, primeira, g.vaoDaParede, dupla)) {
            if (BossProjectile* p = PecaAndando(kGatilhoDaCaixa, onde, "Caixa", Vector2(0.0f, g.velocidadeDaParede))) {
                p->DefinirEnfeite(true);
                parede.caixas.push_back(p);
            }
        }
        mParedesDaCamera.push_back(parede);
    }
    for (ParedeDaCamera& parede : mParedesDaCamera) {
        const bool acesa = te - parede.nasceu >= kParedeAcende;
        for (BossProjectile* p : parede.caixas) {
            if (!p) continue;
            p->DefinirEnfeite(!acesa);
            if (!acesa && pisca) {
                const Vector2 onde = p->GetPosition();
                Retangulo(onde - Vector2(20.0f, 20.0f), onde + Vector2(20.0f, 20.0f), kPerigo);
            }
        }
    }
}

void Ferreira::AtualizarAbertura(const float te) {
    using namespace HudHostil;
    FaixaDaNota* faixa = Faixa();
    const Vector2 placa = faixa ? faixa->LugarDoNumero() : Vector2(Campo().x + Campo().w / 2.0f, Campo().y + Campo().h);
    // Uma vez por luta: se a fase 1 voltar (o ciclo das fases), a nota ja foi reescrita e a barra ja
    // bateu.
    if (mPrimeiroAcertoDado) {
        if (faixa) {
            faixa->EsconderNumero(false);
            faixa->MostrarNoLugar(std::nullopt);
        }
        return;
    }
    if (mNotaAntesDaEdicao < 0.0f) mNotaAntesDaEdicao = Nota();
    const NumeroDaAbertura n = NumeroEm(te, placa, GetPosition(), mNotaAntesDaEdicao);

    if (n.momento == Momento::Devolvido) {
        if (!mNotaEditada) {
            // O 100 encaixa na placa: ela fica dourada, e o teste final acende - a prova final vem.
            // A conta nao muda: e so a placa (e a barra dela) que mostra 100, ate a barra bater.
            mNotaEditada = true;
            mCemNaPlaca = true;
            if (Battle* b = Batalha()) {
                b->DesbloquearAFinal();
                b->Faiscar(placa, Hud::Faisca::Coleta);
            }
            mClarao = 0.2f;
            mCorDoClarao = kOuro;
            SomDoDisparo();
        }
        if (faixa) {
            faixa->EsconderNumero(false);
            faixa->MostrarNoLugar(kNotaDaAbertura);
        }
        return;
    }
    if (faixa) faixa->EsconderNumero(n.momento != Momento::NaPlaca || Aceso(te, 0.08f));

    // O numero vai na camada de cima, como o contador do FPS: o jogo inteiro e dele.
    DrawLinhasComponent* doCampo = mLinhas;
    if (mLinhasDoContador) mLinhas = mLinhasDoContador;
    char texto[16];
    std::snprintf(texto, sizeof(texto), "%.2f", static_cast<double>(n.valor));
    const float altura = 22.0f * n.tamanho;
    // A largura de um caractere e a do ponto, como SeteSegmentos as escreve, para centrar o numero.
    float largura = 0.0f;
    for (const char* ch = texto; *ch; ++ch) largura += *ch == '.' ? altura / 4.0f : altura * 0.5f + std::max(2.0f, altura / 8.0f) * 1.6f;
    Vector2 canto = n.onde - Vector2(largura / 2.0f, altura / 2.0f);
    if (n.momento == Momento::NaPlaca) canto = canto + Vector2(3.0f * Math::Sin(mRelogio * 70.0f), 0.0f);
    const bool piscando = n.momento == Momento::Reescrevendo && Aceso(te, 0.09f);
    const SDL_Color cor = n.momento == Momento::Reescrevendo ? (piscando ? SDL_Color{255, 60, 230, 255} : SDL_Color{255, 240, 255, 255})
                                                             : SDL_Color{240, 244, 255, 255};
    if (n.momento != Momento::NaPlaca) {
        Preencher(canto - Vector2(10.0f, 8.0f), canto + Vector2(largura + 10.0f, altura + 8.0f), SDL_Color{8, 10, 20, 225});
        Retangulo(canto - Vector2(10.0f, 8.0f), canto + Vector2(largura + 10.0f, altura + 8.0f), kMagenta);
    }
    SeteSegmentos(texto, canto, altura, cor);
    if (n.momento == Momento::Reescrevendo) {
        // O cursor de quem edita, piscando depois do numero.
        if (Aceso(te, 0.25f)) Preencher(canto + Vector2(largura + 4.0f, 0.0f), canto + Vector2(largura + 8.0f, altura), kMagenta);
    }
    mLinhas = doCampo;
    // O fio: o professor puxa o numero da HUD ate ele, e o empurra de volta.
    if (n.momento == Momento::Indo || n.momento == Momento::Voltando || n.momento == Momento::NaPlaca) {
        Tracejada(GetPosition() + Vector2(0.0f, 40.0f), n.onde, kMagenta, 10.0f);
    }
}

void Ferreira::SegurarOCem() {
    using namespace HudHostil;
    Battle* b = Batalha();
    if (!b) return;
    if (FaixaDaNota* faixa = Faixa()) faixa->MostrarNoLugar(kNotaDaAbertura);
    // Cheia de ponta a ponta, a barra nao tem vao: o acerto dela e certo, e e capturado - em vez de
    // descer a nota, ele a define (DarOPrimeiroAcerto). Renovado a cada quadro, enquanto o 100 durar.
    b->CapturarAcertos(0.25f, [this](Player& aluno) { DarOPrimeiroAcerto(aluno); });
}

void Ferreira::DarOPrimeiroAcerto(Player& aluno) {
    using namespace HudHostil;
    Battle* b = Batalha();
    if (!b) return;
    if (!mCemNaPlaca) {
        // Dentro da folga: a barra ainda esvaziando pega o outro aluno da dupla, e nao conta.
        aluno.DefinirInvencivel(true);
        return;
    }
    // Nao e um acerto sofrido: a nota vai a 15 sem contar para os que custam a nota cheia.
    mCemNaPlaca = false;
    mPrimeiroAcertoDado = true;
    mFolgaDoPrimeiroAcerto = kFolgaDoPrimeiroAcerto;
    b->GolpearSemContar(aluno, kNotaDoPrimeiroAcerto);
    if (FaixaDaNota* faixa = Faixa()) faixa->MostrarNoLugar(std::nullopt);
    mClarao = 0.3f;
    mCorDoClarao = SDL_Color{255, 60, 50, 255};
    SomDoDisparo();
}

void Ferreira::AtualizarOPrimeiroAcerto(const int etapa, const float deltaTime) {
    using namespace HudHostil;
    Battle* b = Batalha();
    if (!b) return;
    if (mCemNaPlaca) {
        // Quem passou a varredura deitada invencivel (o do Ponto Extra, o que acabou de apanhar) nao
        // escapa: de pe, ela ja o pegou.
        if (etapa >= kEtapaDaBarraDePe) {
            for (Player* a : Jogadores()) DarOPrimeiroAcerto(*a);
            return;
        }
        SegurarOCem();
        return;
    }
    if (mFolgaDoPrimeiroAcerto <= 0.0f) return;
    mFolgaDoPrimeiroAcerto -= deltaTime;
    // Fora do callback da captura (que nao se troca enquanto roda): a folga da dupla.
    b->CapturarAcertos(std::max(0.0f, mFolgaDoPrimeiroAcerto), [](Player& a) { a.DefinirInvencivel(true); });
}

void Ferreira::DevolverABarra() {
    MatarTodos(mBarra);
    if (FaixaDaNota* faixa = Faixa(); faixa && faixa->Solta()) faixa->Devolver();
}

void Ferreira::AtualizarBarra(const int etapa, const float te) {
    using namespace HudHostil;
    FaixaDaNota* faixa = Faixa();
    if (!faixa) return;
    if (mCemNaPlaca) faixa->MostrarNoLugar(kNotaDaAbertura);
    const PoseDaBarra pose = Pose(etapa, te, CampoPuro(), faixa->CentroDoEncaixe(), faixa->ComprimentoNoEncaixe(), mDegrauDoHud);
    if (pose.noEncaixe && etapa == kEtapaDaBarraDePe) {
        // De volta ao rodape: a HUD tem a barra de novo.
        DevolverABarra();
        return;
    }
    faixa->Pousar(pose.centro, pose.comprimento, pose.angulo, pose.espelhada);
    const bool virou = pose.perigo && mPoseDaBarra.perigo && pose.espelhada != mPoseDaBarra.espelhada;
    mPoseDaBarra = pose;

    // O que machuca: um segmento sem cara embaixo de cada pedaco cheio do que a barra MOSTRA - a
    // nota que se ve, e nao a que ela ainda vai alcancar.
    const float mostrada = faixa->Mostrada();
    if (mSuprema && virou) CuspirDaBarra(pose, mostrada);
    const int n = std::max(1, static_cast<int>(pose.comprimento / kSegmento));
    if (static_cast<int>(mBarra.size()) != n) {
        MatarTodos(mBarra);
        mBarra.assign(static_cast<size_t>(n), nullptr);
    }
    mSegmentosDaBarra = n;
    for (int k = 0; k < n; ++k) {
        BossProjectile*& p = mBarra[static_cast<size_t>(k)];
        if (!pose.perigo || !Cheio(k, n, mostrada, pose.espelhada)) {
            Matar(p);
            continue;
        }
        const Vector2 onde = CentroDoSegmento(pose, k, n);
        if (!p) {
            p = Peca(kGatilhoDaBarra, onde, "Vazia");
            if (p) p->DefinirCenario(true);
        }
        if (p) {
            p->SetPosition(onde);
            Parar(p);
        }
    }

    // O puxao: o professor a arranca do rodape.
    if (etapa == kEtapaDaBarraDeitada && te >= kTremorDaBarra * 0.4f && te < kTremorDaBarra + kArrancadaDaBarra) {
        Tracejada(GetPosition() + Vector2(0.0f, 40.0f), pose.centro, kOuro, 9.0f);
        Circulo(pose.centro, 20.0f, kOuro, 14);
    }
    if (!pose.perigo) return;

    // O guia: a faixa por onde se passa, do tamanho do pedaco vazio, e a linha onde o cheio acaba.
    const int cheios = Cheios(mostrada, n);
    if (cheios >= n) return;
    const int primeiro = pose.espelhada ? 0 : cheios;
    const int ultimo = pose.espelhada ? n - cheios - 1 : n - 1;
    const Vector2 a = CentroDoSegmento(pose, primeiro, n) - pose.eixo * (kSegmento / 2.0f);
    const Vector2 b = CentroDoSegmento(pose, ultimo, n) + pose.eixo * (kSegmento / 2.0f);
    const Vector2 corte = pose.espelhada ? b : a;
    const SDL_FRect c = Campo();
    if (std::fabs(pose.eixo.x) > 0.5f) {
        Preencher(Vector2(a.x, c.y), Vector2(b.x, c.y + c.h), kSeguro);
        Tracejada(Vector2(corte.x, c.y), Vector2(corte.x, c.y + c.h), kGuia, 10.0f);
    } else {
        Preencher(Vector2(c.x, a.y), Vector2(c.x + c.w, b.y), kSeguro);
        Tracejada(Vector2(c.x, corte.y), Vector2(c.x + c.w, corte.y), kGuia, 10.0f);
    }
}

void Ferreira::CuspirDaBarra(const HudHostil::PoseDaBarra& pose, const float mostrada) {
    using namespace HudHostil;
    if (mCemNaPlaca) return;
    const int n = std::max(1, static_cast<int>(pose.comprimento / kSegmento));
    const int cheios = std::clamp(Cheios(mostrada, n), 1, n);
    const Vector2 ponta = CentroDoSegmento(pose, pose.espelhada ? n - cheios : cheios - 1, n);
    // Em cima de quem joga nao ha para onde ir: colada nele, ela so vira.
    constexpr float kPertoDemais = 190.0f;
    for (const Player* a : Jogadores()) {
        if ((a->GetPosition() - ponta).Length() < kPertoDemais) return;
    }
    const float centro = AnguloAteOAluno(ponta), v = mDegrauDoHud.velocidade;
    auto leque = DispararEm(kGatilhoDoLeque, ponta, kCuspe, centro, kAberturaDoCuspe, v);
    AndarEmLeque(leque, centro, kAberturaDoCuspe, v);
    for (BossProjectile* p : leque) Cara(p, "Tiro");
    if (Battle* b = Batalha()) b->Faiscar(ponta, Hud::Faisca::Acerto);
    SomDoDisparo();
}

void Ferreira::QuebrarABarra() {
    using namespace HudHostil;
    mBarraAcertada = false;
    mQuebrada = 0.0f;
    Battle* b = Batalha();
    FaixaDaNota* faixa = Faixa();
    const float mostrada = faixa ? faixa->Mostrada() : Nota();
    mCacos = Cacos(mPoseDaBarra, mSegmentosDaBarra, mostrada);
    mNotaAntesDaQuebra = Nota();
    // A barra sai de campo, e com ela o que o professor tinha atirado: agora so os cacos caem.
    MatarTodos(mBarra);
    for (BossProjectile*& p : mTiros) Matar(p);
    mTiros.clear();
    if (faixa) {
        mCorDosCacos = faixa->CorDoCheio();
        faixa->Quebrar();
    }
    if (b) {
        for (int k = 0; k < mSegmentosDaBarra; k += 2) {
            b->Faiscar(CentroDoSegmento(mPoseDaBarra, k, mSegmentosDaBarra), Hud::Faisca::Acerto);
        }
        // Os cacos nao machucam: o que sobrar no campo tambem nao, ate a luta acabar.
        b->CapturarAcertos(kQuebraDaBarra + 0.5f, [](Player&) {});
    }
    mClarao = 0.3f;
    mCorDoClarao = SDL_Color{255, 40, 60, 255};
    SomDoDisparo();
}

void Ferreira::AtualizarQuebra(const float deltaTime) {
    using namespace HudHostil;
    mQuebrada += deltaTime;
    const SDL_Color cheio = mCorDosCacos;
    const SDL_Color vazio{120, 120, 150, 255};
    for (const Caco& c : mCacos) {
        const Vector2 centro = OndeDoCaco(c, mQuebrada);
        if (!DentroDoCampo(centro, 40.0f)) continue;
        const float a = Math::ToRadians(c.giro * mQuebrada);
        const Vector2 u = Vector2(Math::Cos(a), Math::Sin(a)) * (c.lado / 2.0f);
        const Vector2 v(-u.y, u.x);
        const SDL_Color cor = c.cheio ? cheio : vazio;
        Linha(centro - u - v, centro + u - v, cor);
        Linha(centro + u - v, centro + u + v, cor);
        Linha(centro + u + v, centro - u + v, cor);
        Linha(centro - u + v, centro - u - v, cor);
        Linha(centro - u - v, centro + u + v, cor);
    }
    Battle* b = Batalha();
    if (!b || !b->EmCombate()) return;
    if (QuebraAcabou(mQuebrada)) {
        b->DestruirANota(kFraseDaNotaDestruida);
    } else {
        b->DefinirNota(NotaNaQuebra(mNotaAntesDaQuebra, mQuebrada));
    }
}

// ---- A pausa de verdade: o aluno desfaz, mas nao tudo ----

std::vector<ExtrasDaPausa::Linha> Ferreira::LinhasDaPausaDeVerdade() const {
    using namespace HudHostil;
    if (mFase != kFaseDaCamera || mQuebrada >= 0.0f) return {};
    // As opcoes da camera, depois que ele mexeu nelas: o mesmo caminho do menu dele.
    const GrausDaCamera dele = GrausDe(mOpcoesDaCamera);
    if (dele.inverter == 0 && dele.suavizacao == 0 && dele.tremor == 0) return {};
    ExtrasDaPausa::Linha l;
    l.texto = kOpcaoDoProfessor;
    l.abre = true;
    return {l};
}

std::vector<ExtrasDaPausa::Linha> Ferreira::OpcoesDaPausaDeVerdade() const {
    using namespace HudHostil;
    const GrausDaCamera dele = GrausDe(mOpcoesDaCamera);
    const auto linhas = LinhasDoAluno(mGrausDaCamera);
    std::vector<ExtrasDaPausa::Linha> v;
    for (int k = 0; k < kLinhaDeVoltar; ++k) {
        ExtrasDaPausa::Linha l;
        l.texto = linhas[static_cast<size_t>(k)];
        l.ajustavel = true;
        l.travada = Travada(mGrausDaCamera, dele, k);
        l.desce = AjustarACamera(mGrausDaCamera, dele, k, -1).mudou;
        l.sobe = AjustarACamera(mGrausDaCamera, dele, k, +1).mudou;
        v.push_back(l);
    }
    return v;
}

ExtrasDaPausa::Resposta Ferreira::AjustarNaPausaDeVerdade(const int sub, const int passo) {
    using namespace HudHostil;
    ExtrasDaPausa::Resposta r;
    if (mFase != kFaseDaCamera || mQuebrada >= 0.0f || sub < 0) return r;
    // Com o menu dele aberto, quem esta com o controle e ele.
    if (mMenuDaCamera >= 0) {
        r.travou = true;
        return r;
    }
    const AjusteDaCamera a = AjustarACamera(mGrausDaCamera, GrausDe(mOpcoesDaCamera), sub, passo);
    mGrausDaCamera = a.graus;
    r.mudou = a.mudou;
    r.travou = a.travou;
    return r;
}
