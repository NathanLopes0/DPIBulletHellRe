//
// O chefe da INF 310 - Programacao Concorrente e Distribuida.
//

#include "Vitor.h"

#include "../../../Attacks/AttackParameters/AttackParams.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"
#include "../../../Attacks/Coercao.h"
#include "../../../Attacks/Behaviors.h"
#include "../../../Components/RigidBodyComponent.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

    bool Vivo(const BossProjectile* p) { return p && p->GetState() == ActorState::Active; }

    void PorCara(BossProjectile* p, const std::string& cara) {
        if (auto* anim = p->GetComponent<DrawAnimatedComponent>(); anim && anim->GetAnimation() != cara) {
            anim->SetAnimation(cara);
        }
    }

    void Parar(BossProjectile* p) {
        if (auto* rb = p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
    }

    void Lancar(BossProjectile* p, const float graus, const float velocidade) {
        const float a = Math::ToRadians(graus);
        if (auto* rb = p->GetComponent<RigidBodyComponent>()) {
            rb->SetVelocity(Vector2(std::cos(a), std::sin(a)) * velocidade);
        }
    }

    // A fase 1: as cores das threads, as mesmas de Ferramentas/gerar_vitor.py (CORES_DAS_THREADS):
    // o nome da coluna e o chip da instrucao se casam.
    constexpr SDL_Color kCorDaThread[Semaforo::kMaisThreads] = {
        {240, 160, 60, 255}, {90, 200, 235, 255}, {235, 110, 190, 255},
        {160, 220, 90, 255}, {170, 140, 245, 255}};
    constexpr SDL_Color kFundoDoNome{24, 28, 40, 225};
    constexpr SDL_Color kDentro{255, 214, 72, 255};        // na secao critica
    constexpr SDL_Color kFundoDeDentro{70, 62, 24, 235};
    constexpr SDL_Color kPassou{120, 124, 136, 200};        // ja fez V(s): acabou
    constexpr SDL_Color kMolduraDaSecao{255, 214, 72, 200};
    constexpr SDL_Color kFundoDaSecao{70, 62, 24, 90};
    constexpr SDL_Color kMolduraDoCodigo{200, 176, 96, 230};
    constexpr SDL_Color kFundoDoCodigo{40, 36, 20, 225};
    constexpr SDL_Color kTintaDoCodigo{255, 240, 190, 255};

    SDL_Color ComAlfa(SDL_Color c, const Uint8 a) { c.a = a; return c; }

    // As correntes: o ferro nas cores de Ferramentas/gerar_vitor.py (COR_ELO e COR_ELO_ESCURO), a chapa
    // do canto onde ela esta presa, e a mira tracejada do aviso.
    constexpr SDL_Color kElo{186, 192, 208, 255};
    constexpr SDL_Color kEloEscuro{120, 128, 148, 255};
    constexpr SDL_Color kChapaDaCorrente{60, 66, 82, 235};
    constexpr SDL_Color kMiraDaCorrente{235, 96, 96, 220};
    constexpr float kMeiaChapa = 7.0f;

    // A fase 2: a thread fora do processador escurece - ela e os tiros dela -, a bloqueada fica
    // vermelha, e o buffer.
    constexpr float kApagada = 0.5f;
    constexpr float kTintaDaCopia = 0.4f;
    constexpr SDL_Color kBranco{255, 255, 255, 255};
    constexpr SDL_Color kBloqueada{235, 96, 96, 255};
    constexpr SDL_Color kFundoDaBloqueada{70, 24, 28, 235};
    constexpr SDL_Color kCaixaDoBuffer{150, 160, 190, 210};
    constexpr SDL_Color kMolduraDoBuffer{150, 160, 190, 230};
    constexpr SDL_Color kTintaDoBuffer{220, 228, 245, 255};

    /// O desenho na cor 'cor' (o tanto 'quanto' dela, de 0 a 1), e escurecido se 'apagado'.
    void Tingir(DrawAnimatedComponent* d, const SDL_Color cor, const float quanto, const bool apagado) {
        if (!d) return;
        const float luz = apagado ? kApagada : 1.0f;
        const auto canal = [quanto, luz](const Uint8 c) {
            const float tinta = 255.0f + (static_cast<float>(c) - 255.0f) * quanto;
            return static_cast<Uint8>(std::clamp(tinta * luz, 0.0f, 255.0f));
        };
        d->SetColor(canal(cor.r), canal(cor.g), canal(cor.b));
    }

    float Suave(const float u) {
        const float v = std::clamp(u, 0.0f, 1.0f);
        return v * v * (3.0f - 2.0f * v);
    }

    // A final: a mesa, os filosofos conforme o que fazem, e as esperas.
    constexpr SDL_Color kCorDaMesa{186, 130, 80, 230};
    constexpr SDL_Color kPensando{150, 170, 210, 255};
    constexpr SDL_Color kComendo{96, 222, 112, 255};
    constexpr SDL_Color kFundoDeQuemCome{20, 60, 36, 235};
    constexpr SDL_Color kEsperando{235, 96, 96, 255};
    constexpr SDL_Color kFundoDeQuemEspera{70, 24, 28, 235};
    constexpr SDL_Color kMorto{110, 110, 118, 220};
    constexpr SDL_Color kDeFora{120, 126, 140, 160};
    constexpr SDL_Color kLinhaDaEspera{235, 96, 96, 230};

    // A fase 3: o canal e os nomes dos dois processos.
    constexpr SDL_Color kCorDoCanal{120, 200, 230, 110};
    constexpr SDL_Color kMolduraDoProcesso{110, 230, 200, 230};
    constexpr SDL_Color kTintaDoProcesso{200, 255, 240, 255};

    /// O nome da coluna e o codigo da faixa: a mesma conta de largura do
    /// canto do Luizinho (9,5 px por letra mais a folga).
    int LarguraDoTexto(const std::string& texto) {
        return static_cast<int>(static_cast<float>(texto.size()) * 9.5f + 18.0f);
    }
    constexpr int kAlturaDoNome = 26;
}

Vitor::Vitor(Scene* scene) : Boss(scene) {
}

std::optional<Vector2> Vitor::AlvoDoMovimento() const {
    return mAlvo;
}

Variacao::Sorteio& Vitor::Acaso(const std::string& fase) {
    auto it = mAcasos.find(fase);
    if (it == mAcasos.end()) it = mAcasos.emplace(fase, SorteioDaFase(fase + "#acaso")).first;
    return it->second;
}

void Vitor::AoTerminarABatalha() {
    // A tela da nota fica limpa: os projeteis a batalha ja levou.
    if (mSecao) mSecao->Mostrar(false);
    if (mCodigoDaSecao) mCodigoDaSecao->Mostrar(false);
    for (const Thread& th : mThreads) if (th.nome) th.nome->Mostrar(false);
    for (const Fio& fio : mFios) if (fio.nome) fio.nome->Mostrar(false);
    if (mNomeDoBuffer) mNomeDoBuffer->Mostrar(false);
    for (EtiquetaDeCodigo* nome : mNomesDosFilosofos) if (nome) nome->Mostrar(false);
    for (EtiquetaDeCodigo* nome : mNomesDosProcessos) if (nome) nome->Mostrar(false);
    if (mLinhas) mLinhas->Limpar();
    if (mLinhasPorCima) mLinhasPorCima->Limpar();
}

std::vector<BossProjectile*> Vitor::DispararEm(const char* gatilho, const Vector2 onde, const int quantos,
                                  const std::optional<float> centro,
                                  const std::optional<float> abertura, const float rapidez) {
    // O disparo dirigido do Boss, com o fator de rapidez do Disparar no lugar da velocidade.
    return Boss::DispararEm(gatilho, onde, quantos, centro, abertura, std::nullopt, -1, rapidez);
}

void Vitor::AcompanharOAluno(const float deltaTime) {
    if (deltaTime <= 0.0f) return;
    const Vector2 agora = PosicaoDoAluno();
    if (mViuOAluno) {
        // A media que esquece: cada quadro pesa deltaTime / kMemoriaDoAndar.
        const Vector2 doQuadro = (agora - mUltimaDoAluno) * (1.0f / deltaTime);
        const float peso = std::min(1.0f, deltaTime / kMemoriaDoAndar);
        mVelocidadeDoAluno = mVelocidadeDoAluno + (doQuadro - mVelocidadeDoAluno) * peso;
    }
    mUltimaDoAluno = agora;
    mViuOAluno = true;
}

// As correntes: nas fases 1 e 2, dos quatro cantos.

bool Vitor::AlunoLivre(const int i) const {
    if (!Batalha() || i < 0) return false;
    const auto& alunos = Batalha()->Jogadores();
    if (i >= static_cast<int>(alunos.size())) return false;
    const Player* aluno = alunos[static_cast<size_t>(i)];
    return aluno && !aluno->EstaAcorrentado();
}

int Vitor::AlunoLivreMaisPerto(const Correntes::Ponto de) const {
    if (!Batalha()) return -1;
    const auto& alunos = Batalha()->Jogadores();
    int melhor = -1;
    float menor = std::numeric_limits<float>::max();
    for (size_t i = 0; i < alunos.size(); ++i) {
        if (!AlunoLivre(static_cast<int>(i))) continue;
        const float d = (alunos[i]->GetPosition() - Vector2(de.x, de.y)).LengthSq();
        if (d < menor) {
            menor = d;
            melhor = static_cast<int>(i);
        }
    }
    return melhor;
}

void Vitor::ComecarRajada(const float agora) {
    const Correntes::Rajada r = Correntes::SortearRajada(Acaso(kAcasoDasCorrentes), mDegrauDasCorrentes);
    if (!Correntes::CabeNaFase(r, agora, Fase::kDuracao)) {
        // Nao cabe: a fase acaba sem outra rajada.
        mProximaRajada = std::numeric_limits<float>::max();
        return;
    }
    const SDL_FRect f = Campo();
    const Correntes::Campo campo{f.x, f.y, f.w, f.h};
    for (int k = 0; k < Correntes::kCantos; ++k) {
        mCorrentes.push_back({Correntes::Nova(r, k, mDegrauDasCorrentes, campo), nullptr, false});
    }
    mRajadaSaindo = true;
}

