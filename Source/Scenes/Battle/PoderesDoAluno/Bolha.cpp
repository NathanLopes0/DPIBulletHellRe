//
// O event bubbling (INF 321, o Lucas) valendo na luta: quatro raspoes, e um evento sai do aluno e borbulha -
// passa pela div, pelo body e pelo html - ate o professor, estourando os tiros por onde passa.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Bolha;

    /// A tag por onde a bolha passa, ao lado dela (px).
    constexpr float kDaTag = 30.0f;
    /// O clarao da chegada: quanto dura (s) e ate onde abre (px).
    constexpr float kVidaDoClarao = 0.4f;
    constexpr float kClarao = 90.0f;

    class Bolha final : public ACadaRaspoes {
    public:
        explicit Bolha(const Campo& campo) : ACadaRaspoes(campo, kRaspoes), mTag(campo.Texto(18, 90)) {
            mTag->SetColor(ParaVector3(campo.Cor()));
        }

        /// Antes das colisoes: o tiro em que ela encosta estoura antes de acertar o aluno.
        void AntesDasColisoes(Campo& campo) override {
            for (UmaBolha& b : mBolhas) {
                const float raio = Raio(b.u);
                for (BossProjectile* p : campo.TirosSoltos()) {
                    if (b.estoura <= 0) break;
                    const Vector2 onde = CentroDoTiro(*p);
                    const float encosta = raio + RaioDoTiro(*p);
                    if ((onde - b.onde).LengthSq() > encosta * encosta) continue;
                    campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                    p->Kill();
                    --b.estoura;
                }
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const UmaBolha& b : mBolhas) {
                // Ela treme, com o brilho no alto, e deixa bolhinhas para tras.
                const float t = campo.Relogio();
                const float raio = Raio(b.u) + 1.5f * std::sin(t * 9.0f);
                Disco(l, b.onde, raio, campo.Cor(40));
                Circulo(l, b.onde, raio, campo.Cor(230), 24);
                const Vector2 brilho = b.onde + Vector2(-0.45f, -0.45f) * raio;
                Grossa(l, brilho, brilho + Vector2(0.22f, -0.18f) * raio, 4.0f, kBranco);
                for (int k = 1; k <= 3; ++k) {
                    const auto passo = static_cast<float>(k);
                    const Vector2 atras(5.0f * std::sin(t * 7.0f + 2.0f * passo), raio + 13.0f * passo);
                    Circulo(l, b.onde + atras, 7.0f - 1.6f * passo, campo.Cor(static_cast<Uint8>(200 - 45 * k)), 8);
                }
            }
            Clarao(l, mChegou, kClarao, mDesdeAChegada / kVidaDoClarao, kBranco);
            // A tag da que vai mais adiante.
            mTag->SetIsVisible(!mBolhas.empty());
            if (mBolhas.empty()) return;
            const UmaBolha& b = mBolhas.front();
            mTag->SetText(std::string("<") + Elemento(b.u) + ">");
            mTag->GetOwner()->SetPosition(b.onde + Vector2(Raio(b.u) + kDaTag, 0.0f));
        }

    private:
        struct UmaBolha {
            Vector2 onde;
            float inteiro = 0.0f;   ///< a distancia ao professor (px) de onde ela saiu
            float u = 0.0f;         ///< quanto do caminho ja foi (0 a 1)
            int estoura = kEstoura;
        };

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            const Vector2 aluno = campo.Centro();
            const std::optional<Vector2> professor = campo.CentroDoProfessor(aluno);
            if (!professor) return false;
            mBolhas.push_back({aluno, (*professor - aluno).Length()});
            Carimbar(campo, "bubbles: true");
            campo.Tocar("toque.wav", 40);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            mDesdeAChegada += deltaTime;
            for (UmaBolha& b : mBolhas) {
                const std::optional<Vector2> professor = campo.CentroDoProfessor(b.onde);
                // Sem professor (entre duas fases), ela espera onde esta.
                if (!professor) continue;
                const float falta = (*professor - b.onde).Length();
                const float passo = kRapidez * deltaTime;
                b.u = Caminho(b.inteiro, falta - passo);
                if (falta > passo) {
                    b.onde += (*professor - b.onde) * (passo / falta);
                    continue;
                }
                b.u = 1.0f;
                mChegou = *campo.Acertar(b.onde, kVale);
                mDesdeAChegada = 0.0f;
                campo.Avisar(Campo::Feito::Borbulhou, mChegou);
                b.estoura = -1;
            }
            mBolhas.erase(std::remove_if(mBolhas.begin(), mBolhas.end(), [](const UmaBolha& b) { return b.estoura < 0; }),
                          mBolhas.end());
        }

        DrawTextComponent* mTag = nullptr;
        /// As que sobem, da mais velha a mais nova.
        std::vector<UmaBolha> mBolhas;
        Vector2 mChegou;
        float mDesdeAChegada = kVidaDoClarao;
    };
}

    std::unique_ptr<Poder> CriarBolha(Campo& campo) { return std::make_unique<Bolha>(campo); }
}
