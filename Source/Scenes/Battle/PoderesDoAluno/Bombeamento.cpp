//
// O lema do bombeamento (INF 331, o Vladimir) valendo na luta: gasto um Ponto Extra, o meio da palavra
// uvwxy se repete - mais duas ondas curtas, uma por segundo, de onde o aluno estiver.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    namespace B = Aprendizados::Bombeamento;

    class Bombeamento final : public Poder {
    public:
        explicit Bombeamento(Campo& campo) : mCarimbo(campo) { campo.EmVolta(B::kAlcance); }

        void AoGastarPontoExtra(Campo& campo) override {
            mBombas.push_back(Bomba{});
            campo.AlargarAOnda(B::kAlcance);
            Escrever(campo, 1);
            Agiu();
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Bomba& b : mBombas) {
                b.desde += deltaTime;
                for (const int sairam = B::Sairam(b.desde); b.sairam < sairam;) {
                    ++b.sairam;
                    campo.batalha.SoltarOnda(campo.Centro(), B::kAlcance);
                    Escrever(campo, 1 + b.sairam);
                    campo.Tocar("toque.wav", 40);
                }
            }
            mBombas.erase(std::remove_if(mBombas.begin(), mBombas.end(), [](const Bomba& b) { return b.sairam >= B::kVezes; }),
                          mBombas.end());
        }

        void Desenhar(Campo& campo) override {
            if (mBombas.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            // Ate onde vai a proxima, e o anel que enche ate la: ele encosta quando ela sai.
            Circulo(l, c, B::kAlcance, campo.Cor(45), 48);
            for (const Bomba& b : mBombas) {
                const float u = std::fmod(b.desde, B::kEntre) / B::kEntre;
                Circulo(l, c, 26.0f + (B::kAlcance - 26.0f) * u * u, campo.Cor(static_cast<Uint8>(50.0f + 110.0f * u)), 48);
            }
        }

        /// Acesa bombeando; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mBombas.empty()) return campo.AteGastar();
            return {true, 1.0f - mBombas.back().desde / (B::kEntre * static_cast<float>(B::kVezes))};
        }

    private:
        /// Um gasto: ha quanto tempo foi, e quantas ondas ja sairam.
        struct Bomba {
            float desde = 0.0f;
            int sairam = 0;
        };

        void Escrever(Campo& campo, const int i) {
            mCarimbo.Bater(B::Palavra(i), campo.LugarDoCarimbo(), i > 1 ? kBranco : campo.Cor());
        }

        Carimbo mCarimbo;
        std::vector<Bomba> mBombas;
    };
}

    std::unique_ptr<Poder> CriarBombeamento(Campo& campo) { return std::make_unique<Bombeamento>(campo); }
}
