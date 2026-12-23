//
// O observer (INF 221, a Maria Lucia) valendo na luta: a cada quinze Duvidas que acertam o professor, um
// olho se inscreve nele e fica no campo, onde o aluno estava; ate tres. Toda vez que o professor muda de
// direcao, ele notifica os inscritos, e cada olho atira nele.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace O = Aprendizados::Observer;

    /// O olho: a meia largura e a meia altura (px).
    constexpr float kOlhoX = 16.0f;
    constexpr float kOlhoY = 9.0f;
    constexpr float kPupila = 3.5f;
    /// O fio pontilhado da inscricao: o ponto, o passo e a grossura (px).
    constexpr float kPonto = 4.0f;
    constexpr float kPasso = 12.0f;
    constexpr float kGrossura = 2.0f;
    /// A luz do olho e a do pulso (px).
    constexpr float kLuz = 26.0f;
    /// O pulso do notify() corre do professor ao olho em tanto (s); o olho pisca por tanto.
    constexpr float kPulso = 0.25f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class ObserverDoAluno final : public Poder {
    public:
        explicit ObserverDoAluno(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mPulso >= 0.0f) mPulso += deltaTime;
            if (mPulso > kPulso) mPulso = -1.0f;
            // Os acertos inscrevem olhos, onde o aluno esta.
            while (static_cast<int>(mOlhos.size()) < std::min(O::kMaximo, O::Olhos(mAcertos) + mDadas)) Inscrever(campo);
            Vigiar(campo, deltaTime);
            if (campo.Atender(Campo::Pedido::Notificar) > 0) Notificar(campo);
        }

        void AoAcertarOProfessor(Campo& /*campo*/) override { ++mAcertos; }

        void Desenhar(Campo& campo) override {
            if (mOlhos.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            const float u = mPulso >= 0.0f ? mPulso / kPulso : -1.0f;
            for (const Vector2& olho : mOlhos) {
                // O olho: as duas palpebras e a pupila; piscando no notify().
                const bool pisca = u >= 0.0f && u > 0.7f;
                const SDL_Color cor = pisca ? kBranco : campo.Cor();
                const float abre = pisca ? 0.2f : 1.0f;
                for (int k = 1; k <= 8; ++k) {
                    const float x = -kOlhoX + 2.0f * kOlhoX * static_cast<float>(k) / 8.0f;
                    const float y = kOlhoY * abre * (1.0f - (x / kOlhoX) * (x / kOlhoX));
                    const Vector2 cima = olho + Vector2(x, -y);
                    const Vector2 baixo = olho + Vector2(x, y);
                    const float xa = -kOlhoX + 2.0f * kOlhoX * static_cast<float>(k - 1) / 8.0f;
                    const float ya = kOlhoY * abre * (1.0f - (xa / kOlhoX) * (xa / kOlhoX));
                    l.Acrescentar(olho + Vector2(xa, -ya), cima, cor);
                    l.Acrescentar(olho + Vector2(xa, ya), baixo, cor);
                }
                if (!pisca) Disco(l, olho, kPupila, cor);
                l.Clarear(olho, kLuz, ComAlfa(cor, u >= 0.0f ? 0.6f : 0.25f));
                if (!professor) continue;
                // A inscricao: o fio pontilhado ate o professor, e o pulso correndo nele.
                const Vector2 alvo = CentroDe(*professor);
                Vector2 rumo = olho - alvo;
                const float comprimento = rumo.Length();
                if (comprimento < 1.0f) continue;
                rumo.Normalize();
                for (float s = 24.0f; s + kPonto < comprimento - kOlhoX; s += kPasso) {
                    Grossa(l, alvo + rumo * s, alvo + rumo * (s + kPonto), kGrossura, campo.Cor(110));
                }
                if (u >= 0.0f && u <= 1.0f) {
                    const Vector2 pulso = alvo + rumo * (comprimento * std::min(u / 0.7f, 1.0f));
                    l.Clarear(pulso, kLuz, ComAlfa(kBranco, 0.6f));
                    Disco(l, pulso, 5.0f, kBranco);
                }
            }
        }

        /// Acesa com o pulso correndo; sem ele, enchendo a cada Duvida que acerta ate o proximo olho. Com
        /// os tres, cheia.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mPulso >= 0.0f) return {true, 1.0f - mPulso / kPulso};
            if (static_cast<int>(mOlhos.size()) >= O::kMaximo) return {false, 1.0f};
            return {false, static_cast<float>(mAcertos % O::kCadaQuantos) / static_cast<float>(O::kCadaQuantos - 1)};
        }

        /// Agir agora (a compilacao, S12): um olho se inscreve na hora.
        void AgirAgora(Campo& /*campo*/) override {
            ++mDadas;
        }

    private:
        void Inscrever(Campo& campo) {
            mOlhos.push_back(campo.Centro());
            mCarimbo.Bater("subscribe()", campo.Centro() + Vector2(0.0f, -40.0f), campo.Cor());
            campo.Tocar("toque.wav", 30);
        }

        /// O professor andando: quando muda de direcao, notify() - cada olho atira nele.
        void Vigiar(Campo& campo, const float deltaTime) {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            if (!professor || deltaTime <= 0.0f) {
                mTemUltimo = false;
                return;
            }
            const Vector2 onde = CentroDe(*professor);
            mEspera = std::max(0.0f, mEspera - deltaTime);
            if (professor != mProfessor || !mTemUltimo) {
                mProfessor = professor;
                mUltimo = onde;
                mTemUltimo = true;
                mRumo = Vector2::Zero;
                return;
            }
            const Vector2 velocidade = (onde - mUltimo) * (1.0f / deltaTime);
            mUltimo = onde;
            if (velocidade.Length() < O::kParado) return;
            if (mRumo.LengthSq() <= 0.0f) {
                mRumo = velocidade;
                return;
            }
            if (!O::Mudou(mRumo, velocidade)) return;
            mRumo = velocidade;
            if (mEspera > 0.0f || mOlhos.empty()) return;
            mEspera = O::kEntre;
            Notificar(campo);
        }

        /// notify(): cada olho atira no professor.
        void Notificar(Campo& campo) {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            if (!professor || mOlhos.empty()) return;
            const Vector2 onde = CentroDe(*professor);
            for (const Vector2& olho : mOlhos) {
                Vector2 rumo = onde - olho;
                if (rumo.LengthSq() < 1.0f) continue;
                rumo.Normalize();
                campo.aluno.DispararExtra(olho, rumo);
            }
            mPulso = 0.0f;
            Agiu();
            mCarimbo.Bater("notify()", onde + Vector2(0.0f, 50.0f), campo.Cor());
        }

        Carimbo mCarimbo;
        std::vector<Vector2> mOlhos;
        int mAcertos = 0;
        /// Os olhos que a compilacao deu, alem dos acertos.
        int mDadas = 0;
        const Boss* mProfessor = nullptr;
        Vector2 mUltimo;
        bool mTemUltimo = false;
        Vector2 mRumo;
        float mEspera = 0.0f;
        float mPulso = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarObserver(Campo& campo) { return std::make_unique<ObserverDoAluno>(campo); }
}
