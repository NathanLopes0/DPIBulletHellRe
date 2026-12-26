//
// O problema da mochila (INF 332) valendo na luta: gasto um Ponto Extra, os tiros mais perto do aluno entram
// na mochila - ate doze -, e cada um volta como Duvida, no professor.
//

#include "Campo.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    namespace M = Aprendizados::Mochila;

    /// O que entrou vai ate a mochila neste tanto (s), e ela some depois de mais kMostra.
    constexpr float kEntra = 0.25f;
    constexpr float kMostra = 0.9f;
    /// A mochila, a esquerda do aluno: quanto acima do centro dele, as casas por fileira, o lado de cada uma e a
    /// folga de cada lado dela (px).
    constexpr float kAcima = 10.0f;
    constexpr int kPorFileira = 4;
    constexpr float kCasa = 8.0f;
    constexpr float kFolga = 5.0f;
    constexpr float kLargura = kCasa * static_cast<float>(kPorFileira) + 2.0f * kFolga;

    class Mochila final : public Poder {
    public:
        explicit Mochila(Campo& campo) : mCarimbo(campo), mColuna(campo.aEsquerda.Reservar(kLargura, false)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= kMostra) {
                mIdade = -1.0f;
                mLevados.clear();
            }
        }

        void AoGastarPontoExtra(Campo& campo) override {
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            std::vector<Vector2> onde;
            onde.reserve(tiros.size());
            for (const BossProjectile* p : tiros) onde.push_back(CentroDe(*p));
            const Vector2 c = campo.Centro();
            const std::vector<std::size_t> dentro = M::Encher(c, onde);
            if (dentro.empty()) return;

            mLevados.clear();
            const Boss* professor = campo.ProfessorMaisPerto(c);
            for (const std::size_t i : dentro) {
                tiros[i]->Kill();
                campo.batalha.Faiscar(onde[i], Hud::Faisca::Dissolvido);
                mLevados.push_back(onde[i]);
                if (!professor) continue;
                Vector2 rumo = CentroDe(*professor) - onde[i];
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(onde[i], rumo);
            }
            mIdade = 0.0f;
            mCarimbo.Bater(std::to_string(dentro.size()) + "/" + std::to_string(M::kCabem),
                           Meio(campo) + Vector2(0.0f, -26.0f), dentro.size() == static_cast<std::size_t>(M::kCabem) ? kBranco : campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            if (mIdade < 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 meio = Meio(campo);
            const float u = std::min(1.0f, mIdade / kEntra);
            const float alfa = mIdade < kEntra ? 1.0f : 1.0f - (mIdade - kEntra) / (kMostra - kEntra);
            // Cada um que entrou vai ate a casa dele.
            const int fileiras = (M::kCabem + kPorFileira - 1) / kPorFileira;
            const Vector2 canto = meio - Vector2(0.5f * kCasa * static_cast<float>(kPorFileira), 0.5f * kCasa * static_cast<float>(fileiras));
            for (std::size_t k = 0; k < mLevados.size(); ++k) {
                const int i = static_cast<int>(k);
                const Vector2 casa = canto + Vector2(kCasa * (0.5f + static_cast<float>(i % kPorFileira)),
                                                     kCasa * (static_cast<float>(fileiras) - 0.5f - static_cast<float>(i / kPorFileira)));
                const Vector2 onde = Vector2::Lerp(mLevados[k], casa, u * u);
                if (u < 1.0f) l.Acrescentar(onde, casa, campo.Cor(70));
                l.Preencher(onde - Vector2(2.5f, 2.5f), onde + Vector2(2.5f, 2.5f), ComAlfa(campo.Cor(230), alfa));
            }
            // A mochila: o corpo, a tampa e a alca.
            const Vector2 de = canto - Vector2(4.0f, 4.0f);
            const Vector2 ate = canto + Vector2(kCasa * static_cast<float>(kPorFileira), kCasa * static_cast<float>(fileiras)) + Vector2(4.0f, 4.0f);
            const SDL_Color cor = ComAlfa(campo.Cor(220), alfa);
            Retangulo(l, de, ate, cor);
            l.Acrescentar(Vector2(meio.x - 7.0f, de.y), Vector2(meio.x - 7.0f, de.y - 7.0f), cor);
            l.Acrescentar(Vector2(meio.x - 7.0f, de.y - 7.0f), Vector2(meio.x + 7.0f, de.y - 7.0f), cor);
            l.Acrescentar(Vector2(meio.x + 7.0f, de.y - 7.0f), Vector2(meio.x + 7.0f, de.y), cor);
        }

        /// Acesa enchendo; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kMostra};
            return campo.AteGastar();
        }

    private:
        [[nodiscard]] Vector2 Meio(const Campo& campo) const {
            return campo.Centro() - Vector2(campo.aEsquerda.Pe(mColuna) + 0.5f * kLargura, kAcima);
        }

        Carimbo mCarimbo;
        int mColuna = 0;
        /// De onde veio cada um dos que entraram, e ha quanto tempo (s); negativo sem mochila.
        std::vector<Vector2> mLevados;
        float mIdade = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarMochila(Campo& campo) { return std::make_unique<Mochila>(campo); }
}
