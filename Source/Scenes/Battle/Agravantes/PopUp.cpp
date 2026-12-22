//
// O pop-up (INF 321, o Lucas) como agravante: janelas se abrem no alto, em cima do aluno, e descem devagar.
// So o "x" do canto e derrubavel, e derruba-lo fecha a janela inteira.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace P = PopUp;

    constexpr SDL_Color kJanela{120, 190, 255, 255};
    constexpr SDL_Color kX{240, 110, 100, 255};
    /// A janela nasce tanto (px) abaixo do alto do campo.
    constexpr float kDoAlto = 10.0f;
    /// A fechada encolhe por tanto (s).
    constexpr float kFecha = 0.25f;
    /// Metade do lado da moldura, com os tiros dentro (px), e a barra do titulo.
    constexpr float kMeia = P::kEspaco * static_cast<float>(P::kLado) / 2.0f;
    constexpr float kBarra = P::kEspaco;
    /// O "x" e de outra cor: a animacao dele em projeteis.json.
    constexpr const char* kAnimacaoDoX = "Regra";

    class PopUpEmCampo final : public Agravante {
    public:
        PopUpEmCampo(const int nivel, std::vector<Player*> alunos) : mNivel(Nivel(nivel)), mAlunos(std::move(alunos)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float agora = campo.Relogio();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mSeguidos.Conferir(campo.TirosSoltos());
            for (Janela& j : mJanelas) Andar(campo, j, agora);
            const auto acabou = [agora](const Janela& j) {
                return j.estado == Estado::Fora || (j.estado == Estado::Fechada && agora - j.quando > kFecha);
            };
            mJanelas.erase(std::remove_if(mJanelas.begin(), mJanelas.end(), acabou), mJanelas.end());

            if (agora < P::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            const int quantas = P::Janelas(mNivel);
            const float aluno = AlunoDaVez(campo, mVez++);
            for (int k = 0; k < quantas; ++k) {
                Janela j;
                j.centro = Vector2(P::Onde(k, quantas, aluno, f.x, f.x + f.w), f.y + kDoAlto + kMeia);
                j.quando = agora;
                mJanelas.push_back(j);
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            const float agora = campo.Relogio();
            for (const Janela& j : mJanelas) {
                float quanto = 1.0f;
                if (j.estado == Estado::Abrindo) quanto = std::min(1.0f, (agora - j.quando) / P::kAbre);
                if (j.estado == Estado::Fechada) quanto = std::max(0.0f, 1.0f - (agora - j.quando) / kFecha);
                const Vector2 meia(kMeia * quanto, kMeia * quanto);
                DrawLinhasComponent& l = campo.Linhas();
                const SDL_Color cor = PoderesDoAluno::ComAlfa(kJanela, 0.7f);
                l.Preencher(j.centro - meia, j.centro + meia, PoderesDoAluno::ComAlfa(kJanela, 0.08f));
                PoderesDoAluno::Retangulo(l, j.centro - meia, j.centro + meia, cor);
                if (quanto < 1.0f) continue;
                // A barra do titulo, e a casa do "x".
                const Vector2 canto = j.centro + Vector2(kMeia, -kMeia);
                l.Preencher(canto - Vector2(2.0f * kMeia, 0.0f), canto + Vector2(0.0f, kBarra),
                            PoderesDoAluno::ComAlfa(kJanela, 0.12f));
                PoderesDoAluno::Retangulo(l, canto - Vector2(kBarra, 0.0f), canto + Vector2(0.0f, kBarra),
                                          PoderesDoAluno::ComAlfa(kX, 0.8f));
            }
        }

    private:
        enum class Estado { Abrindo, Aberta, Fechada, Fora };
        struct Janela {
            Vector2 centro;
            float quando = 0.0f;   ///< quando ela comecou a abrir, ou a fechar
            Estado estado = Estado::Abrindo;
            BossProjectile* fechar = nullptr;
            std::vector<BossProjectile*> tiros;
        };

        /// O x do aluno em cima de quem a janela da vez 'vez' se abre: na dupla, um de cada vez.
        [[nodiscard]] float AlunoDaVez(const PoderesDoAluno::Campo& campo, const int vez) const {
            const std::size_t n = mAlunos.size();
            for (std::size_t k = 0; k < n; ++k) {
                const Player* aluno = mAlunos[(static_cast<std::size_t>(vez) + k) % n];
                if (aluno && aluno->GetState() == ActorState::Active) return aluno->GetPosition().x;
            }
            return campo.Centro().x;
        }

        /// Onde fica o tiro da celula 'c', em relacao ao centro da janela.
        static Vector2 Lugar(const int c) {
            const float meio = static_cast<float>(P::kLado - 1) / 2.0f;
            return Vector2((static_cast<float>(c % P::kLado) - meio) * P::kEspaco,
                           (static_cast<float>(c / P::kLado) - meio) * P::kEspaco);
        }

        void Andar(PoderesDoAluno::Campo& campo, Janela& j, const float agora) {
            if (j.estado == Estado::Abrindo && agora - j.quando >= P::kAbre) {
                Abrir(campo, j);
                return;
            }
            if (j.estado != Estado::Aberta) return;
            if (mSeguidos.Vivo(j.fechar)) {
                j.centro = j.fechar->GetPosition() - Lugar(P::kFechar);
                return;
            }
            // O "x" saiu do campo junto com a janela, ou alguem o derrubou: ai ela fecha.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            if (j.centro.y + Lugar(P::kFechar).y > f.y + f.h) {
                j.estado = Estado::Fora;
                return;
            }
            j.estado = Estado::Fechada;
            j.quando = agora;
            for (BossProjectile* tiro : j.tiros) {
                if (mSeguidos.Vivo(tiro)) tiro->Kill();
            }
        }

        void Abrir(PoderesDoAluno::Campo& campo, Janela& j) {
            for (const int c : P::Moldura()) {
                BossProjectile* tiro = Lancar(campo.batalha, j.centro + Lugar(c), Vector2(0.0f, P::Rapidez(mNivel)),
                                              mContagem, Id::PopUp);
                if (!tiro) continue;
                tiro->DefinirDerrubavel(c == P::kFechar);
                mSeguidos.Seguir(tiro);
                if (c == P::kFechar) {
                    j.fechar = tiro;
                    if (auto* anim = tiro->GetComponent<DrawAnimatedComponent>()) anim->SetAnimation(kAnimacaoDoX);
                } else {
                    j.tiros.push_back(tiro);
                }
            }
            j.estado = j.fechar ? Estado::Aberta : Estado::Fora;
        }

        int mNivel;
        std::vector<Player*> mAlunos;
        int mVez = 0;
        int mContagem = 0;
        Seguidos mSeguidos;
        std::vector<Janela> mJanelas;
    };
}

    std::unique_ptr<Agravante> CriarPopUp(const int nivel, std::vector<Player*> alunos) {
        return std::make_unique<PopUpEmCampo>(nivel, std::move(alunos));
    }
}
