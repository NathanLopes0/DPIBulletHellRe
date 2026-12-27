//
// A INF 216, prova 7: os poderes - o aluno escolhe um de tres, e o professor fica com o resto.
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    Vector2 Unitario(const Vector2 v, const Vector2 senao) {
        const float n = v.Length();
        return n > 1e-4f ? v * (1.0f / n) : senao;
    }

    Vector2 Girado(const Vector2 v, const float graus) {
        const float a = Math::ToRadians(graus);
        const float c = Math::Cos(a), s = Math::Sin(a);
        return Vector2(v.x * c - v.y * s, v.x * s + v.y * c);
    }
}

// ---- Prova 7: os poderes ----

void Ferreira::AtualizarPoderes(const float te, const float deltaTime) {
    using namespace TresPoderes;
    VarrerOAlto(te, 0.3f, 8.0f);
    AtualizarAsCapsulas(te);
    // Na escolha ele espera dentro de um escudo claro: nem atira, nem leva tiro - quem demora para
    // escolher nao ganha nada com isso.
    mSemLevarTiro = mEscolhaAcabou < 0.0f;
    if (mEscolhaAcabou < 0.0f) DesenharOEscudo(GetPosition(), 74.0f, kGuia);
    PoderesDoAluno(te, deltaTime);
    if (mSuprema) ComprarOConteudo(te);
    PoderesDoProfessor(te, deltaTime);
    AtirarComPoderes(te);
}

void Ferreira::AtualizarAsCapsulas(const float te) {
    using namespace TresPoderes;
    const JogosDigitais::Campo campo = CampoPuro();
    const std::vector<Player*> alunos = Jogadores();
    Battle* b = Batalha();
    if (!mCapsulasMontadas) {
        mCapsulasMontadas = true;
        const std::array<Poder, 3> tres = Sortear(mSorteio);
        for (size_t k = 0; k < mCapsulas.size(); ++k) {
            Capsula& c = mCapsulas[k];
            c = Capsula{};
            c.poder = tres[k];
            c.p = Peca(kGatilhoDaCapsula, LugarDaCapsula(static_cast<int>(k), te, campo), "Poder");
            // De enfeite: o tiro passa, e ninguem se machuca nela.
            if (c.p) c.p->DefinirEnfeite(true);
        }
    }

    // A escolha: quem encosta numa capsula pega a sua - uma por aluno.
    for (size_t k = 0; k < mCapsulas.size(); ++k) {
        Capsula& c = mCapsulas[k];
        if (c.dono >= 0 || !c.p) continue;
        const Vector2 onde = LugarDaCapsula(static_cast<int>(k), te, campo);
        c.p->SetPosition(onde);
        c.p->RenovarTempoDeVida();
        Parar(c.p);
        if (mEscolhaAcabou >= 0.0f) continue;
        for (size_t i = 0; i < alunos.size() && i < mPoderDoAluno.size(); ++i) {
            if (mPoderDoAluno[i]) continue;
            if ((alunos[i]->GetPosition() - onde).Length() > kRaioDaCapsula + RaioDe(alunos[i])) continue;
            c.dono = static_cast<int>(i);
            c.pegaEm = te;
            c.de = onde;
            mPoderDoAluno[i] = c.poder;
            if (b) b->Faiscar(onde, Hud::Faisca::Coleta);
            TocarSom("toque.wav");
            break;
        }
    }

    // A escolha acaba quando todos pegaram a sua, ou quando o tempo dela passa: o que sobrou e dele.
    if (mEscolhaAcabou < 0.0f) {
        bool todos = !alunos.empty();
        for (size_t i = 0; i < alunos.size() && i < mPoderDoAluno.size(); ++i) todos = todos && mPoderDoAluno[i].has_value();
        if (todos || te >= kFimDaEscolha) {
            mEscolhaAcabou = te;
            mPoderesDeleDesde = mRelogio + kVooDaCapsula;
            for (size_t k = 0; k < mCapsulas.size(); ++k) {
                Capsula& c = mCapsulas[k];
                if (c.dono >= 0) continue;
                c.dono = 2;
                c.pegaEm = te;
                c.de = c.p ? c.p->GetPosition() : LugarDaCapsula(static_cast<int>(k), te, campo);
                mPoderesDoProfessor.push_back(c.poder);
            }
            mProximoAnel = te + kRespiro;
            mProximoLeque = te + kRespiro + 0.6f;
            mProximoTiroDoDroneDele = te + kRespiro;
            TocarSom("sinal.wav");
        }
    }

    // O voo: a capsula pega vai ate o dono e some nele.
    for (size_t k = 0; k < mCapsulas.size(); ++k) {
        Capsula& c = mCapsulas[k];
        if (c.dono < 0 || !c.p) continue;
        const auto i = static_cast<size_t>(c.dono);
        const Vector2 para = c.dono < 2 && i < alunos.size() ? alunos[i]->GetPosition() : GetPosition();
        const float s = te - c.pegaEm;
        if (s >= kVooDaCapsula) {
            if (b) b->Faiscar(para, Hud::Faisca::Coleta);
            Matar(c.p);
            continue;
        }
        c.p->SetPosition(NoVoo(c.de, para, s));
        c.p->RenovarTempoDeVida();
        Parar(c.p);
    }

    // O desenho: a luz de cada capsula e o nome do poder em cima - so enquanto ela espera um dono.
    for (size_t k = 0; k < mCapsulas.size(); ++k) {
        const Capsula& c = mCapsulas[k];
        EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDosPoderes, k, 170, 26);
        if (!c.p || c.dono >= 0) {
            if (e) e->Mostrar(false);
            if (c.p) DesenharACapsula(c.p->GetPosition(), c.poder, 0.5f);
            continue;
        }
        const Vector2 onde = c.p->GetPosition();
        DesenharACapsula(onde, c.poder, 1.0f);
        if (e) {
            e->Pintar(kOuro, SDL_Color{10, 12, 24, 225}, SDL_Color{255, 236, 170, 255});
            Escrever(e, NomeDo(c.poder), onde + Vector2(0.0f, -50.0f));
        }
    }
}

