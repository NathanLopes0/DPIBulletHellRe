//
// O HLT (INF 250, o Ricardo) valendo na luta: o clock para, e o professor e os tiros dele congelam onde
// estao; o aluno continua. A cada 18 s, por 1,5 s.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Hlt;

    /// O tiro congelado: o ponteiro guardado so e o mesmo tiro se a idade bate - o pool o recicla. A
    /// mesma folga do hlt do Ricardo orientador (PoderEmCampo).
    constexpr float kFolgaDaIdade = 0.15f;
    /// A onda do clock, no alto do campo, embaixo do quadro da fase e da grade: quanto abaixo do topo, meio
    /// periodo, a altura e a rapidez (px, px/s).
    constexpr float kAbaixoDoTopo = 78.0f;
    constexpr float kMeioPeriodo = 20.0f;
    constexpr float kAlturaDaOnda = 18.0f;
    constexpr float kRapidezDaOnda = 160.0f;
    /// O colchete em volta de cada tiro congelado: a meia largura e o braco (px).
    constexpr float kColchete = 15.0f;
    constexpr float kBraco = 6.0f;
    constexpr float kGrossura = 2.5f;
    /// O veu do campo parado (o alfa do preto): por baixo dos tiros, que continuam a vista (V4).
    constexpr Uint8 kVeu = 60;

    class Hlt final : public Poder {
    public:
        explicit Hlt(Campo& campo) : mCarimbo(campo), mParado(campo.Texto(56, 200)) {
            // Escuro: grande assim, le-se do mesmo jeito, e os tiros por cima continuam mais claros (V4).
            const SDL_Color cor = campo.Cor();
            mParado->SetText("HLT");
            mParado->SetColor(ParaVector3({static_cast<Uint8>(cor.r * 2 / 3), static_cast<Uint8>(cor.g * 2 / 3),
                                           static_cast<Uint8>(cor.b * 2 / 3), 255}));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // HLT: o professor para junto (Boss::Congelar) - a fase dele nao anda e nada sai -, a vez
                // inteira, em segundos de luta: mais longa com a interrupcao (S12).
                mVezes = vezes;
                mCongelados.clear();
                const float segundos = kRitmo.duracao * Relogio().naVez;
                for (Boss* corpo : campo.batalha.Corpos()) {
                    if (corpo && corpo->GetState() == ActorState::Active) corpo->Congelar(segundos);
                }
                const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
                mCarimbo.Bater("HLT", Vector2(f.x + f.w / 2.0f, f.y + kAbaixoDoTopo + 24.0f), kBranco);
                campo.Tocar("toque.wav", 50);
                campo.Avisar(Campo::Feito::ClockParou, campo.Centro());
                mParou = true;
            }
            campo.clockParado = kRitmo.Agindo(t);
            if (mParou && !campo.clockParado) {
                mParou = false;
                campo.Avisar(Campo::Feito::ClockVoltou, campo.Centro());
            }
        }

        /// Antes das colisoes: cada tiro solto do professor volta para onde congelou - os que nascem
        /// tambem. No fim, a velocidade de cada um volta. So os tiros vivos deste quadro
        /// (Campo::TirosSoltos) sao tocados: o ponteiro guardado so serve de chave e nunca e seguido,
        /// porque o tiro pode ter voltado ao pool, ou o pool ter ido embora com o chefe.
        void AntesDasColisoes(Campo& campo) override {
            // A vez e a do relogio do poder; a idade dos tiros (Mesmo), a do relogio da luta.
            const float t = campo.Relogio();
            const bool agindo = kRitmo.Agindo(Agora());
            if (!agindo && mCongelados.empty()) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                auto* corpo = p->GetComponent<RigidBodyComponent>();
                auto achado = mCongelados.find(p);
                const bool mesmo = achado != mCongelados.end() && Mesmo(achado->second, *p, t);
                if (!agindo) {
                    // O clock volta: a velocidade de cada um tambem.
                    if (mesmo && corpo && !achado->second.jaParado) corpo->SetVelocity(achado->second.velocidade);
                    continue;
                }
                if (!mesmo) {
                    // Novo, ou o pool o reciclou no mesmo endereco: congela onde esta agora.
                    const Vector2 velocidade = corpo ? corpo->GetVelocity() : Vector2::Zero;
                    const Congelado novo{p->GetPosition(), velocidade, p->TempoDeVida(), t,
                                         campo.EmDupla() && velocidade.LengthSq() <= 0.0f};
                    achado = mCongelados.insert_or_assign(p, novo).first;
                } else {
                    // O pivo da particao o empurrou neste quadro: o lugar dele agora e o novo.
                    achado->second.posicao.x += campo.Empurrao(*p);
                }
                p->SetPosition(achado->second.posicao);
                if (corpo && !achado->second.jaParado) corpo->SetVelocity(Vector2::Zero);
            }
            if (!agindo) mCongelados.clear();
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            DrawLinhasComponent& l = campo.Linhas();
            const float y = f.y + kAbaixoDoTopo;
            const bool agindo = kRitmo.Agindo(t);
            mParado->SetIsVisible(agindo);
            if (agindo) {
                // Parado: o campo escurece por baixo dos tiros, cada um fica entre colchetes, e o clock e uma
                // linha reta.
                l.Preencher(Vector2(f.x, f.y), Vector2(f.x + f.w, f.y + f.h), SDL_Color{0, 0, 0, kVeu});
                Grossa(l, Vector2(f.x + 8.0f, y), Vector2(f.x + f.w - 8.0f, y), kGrossura, ComAlfa(kBranco, 0.8f));
                mParado->GetOwner()->SetPosition(Vector2(f.x + f.w / 2.0f, f.y + 0.5f * f.h));
                for (const auto& [tiro, c] : mCongelados) {
                    for (const float lado : {-1.0f, 1.0f}) {
                        const float x = c.posicao.x + lado * kColchete;
                        l.Acrescentar(Vector2(x, c.posicao.y - kColchete), Vector2(x, c.posicao.y + kColchete), campo.Cor(170));
                        for (const float ponta : {-kColchete, kColchete}) {
                            l.Acrescentar(Vector2(x, c.posicao.y + ponta), Vector2(x - lado * kBraco, c.posicao.y + ponta),
                                          campo.Cor(170));
                        }
                    }
                }
                return;
            }
            // Logo antes: a onda do clock aparece, batendo - e achata quando para.
            const float proxima = kRitmo.Comeco(kRitmo.Vezes(t));
            if (t < proxima - kAntes) return;
            const float u = std::clamp((proxima - t) / kAntes, 0.0f, 1.0f);
            OndaQuadrada(l, f.x + 8.0f, f.x + f.w - 8.0f, y, kMeioPeriodo, kAlturaDaOnda * u, t * kRapidezDaOnda,
                         ComAlfa(campo.Cor(), 0.5f + 0.4f * (1.0f - u)));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        /// O "HLT" grande no meio do campo, enquanto ele esta parado.
        DrawTextComponent* mParado = nullptr;
        int mVezes = 0;
        bool mParou = false;
        /// O tiro congelado: onde e com que velocidade parou, e a idade dele quando parou.
        struct Congelado {
            Vector2 posicao;
            Vector2 velocidade;
            float idade = 0.0f;
            float desde = 0.0f;
            /// Na dupla, o HLT do outro aluno pode ja ter parado este tiro: a velocidade dele agora e um zero
            /// que nao e dele, e quem a devolve e quem a guardou. Este so segura a posicao.
            bool jaParado = false;
        };
        /// Pelo endereco do tiro, so para achar (a ordem do mapa nunca decide nada).
        std::unordered_map<const BossProjectile*, Congelado> mCongelados;

        /// O pool recicla o projetil: o tiro vivo 'p' no endereco guardado so e o mesmo se a idade dele
        /// bate com a de quando congelou.
        static bool Mesmo(const Congelado& c, const BossProjectile& p, const float agora) {
            return std::fabs(p.TempoDeVida() - (c.idade + (agora - c.desde))) <= kFolgaDaIdade;
        }
    };
}

    std::unique_ptr<Poder> CriarHlt(Campo& campo) { return std::make_unique<Hlt>(campo); }
}
