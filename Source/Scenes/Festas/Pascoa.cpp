//
// Pascoa: petalas, a cesta de ovos e um coelho que passa aos pulinhos.
//

#include "EnfeiteDeFesta.h"

#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kCesta, kOvos, kCoelho = 6 };
    constexpr int kQuantosOvos = 5;

    constexpr SDL_Color kPetalas[] = {{255, 160, 190, 240}, {255, 236, 170, 240}, {206, 180, 255, 240}, {255, 255, 255, 240}};
    constexpr Festejo::Queda kPetala{24.0f, 60.0f, 7.0f, 13.0f, 30.0f, 30.0f};
    constexpr int kQuantasPetalas = 80;
    constexpr int kEscala = 3;

    /// Os ovos escondidos no pe da tela do menu, entre a placa e a borda.
    constexpr float kOvosNoChao[] = {896.0f, 1010.0f, 1066.0f, 1158.0f};

    class Pascoa : public EnfeiteDeFesta {
    public:
        explicit Pascoa(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Pascoa")), mCanto(palco.PedirOCanto()) {}

        void Desenhar(const double t) override {
            for (int i = 0; i < kQuantasPetalas; ++i) {
                const Festejo::Pedaco p = Festejo::Caindo(kPetala, mPalco.Largura(), mPalco.Altura(), i, t);
                const float h = std::max(3.0f, std::round(p.lado * std::abs(std::sin(p.giro * 6.2831853f))));
                const Vector2 canto(std::round(p.x), std::round(p.y - h / 2.0f));
                SDL_Color cor = kPetalas[i % 4];
                // Na selecao de fases, mais fracas: atras delas ha nomes e notas.
                if (mPalco.Qual() == Palco::Tela::Selecao) cor.a = static_cast<Uint8>(cor.a / 2);
                mPalco.Fundo().Preencher(canto, canto + Vector2(std::round(p.lado), h), cor);
            }
            const float chao = mPalco.Chao();
            if (mPalco.Qual() == Palco::Tela::Menu) {
                int i = 0;
                for (const float x : kOvosNoChao) {
                    mPalco.Figura(mFolha, kOvos + i % kQuantosOvos, Vector2(x, chao), kEscala);
                    ++i;
                }
            }
            if (mCanto) mPalco.Figura(mFolha, kCesta, mPalco.Canto(), mPalco.EscalaDoCanto());
            const Festejo::Salto s = Festejo::Coelho(mPalco.Largura(), t);
            if (s.aparece) {
                mPalco.Figura(mFolha, kCoelho + s.pose, Vector2(s.x, chao - s.alto), kEscala, 1.0f, s.paraEsquerda);
            }
        }

    private:
        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarPascoa(Palco& palco) { return std::make_unique<Pascoa>(palco); }
