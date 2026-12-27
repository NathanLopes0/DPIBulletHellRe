//
// A maquina de Turing (INF 331, o Vladimir) valendo na luta: uma fita de oito casas em cima do aluno,
// e a cabeca anda nela de ponta a ponta. Cada 1 lido solta uma Duvida daquela casa; o programa e um
// castor ocupado, que escreve mais um 1 a cada volta e, com a fita cheia, a apaga e recomeca.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Turing;

    /// A fita inteira (px).
    constexpr float kLargura = static_cast<float>(kCasas) * kCasa;
    /// A cabeca: o triangulo em cima da casa lida (px).
    constexpr float kCabeca = 6.0f;
    /// Entre o comeco do andar e a fita (px).
    constexpr float kFolga = 5.0f;
    /// O estado, no fim da fita (px).
    constexpr float kEstado = 28.0f;
    /// O 1 lido pisca por este tempo (s).
    constexpr float kPisca = 0.18f;

    class Turing final : public Poder {
    public:
        explicit Turing(Campo& campo)
            : mRotulo(campo.Texto(12, 40)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura + 2.0f * kEstado, kFolga + kCasa + kCabeca + 5.0f, Campo::Vez::Colado)) {
            mRotulo->SetColor(ParaVector3(campo.Cor()));
            mPiscas.fill(-1.0f);
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (float& p : mPiscas) {
                if (p >= 0.0f && (p += deltaTime) > kPisca) p = -1.0f;
            }
            // A conexao pede casas: o relogio dela anda ja o tempo de cada uma.
            Relogio().t += static_cast<float>(campo.Atender(Campo::Pedido::LerCasas)) * kPasso;
            // Um passo a cada kPasso do relogio do poder; um quadro longo anda mais de um.
            const auto passo = static_cast<int>(std::floor(Agora() / kPasso));
            while (mPasso < passo) {
                ++mPasso;
                const int casa = Cabeca(mPasso);
                if (Um(casa, Uns(mPasso / kPassosPorVolta))) Soltar(campo, casa);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mRotulo->SetIsVisible(lugar.has_value());
            if (!lugar) return;
            const Vector2 meio = Meio(campo, campo.Centro().y - lugar->y + kFolga + kCasa / 2.0f);
            const int uns = Uns(mPasso / kPassosPorVolta);
            const int cabeca = Cabeca(mPasso);
            const float x0 = meio.x - kLargura / 2.0f;
            for (int k = 0; k < kCasas; ++k) {
                const float x = x0 + static_cast<float>(k) * kCasa;
                const bool pisca = mPiscas[static_cast<size_t>(k)] >= 0.0f;
                const SDL_Color cor = pisca ? kBranco : (k == cabeca ? campo.Cor(235) : campo.Cor(120));
                Retangulo(l, Vector2(x, meio.y - kCasa / 2.0f), Vector2(x + kCasa, meio.y + kCasa / 2.0f), cor);
                // O digito em traco, como em letra de codigo: o 1 e a haste com o bico; o 0, uma caixa
                // estreita.
                const Vector2 d(x + kCasa / 2.0f, meio.y);
                if (Um(k, uns)) {
                    l.Acrescentar(d + Vector2(0.5f, -4.0f), d + Vector2(0.5f, 4.0f), cor);
                    l.Acrescentar(d + Vector2(0.5f, -4.0f), d + Vector2(-2.0f, -1.5f), cor);
                } else {
                    Retangulo(l, d + Vector2(-2.0f, -3.5f), d + Vector2(2.0f, 3.5f), ComAlfa(cor, 0.75f));
                }
            }
            // A cabeca: um triangulo em cima da casa lida, apontando para ela; o estado, no fim da fita.
            const float xc = x0 + (static_cast<float>(cabeca) + 0.5f) * kCasa;
            const float yb = meio.y - kCasa / 2.0f - 1.5f;
            const SDL_Color cc = campo.Cor(240);
            l.Acrescentar(Vector2(xc, yb), Vector2(xc - kCabeca / 2.0f, yb - kCabeca), cc);
            l.Acrescentar(Vector2(xc - kCabeca / 2.0f, yb - kCabeca), Vector2(xc + kCabeca / 2.0f, yb - kCabeca), cc);
            l.Acrescentar(Vector2(xc + kCabeca / 2.0f, yb - kCabeca), Vector2(xc, yb), cc);
            const int estado = Estado(mPasso);
            if (estado != mEstadoEscrito) {
                mEstadoEscrito = estado;
                mRotulo->SetText("q" + std::to_string(estado));
            }
            mRotulo->GetOwner()->SetPosition(Vector2(x0 + kLargura + 0.5f * kEstado, meio.y));
        }

        /// A fita enchendo; cheia, acesa.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const int uns = Uns(mPasso / kPassosPorVolta);
            return {uns >= kCasas, static_cast<float>(uns) / static_cast<float>(kCasas)};
        }

        /// Agir agora (a compilacao, S12): a cabeca le a fita toda de uma vez - cada 1 solta a sua.
        void AgirAgora(Campo& campo) override {
            const int uns = Uns(mPasso / kPassosPorVolta);
            for (int k = 0; k < kCasas; ++k) {
                if (Um(k, uns)) Soltar(campo, k);
            }
        }

    private:
        /// O meio da fita, 'acima' px do aluno, sem sair do campo.
        [[nodiscard]] static Vector2 Meio(const Campo& campo, const float acima) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();
            const float topo = f.y + kCasa / 2.0f + kCabeca + 3.0f;
            return Vector2(c.x, std::max(c.y - acima, topo));
        }

        /// A Duvida sai da casa 'casa', para cima, e o 1 pisca. Ela sai sempre a kAcima do aluno, mesmo com a
        /// fita num andar mais alto: o lugar do desenho nao muda o tiro.
        void Soltar(Campo& campo, const int casa) {
            const Vector2 meio = Meio(campo, kAcima);
            const float x = meio.x - kLargura / 2.0f + (static_cast<float>(casa) + 0.5f) * kCasa;
            campo.aluno.DispararExtra(Vector2(x, meio.y - kCasa / 2.0f), Vector2(0.0f, -1.0f));
            mPiscas[static_cast<size_t>(casa)] = 0.0f;
        }

        DrawTextComponent* mRotulo = nullptr;
        Campo::Reserva mLugar;
        int mEstadoEscrito = -1;
        /// O ultimo passo da cabeca ja feito.
        int mPasso = 0;
        std::array<float, static_cast<size_t>(kCasas)> mPiscas{};
    };
}

    std::unique_ptr<Poder> CriarTuring(Campo& campo) { return std::make_unique<Turing>(campo); }
}
