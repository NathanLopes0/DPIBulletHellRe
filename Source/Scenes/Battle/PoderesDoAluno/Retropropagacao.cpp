//
// A retropropagacao (INF 420, o Julio) valendo na luta: o acerto sofrido volta para o professor.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Retropropagacao;

    class Retropropagacao final : public Poder {
    public:
        explicit Retropropagacao(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            // As Duvidas da vez saem uma a uma, do aluno, miradas no professor mais perto.
            if (mFaltam <= 0) return;
            mProxima -= deltaTime;
            while (mFaltam > 0 && mProxima <= 0.0f) {
                mProxima += kEntreDuvidas;
                --mFaltam;
                const Vector2 de = campo.Centro();
                const Boss* alvo = campo.ProfessorMaisPerto(de);
                Vector2 rumo = alvo ? alvo->GetPosition() - de : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(de, rumo);
            }
        }

        /// O acerto de verdade (o que o snapshot desfaz nao chega aqui): o erro volta, se a recarga deixa.
        void AoSerAcertado(Campo& campo) override {
            if (Volta(Agora(), mUltimo)) Voltar(campo);
        }

        /// Agir agora (a compilacao, S12): o erro volta sem esperar o acerto.
        void AgirAgora(Campo& campo) override { Voltar(campo); }

        void Desenhar(Campo& campo) override {
            const float idade = Agora() - mUltimo;
            if (mUltimo < 0.0f || idade >= kVidaDoFio) return;
            const Vector2 de = campo.Centro();
            const Boss* alvo = campo.ProfessorMaisPerto(de);
            if (!alvo) return;
            // O fio tracejado ate o professor, por onde as Duvidas sobem: os tracos correm para ele, e o
            // fio some. Dois tracos lado a lado, para ele se ver no meio dos tiros.
            Vector2 rumo = alvo->GetPosition() - de;
            const float comprimento = rumo.Length();
            if (comprimento < 1.0f) return;
            rumo *= 1.0f / comprimento;
            const Vector2 lado(-rumo.y, rumo.x);
            const SDL_Color cor = ComAlfa(Campo::Cor(), 0.9f * (1.0f - idade / kVidaDoFio));
            DrawLinhasComponent& l = campo.Linhas();
            const float passo = kTraco + kVao;
            for (float s = std::fmod(idade * kCorrer, passo) - kTraco; s < comprimento; s += passo) {
                const float a = std::max(0.0f, s);
                const float b = std::min(comprimento, s + kTraco);
                if (b <= a) continue;
                l.Acrescentar(de + rumo * a, de + rumo * b, cor);
                l.Acrescentar(de + rumo * a + lado, de + rumo * b + lado, cor);
            }
        }

        /// Cheia esperando o acerto; com o fio no ar, acesa, esvaziando; e enchendo ate a recarga acabar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

    private:
        Carimbo mCarimbo;
        /// Quando o ultimo acerto voltou (s de luta); negativo antes do primeiro.
        float mUltimo = -1.0f;
        /// As Duvidas da vez que ainda nao sairam, e o tempo ate a proxima (s).
        int mFaltam = 0;
        float mProxima = 0.0f;

        void Voltar(Campo& campo) {
            mUltimo = Agora();
            mFaltam = kDuvidas;
            mProxima = 0.0f;
            mCarimbo.Bater("backward()", campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
            campo.Avisar(Campo::Feito::Retropropagou, campo.Centro());
        }
    };
}

    std::unique_ptr<Poder> CriarRetropropagacao(Campo& campo) { return std::make_unique<Retropropagacao>(campo); }
}
