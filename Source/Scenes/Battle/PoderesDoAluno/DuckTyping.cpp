//
// O duck typing (INF 340, o Luizinho) valendo na luta: cada raspao confere um metodo do Pato - anda(), nada(),
// grasna(). Com os tres, os tiros mais perto do aluno sao patos: voam para o professor, e cada um o acerta.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::DuckTyping;

    /// O pato voando para o lado 'lado' (-1 a esquerda, 1 a direita), com a asa em 'bate' (-1 a 1).
    void Pato(DrawLinhasComponent& l, const Vector2 onde, const float lado, const float bate, const SDL_Color cor) {
        const auto p = [&](const float x, const float y) { return onde + Vector2(lado * x, y); };
        // O corpo, do rabo ao peito; a cabeca, com o bico; e a asa.
        const Vector2 corpo[] = {p(-15.0f, -5.0f), p(-9.0f, -1.0f), p(5.0f, -1.0f), p(9.0f, 4.0f), p(4.0f, 10.0f), p(-7.0f, 10.0f)};
        constexpr std::size_t kCantos = std::size(corpo);
        for (std::size_t k = 1; k + 1 < kCantos; ++k) l.Triangulo(corpo[0], corpo[k], corpo[k + 1], ComAlfa(cor, 0.35f));
        for (std::size_t k = 0; k < kCantos; ++k) l.Acrescentar(corpo[k], corpo[(k + 1) % kCantos], cor);
        Circulo(l, p(9.0f, -7.0f), 5.5f, cor, 10);
        PontaDeSeta(l, p(22.0f, -6.0f), Vector2(lado, 0.0f), 7.0f, kBranco);
        Grossa(l, p(-1.0f, 3.0f), p(-8.0f, 3.0f - 11.0f * bate), 3.0f, cor);
    }

    class DuckTyping final : public ACadaRaspoes {
    public:
        explicit DuckTyping(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            const float bate = std::sin(campo.Relogio() * 26.0f);
            for (const UmPato& pato : mPatos) Pato(campo.Linhas(), pato.onde, pato.lado, bate, campo.Cor());
        }

    private:
        struct UmPato {
            Vector2 onde;
            float lado = 1.0f;
        };

        void Contou(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/, const int n) override {
            if (n < kRaspoes) Carimbar(campo, Metodo(n));
        }

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            const std::vector<BossProjectile*> tiros = campo.TirosEmVolta(kAlcance, kPatos);
            if (tiros.empty()) return false;
            for (BossProjectile* p : tiros) {
                const Vector2 onde = CentroDoTiro(*p);
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                p->Kill();
                mPatos.push_back({onde, 1.0f});
            }
            Carimbar(campo, std::string(Metodo(kRaspoes)) + ": é pato!");
            campo.Tocar("toque.wav", 45);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            for (UmPato& pato : mPatos) {
                const std::optional<Vector2> professor = campo.CentroDoProfessor(pato.onde);
                // Sem professor (entre duas fases), ele plana no lugar.
                if (!professor) continue;
                const Vector2 falta = *professor - pato.onde;
                if (std::fabs(falta.x) > 4.0f) pato.lado = falta.x < 0.0f ? -1.0f : 1.0f;
                const float distancia = falta.Length();
                const float passo = kRapidez * deltaTime;
                if (distancia > passo) {
                    pato.onde += falta * (passo / distancia);
                    continue;
                }
                campo.Acertar(pato.onde, 1);
                pato.lado = 0.0f;
            }
            // Sem lado, ja chegou.
            mPatos.erase(std::remove_if(mPatos.begin(), mPatos.end(), [](const UmPato& p) { return p.lado == 0.0f; }), mPatos.end());
        }

        std::vector<UmPato> mPatos;
    };
}

    std::unique_ptr<Poder> CriarDuckTyping(Campo& campo) { return std::make_unique<DuckTyping>(campo); }
}