void Ferreira::ComprarOConteudo(const float te) {
    using namespace TresPoderes;
    if (mEscolhaAcabou < 0.0f || te < mEscolhaAcabou + kVooDaCapsula) return;
    if (mComprouEm < 0.0f) {
        mComprouEm = te;
        const Poder novo = ConteudoAdicional(mSorteio, {mCapsulas[0].poder, mCapsulas[1].poder, mCapsulas[2].poder});
        mPoderesDoProfessor.push_back(novo);
        mConteudo = std::string("CONTEÚDO ADICIONAL: ") + NomeDo(novo);
        if (Battle* b = Batalha()) b->Faiscar(GetPosition(), Hud::Faisca::Coleta);
        TocarSom("powerup.wav");
    }
    EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDosPoderes, mCapsulas.size(), 380, 30);
    if (!e) return;
    if (te - mComprouEm >= kAvisoDoConteudo) {
        e->Mostrar(false);
        return;
    }
    e->Pintar(kDoProfessor, SDL_Color{34, 10, 14, 230}, SDL_Color{255, 214, 190, 255});
    Escrever(e, mConteudo, GetPosition() + Vector2(0.0f, 92.0f));
}

float Ferreira::InicioDoPoderDoAluno(const size_t aluno) const {
    for (const Capsula& c : mCapsulas) {
        if (c.dono == static_cast<int>(aluno)) return c.pegaEm + TresPoderes::kVooDaCapsula;
    }
    return -1.0f;
}

bool Ferreira::ProfessorTem(const TresPoderes::Poder p) const {
    return std::find(mPoderesDoProfessor.begin(), mPoderesDoProfessor.end(), p) != mPoderesDoProfessor.end();
}

bool Ferreira::AlunoTem(const size_t aluno, const TresPoderes::Poder p) const {
    return aluno < mPoderDoAluno.size() && mPoderDoAluno[aluno] == p;
}

