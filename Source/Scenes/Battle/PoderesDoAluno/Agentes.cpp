//
// Os agentes (INF 420, o Julio) valendo na luta: dois agentes voam com o aluno e atiram sozinhos.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <memory>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"
#include "../../../Motor/CaminhosArquivo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Agentes;

    /// Os agentes da fase do Julio: a folha dos tokens, a mesma do poder dele de orientador
    /// (PoderEmCampo, Agentes).
    constexpr const char* kFolha = "Teachers/Projectiles/DPIBHJulioToken";
    constexpr float kEscala = 1.3f;
    /// Entre os dois, o segundo pensa um pouco depois do primeiro: os tiros nao saem juntos (s).
    constexpr float kDefasagem = kEntreTiros / 2.0f;

    class Agentes final : public Poder {
    public:
        explicit Agentes(Campo& campo) : mCarimbo(campo) {
            for (Actor*& figura : mFiguras) {
                auto agente = std::make_unique<Actor>(&campo.batalha);
                agente->SetScale(0.0f);
                auto* anim = agente->AddComponent<DrawAnimatedComponent>(Caminhos::Asset(std::string(kFolha) + ".png"),
                                                                         Caminhos::Asset(std::string(kFolha) + ".json"),
                                                                         campo.Ordem() + 5);
                anim->AddAnimation("Anda", {8, 9, 10, 11});
                anim->SetAnimation("Anda");
                anim->SetIsVisible(false);
                figura = campo.batalha.AddActor(std::move(agente));
            }
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                for (size_t k = 0; k < mDesde.size(); ++k) mDesde[k] = kDefasagem * static_cast<float>(k);
                mCarimbo.Bater("agentes", campo.Centro() + Vector2(0.0f, -54.0f), Campo::Cor());
            }
            const bool agindo = kRitmo.Agindo(t);
            const float vida = agindo ? t - kRitmo.Comeco(vezes - 1) : 0.0f;
            for (size_t k = 0; k < mFiguras.size(); ++k) {
                Actor* figura = mFiguras[k];
                auto* anim = figura ? figura->GetComponent<DrawAnimatedComponent>() : nullptr;
                if (!anim) continue;
                anim->SetIsVisible(agindo);
                if (!agindo) continue;
                const Vector2 onde = campo.Centro() + Lugar(static_cast<int>(k), vida);
                figura->SetPosition(onde);
                figura->SetScale(kEscala * Tamanho(vida, kRitmo.duracao));
                // Cada um decide sozinho: pensa (o '…') e lanca uma Duvida no professor mais perto.
                mDesde[k] += deltaTime;
                if (mDesde[k] < kEntreTiros || Tamanho(vida, kRitmo.duracao) < 1.0f) continue;
                mDesde[k] -= kEntreTiros;
                const Boss* alvo = campo.ProfessorMaisPerto(onde);
                Vector2 rumo = alvo ? alvo->GetPosition() - onde : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(onde, rumo);
            }
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!kRitmo.Agindo(t)) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float vida = t - kRitmo.Comeco(kRitmo.Vezes(t) - 1);
            const float tamanho = Tamanho(vida, kRitmo.duracao);
            for (size_t k = 0; k < mFiguras.size(); ++k) {
                if (!mFiguras[k]) continue;
                const Vector2 onde = mFiguras[k]->GetPosition();
                // Nascendo, o anel abre em volta dele.
                if (vida < kNascer * 2.0f) Circulo(l, onde, 26.0f * std::min(1.0f, vida / (kNascer * 2.0f)), Campo::Cor(160), 12);
                if (tamanho < 1.0f) continue;
                // O fio fino ate o alvo dele.
                if (const Boss* alvo = campo.ProfessorMaisPerto(onde)) {
                    Tracejado(l, onde, alvo->GetPosition(), 9.0f, 50.0f * t, 1.5f, Campo::Cor(75));
                }
                l.Clarear(onde, 30.0f, Campo::Cor(90));
                // O '…' de quem esta pensando: um ponto a mais a cada quarto do tempo entre dois tiros.
                const int pontos = Pensando(mDesde[k]);
                for (int p = 0; p < pontos; ++p) {
                    const Vector2 c = onde + Vector2(-10.0f + 10.0f * static_cast<float>(p), -25.0f);
                    Disco(l, c, 3.0f, ComAlfa(kBranco, 0.9f));
                }
            }
        }

        /// Esperando, enche ate a proxima vez; com os agentes no ar, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        std::array<Actor*, kQuantos> mFiguras{};
        /// O tempo de cada um desde o ultimo tiro (s).
        std::array<float, kQuantos> mDesde{};
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarAgentes(Campo& campo) { return std::make_unique<Agentes>(campo); }
}