void Vitor::AtualizarCorrentes(const float deltaTime) {
    if (EhClone()) return;
    const auto* fsm = GetComponent<FSMComponent>();
    if (!fsm) return;
    const std::string fase = fsm->GetStateName();
    const float agora = fsm->GetStateTime();
    const bool aqui = Correntes::FaseDasCorrentes(fase);
    const SDL_FRect f = Campo();
    const Correntes::Campo campo{f.x, f.y, f.w, f.h};
    const std::vector<Player*> alunos = Batalha() ? Batalha()->Jogadores() : std::vector<Player*>{};
    const auto existe = [&alunos](const int i) {
        return i >= 0 && i < static_cast<int>(alunos.size()) && alunos[static_cast<size_t>(i)];
    };
    const auto onde = [&alunos](const int i) {
        const Vector2 p = alunos[static_cast<size_t>(i)]->GetPosition();
        return Correntes::Ponto{p.x, p.y};
    };

    // A fase mudou: o degrau do modo, e quando sai a primeira rajada. Fora das fases delas, a rajada
    // que ainda nao saiu desiste - a que ja saiu termina o que comecou.
    if (fase != mFaseDasCorrentes) {
        mFaseDasCorrentes = fase;
        mDegrauDasCorrentes = Correntes::DegrauDo(NivelDeDificuldade());
        mProximaRajada = mDegrauDasCorrentes.primeira +
                         Acaso(kAcasoDasCorrentes).Real(0.0f, Correntes::kFolgaDaPrimeira);
        if (!aqui) {
            for (CorrenteEmCampo& e : mCorrentes) if (!Correntes::Saiu(e.c)) Correntes::Recolher(e.c);
        }
    }

    // A ponta que sumiu avancando: se alguem esta acorrentado ali perto, ela pegou (Colisoes acorrenta
    // quem ela acerta); se nao, a corrente quebrou e volta sem ela.
    bool pegou = false;
    for (CorrenteEmCampo& e : mCorrentes) {
        if (!e.ponta || Vivo(e.ponta)) continue;
        e.ponta = nullptr;
        // Sem a ponta, a que ainda avisava desiste.
        if (e.c.estado == Correntes::Estado::Avisando) Correntes::Recolher(e.c);
        if (e.c.estado != Correntes::Estado::Avancando) continue;
        int quem = -1;
        float menor = Correntes::kPegaAte;
        for (int i = 0; i < static_cast<int>(alunos.size()); ++i) {
            if (!existe(i) || !alunos[static_cast<size_t>(i)]->EstaAcorrentado()) continue;
            const Correntes::Ponto p = onde(i);
            const float d = std::hypot(p.x - e.c.ponta.x, p.y - e.c.ponta.y);
            if (d < menor) {
                menor = d;
                quem = i;
            }
        }
        if (quem >= 0) {
            Correntes::Prender(e.c, quem, Correntes::Tornozelo(onde(quem)));
            pegou = true;
        } else {
            Correntes::Recolher(e.c);
        }
    }
    // O aluno sozinho e preso nao leva o resto da rajada: as que ainda nao sairam desistem. Na dupla,
    // elas vao atras do outro (logo abaixo).
    if (pegou && AlunoLivreMaisPerto(Correntes::Ponto{}) < 0) {
        for (CorrenteEmCampo& e : mCorrentes) if (!Correntes::Saiu(e.c)) Correntes::Recolher(e.c);
    }

    for (CorrenteEmCampo& e : mCorrentes) {
        Correntes::Corrente& c = e.c;
        // Presa enquanto o aluno esta acorrentado; solto, ela volta para o canto.
        if (c.estado == Correntes::Estado::Presa) {
            if (existe(c.aluno) && alunos[static_cast<size_t>(c.aluno)]->EstaAcorrentado()) {
                Correntes::Puxar(c, Correntes::Tornozelo(onde(c.aluno)));
            } else {
                Correntes::Recolher(c);
            }
        }
        // A que ainda nao saiu mira o aluno livre mais perto do canto dela; ninguem livre, desiste.
        if (!Correntes::Saiu(c) && !AlunoLivre(c.aluno)) {
            c.aluno = AlunoLivreMaisPerto(c.de);
            if (c.aluno < 0) Correntes::Recolher(c);
        }
        Correntes::Avancar(c, deltaTime, existe(c.aluno) ? onde(c.aluno) : c.mira, mDegrauDasCorrentes, campo);

        // A ponta nasce quando a corrente aparece, e acompanha o desenho. So machuca avancando.
        if (!e.teveAPonta && c.estado == Correntes::Estado::Avisando) {
            e.teveAPonta = true;
            const auto criadas = DispararEm(Correntes::kGatilhoDaCorrente, Vector2(c.ponta.x, c.ponta.y), 1);
            if (!criadas.empty()) e.ponta = criadas.front();
        }
        if (!e.ponta) continue;
        if (!Correntes::Aparece(c)) {
            e.ponta->Kill();
            e.ponta = nullptr;
            continue;
        }
        e.ponta->SetPosition(Vector2(c.ponta.x, c.ponta.y));
        e.ponta->RenovarTempoDeVida();
        const bool machuca = Correntes::Machuca(c);
        e.ponta->DefinirEnfeite(!machuca);
        const Vector2 rumo(c.alvo.x - c.de.x, c.alvo.y - c.de.y);
        if (machuca && rumo.LengthSq() > 0.0f) {
            Andar(e.ponta, Vector2::Normalize(rumo) * mDegrauDasCorrentes.velocidade);
        } else {
            Parar(e.ponta);
        }
    }
    mCorrentes.erase(std::remove_if(mCorrentes.begin(), mCorrentes.end(),
                                    [](const CorrenteEmCampo& e) { return e.c.estado == Correntes::Estado::Acabou; }),
                     mCorrentes.end());

    // A rajada acabou de sair: a seguinte vem depois de um intervalo sorteado.
    const bool saindo = std::any_of(mCorrentes.begin(), mCorrentes.end(),
                                    [](const CorrenteEmCampo& e) { return !Correntes::Saiu(e.c); });
    if (mRajadaSaindo && !saindo) {
        mProximaRajada = agora + Correntes::EntreRajadas(Acaso(kAcasoDasCorrentes), mDegrauDasCorrentes);
    }
    mRajadaSaindo = saindo;
    if (aqui && !saindo && agora >= mProximaRajada && AlunoLivreMaisPerto(Correntes::Ponto{}) >= 0) {
        ComecarRajada(agora);
    }
}

void Vitor::DesenharCorrentes() {
    if (!mLinhas) return;
    const auto riscar = [this](const std::vector<Correntes::Traco>& tracos, const SDL_Color escuro,
                               const SDL_Color claro) {
        for (const Correntes::Traco& t : tracos) {
            mLinhas->Acrescentar(Vector2(t.de.x, t.de.y), Vector2(t.ate.x, t.ate.y), t.claro ? claro : escuro);
        }
    };
    for (const CorrenteEmCampo& e : mCorrentes) {
        const Correntes::Corrente& c = e.c;
        if (!Correntes::Aparece(c)) continue;
        // A chapa do canto, onde a corrente esta presa.
        mLinhas->Preencher(Vector2(c.de.x - kMeiaChapa, c.de.y - kMeiaChapa),
                           Vector2(c.de.x + kMeiaChapa, c.de.y + kMeiaChapa), kChapaDaCorrente);
        if (c.estado == Correntes::Estado::Avisando && Correntes::MiraAcesa(c.t, mDegrauDasCorrentes.aviso)) {
            riscar(Correntes::Tracejado(c.ponta, c.mira), kMiraDaCorrente, kMiraDaCorrente);
        }
        riscar(Correntes::Tracos(c.de, c.ponta), kEloEscuro, kElo);
        if (c.estado == Correntes::Estado::Presa && mLinhasPorCima) {
            for (const Correntes::Traco& t : Correntes::Algema(c.ponta)) {
                mLinhasPorCima->Acrescentar(Vector2(t.de.x, t.de.y), Vector2(t.ate.x, t.ate.y),
                                            t.claro ? kElo : kEloEscuro);
            }
        }
    }
}

// A fase 1: os semaforos.

void Vitor::MontarSemaforos() {
    mNosSemaforos = true;
    mRodadaDoSemaforo = -1;
    mAlunoPreso = false;
    const SDL_FRect campo = Campo();

    // O que esta luta sorteia para a fase, e o degrau do modo.
    Variacao::Sorteio sorteio = SorteioDaFase(Semaforo::kFaseDosSemaforos);
    mPlanoDosSemaforos = Semaforo::Sortear(sorteio);
    mDegrauDosSemaforos = Semaforo::DegrauDo(NivelDeDificuldade());

    // A secao critica: a faixa de borda a borda, com o codigo dela no canto.
    auto secao = std::make_unique<PainelDeCodigo>(mScene, static_cast<int>(campo.w - 40.0f),
                                                  static_cast<int>(Semaforo::kAlturaDaSecao), kOrdemDaSecao);
    secao->SetPosition(Vector2(campo.x + campo.w / 2.0f,
                               campo.y + Semaforo::kTopoDaSecao + Semaforo::kAlturaDaSecao / 2.0f));
    secao->Pintar(kMolduraDaSecao, kFundoDaSecao);
    mSecao = secao.get();
    mScene->AddActor(std::move(secao));

    // O canto cabe o codigo mais comprido das quatro rodadas.
    int largura = 0;
    for (int k = 0; k < Semaforo::kRodadas; ++k) {
        largura = std::max(largura, LarguraDoTexto(Semaforo::CodigoDaSecao(Semaforo::RodadaDaVez(k).tipo)));
    }
    auto codigo = std::make_unique<EtiquetaDeCodigo>(mScene, Semaforo::CodigoDaSecao(Semaforo::Tipo::Mutex),
                                                     largura, kAlturaDoNome, kOrdemDosNomes);
    codigo->SetPosition(Vector2(campo.x + 30.0f + static_cast<float>(largura) / 2.0f,
                                campo.y + Semaforo::kTopoDaSecao + Semaforo::kAlturaDaSecao / 2.0f));
    codigo->Pintar(kMolduraDoCodigo, kFundoDoCodigo, kTintaDoCodigo);
    mCodigoDaSecao = codigo.get();
    mScene->AddActor(std::move(codigo));

    mAlvo = Vector2(campo.x + campo.w / 2.0f + kAoLadoDaColuna, campo.y + kAlturaDoProfessor);
}

void Vitor::SoltarAsPilhas(const bool matando) {
    for (Thread& th : mThreads) {
        for (BossProjectile* p : th.paradas) {
            if (!Vivo(p)) continue;
            if (matando) p->Kill();
            else Lancar(p, 90.0f, Semaforo::kVelocidadeDaRajada * mDegrauDosSemaforos.rapidez);
        }
        th.paradas.clear();
    }
}

void Vitor::DesmontarSemaforos() {
    // A faixa some, e com ela a porta: o que estava parado nela some junto.
    SoltarAsPilhas(true);
    for (Thread& th : mThreads) {
        if (th.nome) th.nome->SetState(ActorState::Destroy);
        th.nome = nullptr;
    }
    mThreads.clear();
    mPassando.clear();
    if (mSecao) mSecao->SetState(ActorState::Destroy);
    if (mCodigoDaSecao) mCodigoDaSecao->SetState(ActorState::Destroy);
    mSecao = nullptr;
    mCodigoDaSecao = nullptr;
    RestaurarAnuncio(Semaforo::kFaseDosSemaforos);
    mNosSemaforos = false;
    mRodadaDoSemaforo = -1;
    mAlvo.reset();
}

void Vitor::ComecarRodadaDoSemaforo(const int k) {
    // O que sobrou da rodada anterior passa pela porta.
    SoltarAsPilhas(false);
    for (Thread& th : mThreads) {
        for (const Instrucao& in : th.descendo) mPassando.push_back(in);
        if (th.nome) th.nome->SetState(ActorState::Destroy);
    }
    mThreads.clear();

    mRodadaDoSemaforo = k;
    mInicioDaRodada = Semaforo::kPrimeiro + static_cast<float>(k) * Semaforo::kPorRodada;

    const SDL_FRect campo = Campo();
    const Vector2 aluno = PosicaoDoAluno();
    mColunas = Semaforo::Colunas(aluno.x - campo.x, campo.w, mPlanoDosSemaforos.entreThreads);
    for (float& x : mColunas) x += campo.x;
    const int n = static_cast<int>(mColunas.size());
    // O escalonador desta rodada: a ordem na porta, quanto cada uma fica na secao, e o passo de cada
    // thread - nenhuma rodada e igual a outra.
    Variacao::Sorteio& acaso = Acaso(Semaforo::kFaseDosSemaforos);
    mEscalonador = Semaforo::Comecar(mPlanoDosSemaforos.rodadas[static_cast<size_t>(k)], n,
                                     Semaforo::MaisPerto(mColunas, aluno.x), acaso.Bruto(),
                                     Semaforo::kDesvioDaSecao);
    const auto ritmos = Semaforo::SortearRitmos(acaso, n, mDegrauDosSemaforos.entreInstrucoes);

    mThreads.resize(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        Thread& th = mThreads[static_cast<size_t>(i)];
        th.ritmo = ritmos[static_cast<size_t>(i)];
        th.proximaEm = th.ritmo.comeca;
        const std::string nome = Semaforo::Nome(i);
        auto etiqueta = std::make_unique<EtiquetaDeCodigo>(mScene, nome, LarguraDoTexto(nome), kAlturaDoNome, kOrdemDosNomes);
        etiqueta->SetPosition(Vector2(mColunas[static_cast<size_t>(i)], campo.y + Semaforo::kAlturaDosNomes));
        th.nome = etiqueta.get();
        mScene->AddActor(std::move(etiqueta));
    }
    if (mCodigoDaSecao) mCodigoDaSecao->Escrever(Semaforo::CodigoDaSecao(mEscalonador.rodada.tipo));
}

