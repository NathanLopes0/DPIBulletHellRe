//
// O poder do orientador em campo: um objeto por poder.
//

#include "PoderEmCampo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Orientador.h"
#include "../Player/Player.h"
#include "../Player/PlayerProjectile.h"
#include "../Teachers/Boss.h"
#include "../Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Scenes/Battle/Battle.h"
#include "../../Scenes/Battle/ProjectileManager.h"

namespace {

    /// As folhas das figuras dos poderes, cada uma da batalha do professor.
    constexpr const char* kFolhaDaCapivara = "Teachers/Projectiles/DPIBHSallesCapivarona";
    constexpr const char* kFolhaDosAgentes = "Teachers/Projectiles/DPIBHJulioToken";
    constexpr const char* kFolhaDaBala = "Teachers/Projectiles/DPIBHMariaLuciaRequisito";
    constexpr int kQuadroDaBala = 44;
    constexpr const char* kFolhaDoCaramelo = "Teachers/Projectiles/DPIBHMauroBalas";

    /// O tiro do hlt: o tiro guardado ainda e o mesmo se a idade bate.
    constexpr float kFolgaDaIdade = 0.15f;

    /// O pool recicla o projetil: o ponteiro guardado ('p') so e o mesmo tiro se ainda esta ativo e a idade
    /// dele bate com a que tinha ('idade') quando foi guardado ('desde').
    template <typename Guardado>
    bool Mesmo(const Orientador& o, const Guardado& c) {
        if (!c.p || c.p->GetState() != ActorState::Active) return false;
        return std::fabs(c.p->TempoDeVida() - (c.idade + (o.Tempo() - c.desde))) <= kFolgaDaIdade;
    }

    /// As figuras de um poder (a capivara, os agentes) saem quando ele acaba.
    void Desfazer(std::vector<Actor*>& figuras) {
        for (Actor* f : figuras) if (f) f->SetState(ActorState::Destroy);
        figuras.clear();
    }

    // ---- Andre: os lacos aninhados ----

