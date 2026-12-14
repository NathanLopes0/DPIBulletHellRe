//
// O escopo (INF 340, o Luizinho) valendo na luta: a cada 12 s, por 3 s, um bloco { } se abre em volta do
// professor. O tiro que nasce dentro dele morre ao sair do bloco - a variavel sai do escopo -, e no } morrem
// os que ainda estavam dentro. O que ja estava no campo, ou nasce fora do bloco, segue.
//

#include "Campo.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Escopo;

    /// O '~' do destrutor fica tanto (s) onde o tiro morreu.
    constexpr float kVidaDoTil = 0.4f;
    /// O tracejado do bloco: o traco e o passo (px).
    constexpr float kTraco = 8.0f;
    constexpr float kPasso = 14.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    /// A linha de 'de' a 'ate' tracejada.
    void Tracejar(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const SDL_Color cor) {
        Vector2 passo = ate - de;
        const float comprimento = passo.Length();
        if (comprimento < 1.0f) return;
        passo = passo * (1.0f / comprimento);
        for (float d = 0.0f; d < comprimento; d += kPasso) {
            l.Acrescentar(de + passo * d, de + passo * std::min(comprimento, d + kTraco), cor);
        }
    }

    /// A chave alta do bloco em (x, y), de meia altura 'meia': '{' com 'lado' 1, '}' com -1.
    void Chave(DrawLinhasComponent& l, const float x, const float y, const float meia, const float lado,
               const SDL_Color cor) {
        const float aba = 7.0f * lado;
        l.Acrescentar(Vector2(x + aba, y - meia), Vector2(x, y - meia + 6.0f), cor);
        l.Acrescentar(Vector2(x, y - meia + 6.0f), Vector2(x, y - 6.0f), cor);
        l.Acrescentar(Vector2(x, y - 6.0f), Vector2(x - aba, y), cor);
        l.Acrescentar(Vector2(x - aba, y), Vector2(x, y + 6.0f), cor);
        l.Acrescentar(Vector2(x, y + 6.0f), Vector2(x, y + meia - 6.0f), cor);
        l.Acrescentar(Vector2(x, y + meia - 6.0f), Vector2(x + aba, y + meia), cor);
    }

    class Escopo final : public Poder {
    public:
        explicit Escopo(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Til& m : mTils) m.idade += deltaTime;
            mTils.erase(std::remove_if(mTils.begin(), mTils.end(), [](const Til& m) { return m.idade > kVidaDoTil; }),
                        mTils.end());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // O bloco abre: o que ja esta no campo e de fora.
                mVezes = vezes;
                mComecando = true;
                mNoEscopo.clear();
            }
            const bool aberto = kRitmo.Agindo(t);
            if (mAberto && !aberto) Fechar(campo);
            mAberto = aberto;
        }

        /// Depois de tudo andar no quadro, antes das colisoes: o tiro que nasceu no bloco entra no escopo,
        /// e o do escopo que saiu do bloco morre.
        void AntesDasColisoes(Campo& campo) override {
            if (!mAberto) return;
            const std::vector<Vector2> blocos = Blocos(campo);
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::unordered_map<const BossProjectile*, float> noEscopo;
            for (BossProjectile* p : soltos) {
                const Vector2 c = CentroDe(*p);
                // Novo: nao estava no quadro passado, ou o pool o reciclou (a idade voltou).
                const auto antes = mIdades.find(p);
                const bool novo = !mComecando && (antes == mIdades.end() || p->TempoDeVida() < antes->second);
                const auto it = mNoEscopo.find(p);
                const bool doEscopo = novo ? Dentro(blocos, c) : it != mNoEscopo.end() && p->TempoDeVida() >= it->second;
                if (!doEscopo) continue;
                if (!Dentro(blocos, c)) {
                    Destruir(*p, c);
                    continue;
                }
                noEscopo[p] = p->TempoDeVida();
            }
            mNoEscopo.swap(noEscopo);
            mComecando = false;
            mIdades.clear();
            for (BossProjectile* p : soltos) {
                if (p->GetState() == ActorState::Active) mIdades[p] = p->TempoDeVida();
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // O destrutor: um '~' onde cada tiro morreu.
            for (const Til& m : mTils) {
                const SDL_Color cor = ComAlfa(Campo::Cor(), 1.0f - m.idade / kVidaDoTil);
                const Vector2 c = m.onde;
                l.Acrescentar(c + Vector2(-7.0f, 1.0f), c + Vector2(-3.5f, -2.0f), cor);
                l.Acrescentar(c + Vector2(-3.5f, -2.0f), c + Vector2(0.0f, 0.0f), cor);
                l.Acrescentar(c + Vector2(0.0f, 0.0f), c + Vector2(3.5f, 2.0f), cor);
                l.Acrescentar(c + Vector2(3.5f, 2.0f), c + Vector2(7.0f, -1.0f), cor);
            }
            if (!mAberto) return;
            // O bloco em volta de cada corpo do professor: o retangulo tracejado e as chaves dos lados.
            const SDL_Color linha = Campo::Cor(90);
            const SDL_Color chave = Campo::Cor(230);
            for (const Vector2& c : Blocos(campo)) {
                const Vector2 a = c - Vector2(kLargura / 2.0f, kAltura / 2.0f);
                const Vector2 b = c + Vector2(kLargura / 2.0f, kAltura / 2.0f);
                Tracejar(l, a, Vector2(b.x, a.y), linha);
                Tracejar(l, Vector2(b.x, a.y), b, linha);
                Tracejar(l, b, Vector2(a.x, b.y), linha);
                Tracejar(l, Vector2(a.x, b.y), a, linha);
                Chave(l, a.x - 6.0f, c.y, kAltura / 2.0f - 10.0f, 1.0f, chave);
                Chave(l, b.x + 6.0f, c.y, kAltura / 2.0f - 10.0f, -1.0f, chave);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// O centro do bloco de cada corpo do professor.
        static std::vector<Vector2> Blocos(const Campo& campo) {
            std::vector<Vector2> blocos;
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) blocos.push_back(CentroDe(*corpo));
            }
            return blocos;
        }

        static bool Dentro(const std::vector<Vector2>& blocos, const Vector2 ponto) {
            return std::any_of(blocos.begin(), blocos.end(),
                               [&](const Vector2& c) { return Aprendizados::Escopo::Dentro(c, ponto); });
        }

        void Destruir(BossProjectile& p, const Vector2 onde) {
            p.Kill();
            mTils.push_back({onde, 0.0f});
        }

        /// O }: os do escopo que ainda estavam dentro morrem.
        void Fechar(Campo& campo) {
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto it = mNoEscopo.find(p);
                if (it == mNoEscopo.end() || p->TempoDeVida() < it->second) continue;
                Destruir(*p, CentroDe(*p));
            }
            mNoEscopo.clear();
            mIdades.clear();
            if (const Boss* professor = campo.ProfessorMaisPerto(campo.Centro())) {
                mCarimbo.Bater("}", CentroDe(*professor) + Vector2(kLargura / 2.0f + 20.0f, 0.0f), Campo::Cor());
            }
        }

        Carimbo mCarimbo;
        int mVezes = 0;
        bool mAberto = false;
        /// No primeiro quadro da vez, os tiros que ja estao no campo sao de fora.
        bool mComecando = false;
        /// A idade de cada tiro solto no quadro passado; e os do escopo, com a idade deles.
        std::unordered_map<const BossProjectile*, float> mIdades;
        std::unordered_map<const BossProjectile*, float> mNoEscopo;
        struct Til {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Til> mTils;
    };
}

    std::unique_ptr<Poder> CriarEscopo(Campo& campo) { return std::make_unique<Escopo>(campo); }
}