void Vitor::Mandar(const int thread) {
    const SDL_FRect campo = Campo();
    const auto criadas = DispararEm(Semaforo::kGatilhoDaInstrucao,
                                    Vector2(mColunas[static_cast<size_t>(thread)], campo.y + Semaforo::kNasce), 1,
                                    std::nullopt, std::nullopt, mDegrauDosSemaforos.rapidez);
    for (BossProjectile* p : criadas) {
        PorCara(p, Semaforo::Nome(thread));
        mThreads[static_cast<size_t>(thread)].descendo.push_back({p, false});
    }
}

void Vitor::Acordar(const int thread) {
    // V(s) de quem saiu, p(s) desta: a pilha inteira desce de uma vez.
    Thread& th = mThreads[static_cast<size_t>(thread)];
    const bool giro = mEscalonador.rodada.tipo == Semaforo::Tipo::EsperaOcupada;
    const Player* aluno = Aluno();
    const bool preso = aluno && aluno->EstaAcorrentado();
    const auto* fsm = GetComponent<FSMComponent>();
    const float t = fsm ? fsm->GetStateTime() : 0.0f;

    for (size_t j = 0; j < th.paradas.size(); ++j) {
        BossProjectile* p = th.paradas[j];
        if (!Vivo(p)) continue;
        if (giro) {
            const Semaforo::Ponto d = Semaforo::NoGiro(static_cast<int>(j), Semaforo::kMaiorPilha, t);
            Lancar(p, Math::ToDegrees(Math::Atan2(d.y, d.x)), Semaforo::kVelocidadeDoAnel * mDegrauDosSemaforos.rapidez);
        } else {
            Lancar(p, Semaforo::AnguloNaRajada(static_cast<int>(j), mDegrauDosSemaforos.aberturaDaRajada),
                   Semaforo::kVelocidadeDaRajada * mDegrauDosSemaforos.rapidez);
        }
        // Preso, o aluno deixa de estar seguro ao lado da coluna.
        if (preso) p->insertMotion<TrackingBehavior>(kAtrasoDaPerseguicao, kForcaDaPerseguicao, kDuracaoDaPerseguicao);
    }
    th.paradas.clear();
}

void Vitor::MoverInstrucoes(const float t) {
    const SDL_FRect campo = Campo();
    const Semaforo::Tipo tipo = mEscalonador.rodada.tipo;
    const bool giro = tipo == Semaforo::Tipo::EsperaOcupada;
    const bool corrida = tipo == Semaforo::Tipo::Corrida;

    for (int i = 0; i < static_cast<int>(mThreads.size()); ++i) {
        Thread& th = mThreads[static_cast<size_t>(i)];
        const bool livre = corrida || Semaforo::Dentro(mEscalonador, i) || Semaforo::Passou(mEscalonador, i);
        if (livre) {
            for (const Instrucao& in : th.descendo) mPassando.push_back(in);
            th.descendo.clear();
            continue;
        }

        // Bloqueada: quem chega a porta para.
        const float x = mColunas[static_cast<size_t>(i)];
        for (auto it = th.descendo.begin(); it != th.descendo.end();) {
            BossProjectile* p = it->p;
            const float limite = campo.y + (giro ? Semaforo::kCentroDoGiro - Semaforo::kRaioDoGiro
                                                 : Semaforo::AlturaNaPilha(static_cast<int>(th.paradas.size())));
            if (p->GetPosition().y < limite) { ++it; continue; }
            Parar(p);
            if (!giro) p->SetPosition(Vector2(x, limite));
            th.paradas.push_back(p);
            it = th.descendo.erase(it);
        }
        if (giro) {
            for (size_t j = 0; j < th.paradas.size(); ++j) {
                const Semaforo::Ponto d = Semaforo::NoGiro(static_cast<int>(j), Semaforo::kMaiorPilha, t);
                th.paradas[j]->SetPosition(Vector2(x + d.x, campo.y + Semaforo::kCentroDoGiro + d.y));
                Parar(th.paradas[j]);
            }
        }
    }

    // Quem ja passou do meio da faixa sai da lista.
    const float meio = campo.y + Semaforo::kTopoDaSecao + Semaforo::kAlturaDaSecao / 2.0f;
    for (Instrucao& in : mPassando) {
        if (in.desviou || in.p->GetPosition().y < meio) continue;
        in.desviou = true;
        if (corrida) {
            Lancar(in.p, 90.0f + Semaforo::DesvioNaCorrida(Acaso(Semaforo::kFaseDosSemaforos).Bruto()),
                   Semaforo::kVelocidadeDaInstrucao * mDegrauDosSemaforos.rapidez);
        }
    }
    mPassando.erase(std::remove_if(mPassando.begin(), mPassando.end(),
                                   [](const Instrucao& in) { return in.desviou; }),
                    mPassando.end());
}

void Vitor::PintarThreads() {
    for (int i = 0; i < static_cast<int>(mThreads.size()); ++i) {
        EtiquetaDeCodigo* nome = mThreads[static_cast<size_t>(i)].nome;
        if (!nome) continue;
        const SDL_Color cor = kCorDaThread[i % Semaforo::kMaisThreads];
        if (Semaforo::Dentro(mEscalonador, i)) nome->Pintar(kDentro, kFundoDeDentro, kDentro);
        else if (Semaforo::Passou(mEscalonador, i)) nome->Pintar(kPassou, kFundoDoNome, kPassou);
        else nome->Pintar(cor, kFundoDoNome, cor);
    }
}

void Vitor::DesenharSemaforos() {
    if (!mLinhas) return;
    const SDL_FRect campo = Campo();
    const float de = campo.y + Semaforo::kAlturaDosNomes + static_cast<float>(kAlturaDoNome) / 2.0f;
    const float ate = campo.y + Semaforo::kTopoDaSecao;
    for (int i = 0; i < static_cast<int>(mThreads.size()); ++i) {
        const float x = mColunas[static_cast<size_t>(i)];
        SDL_Color cor = ComAlfa(kCorDaThread[i % Semaforo::kMaisThreads], 110);
        if (Semaforo::Dentro(mEscalonador, i)) cor = kDentro;
        else if (Semaforo::Passou(mEscalonador, i)) cor = ComAlfa(kPassou, 90);
        mLinhas->Acrescentar(Vector2(x, de), Vector2(x, ate), cor);
    }
}

void Vitor::AtualizarSemaforos() {
    for (Thread& th : mThreads) {
        th.descendo.erase(std::remove_if(th.descendo.begin(), th.descendo.end(),
                                         [](const Instrucao& in) { return !Vivo(in.p); }), th.descendo.end());
        th.paradas.erase(std::remove_if(th.paradas.begin(), th.paradas.end(),
                                        [](const BossProjectile* p) { return !Vivo(p); }), th.paradas.end());
    }
    mPassando.erase(std::remove_if(mPassando.begin(), mPassando.end(),
                                   [](const Instrucao& in) { return !Vivo(in.p); }), mPassando.end());

    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Semaforo::kFaseDosSemaforos && !EhClone();
    if (!aqui) {
        if (mNosSemaforos) DesmontarSemaforos();
        return;
    }
    if (!mNosSemaforos) MontarSemaforos();

    const float t = fsm->GetStateTime();
    if (t < Semaforo::kPrimeiro) return;
    const int k = std::min(Semaforo::kRodadas - 1,
                           static_cast<int>((t - Semaforo::kPrimeiro) / Semaforo::kPorRodada));
    if (k != mRodadaDoSemaforo) ComecarRodadaDoSemaforo(k);
    const float u = t - mInicioDaRodada;

    // A corrente: o aluno preso esta bloqueado em P(s), e a coluna em cima dele fura a fila.
    const Player* aluno = Aluno();
    const bool preso = aluno && aluno->EstaAcorrentado();
    if (preso && !mAlunoPreso) {
        const int dele = Semaforo::MaisPerto(mColunas, aluno->GetPosition().x);
        if (dele >= 0) Semaforo::Furar(mEscalonador, dele);
    }
    mAlunoPreso = preso;

    for (const Semaforo::Evento& ev : Semaforo::Avancar(mEscalonador, u)) {
        if (ev.entra) Acordar(ev.thread);
    }

    // As threads mandam instrucoes.
    const bool corrida = mEscalonador.rodada.tipo == Semaforo::Tipo::Corrida;
    for (int i = 0; i < static_cast<int>(mThreads.size()); ++i) {
        Thread& th = mThreads[static_cast<size_t>(i)];
        if (th.mandadas >= mDegrauDosSemaforos.instrucoesPorThread || u < th.proximaEm) continue;
        const bool livre = corrida || Semaforo::Dentro(mEscalonador, i) || Semaforo::Passou(mEscalonador, i);
        const int presas = static_cast<int>(th.descendo.size() + th.paradas.size());
        if (!livre && presas >= Semaforo::kMaiorPilha) continue;
        Mandar(i);
        ++th.mandadas;
        th.proximaEm = u + th.ritmo.entre;
    }

    MoverInstrucoes(t);

    // O professor fica ao lado da coluna que ele vai acordar.
    const SDL_FRect campo = Campo();
    int perto = Semaforo::Proxima(mEscalonador);
    if (perto < 0 && !corrida && !mEscalonador.dentro.empty()) perto = mEscalonador.dentro.back();
    if (perto < 0 && !mColunas.empty()) perto = static_cast<int>(mColunas.size()) / 2;
    if (perto >= 0) {
        const float c = mColunas[static_cast<size_t>(perto)];
        const float lado = mPlanoDosSemaforos.entreThreads / 2.0f;
        const float x = c + (c < campo.x + campo.w / 2.0f ? lado : -lado);
        mAlvo = Vector2(x, campo.y + kAlturaDoProfessor);
    }

    PintarThreads();
    DesenharSemaforos();
    TrocarAnuncio(Semaforo::kFaseDosSemaforos, Semaforo::Placar(mEscalonador, preso));
}

// A fase 2: as threads.

Vector2 Vitor::VagaDaThread(const int i) const {
    const SDL_FRect campo = Campo();
    const int v = mPlanoDasThreads.vaga[static_cast<size_t>(std::clamp(i, 0, Threads::kThreads - 1))];
    return Vector2(campo.x + campo.w * Threads::XDaVaga(v), campo.y + kAlturaDasThreads);
}

Vector2 Vitor::LugarDaThread(const int i) const {
    const int j = std::clamp(i, 0, Threads::kThreads - 1);
    return VagaDaThread(j) + Vector2(Threads::Balanco(mFios[static_cast<size_t>(j)].rotina.cpu), 0.0f);
}

Vector2 Vitor::PosicaoDaThread(const int i) const {
    if (i == 0) return GetPosition();
    const BossProjectile* copia = mFios[static_cast<size_t>(i)].copia;
    return Vivo(copia) ? copia->GetPosition() : VagaDaThread(i);
}

Vector2 Vitor::CaixaDoBuffer(const int k) const {
    const SDL_FRect campo = Campo();
    const float largura = static_cast<float>(mBuffer.capacidade - 1) * kEntreCaixas;
    const int caixa = std::clamp(k, 0, std::max(0, mBuffer.capacidade - 1));
    return Vector2(campo.x + campo.w / 2.0f - largura / 2.0f + static_cast<float>(caixa) * kEntreCaixas,
                   campo.y + kAlturaDoBuffer);
}

Threads::Geometria Vitor::GeometriaDaThread(const int i) const {
    const SDL_FRect campo = Campo();
    const Vector2 de = PosicaoDaThread(i);
    return Threads::Geometria{de.x, de.y, campo.y + campo.h * kAlturaDaBarreira, campo.x + kMargemDaBarreira,
                              campo.x + campo.w - kMargemDaBarreira};
}

bool Vitor::AlgumAlunoPreso() const {
    if (!Batalha()) return false;
    const auto& alunos = Batalha()->Jogadores();
    return std::any_of(alunos.begin(), alunos.end(), [](const Player* a) { return a && a->EstaAcorrentado(); });
}

