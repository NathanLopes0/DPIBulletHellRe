//
// O SELECT (INF 220, o Thiago) valendo na luta: a cada oito Duvidas, a nona e uma consulta - a coluna
// inteira do aluno, de uma vez, sem tempo de voo.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Select;

    /// As casas da consulta, numa coluna do lado esquerdo do aluno (o pipeline fica do direito): o
    /// lado de cada uma, o vao entre elas e quanto ficam do centro (px).
    constexpr float kCasa = 6.0f;
    constexpr float kVao = 2.0f;
    constexpr float kAoLado = 30.0f;
    /// As linhas da tabela na coluna acesa, uma a cada tanto (px).
    constexpr float kEntreLinhas = 26.0f;

    class Select final : public Poder {
    public:
        explicit Select(Campo& campo) : mCabecalho(campo.Texto(16, 120)) {
            mCabecalho->SetText("SELECT");
            mCabecalho->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            if (mIdade >= 0.0f) {
                mIdade += deltaTime;
                if (mIdade >= kVidaDaColuna) mIdade = -1.0f;
            }
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // As Duvidas novas do aluno, uma a uma: a nona depois de oito e a consulta.
            std::unordered_set<std::uint64_t> vivas;
            PlayerProjectile* consulta = nullptr;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Murchando()) continue;
                if (Consulta(mDuvidas++)) consulta = tiro.get();
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            if (consulta) Consultar(campo, *consulta);
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();

            // A coluna acesa: a tabela inteira de uma vez, com o cabecalho, apagando de cima para baixo.
            if (mIdade >= 0.0f) {
                const float u = mIdade / kVidaDaColuna;
                const float baixo = f.y + f.h;
                const float topo = f.y + f.h * u;
                const SDL_Color cor = ComAlfa(campo.Cor(), 0.9f - 0.4f * u);
                const float x0 = mX - kMeiaColuna;
                const float x1 = mX + kMeiaColuna;
                l.Acrescentar(Vector2(x0, topo), Vector2(x0, baixo), cor);
                l.Acrescentar(Vector2(x1, topo), Vector2(x1, baixo), cor);
                for (float y = f.y + kEntreLinhas; y < baixo; y += kEntreLinhas) {
                    if (y >= topo) l.Acrescentar(Vector2(x0, y), Vector2(x1, y), ComAlfa(cor, 0.5f));
                }
                if (topo <= f.y + kEntreLinhas) {
                    // A linha dupla do cabecalho.
                    l.Acrescentar(Vector2(x0, f.y + kEntreLinhas - 3.0f), Vector2(x1, f.y + kEntreLinhas - 3.0f), cor);
                }
                mCabecalho->GetOwner()->SetPosition(Vector2(mX, f.y + 12.0f));
            }
            mCabecalho->SetIsVisible(mIdade >= 0.0f && mIdade < kVidaDaColuna / 2.0f);

            // As casas da consulta, de baixo para cima: quantas Duvidas ja foram desde a ultima.
            const int cheias = Cheias(mDuvidas);
            const float altura = static_cast<float>(kCasas) * kCasa + static_cast<float>(kCasas - 1) * kVao;
            const float x = c.x - kAoLado - kCasa;
            for (int k = 0; k < kCasas; ++k) {
                const float y = c.y + altura / 2.0f - kCasa - static_cast<float>(k) * (kCasa + kVao);
                const bool cheia = k < cheias;
                const SDL_Color cor = cheia ? campo.Cor(230) : campo.Cor(90);
                Retangulo(l, Vector2(x, y), Vector2(x + kCasa, y + kCasa), cor);
                if (cheia) l.Acrescentar(Vector2(x + 1.5f, y + kCasa / 2.0f), Vector2(x + kCasa - 1.5f, y + kCasa / 2.0f), cor);
            }
        }

        /// Enchendo com as oito Duvidas; acesa, a coluna apagando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kVidaDaColuna};
            return {false, static_cast<float>(Cheias(mDuvidas)) / static_cast<float>(kCasas)};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida ja e a consulta.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Consulta(mDuvidas)) ++mDuvidas;
        }

    private:
        DrawTextComponent* mCabecalho = nullptr;
        /// As Duvidas do aluno ja vistas (e as respostas da consulta, que nao contam).
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// A coluna acesa: onde, e ha quanto tempo (s); negativo apagada.
        float mX = 0.0f;
        float mIdade = -1.0f;

        void Consultar(Campo& campo, PlayerProjectile& duvida) {
            mX = campo.Centro().x;
            mIdade = 0.0f;
            duvida.Gastar();
            // O professor na coluna leva na hora: a resposta nasce nele, sem tempo de voo.
            std::vector<Vector2> alvos;
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (!corpo || corpo->GetState() != ActorState::Active) continue;
                const auto* colisor = corpo->GetComponent<CircleColliderComponent>();
                const Vector2 centro = colisor ? colisor->GetCenter() : corpo->GetPosition();
                if (NaColuna(mX, centro.x, colisor ? colisor->GetRadius() : 0.0f)) alvos.push_back(centro);
            }
            for (const Vector2& centro : alvos) {
                if (PlayerProjectile* resposta = campo.aluno.DispararExtra(centro, Vector2(0.0f, -1.0f))) {
                    mVistas.insert(resposta->Id());
                }
            }
            // E os derrubaveis da coluna caem.
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (!p->Derrubavel()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                if (!NaColuna(mX, onde.x, colisor ? colisor->GetRadius() : 0.0f)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
            }
            campo.Avisar(Campo::Feito::Consultou, campo.Centro());
            campo.Tocar("toque.wav", 50);
        }
    };
}

    std::unique_ptr<Poder> CriarSelect(Campo& campo) { return std::make_unique<Select>(campo); }
}
