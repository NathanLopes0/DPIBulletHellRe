//
// O k-medias (INF 425, o Daniel) valendo na luta: a cada 12 s, os tiros do professor a ate 220 px do aluno
// viram tres grupos, e cada grupo vira um tiro so, no centroide. O que fica e o mais perto do centroide; com
// o centroide perto demais do aluno, ele fica onde estava.
//

#include "Campo.h"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::KMedias;

    /// O tamanho do simbolo de cada centroide e a grossura dos tracos (px).
    constexpr float kSimbolo = 15.0f;
    constexpr float kTraco = 3.0f;
    /// O desenho fica mais que a vez, apagando: os grupos juntos se leem depois do puxao (s).
    constexpr float kVidaDoDesenho = 1.2f;
    constexpr float kClarao = 40.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    /// O alfa de cada grupo: o mesmo tom (a cor do aluno), tres forcas.
    SDL_Color CorDoGrupo(const Campo& campo, const int g, const float alfa) {
        static constexpr float kForca[kGrupos] = {1.0f, 0.75f, 0.5f};
        return ComAlfa(campo.Cor(), alfa * kForca[g % kGrupos]);
    }

    class KMedias final : public Poder {
    public:
        explicit KMedias(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            Agrupar(campo);
        }

        void Desenhar(Campo& campo) override {
            const float desde = mVezes > 0 ? Agora() - kRitmo.Comeco(mVezes - 1) : kVidaDoDesenho;
            if (desde >= kVidaDoDesenho || mLigacoes.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            // O puxao: cada traco encolhe de onde o tiro estava ate o centroide, na vez.
            const float u = std::min(1.0f, desde / kRitmo.duracao);
            const float some = std::clamp((kVidaDoDesenho - desde) / (kVidaDoDesenho - kRitmo.duracao), 0.0f, 1.0f);
            for (const Ligacao& c : mLigacoes) {
                if (u >= 1.0f) break;
                const Vector2 de = c.de + (c.centro - c.de) * u;
                Grossa(l, de, c.centro, kTraco, CorDoGrupo(campo, c.grupo, 1.0f - 0.5f * u));
            }
            // Os centroides, cada um com o simbolo do grupo: o losango, o quadrado e o triangulo.
            for (std::size_t g = 0; g < mCentros.size(); ++g) {
                const Vector2 c = mCentros[g];
                const SDL_Color cor = ComAlfa(campo.Cor(), some);
                Clarao(l, c, kClarao, desde / kVidaDoDesenho, cor);
                std::vector<Vector2> cantos;
                switch (g % kGrupos) {
                    case 0:
                        cantos = {Vector2(0.0f, -1.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), Vector2(-1.0f, 0.0f)};
                        break;
                    case 1:
                        cantos = {Vector2(-0.75f, -0.75f), Vector2(0.75f, -0.75f), Vector2(0.75f, 0.75f), Vector2(-0.75f, 0.75f)};
                        break;
                    default:
                        cantos = {Vector2(0.0f, -1.0f), Vector2(1.0f, 0.7f), Vector2(-1.0f, 0.7f)};
                        break;
                }
                for (std::size_t k = 0; k < cantos.size(); ++k) {
                    Grossa(l, c + cantos[k] * kSimbolo, c + cantos[(k + 1) % cantos.size()] * kSimbolo, kTraco, cor);
                }
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Ligacao {
            Vector2 de;
            Vector2 centro;
            int grupo = 0;
        };

        void Agrupar(Campo& campo) {
            mLigacoes.clear();
            mCentros.clear();
            const Vector2 aluno = campo.Centro();
            std::vector<BossProjectile*> tiros;
            std::vector<Vector2> pontos;
            for (BossProjectile* p : campo.TirosSoltos()) {
                // Os da classe do aluno ja passam por ele: nao entram na conta.
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const Vector2 onde = CentroDe(*p);
                if ((onde - aluno).LengthSq() > kAlcance * kAlcance) continue;
                tiros.push_back(p);
                pontos.push_back(onde);
            }
            // Com tres ou menos, cada um ja e o seu grupo: nada a juntar.
            if (pontos.size() <= static_cast<std::size_t>(kGrupos)) return;
            const Agrupamento a = Aprendizados::KMedias::Agrupar(pontos, kGrupos);
            mCentros = a.centros;
            for (int g = 0; g < kGrupos; ++g) {
                const Vector2 centro = a.centros[static_cast<std::size_t>(g)];
                // O que fica: o mais perto do centroide.
                std::size_t fica = pontos.size();
                for (std::size_t i = 0; i < pontos.size(); ++i) {
                    if (a.grupo[i] != g) continue;
                    if (fica == pontos.size() ||
                        (pontos[i] - centro).LengthSq() < (pontos[fica] - centro).LengthSq()) {
                        fica = i;
                    }
                }
                if (fica == pontos.size()) continue;
                for (std::size_t i = 0; i < pontos.size(); ++i) {
                    if (a.grupo[i] != g) continue;
                    mLigacoes.push_back({pontos[i], centro, g});
                    if (i == fica) continue;
                    campo.batalha.Faiscar(pontos[i], Hud::Faisca::Dissolvido);
                    tiros[i]->Kill();
                }
                if ((centro - aluno).LengthSq() >= kSeguro * kSeguro) {
                    tiros[fica]->SetPosition(tiros[fica]->GetPosition() + (centro - pontos[fica]));
                }
            }
            mCarimbo.Bater("k = 3", aluno + Vector2(0.0f, -60.0f), campo.Cor());
            campo.Tocar("toque.wav", 40);
        }

        Carimbo mCarimbo;
        std::vector<Ligacao> mLigacoes;
        std::vector<Vector2> mCentros;
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarKMedias(Campo& campo) { return std::make_unique<KMedias>(campo); }
}