void Vitor::PerseguirSePreso(BossProjectile* p) const {
    if (Vivo(p) && AlgumAlunoPreso()) {
        p->insertMotion<TrackingBehavior>(kAtrasoDaPerseguicao, kForcaDaPerseguicao, kDuracaoDaPerseguicao);
    }
}

void Vitor::AtirarNoAluno(const int i, BossProjectile* p, const float velocidade) {
    if (!Vivo(p) || i < 0 || i >= Threads::kThreads) return;
    p->DefinirEnfeite(false);
    Cara(p, Threads::Nome(i));
    const Vector2 rumo = PosicaoDoAluno() - p->GetPosition();
    Andar(p, rumo.LengthSq() > 0.0f ? Vector2::Normalize(rumo) * velocidade : Vector2(0.0f, velocidade));
    PerseguirSePreso(p);
    mFios[static_cast<size_t>(i)].tiros.push_back({p, Vector2::Zero, -1, false, -1});
}

void Vitor::MontarThreads() {
    mNasThreads = true;
    mJuntouAsThreads = false;

    // O que esta luta sorteia: o programa e a vaga de cada thread, os trechos do escalonador, o buffer.
    Variacao::Sorteio& acaso = Acaso(Threads::kFaseDasThreads);
    mDegrauDasThreads = Threads::DegrauDo(NivelDeDificuldade());
    mPlanoDasThreads = Threads::Sortear(acaso, mDegrauDasThreads);
    mEscalonadorDasThreads = Threads::Comecar(acaso);
    mBuffer = Threads::Buffer{0, mPlanoDasThreads.capacidade};
    mItens.clear();

    // O nome de cada uma cabe o mais comprido que ele pode ter.
    int largura = 0;
    for (const Threads::Programa p : {Threads::Programa::Produtor, Threads::Programa::Consumidor,
                                      Threads::Programa::ForkJoin, Threads::Programa::Barreira}) {
        largura = std::max(largura, LarguraDoTexto(Threads::Rotulo(Threads::kThreads - 1, p, Threads::Estado::Bloqueada)));
    }
    largura = std::max(largura, LarguraDoTexto(Threads::Rotulo(Threads::kThreads - 1, Threads::Programa::Barreira,
                                                               Threads::Estado::Rodando) + " 8/8"));

    for (int i = 0; i < Threads::kThreads; ++i) {
        Fio& fio = mFios[static_cast<size_t>(i)];
        fio = Fio{};
        fio.rotina = Threads::NovaRotina(mPlanoDasThreads.programa[static_cast<size_t>(i)], mDegrauDasThreads);
        auto etiqueta = std::make_unique<EtiquetaDeCodigo>(
            mScene, Threads::Rotulo(i, fio.rotina.programa, Threads::Estado::Pronta), largura, kAlturaDoNome,
            kOrdemDosNomes);
        etiqueta->SetPosition(GetPosition() + Vector2(0.0f, kAbaixoDaThread));
        fio.nome = etiqueta.get();
        mScene->AddActor(std::move(etiqueta));
        // T1 e o proprio professor; as outras saem dele.
        if (i == 0) continue;
        const auto criadas = DispararEm(Threads::kGatilhoDaCopia, GetPosition(), 1);
        if (criadas.empty()) continue;
        fio.copia = criadas.front();
        fio.copia->DefinirEnfeite(true);
        Cara(fio.copia, Threads::kCaraDaCopia);
        Parar(fio.copia);
    }

    // O buffer: o nome dele a esquerda das caixas.
    const std::string cheio = Threads::TextoDoBuffer(Threads::Buffer{mBuffer.capacidade, mBuffer.capacidade});
    const int larguraDoBuffer = LarguraDoTexto(cheio);
    auto buffer = std::make_unique<EtiquetaDeCodigo>(mScene, Threads::TextoDoBuffer(mBuffer), larguraDoBuffer,
                                                     kAlturaDoNome, kOrdemDosNomes);
    buffer->SetPosition(CaixaDoBuffer(0) -
                        Vector2(kMeiaCaixa + 12.0f + static_cast<float>(larguraDoBuffer) / 2.0f, 0.0f));
    buffer->Pintar(kMolduraDoBuffer, kFundoDoNome, kTintaDoBuffer);
    mNomeDoBuffer = buffer.get();
    mScene->AddActor(std::move(buffer));
}

void Vitor::DesmontarThreads() {
    // O que ainda voa termina o caminho - ninguem fica congelado no ar -, e quem esperava na barreira
    // desce.
    for (int i = 0; i < Threads::kThreads; ++i) CongelarThread(i, false);
    for (Fio& fio : mFios) {
        for (TiroDaThread& t : fio.tiros) {
            if (!Vivo(t.p)) continue;
            Tingir(t.p->GetComponent<DrawAnimatedComponent>(), kBranco, 0.0f, false);
            if (t.trabalhador >= 0) Andar(t.p, Vector2(0.0f, mDegrauDasThreads.velocidadeDaBarreira));
        }
        fio.tiros.clear();
        Matar(fio.copia);
        if (fio.nome) fio.nome->SetState(ActorState::Destroy);
        fio.nome = nullptr;
        fio.mirando = false;
    }
    for (Item& item : mItens) Matar(item.p);
    mItens.clear();
    if (mNomeDoBuffer) mNomeDoBuffer->SetState(ActorState::Destroy);
    mNomeDoBuffer = nullptr;
    Tingir(GetComponent<DrawAnimatedComponent>(), kBranco, 0.0f, false);
    RestaurarAnuncio(Threads::kFaseDasThreads);
    mNasThreads = false;
    mAlvo.reset();
}

void Vitor::CongelarThread(const int i, const bool congelar) {
    Fio& fio = mFios[static_cast<size_t>(i)];
    if (fio.congelada == congelar) return;
    fio.congelada = congelar;
    for (TiroDaThread& t : fio.tiros) {
        if (!Vivo(t.p)) continue;
        auto* rb = t.p->GetComponent<RigidBodyComponent>();
        if (!rb) continue;
        if (congelar) {
            t.velocidade = rb->GetVelocity();
            rb->SetVelocity(Vector2::Zero);
        } else {
            rb->SetVelocity(t.velocidade);
            t.velocidade = Vector2::Zero;
        }
    }
}

void Vitor::ExecutarNaThread(const int i, const Threads::Acontecimento& a) {
    Fio& fio = mFios[static_cast<size_t>(i)];
    const Threads::Degrau& d = mDegrauDasThreads;
    const Vector2 de = PosicaoDaThread(i);
    const std::string cara = Threads::Nome(i);
    switch (a.evento) {
        case Threads::Evento::Produziu: {
            // O item sai do produtor e anda ate a caixa dele (MoverOsItens). No buffer, ele nao machuca.
            BossProjectile* p = nullptr;
            const auto criados = DispararEm(Threads::kGatilhoDoItem, de, 1);
            if (!criados.empty()) {
                p = criados.front();
                p->DefinirEnfeite(true);
                Cara(p, cara);
                Parar(p);
            }
            mItens.push_back({p, false});
            break;
        }
        case Threads::Evento::Consumiu: {
            // O mais velho sai do buffer, na cor de quem o consumiu, no aluno.
            if (mItens.empty()) break;
            BossProjectile* p = mItens.front().p;
            mItens.pop_front();
            if (!Vivo(p)) {
                const auto criados = DispararEm(Threads::kGatilhoDoItem, CaixaDoBuffer(0), 1);
                p = criados.empty() ? nullptr : criados.front();
            }
            AtirarNoAluno(i, p, d.velocidadeDoConsumo);
            break;
        }
        case Threads::Evento::Lancou: {
            // A tarefa inteira sai da thread, para baixo e um pouco torta.
            ++fio.ciclo;
            fio.mirando = false;
            const float rumo = 90.0f + Acaso(Threads::kFaseDasThreads).Real(-20.0f, 20.0f);
            for (BossProjectile* p : Boss::DispararEm(Threads::kGatilhoDaTarefa, de, 1, rumo, std::nullopt,
                                                      d.velocidadeDoFork)) {
                Cara(p, cara);
                fio.tiros.push_back({p, Vector2::Zero, fio.ciclo, false, -1});
            }
            break;
        }
        case Threads::Evento::Dividiu: {
            // Cada tarefa do ciclo vira duas, abertas para os lados.
            const float abertura = Threads::AberturaDaDivisao(d, a.n);
            std::vector<TiroDaThread> filhas;
            for (TiroDaThread& t : fio.tiros) {
                if (t.ciclo != fio.ciclo || t.juntou || !Vivo(t.p)) continue;
                Vector2 v(0.0f, d.velocidadeDoFork);
                if (const auto* rb = t.p->GetComponent<RigidBodyComponent>(); rb && rb->GetVelocity().LengthSq() > 0.0f) {
                    v = rb->GetVelocity();
                }
                const float rumo = Math::ToDegrees(Math::Atan2(v.y, v.x));
                const Vector2 onde = t.p->GetPosition();
                Matar(t.p);
                for (const float lado : {-0.5f, 0.5f}) {
                    for (BossProjectile* p : Boss::DispararEm(Threads::kGatilhoDaTarefa, onde, 1, rumo + lado * abertura,
                                                              std::nullopt, d.velocidadeDoFork)) {
                        Cara(p, cara);
                        filhas.push_back({p, Vector2::Zero, fio.ciclo, false, -1});
                    }
                }
            }
            fio.tiros.insert(fio.tiros.end(), filhas.begin(), filhas.end());
            break;
        }
        case Threads::Evento::Mirou:
            // O ponto do join aparece onde o aluno esta.
            fio.mira = PosicaoDoAluno();
            fio.mirando = true;
            break;
        case Threads::Evento::Juntou:
            for (TiroDaThread& t : fio.tiros) {
                if (t.ciclo != fio.ciclo || t.juntou || !Vivo(t.p)) continue;
                t.juntou = true;
                const Vector2 rumo = fio.mira - t.p->GetPosition();
                Andar(t.p, rumo.LengthSq() > 0.0f ? Vector2::Normalize(rumo) * d.velocidadeDoJoin
                                                  : Vector2(0.0f, d.velocidadeDoJoin));
            }
            break;
        case Threads::Evento::Soltou: {
            // O trabalhador sai da thread para o lugar dele na barreira, na velocidade dele.
            if (a.n < 0 || a.n >= static_cast<int>(fio.rotina.trabalhadores.size())) break;
            const Threads::Trabalhador& w = fio.rotina.trabalhadores[static_cast<size_t>(a.n)];
            const Vector2 lugar(w.x, GeometriaDaThread(i).yDaBarreira);
            for (BossProjectile* p : Boss::DispararEm(Threads::kGatilhoDoTrabalhador, de, 1, Angulo(de, lugar),
                                                      std::nullopt, w.velocidade)) {
                Cara(p, cara);
                fio.tiros.push_back({p, Vector2::Zero, -1, false, a.n});
            }
            break;
        }
        case Threads::Evento::Chegou: {
            // Chegou: espera, parado na barreira.
            if (a.n < 0 || a.n >= static_cast<int>(fio.rotina.trabalhadores.size())) break;
            const Vector2 lugar(fio.rotina.trabalhadores[static_cast<size_t>(a.n)].x, GeometriaDaThread(i).yDaBarreira);
            for (TiroDaThread& t : fio.tiros) {
                if (t.trabalhador != a.n || !Vivo(t.p)) continue;
                t.p->SetPosition(lugar);
                Parar(t.p);
            }
            break;
        }
        case Threads::Evento::Liberou:
            // Chegaram todos: descem juntos.
            for (TiroDaThread& t : fio.tiros) {
                if (t.trabalhador < 0 || !Vivo(t.p)) continue;
                t.trabalhador = -1;
                Andar(t.p, Vector2(0.0f, d.velocidadeDaBarreira));
                PerseguirSePreso(t.p);
            }
            break;
    }
}

