//
// O produtor-consumidor (INF 310, o Vitor) valendo na luta: o professor produz as estrelas e o aluno as
// consome. Com o bolso vazio, o produtor corre - cada acerto conta em dobro -; com ele cheio, a estrela que
// ficou pronta espera a vaga no buffer, em vez de cair e se perder.
//

#include "Campo.h"

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"

namespace PoderesDoAluno {
namespace {

    namespace P = Aprendizados::Produtor;

    /// O buffer ao lado do professor: a esquerda dele, ou a direita, se ali nao cabe; e o meio lado da vaga (px).
    constexpr float kAoLado = 104.0f;
    constexpr float kMeiaVaga = 14.0f;
    /// A esteira, de quem produz para a vaga: o comprimento (px) e a rapidez dela com e sem pressa (px/s).
    constexpr float kEsteira = 40.0f;
    constexpr float kDevagar = 24.0f;
    constexpr float kDepressa = 110.0f;

    class Produtor final : public Poder {
    public:
        explicit Produtor(Campo& campo) : mCarimbo(campo) {}

        [[nodiscard]] float AMaisPorAcerto(const Campo& campo) const override {
            return P::AMais(campo.aluno.PontosExtras());
        }

        bool GuardarEstrela(Campo& campo) override {
            if (!P::Segura(campo.aluno.PontosExtras(), campo.aluno.CabemNoBolso(), mEsperando)) return false;
            ++mEsperando;
            mCarimbo.Bater("wait()", mVaga + Vector2(0.0f, -30.0f), campo.Cor());
            return true;
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            mTem = professor != nullptr;
            if (!professor) return;
            const Vector2 p = professor->GetPosition();
            const bool cabe = p.x - kAoLado - kMeiaVaga >= campo.DentroDaMoldura().esquerda;
            mLado = cabe ? -1.0f : 1.0f;
            mVaga = p + Vector2(mLado * kAoLado, 0.0f);
            // Abriu a vaga no bolso: a que esperava cai.
            if (mEsperando > 0 && campo.aluno.PontosExtras() < campo.aluno.CabemNoBolso()) {
                --mEsperando;
                campo.batalha.SoltarPontoExtra(mVaga);
                mCarimbo.Bater("signal()", mVaga + Vector2(0.0f, -30.0f), kBranco);
                Agiu();
            }
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // O aluno consome: a onda sai de quem produz.
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            if (!professor) return;
            campo.batalha.SoltarOnda(professor->GetPosition(), P::kAlcance);
            mCarimbo.Bater("consume()", mVaga + Vector2(0.0f, -30.0f), kBranco);
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            if (!mTem) return;
            DrawLinhasComponent& l = campo.Linhas();
            const bool corre = campo.aluno.PontosExtras() <= 0;
            const Vector2 meia(kMeiaVaga, kMeiaVaga);
            l.Preencher(mVaga - meia, mVaga + meia, campo.Cor(mEsperando > 0 ? 80 : 25));
            Retangulo(l, mVaga - meia, mVaga + meia, campo.Cor(mEsperando > 0 ? 255 : 130));
            Estrela(l, mVaga, 8.0f, mEsperando > 0 ? kAmareloDaEstrela : campo.Cor(90), mEsperando > 0);
            // A esteira, do professor para a vaga: com o bolso vazio, ela corre.
            const Vector2 ate = mVaga - Vector2(mLado * (kMeiaVaga + 2.0f), 0.0f);
            const Vector2 de = ate - Vector2(mLado * kEsteira, 0.0f);
            Tracejado(l, de, ate, 7.0f, campo.Relogio() * (corre ? kDepressa : kDevagar), 3.0f, campo.Cor(corre ? 220 : 90));
            // A proxima, enchendo embaixo da vaga.
            const Vector2 pe = mVaga + Vector2(-kMeiaVaga, kMeiaVaga + 3.0f);
            l.Preencher(pe, pe + Vector2(2.0f * kMeiaVaga, 4.0f), campo.Cor(50));
            l.Preencher(pe, pe + Vector2(2.0f * kMeiaVaga * campo.DaProximaEstrela(), 4.0f), campo.Cor(corre ? 255 : 170));
        }

        /// Acesa com o produtor correndo; senao, o quanto falta da proxima - cheia com uma esperando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mEsperando > 0) return {false, 1.0f};
            return {campo.aluno.PontosExtras() <= 0, campo.DaProximaEstrela()};
        }

    private:
        Carimbo mCarimbo;
        int mEsperando = 0;
        /// Onde esta a vaga, de que lado do professor, e se ha professor.
        Vector2 mVaga;
        float mLado = -1.0f;
        bool mTem = false;
    };
}

    std::unique_ptr<Poder> CriarProdutor(Campo& campo) { return std::make_unique<Produtor>(campo); }
}