bool Ferreira::EscudoDoProfessor() const {
    if (mFase != TresPoderes::kFase || mPoderesDeleDesde < 0.0f || mRelogio < mPoderesDeleDesde) return false;
    return ProfessorTem(TresPoderes::Poder::Escudo) && TresPoderes::EscudoLigado(mRelogio - mPoderesDeleDesde);
}

std::optional<TresPoderes::Poder> Ferreira::PoderDoAluno(const size_t aluno) const {
    if (aluno >= mPoderDoAluno.size()) return std::nullopt;
    return mPoderDoAluno[aluno];
}

std::optional<Vector2> Ferreira::LugarDoPiloto(const Vector2 aluno) const {
    if (mVestido) return LugarNoMotor(aluno);
    if (mSuprema && mFase == RegrasTrocadas::kFaseDoFogoAmigo) return MacaDoPiloto(aluno);
    // Na escolha, a capsula mais perto que ainda espera um dono.
    if (mFase != TresPoderes::kFase || !mCapsulasMontadas || mEscolhaAcabou >= 0.0f) return std::nullopt;
    std::optional<Vector2> melhor;
    for (const Capsula& c : mCapsulas) {
        if (c.dono >= 0 || !c.p) continue;
        const Vector2 onde = c.p->GetPosition();
        if (!melhor || (onde - aluno).Length() < (*melhor - aluno).Length()) melhor = onde;
    }
    return melhor;
}

void Ferreira::TiroExtra(Player& aluno, const Vector2 onde, const Vector2 rumo) {
    if (PlayerProjectile* t = aluno.DispararExtra(onde, rumo)) mTirosVistos.insert(t->Id());
}

void Ferreira::PoderesDoAluno(const float te, const float deltaTime) {
    using namespace TresPoderes;
    Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    const std::vector<Player*> alunos = Jogadores();
    const JogosDigitais::Campo campo = CampoPuro();
    // Os tiros a mais ficam para depois da volta pelos tiros: pedi-los no meio dela mexeria no vetor.
    struct Pedido {
        Player* aluno = nullptr;
        Vector2 onde;
        Vector2 rumo;
    };
    std::vector<Pedido> pedidos;
    std::array<bool, 2> valendo{};

    for (size_t i = 0; i < alunos.size() && i < mPoderDoAluno.size(); ++i) {
        Player* a = alunos[i];
        const float desde = InicioDoPoderDoAluno(i);
        if (!mPoderDoAluno[i] || desde < 0.0f || te < desde) continue;
        valendo[i] = true;
        const float s = te - desde;
        switch (*mPoderDoAluno[i]) {
            case Poder::TiroDuplo:
                // O reforco do Elixir: duas duvidas lado a lado, na cor do aluno.
                a->Reforcar(0.25f, kDoAluno, SDL_Color{kDoAluno.r, kDoAluno.g, kDoAluno.b, 90});
                break;
            case Poder::Escudo:
                // Invencivel em ciclos: o tiro que encosta no escudo some (Colisoes::Escudo).
                if (EscudoLigado(s)) {
                    a->Proteger(kEscudo - std::fmod(s, kCicloDoEscudo));
                    DesenharOEscudo(a->GetPosition(), 40.0f, kDoAluno);
                }
                break;
            case Poder::Drone: {
                const Vector2 d = LugarDoDrone(a->GetPosition(), s);
                DesenharODrone(d, kDoAluno);
                if (te >= mProximoTiroDoDrone[i]) {
                    mProximoTiroDoDrone[i] = te + kTiroDoDroneDoAluno;
                    pedidos.push_back({a, d, Unitario(GetPosition() - d, Vector2(0.0f, -1.0f))});
                }
                break;
            }
            default:
                break;
        }
    }

    // Os tiros do aluno: o novo ganha o que o poder do dono da na hora (o leque, o gigante); o que ja
    // anda, o que o guia (o teleguiado, o ricochete).
    if (gerente) {
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
            size_t i = 0;
            while (i < alunos.size() && alunos[i] != tiro->Dono()) ++i;
            if (i >= alunos.size() || i >= mPoderDoAluno.size() || !valendo[i]) continue;
            const Poder poder = *mPoderDoAluno[i];
            auto* corpo = tiro->GetComponent<RigidBodyComponent>();
            if (mTirosVistos.insert(tiro->Id()).second) {
                if (poder == Poder::Gigante) tiro->SetScale(tiro->GetScale() * kGiganteDoAluno);
                if (poder == Poder::Leque && corpo) {
                    const Vector2 rumo = Unitario(corpo->GetVelocity(), Vector2(0.0f, -1.0f));
                    for (int k = 1; k <= (kTirosDoLeque - 1) / 2; ++k) {
                        for (const float lado : {-1.0f, 1.0f}) {
                            pedidos.push_back({alunos[i], tiro->GetPosition(),
                                               Girado(rumo, lado * kAberturaDoLeque * static_cast<float>(k))});
                        }
                    }
                }
                continue;
            }
            if (!corpo) continue;
            if (poder == Poder::Teleguiado) {
                corpo->SetVelocity(Guiar(tiro->GetPosition(), corpo->GetVelocity(), GetPosition(), kGiroDoAluno * deltaTime));
            } else if (poder == Poder::Ricochete) {
                int& quiques = mQuiquesDoAluno[tiro->Id()];
                if (quiques < kQuiquesDoAluno) {
                    const Vector2 v = corpo->GetVelocity();
                    const Vector2 nova = Quicar(tiro->GetPosition(), v, campo, true, true, false);
                    if (nova.x != v.x || nova.y != v.y) {
                        ++quiques;
                        corpo->SetVelocity(nova);
                        if (b) b->Faiscar(tiro->GetPosition(), Hud::Faisca::Acerto);
                    }
                }
            }
        }
    }
    for (const Pedido& p : pedidos) TiroExtra(*p.aluno, p.onde, p.rumo);
}