void Vitor::JuntarAsThreads() {
    mJuntouAsThreads = true;
    for (int i = 0; i < Threads::kThreads; ++i) CongelarThread(i, false);
    const Threads::Degrau& d = mDegrauDasThreads;

    // O que ficou no buffer sai de uma vez, no aluno, na cor do consumidor.
    const int consumidor = Threads::QuemRoda(mPlanoDasThreads, Threads::Programa::Consumidor);
    while (!mItens.empty()) {
        BossProjectile* p = mItens.front().p;
        mItens.pop_front();
        AtirarNoAluno(consumidor, p, d.velocidadeDoConsumo);
    }
    mBuffer.itens = 0;

    // A barreira e o fork/join terminam: quem espera na barreira desce, e as tarefas que ainda nao se
    // juntaram vao para o aluno.
    for (Fio& fio : mFios) {
        for (TiroDaThread& t : fio.tiros) {
            if (!Vivo(t.p)) continue;
            if (t.trabalhador >= 0) {
                t.trabalhador = -1;
                Andar(t.p, Vector2(0.0f, d.velocidadeDaBarreira));
                PerseguirSePreso(t.p);
            } else if (t.ciclo >= 0 && !t.juntou) {
                t.juntou = true;
                const Vector2 rumo = PosicaoDoAluno() - t.p->GetPosition();
                Andar(t.p, rumo.LengthSq() > 0.0f ? Vector2::Normalize(rumo) * d.velocidadeDoJoin
                                                  : Vector2(0.0f, d.velocidadeDoJoin));
            }
        }
        fio.mirando = false;
    }
}

void Vitor::MoverAsCopias(const float t) {
    // No pthread_create as copias saem dele ate a vaga de cada uma; no pthread_join elas voltam.
    for (int i = 1; i < Threads::kThreads; ++i) {
        Fio& fio = mFios[static_cast<size_t>(i)];
        if (!Vivo(fio.copia)) continue;
        const Vector2 vaga = LugarDaThread(i);
        Vector2 onde = vaga;
        if (t < Threads::kDivide) {
            onde = GetPosition() + (vaga - GetPosition()) * Suave(t / Threads::kDivide);
        } else if (t >= Threads::kJunta) {
            onde = vaga + (GetPosition() - vaga) * Suave((t - Threads::kJunta) / (Threads::kJuntou - Threads::kJunta));
        }
        fio.copia->SetPosition(onde);
        Parar(fio.copia);
        fio.copia->RenovarTempoDeVida();
        if (t >= Threads::kJuntou) Matar(fio.copia);
    }
}

void Vitor::MoverOsItens(const float deltaTime) {
    // A caminho do buffer, o item e do produtor: so anda com ele no processador. No buffer, ele
    // escorrega para a caixa da vez dele quando o da frente sai.
    const int produtor = Threads::QuemRoda(mPlanoDasThreads, Threads::Programa::Produtor);
    const bool andando = produtor >= 0 && !mFios[static_cast<size_t>(produtor)].congelada;
    for (size_t k = 0; k < mItens.size(); ++k) {
        Item& item = mItens[k];
        if (!Vivo(item.p)) continue;
        item.p->RenovarTempoDeVida();
        Parar(item.p);
        Tingir(item.p->GetComponent<DrawAnimatedComponent>(), kBranco, 0.0f, !item.chegou && !andando);
        if (!item.chegou && !andando) continue;
        const Vector2 alvo = CaixaDoBuffer(static_cast<int>(k));
        const Vector2 falta = alvo - item.p->GetPosition();
        const float passo = kVelocidadeDoItem * deltaTime;
        if (falta.Length() <= passo) {
            item.p->SetPosition(alvo);
            item.chegou = true;
        } else {
            item.p->SetPosition(item.p->GetPosition() + Vector2::Normalize(falta) * passo);
        }
    }
}

void Vitor::PintarAsThreads(const float t) {
    const bool escalonando = t >= Threads::kDivide && t < Threads::kJunta;
    for (int i = 0; i < Threads::kThreads; ++i) {
        Fio& fio = mFios[static_cast<size_t>(i)];
        const Threads::Estado estado = escalonando ? mEscalonadorDasThreads.estado[static_cast<size_t>(i)]
                                                   : Threads::Estado::Rodando;
        const bool apagada = estado != Threads::Estado::Rodando;
        const SDL_Color cor = kCorDaThread[i % Semaforo::kMaisThreads];

        // O nome: na cor dela rodando, apagado na fila, vermelho bloqueada; a barreira conta quem chegou.
        if (fio.nome) {
            std::string texto = Threads::Rotulo(i, fio.rotina.programa, estado);
            if (fio.rotina.programa == Threads::Programa::Barreira && !fio.rotina.trabalhadores.empty()) {
                const auto chegaram = std::count_if(fio.rotina.trabalhadores.begin(), fio.rotina.trabalhadores.end(),
                                                    [](const Threads::Trabalhador& w) { return w.chegou; });
                texto += " " + std::to_string(chegaram) + "/" + std::to_string(fio.rotina.trabalhadores.size());
            }
            fio.nome->Escrever(texto);
            if (estado == Threads::Estado::Bloqueada) fio.nome->Pintar(kBloqueada, kFundoDaBloqueada, kBloqueada);
            else if (apagada) fio.nome->Pintar(ComAlfa(cor, 120), kFundoDoNome, ComAlfa(cor, 140));
            else fio.nome->Pintar(cor, kFundoDoNome, cor);
            // O nome fica na vaga: quem balanca e a thread.
            fio.nome->SetPosition(PosicaoDaThread(i) + Vector2(-Threads::Balanco(fio.rotina.cpu), kAbaixoDaThread));
        }

        // O corpo (T1 e o professor; as outras, as copias) e os tiros escurecem fora do processador.
        DrawAnimatedComponent* corpo = i == 0 ? GetComponent<DrawAnimatedComponent>()
                                              : (Vivo(fio.copia) ? fio.copia->GetComponent<DrawAnimatedComponent>() : nullptr);
        Tingir(corpo, cor, i == 0 ? 0.0f : kTintaDaCopia, apagada);
        for (const TiroDaThread& tiro : fio.tiros) {
            if (Vivo(tiro.p)) Tingir(tiro.p->GetComponent<DrawAnimatedComponent>(), kBranco, 0.0f, apagada);
        }
    }
    if (mNomeDoBuffer) mNomeDoBuffer->Escrever(Threads::TextoDoBuffer(mBuffer));
}

void Vitor::DesenharThreads() {
    if (!mLinhas) return;
    const auto* fsm = GetComponent<FSMComponent>();
    const float t = fsm ? fsm->GetStateTime() : 0.0f;

    // O buffer: as caixas.
    for (int k = 0; k < mBuffer.capacidade; ++k) {
        Retangulo(CaixaDoBuffer(k), 2.0f * kMeiaCaixa, 2.0f * kMeiaCaixa, kCaixaDoBuffer);
    }

    // A barreira: a linha tracejada na cor da thread dela, apagada fora do processador.
    const int barreira = Threads::QuemRoda(mPlanoDasThreads, Threads::Programa::Barreira);
    if (barreira >= 0 && t >= Threads::kDivide && t < Threads::kJunta) {
        const Threads::Geometria g = GeometriaDaThread(barreira);
        SDL_Color cor = kCorDaThread[barreira % Semaforo::kMaisThreads];
        if (mFios[static_cast<size_t>(barreira)].congelada) cor = ComAlfa(cor, 90);
        Tracejada(Vector2(g.xMenor - 30.0f, g.yDaBarreira), Vector2(g.xMaior + 30.0f, g.yDaBarreira), cor, 12.0f);
    }

    // A mira do join: um alvo na cor da thread do fork.
    for (int i = 0; i < Threads::kThreads; ++i) {
        const Fio& fio = mFios[static_cast<size_t>(i)];
        if (!fio.mirando) continue;
        SDL_Color cor = kCorDaThread[i % Semaforo::kMaisThreads];
        if (fio.congelada && t < Threads::kJunta) cor = ComAlfa(cor, 110);
        Circulo(fio.mira, kRaioDaMira, cor, 20);
        Circulo(fio.mira, kRaioDaMira * 0.4f, cor, 12);
        Linha(fio.mira - Vector2(kRaioDaMira + 8.0f, 0.0f), fio.mira - Vector2(kRaioDaMira * 0.4f, 0.0f), cor);
        Linha(fio.mira + Vector2(kRaioDaMira * 0.4f, 0.0f), fio.mira + Vector2(kRaioDaMira + 8.0f, 0.0f), cor);
        Linha(fio.mira - Vector2(0.0f, kRaioDaMira + 8.0f), fio.mira - Vector2(0.0f, kRaioDaMira * 0.4f), cor);
        Linha(fio.mira + Vector2(0.0f, kRaioDaMira * 0.4f), fio.mira + Vector2(0.0f, kRaioDaMira + 8.0f), cor);
    }
}

void Vitor::AtualizarThreads(const float deltaTime) {
    // Os mortos saem das listas antes de tudo: o pool reaproveita o ponteiro.
    for (Fio& fio : mFios) {
        fio.tiros.erase(std::remove_if(fio.tiros.begin(), fio.tiros.end(),
                                       [](const TiroDaThread& t) { return !Vivo(t.p); }), fio.tiros.end());
        if (fio.copia && !Vivo(fio.copia)) fio.copia = nullptr;
    }
    for (Item& item : mItens) if (item.p && !Vivo(item.p)) item.p = nullptr;

    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Threads::kFaseDasThreads && !EhClone();
    if (!aqui) {
        if (mNasThreads) DesmontarThreads();
        return;
    }
    if (!mNasThreads) MontarThreads();
    const float t = fsm->GetStateTime();
    Variacao::Sorteio& acaso = Acaso(Threads::kFaseDasThreads);

    if (t >= Threads::kDivide && t < Threads::kJunta) {
        // O escalonador: quem tem o processador roda; quem nao tem congela, com os tiros dela.
        std::array<bool, Threads::kThreads> bloqueada{};
        for (int i = 0; i < Threads::kThreads; ++i) {
            bloqueada[static_cast<size_t>(i)] = Threads::Bloqueada(mFios[static_cast<size_t>(i)].rotina, mBuffer);
        }
        Threads::Escalar(mEscalonadorDasThreads, t, Threads::NucleosEm(mPlanoDasThreads, t), bloqueada, acaso,
                         mDegrauDasThreads);
        for (int i = 0; i < Threads::kThreads; ++i) CongelarThread(i, !Threads::Rodando(mEscalonadorDasThreads, i));
        for (int i = 0; i < Threads::kThreads; ++i) {
            if (!Threads::Rodando(mEscalonadorDasThreads, i)) continue;
            Fio& fio = mFios[static_cast<size_t>(i)];
            for (const Threads::Acontecimento& a :
                 Threads::Rodar(fio.rotina, deltaTime, mBuffer, mDegrauDasThreads, acaso, GeometriaDaThread(i))) {
                ExecutarNaThread(i, a);
            }
        }
    } else if (t >= Threads::kJunta && !mJuntouAsThreads) {
        JuntarAsThreads();
    }

    // O tiro congelado nao anda: a velocidade que um comportamento der a ele fica guardada para quando
    // a thread voltar. E o congelado nao morre de velho.
    for (Fio& fio : mFios) {
        if (!fio.congelada) continue;
        for (TiroDaThread& tiro : fio.tiros) {
            // A divisao mata a mae no meio do quadro: ela so sai da lista no seguinte.
            if (!Vivo(tiro.p)) continue;
            tiro.p->RenovarTempoDeVida();
            auto* rb = tiro.p->GetComponent<RigidBodyComponent>();
            if (!rb || rb->GetVelocity().LengthSq() <= 0.0f) continue;
            tiro.velocidade = rb->GetVelocity();
            rb->SetVelocity(Vector2::Zero);
        }
    }

    // T1 e o professor: vai para a vaga dele - balancando enquanto roda -, e no pthread_join para o meio,
    // onde as copias voltam.
    const SDL_FRect campo = Campo();
    mAlvo = t < Threads::kJunta ? LugarDaThread(0) : Vector2(campo.x + campo.w / 2.0f, campo.y + kAlturaDasThreads);
    MoverAsCopias(t);
    MoverOsItens(deltaTime);
    PintarAsThreads(t);
    DesenharThreads();
    TrocarAnuncio(Threads::kFaseDasThreads, Threads::Placar(mEscalonadorDasThreads, t));
}

