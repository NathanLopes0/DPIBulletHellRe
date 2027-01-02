//
// Carnaval: confete, serpentinas penduradas e o estandarte do bloco.
//

#include "EnfeiteDeFesta.h"

#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kEstandarte, kPandeiro, kSurdo };

    constexpr SDL_Color kCores[] = {{232, 58, 56, 235},  {255, 214, 60, 235}, {44, 123, 224, 235},
                                    {72, 190, 96, 235},  {232, 92, 176, 235}, {138, 60, 208, 235}};
    constexpr int kQuantasCores = 6;

    constexpr Festejo::Queda kConfete{45.0f, 120.0f, 7.0f, 14.0f, 22.0f, 30.0f};
    constexpr int kConfetes = 130;

    /// Onde cada serpentina se pendura, em fracao da largura, e o comprimento dela: nas pontas, longe do titulo.
    struct Serpentina {
        float x;
        float comprimento;
        int cor;
    };
    constexpr Serpentina kSerpentinas[] = {{0.035f, 380.0f, 4}, {0.105f, 250.0f, 1}, {0.185f, 320.0f, 2},
                                           {0.815f, 300.0f, 0}, {0.895f, 400.0f, 3}, {0.965f, 260.0f, 5}};
    constexpr float kRaioDaSerpentina = 20.0f;
    constexpr int kPedacosDaSerpentina = 110;
    constexpr float kLadoDaSerpentina = 6.0f;

    // No canto, em pixels da arte acima do chao.
    constexpr float kPeDoEstandarte = 30.0f;
    constexpr int kEscalaDoBloco = 3;
    constexpr SDL_Color kLetra{255, 240, 190, 255};

    class Carnaval : public EnfeiteDeFesta {
    public:
        explicit Carnaval(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Carnaval")), mCanto(palco.PedirOCanto()) {
            if (!mCanto) return;
            const Vector2 meio = mPalco.Canto() - Vector2(0.0f, (kPeDoEstandarte + 32.0f) * kEscalaDoBloco);
            palco.Texto("Unidos do", meio - Vector2(0.0f, 14.0f), 22, 150, kLetra);
            palco.Texto("while (true)", meio + Vector2(0.0f, 14.0f), 24, 150, kLetra);
        }

        void Desenhar(const double t) override {
            const bool menu = mPalco.Qual() == Palco::Tela::Menu;
            const bool selecao = mPalco.Qual() == Palco::Tela::Selecao;
            for (const Serpentina& s : kSerpentinas) {
                // Na selecao de fases, so as das pontas: as outras cairiam no nome do aluno e nas aprovadas.
                if (selecao && std::abs(s.x - 0.5f) < 0.45f) continue;
                // Fora do menu, mais curtas: embaixo delas ha o que ler.
                const float comprimento = s.comprimento * (menu ? 1.0f : 0.4f);
                for (int k = 0; k < kPedacosDaSerpentina; ++k) {
                    const Festejo::Volta v =
                        Festejo::NaSerpentina({s.x * mPalco.Largura(), -6.0f}, comprimento, kRaioDaSerpentina,
                                              static_cast<float>(k) / kPedacosDaSerpentina, t);
                    SDL_Color cor = kCores[s.cor];
                    if (!v.frente) cor = SDL_Color{static_cast<Uint8>(cor.r * 3 / 5), static_cast<Uint8>(cor.g * 3 / 5), static_cast<Uint8>(cor.b * 3 / 5), cor.a};
                    const Vector2 canto(std::round(v.x), std::round(v.y));
                    mPalco.Fundo().Preencher(canto, canto + Vector2(kLadoDaSerpentina, kLadoDaSerpentina), cor);
                }
            }
            for (int i = 0; i < kConfetes; ++i) {
                const Festejo::Pedaco p = Festejo::Caindo(kConfete, mPalco.Largura(), mPalco.Altura(), i, t);
                // Virando no ar, o papel afina e engorda.
                const float w = std::max(2.0f, std::round(p.lado * std::abs(std::cos(p.giro * 6.2831853f))));
                const Vector2 canto(std::round(p.x - w / 2.0f), std::round(p.y));
                SDL_Color cor = kCores[i % kQuantasCores];
                if (selecao) cor.a = static_cast<Uint8>(cor.a / 2);
                mPalco.Fundo().Preencher(canto, canto + Vector2(w, std::round(p.lado)), cor);
            }
            if (!mCanto) return;
            const Vector2 chao = mPalco.Canto();
            constexpr auto kEscala = static_cast<float>(kEscalaDoBloco);
            // O surdo e o pandeiro pulam no compasso, um de cada vez.
            const double compasso = std::fmod(t * 2.0, 2.0);
            const auto pulo = [compasso](const double quando) {
                const double d = std::fmod(compasso - quando + 2.0, 2.0);
                return d < 0.5 ? -6.0f * static_cast<float>(1.0 - d / 0.5) : 0.0f;
            };
            mPalco.Figura(mFolha, kEstandarte, chao - Vector2(0.0f, kPeDoEstandarte * kEscala), kEscalaDoBloco);
            mPalco.Figura(mFolha, kSurdo, chao + Vector2(-48.0f, pulo(0.0)), kEscalaDoBloco);
            mPalco.Figura(mFolha, kPandeiro, chao + Vector2(52.0f, pulo(1.0)), kEscalaDoBloco);
        }

    private:
        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarCarnaval(Palco& palco) { return std::make_unique<Carnaval>(palco); }