void Ferreira::MarcarComPoder(BossProjectile* p, const float te) {
    using namespace TresPoderes;
    if (!p) return;
    if (ProfessorTem(Poder::Gigante)) p->SetScale(p->GetScale() * kGiganteDoProfessor);
    if (ProfessorTem(Poder::Teleguiado) || ProfessorTem(Poder::Ricochete)) mTirosComPoder.push_back({p, te, 0});
}

void Ferreira::PoderesDoProfessor(const float te, const float deltaTime) {
    using namespace TresPoderes;
    if (mEscolhaAcabou < 0.0f || te < mEscolhaAcabou + kVooDaCapsula) return;
    const float s = te - mEscolhaAcabou - kVooDaCapsula;
    const JogosDigitais::Campo campo = CampoPuro();
    if (EscudoDoProfessor()) DesenharOEscudo(GetPosition(), 74.0f, kDoProfessor);
    if (ProfessorTem(Poder::Drone)) {
        const Vector2 d = LugarDoDrone(GetPosition(), s);
        DesenharODrone(d, kDoProfessor);
        if (te >= mProximoTiroDoDroneDele) {
            mProximoTiroDoDroneDele = te + kTiroDoDroneDoProfessor;
            const Vector2 rumo = Unitario(PosicaoDoAluno() - d, Vector2(0.0f, 1.0f));
            MarcarComPoder(Um(kGatilhoDoDrone, d, "Tiro", rumo * (mDegrauDosPoderes.velocidade + 40.0f)), te);
            SomDoDisparo();
        }
    }
    // Os tiros dele: o teleguiado vira para o aluno no comeco; o ricochete quica uma vez.
    for (TiroComPoder& t : mTirosComPoder) {
        if (!Vivo(t.p)) continue;
        Vector2 v = VelocidadeDe(t.p);
        if (ProfessorTem(Poder::Teleguiado) && te - t.nasceu < kCacaDoProfessor) {
            v = Guiar(t.p->GetPosition(), v, PosicaoDoAluno(), kGiroDoProfessor * deltaTime);
        }
        if (ProfessorTem(Poder::Ricochete) && t.quiques < kQuiquesDoProfessor) {
            const Vector2 nova = Quicar(t.p->GetPosition(), v, campo, true, false, true);
            if (nova.x != v.x || nova.y != v.y) {
                ++t.quiques;
                v = nova;
            }
        }
        Andar(t.p, v);
    }
}