    class Matriz final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            mProxima = 0;
            mInicio = o.Tempo();
        }
        void Atualizar(Orientador& o, Battle& batalha, float, bool) override {
            // for (i) for (j): a matriz sai linha por linha, centrada no aluno - quem esta embaixo do
            // Hugo acerta a matriz inteira.
            const int total = o.Descricao().tiros;
            if (mProxima < 0 || mProxima >= total || !batalha.Chefe()) return;
            const Vector2 aluno = o.PosicaoDoAluno();
            while (mProxima < total) {
                const Poder::Celula c = Poder::CelulaDaMatriz(mProxima);
                if (o.Tempo() - mInicio < c.quando) break;
                ++mProxima;
                Golpe::Tiro tiro;
                tiro.velocidade = Poder::kVelocidadeDaMatriz;
                o.Disparar(batalha, tiro, Vector2(aluno.x + c.dx, aluno.y - kAcimaDoAluno), Vector2(0.0f, -1.0f));
            }
        }
    private:
        static constexpr float kAcimaDoAluno = 34.0f;
        int mProxima = -1;
        float mInicio = 0.0f;
    };

    // ---- Salles: a pilha ----

    class Pilha final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2& aluno, const Vector2&) override {
            Desfazer(mFiguras);
            Actor* capivara = o.Figura(kFolhaDaCapivara, {0, 1, 2, 3}, 1.2f);
            if (auto* anim = capivara->GetComponent<DrawAnimatedComponent>()) anim->AddAnimation("Volta", {4, 5, 6, 7});
            capivara->SetPosition(Vector2(aluno.x, aluno.y + 10.0f));
            mFiguras.push_back(capivara);
            mPilha = 0;
            mTransbordou = false;
        }
        void Atualizar(Orientador& o, Battle& batalha, const float deltaTime, const bool ativo) override {
            if (mFiguras.empty() || !mFiguras.front()) return;
            Boss* chefe = batalha.Chefe();
            if (!chefe) {
                Desfazer(mFiguras);
                return;
            }
            // A capivara anda embaixo do aluno.
            const Vector2 aluno = o.PosicaoDoAluno();
            Actor* c = mFiguras.front();
            const float dx = aluno.x - c->GetPosition().x;
            const float passo = std::clamp(dx, -Poder::kRapidezDaCapivara * deltaTime,
                                           Poder::kRapidezDaCapivara * deltaTime);
            c->SetPosition(Vector2(c->GetPosition().x + passo, aluno.y + 10.0f));
            if (auto* anim = c->GetComponent<DrawAnimatedComponent>()) {
                const char* rumo = dx < -2.0f ? "Volta" : "Anda";
                if (anim->GetAnimation() != rumo) anim->SetAnimation(rumo);
            }

            if (ativo) {
                // Push: o que encosta nela entra na pilha. Cheia, e stack overflow - ela devolve ja.
                for (BossProjectile* p : o.TirosSoltos(batalha)) {
                    if (mPilha >= Poder::kMaiorPilha) break;
                    if (!Poder::NoAlcance(c->GetPosition(), p->GetPosition(), o.Descricao().raio)) continue;
                    p->Kill();
                    ++mPilha;
                }
                if (mPilha >= Poder::kMaiorPilha) mTransbordou = true;
            }
            if (mPilha == 0) mTransbordou = false;
            if (mPilha > 0 && (!ativo || mTransbordou)) {
                // Pop: o ultimo que entrou sai primeiro, e vai no Hugo.
                if (o.Tempo() >= mProximoPop) {
                    mProximoPop = o.Tempo() + o.Descricao().intervalo;
                    const Vector2 topo = Topo(*c, mPilha - 1);
                    --mPilha;
                    o.Disparar(batalha, Golpe::Tiro{}, topo, Golpe::Rumo(topo, chefe->GetPosition(), 0.0f));
                }
            } else if (!ativo) {
                Desfazer(mFiguras);
                return;
            }

            // A pilha, ao lado dela: um bloco por tiro.
            for (int b = 0; b < mPilha; ++b) {
                const Vector2 m = Topo(*c, b);
                const Vector2 a(m.x - kLarguraDoBloco / 2.0f, m.y - kAlturaDoBloco / 2.0f);
                const Vector2 z(m.x + kLarguraDoBloco / 2.0f, m.y + kAlturaDoBloco / 2.0f);
                o.Tracar(a, Vector2(z.x, a.y), kCorDaPilha);
                o.Tracar(Vector2(z.x, a.y), z, kCorDaPilha);
                o.Tracar(z, Vector2(a.x, z.y), kCorDaPilha);
                o.Tracar(Vector2(a.x, z.y), a, kCorDaPilha);
                o.Tracar(Vector2(a.x, m.y), Vector2(z.x, m.y), kCorDaPilha);
            }
        }
    private:
        static constexpr float kLarguraDoBloco = 24.0f;
        static constexpr float kAlturaDoBloco = 9.0f;
        static constexpr float kAoLado = 58.0f;
        static constexpr SDL_Color kCorDaPilha{255, 196, 92, 255};

        /// O meio do bloco 'b' da pilha (0 e o de baixo).
        static Vector2 Topo(const Actor& capivara, const int b) {
            return Vector2(capivara.GetPosition().x + kAoLado,
                           capivara.GetPosition().y + 6.0f - static_cast<float>(b) * (kAlturaDoBloco + 2.0f));
        }

        std::vector<Actor*> mFiguras;
        int mPilha = 0;
        bool mTransbordou = false;
        float mProximoPop = 0.0f;
    };

    // ---- Ricardo: hlt ----

    class Congelar final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            mCongelados.clear();
            mJaCongelados.clear();
            // O chefe para junto (Boss::Congelar).
            for (Boss* corpo : batalha.Corpos()) {
                if (corpo) corpo->Congelar(o.Descricao().duracao);
            }
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            if (!ativo && !mCongelados.empty()) {
                for (const Congelado& c : mCongelados) {
                    if (!Mesmo(o, c)) continue;
                    if (auto* rb = c.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(c.velocidade);
                }
                mCongelados.clear();
                mJaCongelados.clear();
            }
            if (!ativo || !batalha.Chefe()) return;
            // Hlt: todo tiro solto para onde esta - os que nascem tambem.
            for (BossProjectile* p : o.TirosSoltos(batalha)) {
                if (mJaCongelados.insert(p).second) {
                    auto* rb = p->GetComponent<RigidBodyComponent>();
                    mCongelados.push_back({p, p->GetPosition(), rb ? rb->GetVelocity() : Vector2::Zero,
                                           p->TempoDeVida(), o.Tempo()});
                }
            }
            for (const Congelado& c : mCongelados) {
                if (!Mesmo(o, c)) continue;
                c.p->SetPosition(c.posicao);
                if (auto* rb = c.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
            }
        }
    private:
        struct Congelado {
            BossProjectile* p = nullptr;
            Vector2 posicao;
            Vector2 velocidade;
            float idade = 0.0f;
            float desde = 0.0f;
        };
        std::vector<Congelado> mCongelados;
        std::unordered_set<const BossProjectile*> mJaCongelados;
    };

    // ---- Thiago: a transacao ----

    class Transacao final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            // BEGIN: a nota de agora e o ponto de volta. Se a fase que decide acabar antes do fim, a
            // transacao fecha la (Battle::FecharPendencias): a nota que decide ja e a certa.
            mMarca = batalha.MarcarNota();
            mAberta = true;
            batalha.DeixarPendencia([this, &o, &batalha] { Fechar(o, batalha); });
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            if (!mAberta) return;
            if (!ativo) {
                batalha.DeixarPendencia(nullptr);
                Fechar(o, batalha);
                return;
            }
            // O bloco aberto: uma moldura tracejada em volta de cada aluno.
            for (const Player* aluno : batalha.Jogadores()) {
                if (!aluno) continue;
                const Vector2 p = aluno->GetPosition();
                const float fase = std::fmod(o.Tempo() * 40.0f, 2.0f * kTraco);
                for (float d = -kMeiaMoldura - fase; d < kMeiaMoldura; d += 2.0f * kTraco) {
                    const float a = std::max(-kMeiaMoldura, d), z = std::min(kMeiaMoldura, d + kTraco);
                    if (z <= a) continue;
                    o.Tracar(p + Vector2(a, -kMeiaMoldura), p + Vector2(z, -kMeiaMoldura), kCorDaTransacao);
                    o.Tracar(p + Vector2(a, kMeiaMoldura), p + Vector2(z, kMeiaMoldura), kCorDaTransacao);
                    o.Tracar(p + Vector2(-kMeiaMoldura, a), p + Vector2(-kMeiaMoldura, z), kCorDaTransacao);
                    o.Tracar(p + Vector2(kMeiaMoldura, a), p + Vector2(kMeiaMoldura, z), kCorDaTransacao);
                }
            }
        }
    private:
        static constexpr float kMeiaMoldura = 44.0f;
        static constexpr float kTraco = 8.0f;
        static constexpr SDL_Color kCorDaTransacao{120, 220, 255, 230};

        /// O fim: ROLLBACK se a nota caiu (e os tiros do Hugo voltam por onde vieram), COMMIT se nao.
        void Fechar(Orientador& o, Battle& batalha) {
            if (!mAberta) return;
            mAberta = false;
            if (batalha.DesfazerNota(mMarca)) {
                for (BossProjectile* p : o.TirosSoltos(batalha)) {
                    if (auto* rb = p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(rb->GetVelocity() * -1.0f);
                }
            }
        }

        Nota::Conta::Marca mMarca;
        bool mAberta = false;
    };

    // ---- Luizinho: try / catch ----

    class TryCatch final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            mCapturas = 0;
            mPendentes.clear();
            batalha.CapturarAcertos(o.Descricao().duracao, [this](Player& aluno) {
                mPendentes.push_back(aluno.GetPosition());
            });
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            // Cada acerto capturado: o catch nao deixa a nota cair, e o finally responde com um leque.
            const Boss* chefe = batalha.Chefe();
            const int n = o.Descricao().tiros;
            for (const Vector2& de : mPendentes) {
                ++mCapturas;
                if (!chefe) continue;
                for (int k = 0; k < n; ++k) {
                    const float desvio = Poder::DesvioNoLeque(k, n, Poder::kAberturaDoFinally);
                    o.Disparar(batalha, Golpe::Tiro{}, de, Golpe::Rumo(de, chefe->GetPosition(), desvio),
                               Poder::kFolhaDasMaterias, Poder::QuadroDaMateria(Golpe::Materia::Luizinho), 1.0f);
                }
            }
            mPendentes.clear();
            if (!ativo) return;
            // As chaves do bloco, em volta de cada aluno.
            for (const Player* aluno : batalha.Jogadores()) {
                if (!aluno) continue;
                const Vector2 p = aluno->GetPosition();
                for (const float lado : {-1.0f, 1.0f}) {
                    const float x = p.x + lado * kAoLado;
                    o.Tracar(Vector2(x - lado * 8.0f, p.y - kMeiaAltura), Vector2(x, p.y - kMeiaAltura + 8.0f), kCorDoTry);
                    o.Tracar(Vector2(x, p.y - kMeiaAltura + 8.0f), Vector2(x, p.y - 6.0f), kCorDoTry);
                    o.Tracar(Vector2(x, p.y - 6.0f), Vector2(x + lado * 7.0f, p.y), kCorDoTry);
                    o.Tracar(Vector2(x + lado * 7.0f, p.y), Vector2(x, p.y + 6.0f), kCorDoTry);
                    o.Tracar(Vector2(x, p.y + 6.0f), Vector2(x, p.y + kMeiaAltura - 8.0f), kCorDoTry);
                    o.Tracar(Vector2(x, p.y + kMeiaAltura - 8.0f), Vector2(x - lado * 8.0f, p.y + kMeiaAltura), kCorDoTry);
                }
            }
        }
    private:
        static constexpr float kAoLado = 40.0f;
        static constexpr float kMeiaAltura = 44.0f;
        static constexpr SDL_Color kCorDoTry{150, 235, 150, 240};

        int mCapturas = 0;
        std::vector<Vector2> mPendentes;
    };

    // ---- Vladimir: o automato rejeita ----

    class Converter final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2& aluno, const Vector2& alvo) override {
            // O automato rejeita o que esta perto, e cada um volta como tiro nosso.
            const int quadroDele = Poder::QuadroDaMateria(Golpe::Materia::Vladimir);
            for (BossProjectile* p : o.TirosSoltos(batalha)) {
                if (!Poder::NoAlcance(aluno, p->GetPosition(), o.Descricao().raio)) continue;
                const Vector2 de = p->GetPosition();
                p->Kill();
                o.Disparar(batalha, Golpe::Tiro{}, de, Golpe::Rumo(de, alvo, 0.0f), Poder::kFolhaDasMaterias,
                           quadroDele, 1.0f);
            }
            o.AbrirAnel();
        }
    };

    // ---- Arroyo: a busca binaria ----

    class BuscaBinaria final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            mInicio = o.Tempo();
            mPasso = 0;
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            // A cada passo some a metade dos tiros do Hugo, a mais perto do aluno: n, n/2, n/4...
            if (!ativo || mPasso >= o.Descricao().tiros) return;
            if (o.Tempo() - mInicio < static_cast<float>(mPasso) * o.Descricao().intervalo) return;
            ++mPasso;
            std::vector<BossProjectile*> tiros = o.TirosSoltos(batalha);
            const Vector2 aluno = o.PosicaoDoAluno();
            std::sort(tiros.begin(), tiros.end(), [&](const BossProjectile* a, const BossProjectile* b) {
                return (a->GetPosition() - aluno).LengthSq() < (b->GetPosition() - aluno).LengthSq();
            });
            const int leva = Poder::LevaNoPasso(static_cast<int>(tiros.size()));
            for (int k = 0; k < leva; ++k) tiros[static_cast<size_t>(k)]->Kill();
            o.AbrirAnel();
        }
    private:
        float mInicio = 0.0f;
        int mPasso = 0;
    };

    // ---- Daniel: as k-medias ----

    class KMedias final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            // Na hora e a cada kEntreRodadasDasKMedias segundos, kRodadasDasKMedias vezes.
            mRodadas = 0;
            Agrupar(o, batalha);
        }
        void Agrupar(Orientador& o, Battle& batalha) {
            // Os tiros do Hugo em campo viram grupos, e cada grupo vira um tiro so, no centroide: o
            // mais perto dele fica, la, e os outros somem. Antes, por um instante, eles param, cada
            // um ligado por uma linha ao centroide do grupo dele, e sao puxados ate la (Atualizar).
            Terminar();
            ++mRodadas;
            mProximaRodada = o.Tempo() + Poder::kEntreRodadasDasKMedias;
            std::vector<BossProjectile*> tiros = o.TirosSoltos(batalha);
            std::vector<Vector2> pontos;
            for (const BossProjectile* p : tiros) pontos.push_back(p->GetPosition());
            std::vector<int> grupos;
            const std::vector<Vector2> centros = Poder::KMedias(pontos, o.Descricao().tiros, grupos);
            std::vector<int> fica(centros.size(), -1);
            std::vector<float> perto(centros.size(), std::numeric_limits<float>::max());
            for (size_t k = 0; k < tiros.size(); ++k) {
                const int g = grupos[k];
                if (g < 0) continue;
                const float d = (pontos[k] - centros[static_cast<size_t>(g)]).LengthSq();
                if (d < perto[static_cast<size_t>(g)]) {
                    perto[static_cast<size_t>(g)] = d;
                    fica[static_cast<size_t>(g)] = static_cast<int>(k);
                }
            }
            mCentros = centros;
            mInicio = o.Tempo();
            for (size_t k = 0; k < tiros.size(); ++k) {
                Membro m;
                m.p = tiros[k];
                m.grupo = grupos[k];
                m.de = tiros[k]->GetPosition();
                m.idade = tiros[k]->TempoDeVida();
                m.fica = m.grupo >= 0 && fica[static_cast<size_t>(m.grupo)] == static_cast<int>(k);
                if (auto* rb = tiros[k]->GetComponent<RigidBodyComponent>()) {
                    m.velocidade = rb->GetVelocity();
                    rb->SetVelocity(Vector2::Zero);
                }
                mMembros.push_back(m);
            }
            mAtivo = !tiros.empty();
        }
        void Atualizar(Orientador& o, Battle& batalha, float, bool) override {
            if (!mAtivo && mRodadas > 0 && mRodadas < Poder::kRodadasDasKMedias && o.Tempo() >= mProximaRodada) {
                Agrupar(o, batalha);
            }
            if (!mAtivo) return;
            const float t = o.Tempo() - mInicio;
            const float u = std::clamp(t / Poder::kJuntaDasKMedias, 0.0f, 1.0f);
            const float suave = Math::Suave(u);
            for (const Membro& m : mMembros) {
                if (!Vivo(o, m) || m.grupo < 0) continue;
                const Vector2 c = mCentros[static_cast<size_t>(m.grupo)];
                const Vector2 agora = m.de + (c - m.de) * suave;
                m.p->SetPosition(agora);
                if (auto* rb = m.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
                // A atribuicao: cada tiro ligado ao centroide do grupo dele, na cor do grupo.
                if (!m.fica) o.Tracar(agora, c, Cor(m.grupo, 1.0f - 0.5f * u));
            }
            // O centroide: um losango na cor do grupo, que fecha enquanto o grupo chega.
            for (size_t g = 0; g < mCentros.size(); ++g) {
                const float r = 14.0f - 6.0f * u;
                const Vector2 c = mCentros[g];
                const Vector2 pontas[4] = {c + Vector2(r, 0.0f), c + Vector2(0.0f, r), c + Vector2(-r, 0.0f), c + Vector2(0.0f, -r)};
                for (int k = 0; k < 4; ++k) o.Tracar(pontas[k], pontas[(k + 1) % 4], Cor(static_cast<int>(g), 1.0f));
            }
            if (t < Poder::kJuntaDasKMedias) return;
            // O grupo vira um tiro so: o que fica segue do centroide, com a velocidade dele.
            for (const Membro& m : mMembros) {
                if (!Vivo(o, m)) continue;
                if (!m.fica) {
                    m.p->Kill();
                    continue;
                }
                m.p->SetPosition(mCentros[static_cast<size_t>(m.grupo)]);
                if (auto* rb = m.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(m.velocidade);
            }
            o.AbrirAnel();
            Terminar();
        }
    private:
        struct Membro {
            BossProjectile* p = nullptr;
            int grupo = -1;
            Vector2 de;
            Vector2 velocidade;
            float idade = 0.0f;
            bool fica = false;
        };
        /// O pool recicla o projetil: o guardado so e o mesmo tiro se esta ativo e a idade bate.
        [[nodiscard]] bool Vivo(const Orientador& o, const Membro& m) const {
            if (!m.p || m.p->GetState() != ActorState::Active) return false;
            return std::fabs(m.p->TempoDeVida() - (m.idade + (o.Tempo() - mInicio))) <= kFolgaDaIdade;
        }
        /// As cores dos grupos, as das especies do Daniel: fogo, agua, planta e eletrico.
        static SDL_Color Cor(const int g, const float opacidade) {
            static constexpr SDL_Color kCores[4] = {{255, 130, 70, 255}, {90, 170, 255, 255}, {110, 210, 110, 255},
                                                    {250, 220, 70, 255}};
            SDL_Color c = kCores[((g % 4) + 4) % 4];
            c.a = static_cast<Uint8>(255.0f * std::clamp(opacidade, 0.0f, 1.0f));
            return c;
        }
        void Terminar() {
            mMembros.clear();
            mCentros.clear();
            mAtivo = false;
        }
        std::vector<Membro> mMembros;
        std::vector<Vector2> mCentros;
        float mInicio = 0.0f;
        bool mAtivo = false;
        int mRodadas = 0;
        float mProximaRodada = 0.0f;
    };

    // ---- Goulart: o Round Robin ----

    class Rodizio final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            mInicio = o.Tempo();
            mTiros.clear();
            mVistos.clear();
            mProximoGrupo = 0;
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            mTiros.erase(std::remove_if(mTiros.begin(), mTiros.end(), [&o](const Tiro& c) { return !Mesmo(o, c); }),
                         mTiros.end());
            if (!ativo) {
                // Acabou o rodizio: quem esperava a vez volta a andar.
                for (Tiro& c : mTiros) {
                    if (c.parado) if (auto* rb = c.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(c.velocidade);
                }
                mTiros.clear();
                return;
            }
            // Cada tiro novo do Hugo entra num grupo, em rodizio.
            for (BossProjectile* p : o.TirosSoltos(batalha)) {
                if (!mVistos.insert(p).second) continue;
                auto* rb = p->GetComponent<RigidBodyComponent>();
                mTiros.push_back({p, mProximoGrupo++ % Poder::kGruposDoRodizio, p->GetPosition(),
                                  rb ? rb->GetVelocity() : Vector2::Zero, false, p->TempoDeVida(), o.Tempo()});
            }
            // So o grupo da vez anda; os outros esperam onde estao.
            const int daVez = Poder::GrupoDaVez(o.Tempo() - mInicio);
            for (Tiro& c : mTiros) {
                auto* rb = c.p->GetComponent<RigidBodyComponent>();
                if (c.grupo == daVez) {
                    if (c.parado && rb) rb->SetVelocity(c.velocidade);
                    c.parado = false;
                    continue;
                }
                if (!c.parado) {
                    c.parado = true;
                    c.posicao = c.p->GetPosition();
                    if (rb) c.velocidade = rb->GetVelocity();
                }
                c.p->SetPosition(c.posicao);
                if (rb) rb->SetVelocity(Vector2::Zero);
            }
        }
    private:
        struct Tiro {
            BossProjectile* p = nullptr;
            int grupo = 0;
            Vector2 posicao;
            Vector2 velocidade;
            bool parado = false;
            float idade = 0.0f;
            float desde = 0.0f;
        };
        float mInicio = 0.0f;
        int mProximoGrupo = 0;
        std::vector<Tiro> mTiros;
        std::unordered_set<const BossProjectile*> mVistos;
    };

    // ---- Sabrina: a dupla helice ----

    class Helice final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            mPares.clear();
            mEscritos = 0;
            mProximo = o.Tempo();
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            // Enquanto o poder dura, sai um par de bases por vez, do lado do aluno: um tiro em cada
            // fita. O eixo do par fica onde o aluno estava - quem anda entorta a helice.
            const Vector2 aluno = o.PosicaoDoAluno();
            const int quadro = Poder::QuadroDaMateria(Golpe::Materia::Sabrina);
            while (ativo && o.Tempo() >= mProximo) {
                mProximo += Poder::kEntrePares;
                Par par;
                par.base = Poder::BaseDoGene(mEscritos++);
                par.nasceu = o.Tempo();
                par.eixo = aluno.x;
                for (int fita = 0; fita < 2; ++fita) {
                    Golpe::Tiro t;
                    t.velocidade = Poder::kSubidaDaHelice;
                    const Vector2 de(aluno.x + Poder::Base(fita, 0.0f).dx, aluno.y - kAcimaDoAluno);
                    PlayerProjectile* p = o.Disparar(batalha, t, de, Vector2(0.0f, -1.0f), Poder::kFolhaDasMaterias, quadro, 1.0f);
                    if (p) par.fitas[fita] = {p, p->Id(), de, 0.0f};
                }
                mPares.push_back(par);
            }
            if (mPares.empty()) return;

            // O tiro guardado pode ter sido apagado (nao so reciclado): cada base e achada de novo, a
            // cada quadro, pelo id, entre os tiros vivos - o ponteiro velho nunca e lido.
            std::unordered_map<std::uint64_t, PlayerProjectile*> vivos;
            if (ProjectileManager* tiros = batalha.GerenteDeProjeteis()) {
                for (const auto& p : tiros->GetPlayerProjectiles()) {
                    if (p && p->GetState() == ActorState::Active && !p->Murchando()) vivos[p->Id()] = p.get();
                }
            }
            // Cada base gira em volta do eixo do par dela: a da frente cresce e varre o tiro do Hugo
            // que encosta; a de tras, menor, passa por tras.
            std::vector<BossProjectile*> doHugo = o.TirosSoltos(batalha);
            for (Par& par : mPares) {
                for (int fita = 0; fita < 2; ++fita) {
                    Fita& f = par.fitas[fita];
                    const auto achado = f.id == 0 ? vivos.end() : vivos.find(f.id);
                    if (achado == vivos.end()) {
                        f.p = nullptr;
                        f.id = 0;
                        continue;
                    }
                    f.p = achado->second;
                    const Poder::NaHelice h = Poder::Base(fita, o.Tempo() - par.nasceu);
                    f.onde = Vector2(par.eixo + h.dx, f.p->GetPosition().y);
                    f.frente = h.frente;
                    f.p->SetPosition(f.onde);
                    f.p->SetScale(1.0f + 0.35f * h.frente);
                    if (h.frente < Poder::kFrenteQueVarre) continue;
                    for (BossProjectile*& q : doHugo) {
                        if (!q || q->GetState() != ActorState::Active) continue;
                        if ((q->GetPosition() - f.onde).LengthSq() > Poder::kVarreduraDaHelice * Poder::kVarreduraDaHelice) continue;
                        batalha.Faiscar(q->GetPosition(), Hud::Faisca::Dissolvido);
                        q->Kill();
                        q = nullptr;
                    }
                }
            }
            // O desenho: a ligacao de cada par (metade na cor de cada base) e o esqueleto de cada
            // fita, claro na frente e apagado atras.
            for (size_t k = 0; k < mPares.size(); ++k) {
                const Par& par = mPares[k];
                const Fita& a = par.fitas[0];
                const Fita& b = par.fitas[1];
                if (a.p && b.p) {
                    // A ligacao, grossa (tres tracos), para se ler a cor de cada base.
                    const Vector2 meio = (a.onde + b.onde) * 0.5f;
                    for (const float dy : {-1.0f, 0.0f, 1.0f}) {
                        const Vector2 d(0.0f, dy);
                        o.Tracar(a.onde + d, meio + d, CorDaBase(par.base));
                        o.Tracar(meio + d, b.onde + d, CorDaBase(Poder::Par(par.base)));
                    }
                }
                if (k + 1 >= mPares.size()) continue;
                for (int fita = 0; fita < 2; ++fita) {
                    const Fita& de = par.fitas[fita];
                    const Fita& ate = mPares[k + 1].fitas[fita];
                    if (!de.p || !ate.p) continue;
                    const float frente = 0.5f * (de.frente + ate.frente);
                    const Uint8 luz = static_cast<Uint8>(frente > 0.0f ? 235 : 110);
                    const SDL_Color cor{luz, luz, static_cast<Uint8>(std::min(255, luz + 15)), luz};
                    o.Tracar(de.onde, ate.onde, cor);
                    if (frente > 0.0f) o.Tracar(de.onde + Vector2(1.0f, 0.0f), ate.onde + Vector2(1.0f, 0.0f), cor);
                }
            }
            // Os pares que ja se foram saem da lista.
            while (!mPares.empty() && !mPares.front().fitas[0].p && !mPares.front().fitas[1].p) mPares.erase(mPares.begin());
        }
    private:
        struct Fita {
            PlayerProjectile* p = nullptr;
            std::uint64_t id = 0;
            Vector2 onde;
            float frente = 0.0f;
        };
        struct Par {
            Fita fitas[2];
            int base = 0;
            float nasceu = 0.0f;
            float eixo = 0.0f;
        };
        static constexpr float kAcimaDoAluno = 30.0f;
        /// As cores das bases: A verde, T vermelho, C azul e G amarelo.
        static SDL_Color CorDaBase(const int base) {
            static constexpr SDL_Color kCores[4] = {{110, 220, 110, 255}, {255, 95, 95, 255}, {90, 170, 255, 255},
                                                    {250, 220, 70, 255}};
            return kCores[((base % 4) + 4) % 4];
        }
        std::vector<Par> mPares;
        int mEscritos = 0;
        float mProximo = 0.0f;
    };

    // ---- Lucas Ferreira: o modo deus ----

    class ModoDeus final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            mInicio = o.Tempo();
            mRaios = 0;
            mAtivo = true;
            for (Player* a : batalha.Jogadores()) {
                if (!a) continue;
                a->Proteger(Poder::kDuracaoDoModoDeus);
                a->LigarRastro(true);
            }
            o.AbrirAnel();
        }
        void Atualizar(Orientador& o, Battle& batalha, const float deltaTime, const bool ativo) override {
            // Os raios ja soltos terminam de se apagar, mesmo depois do fim.
            for (Raio& r : mAcesos) r.idade += deltaTime;
            mAcesos.erase(std::remove_if(mAcesos.begin(), mAcesos.end(),
                                         [](const Raio& r) { return r.idade >= Poder::kVidaDoRaio; }),
                          mAcesos.end());
            if (mAtivo && !ativo) {
                mAtivo = false;
                for (Player* a : batalha.Jogadores()) {
                    if (a) a->LigarRastro(false);
                }
            }
            if (mAtivo) {
                const float t = o.Tempo() - mInicio;
                Disparar(o, batalha, Poder::RaiosAte(t));
                DesenharABorda(o, batalha, t);
            }
            for (const Raio& r : mAcesos) DesenharRaio(o, r);
        }
    private:
        struct Raio {
            Vector2 de;
            Vector2 ate;
            float idade = 0.0f;
            float matiz = 0.0f;
        };

        /// Os raios que faltam ate 'devidos': um de cada aluno por vez, no tiro do Hugo mais perto dele.
        void Disparar(Orientador& o, Battle& batalha, const int devidos) {
            std::vector<const Player*> alunos;
            for (const Player* a : batalha.Jogadores()) {
                if (a) alunos.push_back(a);
            }
            if (alunos.empty()) {
                mRaios = devidos;
                return;
            }
            while (mRaios < devidos) {
                const Player* a = alunos[static_cast<size_t>(mRaios) % alunos.size()];
                ++mRaios;
                // O que o raio anterior apagou ja nao esta Active: TirosSoltos nao o devolve.
                const std::vector<BossProjectile*> tiros = o.TirosSoltos(batalha);
                std::vector<Vector2> onde;
                onde.reserve(tiros.size());
                for (const BossProjectile* p : tiros) onde.push_back(p->GetPosition());
                const int k = Poder::MaisPerto(onde, a->GetPosition());
                if (k < 0) continue;
                const Vector2 alvo = onde[static_cast<size_t>(k)];
                tiros[static_cast<size_t>(k)]->Kill();
                batalha.Faiscar(alvo, Hud::Faisca::Dissolvido);
                batalha.Conquistar(Poder::kNotaPorRaio);
                mAcesos.push_back({a->GetPosition(), alvo, 0.0f, static_cast<float>(mRaios) * 0.083f});
            }
        }

        /// O raio: um nucleo branco e duas linhas na cor dele, um pouco tortas, que se apagam.
        static void DesenharRaio(Orientador& o, const Raio& r) {
            const float u = 1.0f - r.idade / Poder::kVidaDoRaio;
            const Hud::Rgb c = Hud::ArcoIris(r.matiz);
            const auto alfa = [u](const float a) { return static_cast<Uint8>(std::clamp(a * u, 0.0f, 255.0f)); };
            const SDL_Color cor{c.r, c.g, c.b, alfa(235.0f)};
            const SDL_Color nucleo{255, 255, 255, alfa(255.0f)};
            const Vector2 d = r.ate - r.de;
            const float comprimento = d.Length();
            if (comprimento < 1.0f) return;
            const Vector2 normal = Vector2(-d.y, d.x) * (1.0f / comprimento);
            // O zigue-zague: quatro dobras, para o lado e para o outro.
            constexpr int kDobras = 5;
            Vector2 antes = r.de;
            for (int k = 1; k <= kDobras; ++k) {
                const float f = static_cast<float>(k) / kDobras;
                const float lado = (k == kDobras) ? 0.0f : ((k % 2 == 0) ? 1.0f : -1.0f) * 6.0f;
                const Vector2 agora = r.de + d * f + normal * lado;
                o.Tracar(antes, agora, nucleo);
                o.Tracar(antes + normal * 2.0f, agora + normal * 2.0f, cor);
                o.Tracar(antes - normal * 2.0f, agora - normal * 2.0f, cor);
                antes = agora;
            }
        }

        /// As bordas do campo brilham: um arco-iris que corre por elas, em faixas que se apagam para
        /// dentro, e pulsa.
        static void DesenharABorda(Orientador& o, Battle& batalha, const float t) {
            const SDL_FRect c = batalha.GetPlayfieldBounds();
            const float pulso = 0.75f + 0.25f * std::sin(t * 6.0f);
            constexpr int kFaixas = 6;
            constexpr int kPedacosPorLado = 16;
            const float perimetro = 2.0f * (c.w + c.h);
            for (int f = 0; f < kFaixas; ++f) {
                const float dentro = 1.0f + 2.5f * static_cast<float>(f);
                const Vector2 cantos[4] = {Vector2(c.x + dentro, c.y + dentro), Vector2(c.x + c.w - dentro, c.y + dentro),
                                           Vector2(c.x + c.w - dentro, c.y + c.h - dentro),
                                           Vector2(c.x + dentro, c.y + c.h - dentro)};
                const auto a = static_cast<Uint8>(std::clamp(pulso * (245.0f - 38.0f * static_cast<float>(f)), 0.0f, 255.0f));
                float andado = 0.0f;
                for (int lado = 0; lado < 4; ++lado) {
                    const Vector2 de = cantos[lado], ate = cantos[(lado + 1) % 4];
                    const float comprimento = (ate - de).Length();
                    for (int k = 0; k < kPedacosPorLado; ++k) {
                        const float f0 = static_cast<float>(k) / kPedacosPorLado, f1 = static_cast<float>(k + 1) / kPedacosPorLado;
                        const float matiz = (andado + comprimento * f0) / perimetro * 2.0f - t * 0.6f;
                        const Hud::Rgb rgb = Hud::ArcoIris(matiz);
                        o.Tracar(de + (ate - de) * f0, de + (ate - de) * f1, SDL_Color{rgb.r, rgb.g, rgb.b, a});
                    }
                    andado += comprimento;
                }
            }
        }

        std::vector<Raio> mAcesos;
        float mInicio = 0.0f;
        int mRaios = 0;
        bool mAtivo = false;
    };

    // ---- Michel: a camera escura ----

    class CameraEscura final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            mInvertidos.clear();
            o.AbrirAnel();
        }
        void Atualizar(Orientador& o, Battle& batalha, float, const bool ativo) override {
            if (!ativo) {
                mInvertidos.clear();
                return;
            }
            // A parede vai com o aluno, um pouco acima dele, e o furo fica em cima dele.
            const SDL_FRect c = batalha.GetPlayfieldBounds();
            const Vector2 aluno = o.PosicaoDoAluno();
            const float parede = aluno.y - Poder::kDistanciaDaParede;
            const Vector2 furo(aluno.x, parede);
            o.Tracar(Vector2(c.x, parede), Vector2(furo.x - 14.0f, parede), kCorDaParede);
            o.Tracar(Vector2(furo.x + 14.0f, parede), Vector2(c.x + c.w, parede), kCorDaParede);
            for (BossProjectile* p : o.TirosSoltos(batalha)) {
                auto* rb = p->GetComponent<RigidBodyComponent>();
                if (!rb) continue;
                // Cada tiro passa pelo furo uma vez so (o pool recicla: a idade diz se e o mesmo).
                const auto visto = mInvertidos.find(p);
                if (visto != mInvertidos.end() && p->TempoDeVida() >= visto->second) continue;
                const Vector2 v = rb->GetVelocity();
                if (!Poder::CruzouAParede(p->GetPosition().y, v.y, parede)) continue;
                p->SetPosition(Poder::PeloFuro(p->GetPosition(), furo));
                rb->SetVelocity(v * -1.0f);
                mInvertidos[p] = p->TempoDeVida();
                o.Tracar(furo, p->GetPosition(), kCorDaParede);
            }
        }
    private:
        static constexpr SDL_Color kCorDaParede = {255, 236, 160, 200};
        std::unordered_map<const BossProjectile*, float> mInvertidos;
    };

    // ---- Mauro: as balas de caramelo ----

    class Caramelos final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2& aluno, const Vector2&) override {
            Desfazer(mFiguras);
            const std::vector<BossProjectile*> tiros = o.TirosSoltos(batalha);
            std::vector<Vector2> onde;
            onde.reserve(tiros.size());
            for (const BossProjectile* p : tiros) onde.push_back(p->GetPosition());
            for (const int k : Poder::ViramCaramelos(onde, aluno)) {
                const Vector2 lugar = onde[static_cast<size_t>(k)];
                tiros[static_cast<size_t>(k)]->Kill();
                batalha.Faiscar(lugar, Hud::Faisca::Dissolvido);
                Actor* bala = o.Figura(kFolhaDoCaramelo, {0}, 1.8f);
                bala->SetPosition(lugar);
                mFiguras.push_back(bala);
            }
            o.AbrirAnel();
        }
        void Atualizar(Orientador& o, Battle& batalha, const float deltaTime, const bool ativo) override {
            if (!ativo) Desfazer(mFiguras);
            // Cada bala vai com o aluno mais perto dela: na dupla, os dois comem.
            std::vector<Vector2> alunos;
            for (const Player* a : batalha.Jogadores()) if (a) alunos.push_back(a->GetPosition());
            if (alunos.empty()) return;
            for (Actor*& bala : mFiguras) {
                const Vector2 onde = bala->GetPosition();
                const Vector2 aluno = alunos[static_cast<size_t>(Poder::MaisPerto(alunos, onde))];
                const Vector2 agora = Poder::AndaOCaramelo(onde, aluno, deltaTime);
                bala->SetPosition(agora);
                if (!Poder::NoAlcance(aluno, agora, Poder::kPegaOCaramelo)) continue;
                batalha.Conquistar(Poder::kNotaPorCaramelo);
                batalha.Faiscar(agora, Hud::Faisca::Coleta);
                bala->SetState(ActorState::Destroy);
                bala = nullptr;
            }
            mFiguras.erase(std::remove(mFiguras.begin(), mFiguras.end(), nullptr), mFiguras.end());
        }
    private:
        std::vector<Actor*> mFiguras;
    };

    // ---- Julio: agentes autonomos ----

    class Agentes final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle&, const Vector2&, const Vector2&) override {
            // Os agentes voam em volta do aluno enquanto o poder dura.
            mInicio = o.Tempo();
            for (int k = 0; k < o.Descricao().tiros; ++k) {
                mFiguras.push_back(o.Figura(kFolhaDosAgentes, {8, 9, 10, 11}, 1.3f));
            }
        }
        void Atualizar(Orientador& o, Battle& batalha, const float deltaTime, const bool ativo) override {
            if (!ativo) Desfazer(mFiguras);
            Boss* chefe = batalha.Chefe();
            if (!ativo || !chefe) return;
            const Vector2 aluno = o.PosicaoDoAluno();
            const Vector2 alvo = chefe->GetPosition();
            const int n = static_cast<int>(mFiguras.size());
            for (int k = 0; k < n; ++k) {
                if (mFiguras[static_cast<size_t>(k)]) {
                    mFiguras[static_cast<size_t>(k)]->SetPosition(
                        Poder::Agente(aluno, k, n, o.Tempo() - mInicio, o.Descricao().raio));
                }
            }
            // ...e todo tiro do aluno e do orientador caca um alvo.
            const std::vector<Vector2> destrutiveis = chefe->AlvosDestrutiveis();
            ProjectileManager* tiros = batalha.GerenteDeProjeteis();
            if (!tiros) return;
            for (const auto& p : tiros->GetPlayerProjectiles()) {
                if (!p || p->GetState() != ActorState::Active || p->Murchando()) continue;
                auto* rb = p->GetComponent<RigidBodyComponent>();
                if (!rb) continue;
                const Vector2 de = p->GetPosition();
                Vector2 caca = alvo;
                float perto = (alvo - de).LengthSq();
                if (!destrutiveis.empty()) perto = std::numeric_limits<float>::max();
                for (const Vector2& d : destrutiveis) {
                    if ((d - de).LengthSq() < perto) { perto = (d - de).LengthSq(); caca = d; }
                }
                for (Boss* corpo : batalha.Corpos()) {
                    if (!destrutiveis.empty() || !corpo) continue;
                    if ((corpo->GetPosition() - de).LengthSq() < perto) {
                        perto = (corpo->GetPosition() - de).LengthSq();
                        caca = corpo->GetPosition();
                    }
                }
                rb->SetVelocity(Poder::Guiar(rb->GetVelocity(), de, caca, Poder::kGiroDosAgentes, deltaTime));
            }
        }
    private:
        float mInicio = 0.0f;
        std::vector<Actor*> mFiguras;
    };

    // ---- Maria Lucia: a bala de prata ----

    class BalaDePrata final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2& alvo) override {
            // A bala de prata curva ate o chefe e, chegando, quebra o escudo.
            Golpe::Tiro t;
            t.velocidade = 650.0f;
            t.curva = 400.0f;
            t.curvaAte = 3.0f;
            PlayerProjectile* bala = o.Disparar(batalha, t, o.GetPosition(), Golpe::Rumo(o.GetPosition(), alvo, 0.0f),
                                                kFolhaDaBala, kQuadroDaBala, 2.2f);
            mBala = bala ? bala->Id() : 0;
        }
        void Atualizar(Orientador&, Battle& batalha, float, bool) override {
            Boss* chefe = batalha.Chefe();
            if (mBala == 0 || !chefe) return;
            bool achou = false;
            if (ProjectileManager* tiros = batalha.GerenteDeProjeteis()) {
                for (const auto& p : tiros->GetPlayerProjectiles()) {
                    // A bala barrada pelo escudo murcha (PlayerProjectile::Murchar): ja acertou.
                    if (!p || p->Id() != mBala || p->GetState() != ActorState::Active || p->Murchando()) continue;
                    achou = true;
                    // Perto do chefe, o escudo quebra - uma vez.
                    if ((p->GetPosition() - chefe->GetPosition()).Length() < 90.0f) {
                        chefe->QuebrarEscudo();
                        mBala = 0;
                    }
                }
            }
            // Acertou antes de chegar perto (o colisor do chefe e grande): quebra.
            if (!achou && mBala != 0) {
                chefe->QuebrarEscudo();
                mBala = 0;
            }
        }
    private:
        std::uint64_t mBala = 0;
    };

    // ---- Lucas: Promise.all() ----

    class PromiseAll final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2&, const Vector2&) override {
            // Doze promessas em volta dele, pendentes, que resolvem juntas.
            const Poder::Descricao& d = o.Descricao();
            const int quadroDele = Poder::QuadroDaMateria(Golpe::Materia::Lucas);
            for (int k = 0; k < d.tiros; ++k) {
                const float a = 2.0f * Math::Pi * static_cast<float>(k) / static_cast<float>(d.tiros);
                Golpe::Tiro t;
                t.dx = Math::Cos(a) * d.raio;
                t.dy = Math::Sin(a) * d.raio;
                t.espera = d.duracao;
                if (PlayerProjectile* p = o.Disparar(batalha, t, o.GetPosition() + Vector2(t.dx, t.dy),
                                                     Vector2(0.0f, -1.0f), Poder::kFolhaDasMaterias,
                                                     quadroDele, 1.0f)) {
                    p->FazerPromessa();
                }
            }
        }
    };

    // ---- Vitor: o semaforo ----

    class Mutex final : public PoderEmCampo {
    public:
        void Soltar(Orientador& o, Battle& batalha, const Vector2& aluno, const Vector2&) override {
            // P(s): a porta fica onde o aluno estava, de parede a parede.
            const SDL_FRect campo = batalha.GetPlayfieldBounds();
            mPorta = std::max(campo.y + kMaisAlta, aluno.y - Poder::kPortaAcimaDoAluno);
            mParados.clear();
            mVistos.clear();
            mUltimoY.clear();
            mProximaPassagem = o.Tempo() + o.Descricao().intervalo;
            mFechada = true;
        }
        void Atualizar(Orientador& o, Battle& batalha, const float deltaTime, const bool ativo) override {
            if (!mFechada) return;
            mParados.erase(std::remove_if(mParados.begin(), mParados.end(),
                                          [&o](const Parado& c) { return !Mesmo(o, c); }), mParados.end());
            if (!ativo) {
                // V(s): a trava abre, e quem ainda esperava morre de inanicao.
                for (const Parado& c : mParados) c.p->Kill();
                mParados.clear();
                mFechada = false;
                return;
            }

            // Quem chega na porta descendo para, e entra na fila.
            for (BossProjectile* p : o.TirosSoltos(batalha)) {
                const float y = p->GetPosition().y;
                const auto antes = mUltimoY.find(p);
                const float vy = (antes != mUltimoY.end() && deltaTime > 0.0f) ? (y - antes->second) / deltaTime : 0.0f;
                mUltimoY[p] = y;
                if (mVistos.count(p) || !Poder::NaPorta(y, vy, mPorta)) continue;
                mVistos.insert(p);
                auto* rb = p->GetComponent<RigidBodyComponent>();
                mParados.push_back({p, p->GetPosition(), rb ? rb->GetVelocity() : Vector2::Zero, p->TempoDeVida(),
                                    o.Tempo()});
            }

            // Um de cada vez: o primeiro da fila passa.
            if (o.Tempo() >= mProximaPassagem && !mParados.empty()) {
                const Parado c = mParados.front();
                mParados.erase(mParados.begin());
                if (auto* rb = c.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(c.velocidade);
                mProximaPassagem = o.Tempo() + o.Descricao().intervalo;
            }
            for (const Parado& c : mParados) {
                c.p->SetPosition(c.posicao);
                if (auto* rb = c.p->GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
            }

            // A porta: a faixa da secao critica, como na fase dele.
            const SDL_FRect campo = batalha.GetPlayfieldBounds();
            for (const float dy : {0.0f, 5.0f}) {
                o.Tracar(Vector2(campo.x + 6.0f, mPorta + dy), Vector2(campo.x + campo.w - 6.0f, mPorta + dy), kCorDaPorta);
            }
        }
    private:
        /// A porta nunca fica colada no professor.
        static constexpr float kMaisAlta = 150.0f;
        static constexpr SDL_Color kCorDaPorta{255, 214, 72, 235};

        struct Parado {
            BossProjectile* p = nullptr;
            Vector2 posicao;
            Vector2 velocidade;
            float idade = 0.0f;
            float desde = 0.0f;
        };

        float mPorta = 0.0f;
        bool mFechada = false;
        float mProximaPassagem = 0.0f;
        std::vector<Parado> mParados;
        std::unordered_set<const BossProjectile*> mVistos;
        std::unordered_map<const BossProjectile*, float> mUltimoY;
    };
}

std::unique_ptr<PoderEmCampo> PoderEmCampo::Do(const Poder::Tipo t) {
    switch (t) {
        case Poder::Tipo::Matriz:      return std::make_unique<Matriz>();
        case Poder::Tipo::Pilha:       return std::make_unique<Pilha>();
        case Poder::Tipo::Congelar:    return std::make_unique<Congelar>();
        case Poder::Tipo::Transacao:   return std::make_unique<Transacao>();
        case Poder::Tipo::TryCatch:    return std::make_unique<TryCatch>();
        case Poder::Tipo::Converter:   return std::make_unique<Converter>();
        case Poder::Tipo::Agentes:     return std::make_unique<Agentes>();
        case Poder::Tipo::BalaDePrata: return std::make_unique<BalaDePrata>();
        case Poder::Tipo::PromiseAll:  return std::make_unique<PromiseAll>();
        case Poder::Tipo::Mutex:       return std::make_unique<Mutex>();
        case Poder::Tipo::BuscaBinaria: return std::make_unique<BuscaBinaria>();
        case Poder::Tipo::Rodizio:     return std::make_unique<Rodizio>();
        case Poder::Tipo::KMedias:     return std::make_unique<KMedias>();
        case Poder::Tipo::CameraEscura: return std::make_unique<CameraEscura>();
        case Poder::Tipo::Helice:      return std::make_unique<Helice>();
        case Poder::Tipo::ModoDeus:    return std::make_unique<ModoDeus>();
        case Poder::Tipo::Caramelos:   return std::make_unique<Caramelos>();
        case Poder::Tipo::Nenhum:      break;
    }
    return nullptr;
}