void Vitor::OnUpdate(const float deltaTime) {

    // No fork o corpo nao anda sozinho nem ataca.
    if (mTempoNoFork >= 0.0f) {
        mTempoNoFork += deltaTime;
        if (auto* rb = GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
        if (auto* d = GetComponent<DrawAnimatedComponent>()) {
            d->SetIsVisible(Nuvem::Visivel(kFork, mTempoNoFork, mNasceuDentro));
        }
        SetPosition(mSaiDe + (mVaiPara - mSaiDe) * Nuvem::Saida(kFork, mTempoNoFork));
        if (!mNasceuDentro) AtualizarANuvemDoFork();
        if (mTempoNoFork >= kFork.sai) SairDaNuvem();
        // As correntes da fase 2 que ainda estavam no campo terminam o que comecaram, mesmo com ele
        // dentro da nuvem.
        if (!EhClone()) {
            if (mLinhas) mLinhas->Limpar();
            if (mLinhasPorCima) mLinhasPorCima->Limpar();
            AtualizarCorrentes(deltaTime);
            DesenharCorrentes();
        }
        return;
    }

    Boss::OnUpdate(deltaTime);

    if (!mLinhas && mScene && !EhClone()) {
        auto ator = std::make_unique<Actor>(mScene);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdemDasLinhas);
        mLinhasPorCima = ator->AddComponent<DrawLinhasComponent>(kOrdemDasLinhasPorCima);
        mScene->AddActor(std::move(ator));
    }
    if (mLinhas) mLinhas->Limpar();
    if (mLinhasPorCima) mLinhasPorCima->Limpar();

    if (!EhClone()) AcompanharOAluno(deltaTime);
    AtualizarSemaforos();
    AtualizarThreads(deltaTime);
    AtualizarOFork();
    AtualizarMensagens();
    AtualizarJantar(deltaTime);
    AtualizarCorrentes(deltaTime);
    DesenharCorrentes();
}

