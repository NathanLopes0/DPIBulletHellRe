//
// O balanceamento de carga (INF 310, o Vitor) valendo na luta: a cada 10 s o balanceador fica armado e
// olha a metade de baixo do campo como dois nos, o da esquerda e o da direita. Se o no do aluno pesa -
// pelo menos quatro tiros e o dobro dos do outro - e o aluno ja corre para o outro, migra para ele, no espelho de onde
// estava, se la esta livre. Senao, espera armado. No modo de plataforma e na camera do Lucas Ferreira
// nao migra.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Balanceamento;

    /// A seta da migracao fica no campo por tanto (s).
    constexpr float kVidaDaMigracao = 0.9f;
    /// As barras de carga: tanto (px) acima do fundo da moldura, com esta altura; cheias com kCheia tiros.
    constexpr float kBarraAcima = 6.0f;
    constexpr float kBarraAltura = 3.0f;
    constexpr int kCheia = 8;

    class Balanceamento final : public Poder {
    public:
        explicit Balanceamento(Campo& campo)
            : mCarimbo(campo), mNo0(campo.Texto(12, 70)), mNo1(campo.Texto(12, 70)), mMigrate(campo.Texto(13, 70)) {
            for (DrawTextComponent* t : {mNo0, mNo1, mMigrate}) t->SetColor(ParaVector3(campo.Cor()));
            mMigrate->SetText("migrate");
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mMigracao) {
                mMigracao->idade += deltaTime;
                if (mMigracao->idade > kVidaDaMigracao) mMigracao.reset();
            }
            // A carga de cada no, para as barras e para a conta: os tiros soltos que machucariam o aluno
            // (os da classe dele passam por ele).
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            std::vector<Vector2> soltos;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Classe() < 0 || p->Classe() != campo.aluno.Classe()) soltos.push_back(CentroDe(*p));
            }
            mCargas = Cargas(soltos, f.x, f.x + f.w, f.y + f.h / 2.0f);
            const float t = Agora();
            // No modo de plataforma, ou preso na camera do Lucas Ferreira, nao ha outro no; e o snapshot
            // voltando (que corre depois) desfaria a migracao.
            if (!Armado(t, mUltimo) || campo.aluno.Chao() || campo.aluno.NaCamera() || campo.restaurando) return;
            const Vector2 c = campo.Centro();
            const int no = No(c.x, f.x, f.x + f.w);
            const int meus = no == 0 ? mCargas.first : mCargas.second;
            const int outros = no == 0 ? mCargas.second : mCargas.first;
            if (!Migra(meus, outros) || !campo.aluno.Embalado() || !ParaOOutro(no, campo.Rumo())) return;
            // O outro no: o espelho de onde ele esta, nos limites dele (Player::PrenderNoCampo), como o do
            // nao-determinismo.
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float largura = desenho ? static_cast<float>(desenho->GetSpriteWidth()) : 0.0f;
            const Vector2 posicao =
                Aprendizados::NaoDeterminismo::Espelho(campo.aluno.GetPosition(), f.x + largura, f.x + f.w - largura);
            const Vector2 aoCentro = c - campo.aluno.GetPosition();
            const Vector2 para = posicao + aoCentro;
            if (!Livre(para, Perigos(campo)) || campo.EmZona(para)) return;
            campo.aluno.SetPosition(posicao);
            campo.DarImpeto(Aprendizados::Impulso::kDepoisDoSalto);
            mMigracao = Migracao{c, para, 0.0f};
            mUltimo = t;
            Agiu();
            mCarimbo.Bater("migrou", para + Vector2(0.0f, -46.0f), campo.Cor());
            campo.Tocar("toque.wav", 35);
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            // Embaixo, as duas barras de carga, cada uma na metade dela, com a conta - rente ao fundo da
            // moldura, que fica meio desenho do aluno acima do fim do campo (Hud::AreaDoAluno).
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float alturaDoAluno = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 0.0f;
            const float y = f.y + f.h - alturaDoAluno / 2.0f - kBarraAcima - kBarraAltura;
            const float meia = f.w / 2.0f;
            const std::pair<int, int> cargas = mCargas;
            const int cada[2]{cargas.first, cargas.second};
            for (int k = 0; k < 2; ++k) {
                const float x0 = f.x + meia * static_cast<float>(k) + 60.0f;
                const float largura = meia - 120.0f;
                const float cheia = std::min(1.0f, static_cast<float>(cada[k]) / static_cast<float>(kCheia));
                Retangulo(l, Vector2(x0, y), Vector2(x0 + largura, y + kBarraAltura), campo.Cor(110));
                if (cheia > 0.0f) {
                    l.Preencher(Vector2(x0, y), Vector2(x0 + largura * cheia, y + kBarraAltura), campo.Cor(150));
                }
            }
            Escrever(mNo0, mEscrito0, "nó 0: " + std::to_string(cargas.first), Vector2(f.x + 100.0f, y - 11.0f));
            Escrever(mNo1, mEscrito1, "nó 1: " + std::to_string(cargas.second), Vector2(f.x + meia + 100.0f, y - 11.0f));
            // A migracao: a seta do lugar de antes ao novo, com migrate.
            mMigrate->SetIsVisible(mMigracao.has_value());
            if (!mMigracao) return;
            const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - mMigracao->idade / kVidaDaMigracao);
            Vector2 rumo = mMigracao->ate - mMigracao->de;
            if (rumo.LengthSq() < 1.0f) return;
            rumo.Normalize();
            const Vector2 de = mMigracao->de + rumo * 20.0f;
            const Vector2 ate = mMigracao->ate - rumo * 20.0f;
            l.Acrescentar(de, ate, cor);
            const Vector2 lado(-rumo.y, rumo.x);
            l.Acrescentar(ate, ate - rumo * 8.0f + lado * 4.5f, cor);
            l.Acrescentar(ate, ate - rumo * 8.0f - lado * 4.5f, cor);
            Contorno(l, mMigracao->de, ComAlfa(campo.Cor(), 0.5f * (1.0f - mMigracao->idade / kVidaDaMigracao)));
            mMigrate->GetOwner()->SetPosition((mMigracao->de + mMigracao->ate) * 0.5f + Vector2(0.0f, -14.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

    private:
        struct Migracao {
            Vector2 de;
            Vector2 ate;
            float idade = 0.0f;
        };

        static Vector2 CentroDe(const Actor& quem) {
            const auto* colisor = quem.GetComponent<CircleColliderComponent>();
            return colisor ? colisor->GetCenter() : quem.GetPosition();
        }

        /// O que machuca o aluno onde ele chegar, com o raio de cada um: os tiros do professor que o
        /// acertariam (os postos tambem; Colisoes::TiroDoChefeNoAluno) e os corpos do professor.
        static std::vector<Perigo> Perigos(const Campo& campo) {
            std::vector<Perigo> perigos;
            const auto perigo = [](const Actor& quem) {
                const auto* colisor = quem.GetComponent<CircleColliderComponent>();
                return colisor ? Perigo{colisor->GetCenter(), colisor->GetRadius()} : Perigo{quem.GetPosition(), 0.0f};
            };
            if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis()) {
                for (const auto& p : gerente->GetBossProjectiles()) {
                    if (!p || p->GetState() != ActorState::Active) continue;
                    if (p->Enfeite() || p->Abrigo() || p->Falso()) continue;
                    if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                    perigos.push_back(perigo(*p));
                }
            }
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) perigos.push_back(perigo(*corpo));
            }
            return perigos;
        }

        static void Escrever(DrawTextComponent* texto, std::string& escrito, const std::string& novo,
                             const Vector2 onde) {
            if (novo != escrito) {
                escrito = novo;
                texto->SetText(novo);
            }
            texto->GetOwner()->SetPosition(onde);
            texto->SetIsVisible(true);
        }

        Carimbo mCarimbo;
        DrawTextComponent* mNo0 = nullptr;
        DrawTextComponent* mNo1 = nullptr;
        DrawTextComponent* mMigrate = nullptr;
        std::string mEscrito0;
        std::string mEscrito1;
        std::pair<int, int> mCargas{0, 0};
        std::optional<Migracao> mMigracao;
        /// Quando migrou pela ultima vez (relogio do poder); negativo nunca.
        float mUltimo = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarBalanceamento(Campo& campo) { return std::make_unique<Balanceamento>(campo); }
}