void Ferreira::AtirarComPoderes(const float te) {
    using namespace TresPoderes;
    const Degrau& g = mDegrauDosPoderes;
    if (mEscolhaAcabou < 0.0f || te < mEscolhaAcabou + kRespiro) return;
    const bool leque = ProfessorTem(Poder::Leque);
    const float abertura = leque ? 56.0f : 28.0f;
    const auto marcar = [this, te](const std::vector<BossProjectile*>& ps) {
        for (BossProjectile* p : ps) MarcarComPoder(p, te);
    };
    if (te >= mProximoAnel) {
        mProximoAnel = te + g.entreAneis;
        const int n = leque ? static_cast<int>(std::lround(static_cast<float>(g.tirosDoAnel) * kAnelDoLeque)) : g.tirosDoAnel;
        marcar(Anel(kGatilhoDoAnel, n, g.velocidade, "Tiro"));
    }
    if (te >= mProximoLeque) {
        mProximoLeque = te + g.entreLeques;
        marcar(Leque(kGatilhoDoTiro, g.tirosDoLeque, abertura, g.velocidade + 60.0f, "Tiro"));
        // O tiro duplo dele: o mesmo leque de novo, logo depois.
        if (ProfessorTem(Poder::TiroDuplo)) mSegundoLeque = te + kSegundoLeque;
    }
    if (mSegundoLeque >= 0.0f && te >= mSegundoLeque) {
        mSegundoLeque = -1.0f;
        marcar(Leque(kGatilhoDoTiro, g.tirosDoLeque, abertura, g.velocidade + 60.0f, "Tiro"));
    }
}

// ---- O desenho dos poderes ----

void Ferreira::DesenharACapsula(const Vector2 onde, const TresPoderes::Poder /*p*/, const float luz) {
    const auto a = static_cast<Uint8>(std::clamp(luz, 0.0f, 1.0f) * 220.0f);
    const float pulso = 3.0f * Math::Sin(mRelogio * 6.0f);
    Circulo(onde, TresPoderes::kRaioDaCapsula + pulso, SDL_Color{kOuro.r, kOuro.g, kOuro.b, a}, 24);
    Circulo(onde, TresPoderes::kRaioDaCapsula - 7.0f, SDL_Color{255, 244, 200, static_cast<Uint8>(a / 3)}, 20);
}

void Ferreira::DesenharODrone(const Vector2 onde, const SDL_Color cor) {
    // Um quadricoptero de bolso: o corpo, os bracos e as helices que piscam.
    Preencher(onde - Vector2(7.0f, 4.0f), onde + Vector2(7.0f, 4.0f), cor);
    const bool gira = Math::Sin(mRelogio * 40.0f) > 0.0f;
    for (const float lado : {-1.0f, 1.0f}) {
        const Vector2 helice = onde + Vector2(lado * 12.0f, -7.0f);
        Linha(onde + Vector2(lado * 6.0f, -2.0f), helice, cor);
        const float meia = gira ? 7.0f : 4.0f;
        Linha(helice - Vector2(meia, 0.0f), helice + Vector2(meia, 0.0f), cor);
    }
}

void Ferreira::DesenharOEscudo(const Vector2 onde, const float raio, const SDL_Color cor) {
    Circulo(onde, raio + 2.0f * Math::Sin(mRelogio * 8.0f), cor, 28);
    Circulo(onde, raio - 6.0f, SDL_Color{cor.r, cor.g, cor.b, static_cast<Uint8>(cor.a / 3)}, 28);
}