void Vitor::EntrarNaNuvem(const Vector2 onde, const Vector2 destino, const bool nasceuDentro) {
    SetPosition(onde);
    mSaiDe = onde;
    mVaiPara = destino;
    mNasceuDentro = nasceuDentro;
    mTempoNoFork = 0.0f;
    if (auto* rb = GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
    if (auto* d = GetComponent<DrawAnimatedComponent>()) d->SetIsVisible(Nuvem::Visivel(kFork, 0.0f, nasceuDentro));
}

void Vitor::SairDaNuvem() {
    mTempoNoFork = -1.0f;
    SetPosition(mVaiPara);
    if (auto* d = GetComponent<DrawAnimatedComponent>()) d->SetIsVisible(true);
    if (EhClone()) return;

    // A nuvem se desfaz, e o placar volta ao nome da fase: sairam dois.
    for (BossProjectile* nuvem : Nuvens()) nuvem->Kill();
    if (!mNomeDaFaseDoFork.empty()) RegistrarAnuncio(kFaseDoFork, mNomeDaFaseDoFork);
}

void Vitor::AtualizarOFork() {
    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == kFaseDoFork && !EhClone();
    if (!aqui) {
        mNoFork = false;
        return;
    }
    if (mNoFork) return;
    mNoFork = true;
    ComecarOFork();
}

void Vitor::ComecarOFork() {
    auto* batalha = Batalha();
    if (!batalha) return;

    // A fase das mensagens desta luta: cada corpo sai da nuvem para o lugar da primeira rodada.
    SortearMensagens();
    const SDL_FRect campo = Campo();
    const auto lugar = [this, &campo](const int processo) {
        const Mensagens::Ponto p = Mensagens::Lugar(processo, 0, campo.w, mPlanoDasMensagens);
        return Vector2(campo.x + p.x, campo.y + p.y);
    };

    // As duas nuvens saem dele e vao para os lados (vitor/regras.json); AtualizarANuvemDoFork as
    // junta em cima dele. Ele entra quando ela o cobre; o outro corpo ja nasce dentro dela.
    DispararNuvem(Nuvem::kGatilhoDasNuvens);
    mEscalaDaNuvem = -1.0f;
    mNuvensJuntas = false;
    const Vector2 aqui = GetPosition();
    EntrarNaNuvem(aqui, lugar(Mensagens::kCliente), false);
    for (Boss* corpo : batalha->Corpos()) {
        if (corpo == this) continue;
        if (auto* outro = dynamic_cast<Vitor*>(corpo)) outro->EntrarNaNuvem(aqui, lugar(Mensagens::kServidor), true);
    }

    if (mNomeDaFaseDoFork.empty()) mNomeDaFaseDoFork = AnuncioDaFase(kFaseDoFork);
    RegistrarAnuncio(kFaseDoFork, kNoFork);
}

void Vitor::AtualizarANuvemDoFork() {
    // As nuvens recem-disparadas so entram no campo no quadro seguinte.
    const auto nuvens = Nuvens();
    if (nuvens.empty()) return;
    if (mEscalaDaNuvem < 0.0f) mEscalaDaNuvem = nuvens.front()->GetScale();

    // Em 'junta' as duas voltam para cima dele, e crescem ate cobri-lo.
    if (!mNuvensJuntas && mTempoNoFork >= kFork.junta) {
        mNuvensJuntas = true;
        for (BossProjectile* nuvem : nuvens) {
            nuvem->RenovarTempoDeVida();
            nuvem->insertMotion<AncorarBehavior>(Vector2::Zero, kFork.sai + 0.5f, 200.0f);
        }
    }
    const float escala = mEscalaDaNuvem + (kEscalaDaNuvemJunta - mEscalaDaNuvem) * Nuvem::Crescimento(kFork, mTempoNoFork);
    const char* cara = mTempoNoFork < kFork.abre ? Nuvem::kCaraProcessando : Nuvem::kCaraOciosa;
    for (BossProjectile* nuvem : nuvens) {
        nuvem->SetScale(escala);
        PorCara(nuvem, cara);
    }
}

std::vector<BossProjectile*> Vitor::Nuvens() const {
    std::vector<BossProjectile*> nuvens;
    const auto* batalha = Batalha();
    if (!batalha || !batalha->GerenteDeProjeteis()) return nuvens;
    for (const auto& p : batalha->GerenteDeProjeteis()->GetBossProjectiles()) {
        if (p && p->GetState() == ActorState::Active && p->Posto() == Nuvem::kPostoDasNuvens) {
            nuvens.push_back(p.get());
        }
    }
    return nuvens;
}

void Vitor::DispararNuvem(const char* gatilho) {
    Disparar(gatilho);
}

float Vitor::Angulo(const Vector2 de, const Vector2 para) {
    const Vector2 d = para - de;
    return Math::ToDegrees(Math::Atan2(d.y, d.x));
}

float Vitor::AnguloAdiante(const Vector2 de, const float rapidez, const float quanto) const {
    const Vector2 aluno = PosicaoDoAluno();
    const Mensagens::Ponto alvo = Mensagens::Mira({de.x, de.y}, {aluno.x, aluno.y},
                                                  {mVelocidadeDoAluno.x, mVelocidadeDoAluno.y}, rapidez, quanto);
    return Angulo(de, Vector2(alvo.x, alvo.y));
}

void Vitor::Estilhacar(const Vector2 onde) {
    // Um anel em tres sai com um caco no aluno - so que ninguem sabe qual.
    const int n = mDegrauDasMensagens.anelDoDescarte;
    const int terco = Acaso(Mensagens::kFaseDasMensagens).Inteiro(0, 2);
    const float centro = Coercao::CentroDoAnel(n, Angulo(onde, PosicaoDoAluno()) + Mensagens::GiroDoDescarte(terco, n));
    for (BossProjectile* caco : DispararEm(Mensagens::kGatilhoDoDescarte, onde, n, centro, Coercao::AberturaDoAnel(n),
                                           mDegrauDasMensagens.rapidez)) {
        PorCara(caco, Mensagens::kCaraDoDescartado);
    }
}

// A final: o jantar dos filosofos.

Vector2 Vitor::NoCampo(const Filosofos::Ponto p) const {
    const SDL_FRect campo = Campo();
    return Vector2(campo.x + p.x, campo.y + p.y);
}

int Vitor::FilosofoMaisPerto() const {
    const float w = Campo().w;
    const Vector2 aluno = PosicaoDoAluno();
    int melhor = 0;
    float menor = std::numeric_limits<float>::max();
    for (int f = 0; f < Filosofos::kFilosofos; ++f) {
        const float d = (NoCampo(Filosofos::Lugar(f, w)) - aluno).Length();
        if (d < menor) { menor = d; melhor = f; }
    }
    return melhor;
}

void Vitor::MontarJantar() {
    mNoJantar = true;
    mRodadaDoJantar = -1;
    mRelogioDoJantar = 0.0f;
    mMesa = Filosofos::MesaPosta();
    const float w = Campo().w;

    // O que esta luta sorteia para o jantar, e o degrau do modo.
    Variacao::Sorteio sorteio = SorteioDaFase(Filosofos::kFaseDoJantar);
    mPlanoDoJantar = Filosofos::Sortear(sorteio);
    mDegrauDoJantar = Filosofos::DegrauDo(NivelDeDificuldade());

    // Os filosofos: o nome de cada um, em volta da mesa.
    for (int f = 0; f < Filosofos::kFilosofos; ++f) {
        const std::string nome = mPlanoDoJantar.nomes[static_cast<size_t>(f)];
        auto etiqueta = std::make_unique<EtiquetaDeCodigo>(mScene, nome, LarguraDoTexto(nome), kAlturaDoNome,
                                                           kOrdemDosFilosofos);
        etiqueta->SetPosition(NoCampo(Filosofos::Lugar(f, w)));
        mNomesDosFilosofos[static_cast<size_t>(f)] = etiqueta.get();
        mScene->AddActor(std::move(etiqueta));
    }

    // Os garfos: enfeites - nao machucam, e o Ponto Extra nao os leva -, na mesa, entre cada dois.
    for (int g = 0; g < Filosofos::kFilosofos; ++g) {
        const auto criados = DispararEm(Filosofos::kGatilhoDoGarfo, NoCampo(Filosofos::LugarDoGarfo(g, w)), 1);
        BossProjectile* garfo = criados.empty() ? nullptr : criados.front();
        if (garfo) {
            garfo->DefinirEnfeite(true);
            Parar(garfo);
        }
        mGarfos[static_cast<size_t>(g)] = garfo;
    }
    PintarFilosofos();
}

void Vitor::DesmontarJantar() {
    for (EtiquetaDeCodigo*& nome : mNomesDosFilosofos) {
        if (nome) nome->SetState(ActorState::Destroy);
        nome = nullptr;
    }
    for (BossProjectile*& garfo : mGarfos) {
        if (Vivo(garfo)) garfo->Kill();
        garfo = nullptr;
    }
    for (BossProjectile* p : mCerco) if (Vivo(p)) p->Kill();
    mCerco.clear();
    RestaurarAnuncio(Filosofos::kFaseDoJantar);
    mNoJantar = false;
    mRodadaDoJantar = -1;
    mPassos.clear();
    mAlvo.reset();
}

void Vitor::ComecarRodadaDoJantar(const int k) {
    // A mesa e posta de novo: os garfos voltam ao lugar, e quem morreu ou saiu volta a mesa.
    for (BossProjectile* p : mCerco) if (Vivo(p)) p->Kill();
    mCerco.clear();
    mPostasNoCerco = 0;
    mCercoAberto = false;
    mMesa = Filosofos::MesaPosta();
    mProximaGarfada.fill(0.0f);
    for (BossProjectile* garfo : mGarfos) if (Vivo(garfo)) garfo->RenovarTempoDeVida();

    mRodadaDoJantar = k;
    mInicioDoJantar = Filosofos::kPrimeiro + static_cast<float>(k) * Filosofos::kPorRodada;
    mEscolhido = FilosofoMaisPerto();
    // O jantar e a ordem comecam de outro lugar da mesa a cada luta.
    const Filosofos::Rodada rodada = mPlanoDoJantar.rodadas[static_cast<size_t>(k)];
    mPassos = Filosofos::Roteiro(rodada, mEscolhido);
    if (rodada == Filosofos::Rodada::Jantar || rodada == Filosofos::Rodada::Ordem) {
        mPassos = Filosofos::Rodar(mPassos, mPlanoDoJantar.giro);
    }
    // Ninguem pensa nem come o mesmo tempo duas vezes.
    mPassos = Filosofos::NoRitmo(mPassos, Acaso(Filosofos::kFaseDoJantar), Filosofos::kDesvioDoRitmo);
    mProximoPasso = 0;
}

void Vitor::ExecutarNoJantar(const Filosofos::Passo& p) {
    if (!Filosofos::Aplicar(mMesa, p)) return;
    switch (p.acao) {
        case Filosofos::Acao::Come:
            mProximaGarfada[static_cast<size_t>(p.filosofo)] =
                mRelogioDoJantar + Filosofos::kPrimeiraGarfada;
            break;
        case Filosofos::Acao::Morre:
            // Kill -9: o ciclo quebra, e o cerco das esperas estoura para fora.
            EstourarCerco();
            break;
        default:
            break;
    }
}

void Vitor::MoverGarfos(const float deltaTime) {
    const float w = Campo().w;
    for (int g = 0; g < Filosofos::kFilosofos; ++g) {
        BossProjectile* garfo = mGarfos[static_cast<size_t>(g)];
        if (!Vivo(garfo)) continue;
        const int dono = mMesa.dono[static_cast<size_t>(g)];
        const Vector2 alvo = NoCampo(dono >= 0 ? Filosofos::NaMao(dono, g, w) : Filosofos::LugarDoGarfo(g, w));
        const Vector2 falta = alvo - garfo->GetPosition();
        const float passo = kVelocidadeDoGarfo * deltaTime;
        garfo->SetPosition(falta.Length() <= passo ? alvo : garfo->GetPosition() + falta * (passo / falta.Length()));
        Parar(garfo);
    }
}

void Vitor::FecharCerco(const float u) {
    // O cerco cresce enquanto ninguem cede.
    if (mCercoAberto || !Filosofos::EmDeadlock(mMesa)) return;
    const float w = Campo().w;
    const auto esperas = Filosofos::Esperas(mMesa);
    const int porAresta = mDegrauDoJantar.porAresta;
    const int total = static_cast<int>(esperas.size()) * porAresta;
    if (mPostasNoCerco == 0) mInicioDoCerco = u;
    while (mPostasNoCerco < total
           && u >= mInicioDoCerco + static_cast<float>(mPostasNoCerco) * Filosofos::kEntreEsperas) {
        const auto& [de, para] = esperas[static_cast<size_t>(mPostasNoCerco / porAresta)];
        const auto pontos = Filosofos::Cerco(de, para, w, porAresta);
        const Vector2 onde = NoCampo(pontos[static_cast<size_t>(mPostasNoCerco % porAresta)]);
        for (BossProjectile* p : DispararEm(Filosofos::kGatilhoDaEspera, onde, 1)) {
            Parar(p);
            mCerco.push_back(p);
        }
        ++mPostasNoCerco;
    }
}

void Vitor::EstourarCerco() {
    mCercoAberto = true;
    const Vector2 c = NoCampo(Filosofos::Centro(Campo().w));
    for (BossProjectile* p : mCerco) {
        if (!Vivo(p)) continue;
        Lancar(p, Angulo(c, p->GetPosition()), mDegrauDoJantar.velocidadeDoEstouro);
    }
    mCerco.clear();
}

void Vitor::PintarFilosofos() {
    for (int f = 0; f < Filosofos::kFilosofos; ++f) {
        EtiquetaDeCodigo* nome = mNomesDosFilosofos[static_cast<size_t>(f)];
        if (!nome) continue;
        switch (mMesa.estado[static_cast<size_t>(f)]) {
            case Filosofos::Estado::Comendo:   nome->Pintar(kComendo, kFundoDeQuemCome, kComendo); break;
            case Filosofos::Estado::Esperando: nome->Pintar(kEsperando, kFundoDeQuemEspera, kEsperando); break;
            case Filosofos::Estado::Morto:     nome->Pintar(kMorto, kFundoDoNome, kMorto); break;
            case Filosofos::Estado::DeFora:    nome->Pintar(kDeFora, kFundoDoNome, kDeFora); break;
            default:                           nome->Pintar(kPensando, kFundoDoNome, kPensando); break;
        }
    }
}

void Vitor::DesenharJantar() {
    if (!mLinhas) return;
    const float w = Campo().w;
    const Vector2 c = NoCampo(Filosofos::Centro(w));

    // A mesa: um circulo de 24 lados.
    constexpr int kLados = 24;
    for (int i = 0; i < kLados; ++i) {
        const float a0 = Math::TwoPi * static_cast<float>(i) / kLados;
        const float a1 = Math::TwoPi * static_cast<float>(i + 1) / kLados;
        mLinhas->Acrescentar(c + Vector2(std::cos(a0), std::sin(a0)) * Filosofos::kRaioDaMesa,
                             c + Vector2(std::cos(a1), std::sin(a1)) * Filosofos::kRaioDaMesa, kCorDaMesa);
    }

    // As esperas: de quem espera ate quem tem o garfo, com a ponta da seta.
    for (const auto& [quem, de] : Filosofos::Esperas(mMesa)) {
        const Vector2 a = NoCampo(Filosofos::Lugar(quem, w));
        const Vector2 b = NoCampo(Filosofos::Lugar(de, w));
        Vector2 d = b - a;
        const float n = d.Length();
        if (n < 1.0f) continue;
        d = d * (1.0f / n);
        const Vector2 de0 = a + d * 30.0f;
        const Vector2 ate = b - d * 30.0f;
        mLinhas->Acrescentar(de0, ate, kLinhaDaEspera);
        const Vector2 lado(-d.y, d.x);
        mLinhas->Acrescentar(ate, ate - d * 12.0f + lado * 7.0f, kLinhaDaEspera);
        mLinhas->Acrescentar(ate, ate - d * 12.0f - lado * 7.0f, kLinhaDaEspera);
    }
}

void Vitor::AtualizarJantar(const float deltaTime) {
    mCerco.erase(std::remove_if(mCerco.begin(), mCerco.end(),
                                [](const BossProjectile* p) { return !Vivo(p); }), mCerco.end());

    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Filosofos::kFaseDoJantar && !EhClone();
    if (!aqui) {
        if (mNoJantar) DesmontarJantar();
        return;
    }
    if (!mNoJantar) MontarJantar();

    const float t = fsm->GetStateTime();
    const SDL_FRect campo = Campo();
    const Vector2 centro = NoCampo(Filosofos::Centro(campo.w));
    mAlvo = centro;
    MoverGarfos(deltaTime);
    DesenharJantar();
    if (t < Filosofos::kPrimeiro) return;

    const int k = std::min(Filosofos::kRodadas - 1,
                           static_cast<int>((t - Filosofos::kPrimeiro) / Filosofos::kPorRodada));
    if (k != mRodadaDoJantar) ComecarRodadaDoJantar(k);
    const float u = t - mInicioDoJantar;
    mRelogioDoJantar = u;

    while (mProximoPasso < mPassos.size() && u >= mPassos[mProximoPasso].quando) {
        ExecutarNoJantar(mPassos[mProximoPasso++]);
    }
    FecharCerco(u);

    // Quem come, ataca: garfadas em leque, miradas no aluno.
    const Vector2 aluno = PosicaoDoAluno();
    for (int f = 0; f < Filosofos::kFilosofos; ++f) {
        if (mMesa.estado[static_cast<size_t>(f)] != Filosofos::Estado::Comendo) continue;
        float& proxima = mProximaGarfada[static_cast<size_t>(f)];
        if (u < proxima) continue;
        const Vector2 de = NoCampo(Filosofos::Lugar(f, campo.w));
        DispararEm(Filosofos::kGatilhoDaGarfada, de, Filosofos::kGarfadasPorLeque, Angulo(de, aluno), kAbertoDaGarfada,
                   mDegrauDoJantar.rapidez);
        proxima = u + mDegrauDoJantar.entreGarfadas *
                      Acaso(Filosofos::kFaseDoJantar).Real(1.0f - Filosofos::kDesvioDaGarfada,
                                                           1.0f + Filosofos::kDesvioDaGarfada);
    }

    // O professor e o monitor: no deadlock vai ate a vitima; fora dele, vai ate quem come.
    const Filosofos::Rodada rodada = mPlanoDoJantar.rodadas[static_cast<size_t>(k)];
    Vector2 alvo = centro + Vector2(kBalancoNaMesa * std::sin(kRitmoDoBalanco * t), 0.0f);
    int vigiado = -1;
    if (rodada == Filosofos::Rodada::Deadlock && Filosofos::EmDeadlock(mMesa)) vigiado = mEscolhido;
    else if (const auto comem = Filosofos::Comendo(mMesa); !comem.empty()) vigiado = comem.front();
    else if (rodada == Filosofos::Rodada::Garcom && u >= 0.1f) vigiado = mEscolhido;
    if (vigiado >= 0) {
        const Vector2 la = NoCampo(Filosofos::Lugar(vigiado, campo.w));
        alvo = centro + (la - centro) * kPertoDoEscolhido;
    }
    mAlvo = alvo;

    PintarFilosofos();
    TrocarAnuncio(Filosofos::kFaseDoJantar, Filosofos::Placar(rodada, mMesa, mPlanoDoJantar));
}

// A fase 3: a troca de mensagens.

Vitor* Vitor::Servidor() const {
    const auto* batalha = Batalha();
    if (!batalha) return nullptr;
    for (Boss* corpo : batalha->Corpos()) {
        if (corpo && corpo != this && corpo->EhClone()) return dynamic_cast<Vitor*>(corpo);
    }
    return nullptr;
}

Vector2 Vitor::PosicaoDe(const int processo) const {
    if (processo == Mensagens::kCliente) return GetPosition();
    if (const Vitor* servidor = Servidor()) return servidor->GetPosition();
    return Vector2(Campo().x + Campo().w - (GetPosition().x - Campo().x), GetPosition().y);
}

Mensagens::Rodada Vitor::RodadaDasMensagens(const int k) const {
    return mPlanoDasMensagens.rodadas[static_cast<size_t>(((k % Mensagens::kRodadas) + Mensagens::kRodadas) %
                                                          Mensagens::kRodadas)];
}

void Vitor::SortearMensagens() {
    // O que esta luta sorteia para a fase, e o degrau do modo.
    Variacao::Sorteio sorteio = SorteioDaFase(Mensagens::kFaseDasMensagens);
    mPlanoDasMensagens = Mensagens::Sortear(sorteio);
    mDegrauDasMensagens = Mensagens::DegrauDo(NivelDeDificuldade());
}

void Vitor::MontarMensagens() {
    mNasMensagens = true;
    mRodadaDasMensagens = -1;

    // O nome cabe a caixa postal cheia ao lado.
    for (int processo = 0; processo < 2; ++processo) {
        const std::string nome = Mensagens::Nome(processo);
        const std::string comACaixa = nome + " " + std::to_string(mPlanoDasMensagens.limiteDaCaixa) + "/" +
                                      std::to_string(mPlanoDasMensagens.limiteDaCaixa);
        auto etiqueta = std::make_unique<EtiquetaDeCodigo>(mScene, nome, LarguraDoTexto(comACaixa), kAlturaDoNome,
                                                           kOrdemDosFilosofos);
        etiqueta->SetPosition(PosicaoDe(processo) + Vector2(0.0f, kAbaixoDoProcesso));
        etiqueta->Pintar(kMolduraDoProcesso, kFundoDoNome, kTintaDoProcesso);
        mNomesDosProcessos[static_cast<size_t>(processo)] = etiqueta.get();
        mScene->AddActor(std::move(etiqueta));
    }
}

void Vitor::DesmontarMensagens() {
    for (EtiquetaDeCodigo*& nome : mNomesDosProcessos) {
        if (nome) nome->SetState(ActorState::Destroy);
        nome = nullptr;
    }
    for (const Envelope& e : mEnvelopes) if (Vivo(e.p)) e.p->Kill();
    mEnvelopes.clear();
    RestaurarAnuncio(Mensagens::kFaseDasMensagens);
    mNasMensagens = false;
    mRodadaDasMensagens = -1;
    mAlvo.reset();
    if (Vitor* servidor = Servidor()) servidor->mAlvo.reset();
}

void Vitor::ComecarRodadaDasMensagens(const int k) {
    // O que ainda corria no canal some: os dois mudam de lugar, e o canal e outro.
    for (const Envelope& e : mEnvelopes) if (Vivo(e.p)) e.p->Kill();
    mEnvelopes.clear();
    mRodadaDasMensagens = k;
    mInicioDasMensagens = Mensagens::kComeca + static_cast<float>(k) * Mensagens::kPorRodada;
    // A latencia desta rodada: cada envelope leva o seu tempo.
    mRoteiroDasMensagens = Mensagens::Roteiro(RodadaDasMensagens(k), mPlanoDasMensagens, mDegrauDasMensagens,
                                              &Acaso(Mensagens::kFaseDasMensagens));
    mProximaMensagem = 0;
    mChamadaDaRpc = 0;
    mEsperandoRpc = false;
    mEstourou = false;

    // Os dois vao para o lugar da rodada: o original conduz os dois corpos.
    const SDL_FRect campo = Campo();
    const Mensagens::Ponto cliente = Mensagens::Lugar(Mensagens::kCliente, k, campo.w, mPlanoDasMensagens);
    const Mensagens::Ponto servidor = Mensagens::Lugar(Mensagens::kServidor, k, campo.w, mPlanoDasMensagens);
    mAlvo = Vector2(campo.x + cliente.x, campo.y + cliente.y);
    if (Vitor* outro = Servidor()) outro->mAlvo = Vector2(campo.x + servidor.x, campo.y + servidor.y);
}

void Vitor::ExecutarMensagem(const Mensagens::Evento& e) {
    const Vector2 aluno = PosicaoDoAluno();
    const Mensagens::Rodada rodada = RodadaDasMensagens(mRodadaDasMensagens);
    const float rapidez = mDegrauDasMensagens.rapidez;
    const float processado = Mensagens::kVelocidadeDoProcessado * rapidez;
    auto anel = [this, aluno, rapidez](const Vector2 de) {
        const int n = mDegrauDasMensagens.anelDoEncontro;
        DispararEm(Mensagens::kGatilhoDoEncontro, de, n, Coercao::CentroDoAnel(n, Angulo(de, aluno)),
                   Coercao::AberturaDoAnel(n), rapidez);
    };
    switch (e.o) {
        case Mensagens::Acontece::Envia:
        case Mensagens::Acontece::Responde: {
            // O envelope sai e corre pelo canal; quem o move e MoverEnvelopes.
            const auto criados = DispararEm(Mensagens::kGatilhoDoEnvelope, PosicaoDe(e.de), 1);
            for (BossProjectile* p : criados) {
                Parar(p);
                PorCara(p, Mensagens::kCaraDoEnvelope);
                mEnvelopes.push_back({p, e.de, mRelogioDasMensagens, e.voo, e.paraNaPorta, e.descartado});
            }
            if (e.o == Mensagens::Acontece::Envia && rodada == Mensagens::Rodada::Rpc) mEsperandoRpc = true;
            break;
        }
        case Mensagens::Acontece::Recebe: {
            // Receive: a mensagem processada vai para o aluno.
            const Vector2 de = PosicaoDe(e.de);
            const int leque = mDegrauDasMensagens.lequeDoRecebido;
            DispararEm(Mensagens::kGatilhoDoProcessado, de, leque,
                       AnguloAdiante(de, processado,
                                     Mensagens::Antecipacao(Acaso(Mensagens::kFaseDasMensagens).Inteiro(0, 1))),
                       leque > 1 ? std::optional<float>(mDegrauDasMensagens.aberturaDoRecebido) : std::nullopt, rapidez);
            break;
        }
        case Mensagens::Acontece::Encontro:
            // O rendezvous: os dois andam juntos, e atiram juntos.
            anel(PosicaoDe(Mensagens::kCliente));
            anel(PosicaoDe(Mensagens::kServidor));
            break;
        case Mensagens::Acontece::Resultado: {
            // O retorno da rpc: um leque com tantos quanto a soma, o do meio no aluno (as somas sao impares).
            const Vector2 de = PosicaoDe(Mensagens::kCliente);
            DispararEm(Mensagens::kGatilhoDoProcessado, de, e.valor,
                       AnguloAdiante(de, processado, 1.0f),
                       kAberturaPorDado * static_cast<float>(e.valor - 1), rapidez);
            mEsperandoRpc = false;
            break;
        }
        case Mensagens::Acontece::Estoura:
            // O timeout: os envelopes parados na porta estouram.
            for (const Envelope& env : mEnvelopes) {
                if (!env.paraNaPorta || !Vivo(env.p)) continue;
                anel(env.p->GetPosition());
                env.p->Kill();
            }
            mEstourou = true;
            break;
    }
}

void Vitor::MoverEnvelopes(const float u) {
    const float fundo = Campo().y + Mensagens::Fundo(RodadaDasMensagens(mRodadaDasMensagens));
    for (auto it = mEnvelopes.begin(); it != mEnvelopes.end();) {
        if (!Vivo(it->p)) { it = mEnvelopes.erase(it); continue; }
        float s = it->voo > 0.0f ? (u - it->saiu) / it->voo : 1.0f;
        if (it->paraNaPorta && s >= Mensagens::kNaPorta) {
            s = Mensagens::kNaPorta;
            PorCara(it->p, Mensagens::kCaraDoEsperando);
        }
        const Vector2 de = PosicaoDe(it->de);
        const Vector2 para = PosicaoDe(it->de == Mensagens::kCliente ? Mensagens::kServidor : Mensagens::kCliente);
        // Chegou: entra na caixa postal de quem recebe - o roteiro conta. Com a caixa cheia, ele e
        // descartado e estoura na porta.
        if (s >= 1.0f) {
            if (it->descartado) Estilhacar(para);
            it->p->Kill();
            it = mEnvelopes.erase(it);
            continue;
        }
        const Mensagens::Ponto q = Mensagens::NoArco({de.x, de.y}, {para.x, para.y}, s, fundo);
        it->p->SetPosition(Vector2(q.x, q.y));
        Parar(it->p);
        ++it;
    }
}

void Vitor::DesenharCanal() {
    if (!mLinhas) return;
    const float fundo = Campo().y + Mensagens::Fundo(RodadaDasMensagens(mRodadaDasMensagens));
    const Vector2 de = PosicaoDe(Mensagens::kCliente);
    const Vector2 para = PosicaoDe(Mensagens::kServidor);
    constexpr int kPedacos = 24;
    for (int i = 0; i < kPedacos; ++i) {
        const Mensagens::Ponto a = Mensagens::NoArco({de.x, de.y}, {para.x, para.y},
                                                     static_cast<float>(i) / kPedacos, fundo);
        const Mensagens::Ponto b = Mensagens::NoArco({de.x, de.y}, {para.x, para.y},
                                                     static_cast<float>(i + 1) / kPedacos, fundo);
        if (i % 2 == 0) mLinhas->Acrescentar(Vector2(a.x, a.y), Vector2(b.x, b.y), kCorDoCanal);
    }
}

void Vitor::EscreverOsNomesDosProcessos(const float u) {
    // Quem recebe sem esperar mostra a caixa postal - vermelha quando esta cheia, e o proximo envelope
    // estoura na porta: o cliente na assincrona, os dois no impasse depois do timeout.
    const Mensagens::Rodada rodada = RodadaDasMensagens(mRodadaDasMensagens);
    for (int processo = 0; processo < 2; ++processo) {
        EtiquetaDeCodigo* nome = mNomesDosProcessos[static_cast<size_t>(processo)];
        if (!nome) continue;
        nome->SetPosition(PosicaoDe(processo) + Vector2(0.0f, kAbaixoDoProcesso));
        const bool comCaixa = u >= 0.0f && ((rodada == Mensagens::Rodada::Assincrona && processo == Mensagens::kCliente) ||
                                            (rodada == Mensagens::Rodada::Impasse && mEstourou));
        if (!comCaixa) {
            nome->Escrever(Mensagens::Nome(processo));
            nome->Pintar(kMolduraDoProcesso, kFundoDoNome, kTintaDoProcesso);
            continue;
        }
        const int naCaixa = Mensagens::NaCaixa(mRoteiroDasMensagens, processo, u);
        nome->Escrever(Mensagens::Nome(processo) + " " + std::to_string(naCaixa) + "/" +
                       std::to_string(mPlanoDasMensagens.limiteDaCaixa));
        if (naCaixa >= mPlanoDasMensagens.limiteDaCaixa) nome->Pintar(kBloqueada, kFundoDaBloqueada, kBloqueada);
        else nome->Pintar(kMolduraDoProcesso, kFundoDoNome, kTintaDoProcesso);
    }
}

void Vitor::AtualizarMensagens() {
    mEnvelopes.erase(std::remove_if(mEnvelopes.begin(), mEnvelopes.end(),
                                    [](const Envelope& e) { return !Vivo(e.p); }), mEnvelopes.end());

    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Mensagens::kFaseDasMensagens && !EhClone();
    if (!aqui) {
        if (mNasMensagens) DesmontarMensagens();
        return;
    }
    // No fork ainda nao ha dois: os nomes e o canal so aparecem quando a nuvem se desfaz.
    if (mTempoNoFork >= 0.0f) return;
    if (!mNasMensagens) MontarMensagens();

    const float t = fsm->GetStateTime();
    if (t < Mensagens::kComeca) {
        EscreverOsNomesDosProcessos(-1.0f);
        return;
    }
    const int k = std::min(Mensagens::kRodadas - 1,
                           static_cast<int>((t - Mensagens::kComeca) / Mensagens::kPorRodada));
    if (k != mRodadaDasMensagens) ComecarRodadaDasMensagens(k);
    const float u = t - mInicioDasMensagens;
    mRelogioDasMensagens = u;

    while (mProximaMensagem < mRoteiroDasMensagens.size() && u >= mRoteiroDasMensagens[mProximaMensagem].quando) {
        const Mensagens::Evento& e = mRoteiroDasMensagens[mProximaMensagem++];
        if (e.o == Mensagens::Acontece::Envia && RodadaDasMensagens(k) == Mensagens::Rodada::Rpc) {
            mChamadaDaRpc = 0;
            for (size_t i = 0; i + 1 < mProximaMensagem; ++i) {
                if (mRoteiroDasMensagens[i].o == Mensagens::Acontece::Envia) ++mChamadaDaRpc;
            }
        }
        ExecutarMensagem(e);
    }
    MoverEnvelopes(u);
    DesenharCanal();
    EscreverOsNomesDosProcessos(u);

    // O placar: a caixa do cliente na assincrona.
    const Mensagens::Rodada rodada = RodadaDasMensagens(k);
    bool bloqueado = false;
    if (rodada == Mensagens::Rodada::Sincrona) {
        for (const Envelope& e : mEnvelopes) bloqueado = bloqueado || e.de == Mensagens::kCliente;
    } else if (rodada == Mensagens::Rodada::Rpc) {
        bloqueado = mEsperandoRpc;
    }
    TrocarAnuncio(Mensagens::kFaseDasMensagens,
             Mensagens::Placar(rodada, Mensagens::NaCaixa(mRoteiroDasMensagens, Mensagens::kCliente, u),
                               mChamadaDaRpc, bloqueado, mEstourou, mPlanoDasMensagens));
}
