//
// O fecho de Kleene (INF 331, o Vladimir) valendo na luta: cada raspao escreve uma letra - a, se o tiro passou
// pela esquerda; b, se passou pela direita. Sem raspar mais nada, a palavra acaba e e aceita: cada letra sai
// como Duvida, direto no professor. Levar tiro a rejeita.
//

#include "Campo.h"

#include <algorithm>
#include <string>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Kleene;

    /// O andar da palavra em cima do aluno, e a linha embaixo dela, que encurta ate ela acabar (px).
    constexpr float kLargura = 130.0f;
    constexpr float kAltura = 30.0f;
    constexpr float kMeiaLinha = 30.0f;

    class Kleene final : public Poder {
    public:
        explicit Kleene(Campo& campo)
            : mCarimbo(campo), mTexto(campo.Texto(22, static_cast<int>(kLargura))),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura, kAltura, Campo::Vez::Sempre)) {}

        void ComecarDeUm() override { mPalavra.ComecarDeUm(); }

        void AoRaspar(Campo& /*campo*/, const BossProjectile& /*tiro*/, const Aprendizados::Raspoes::TiroRente& rente) override {
            mPalavra.Ler(rente.Lado());
        }

        void AoSerAcertado(Campo& campo) override {
            if (mPalavra.Rejeitar()) mCarimbo.Bater("rejeitada", campo.LugarDoCarimbo(), campo.Cor());
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (const int letras = mPalavra.Andar(deltaTime); letras > 0) {
                const int duvidas = Vale(letras);
                mFaltam += duvidas;
                Agiu();
                mCarimbo.Bater("(a|b)*: " + std::to_string(duvidas), campo.LugarDoCarimbo(), letras >= kDobra ? kBranco : campo.Cor());
                campo.Tocar("toque.wav", 45);
            }
            mProxima = std::max(0.0f, mProxima - deltaTime);
            if (mFaltam <= 0 || mProxima > 0.0f) return;
            --mFaltam;
            mProxima = kEntre;
            campo.aluno.DispararExtra(campo.Centro(), campo.RumoAoProfessor(campo.Centro()));
        }

        void Desenhar(Campo& campo) override {
            const std::string& letras = mPalavra.Letras();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mTexto->SetIsVisible(!letras.empty() && lugar);
            if (letras.empty() || !lugar) return;
            const bool dobra = static_cast<int>(letras.size()) >= kDobra;
            const Vector2 pe = *lugar;
            if (letras != mEscrita) {
                mEscrita = letras;
                mTexto->SetText(letras);
                mTexto->SetColor(ParaVector3(dobra ? kBranco : campo.Cor()));
            }
            mTexto->GetOwner()->SetPosition(pe - Vector2(0.0f, 0.55f * kAltura));
            // O que falta para ela acabar.
            const float meia = kMeiaLinha * mPalavra.Resta();
            Grossa(campo.Linhas(), pe - Vector2(meia, 2.0f), pe + Vector2(meia, -2.0f), 3.0f, dobra ? kBranco : campo.Cor(220));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return mPalavra.NaGrade(); }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mTexto = nullptr;
        Campo::Reserva mLugar;
        Palavra mPalavra;
        /// A palavra que o texto mostra.
        std::string mEscrita;
        /// Quantas Duvidas da palavra aceita ainda nao sairam, e quanto falta (s) para a proxima.
        int mFaltam = 0;
        float mProxima = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarKleene(Campo& campo) { return std::make_unique<Kleene>(campo); }
}
