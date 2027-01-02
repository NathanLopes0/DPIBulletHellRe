//
// Halloween: aboboras acesas, a lapide da piada, a teia, a lua e os morcegos.
//

#include "EnfeiteDeFesta.h"

#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kAbobora, kAboborinha = 2, kMorcego = 4, kTeia = 7, kAranha, kLapide, kLua };

    constexpr SDL_Color kNoite{20, 6, 44, 150};
    constexpr SDL_Color kVela{255, 140, 30, 40};
    constexpr SDL_Color kGravado{40, 40, 58, 255};
    constexpr SDL_Color kFio{223, 228, 244, 190};
    constexpr SDL_Color kLuar{255, 236, 170, 26};
    constexpr int kMorcegos = 9;

    class Halloween : public EnfeiteDeFesta {
    public:
        explicit Halloween(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Halloween")), mCanto(palco.PedirOCanto()) {
            palco.Anoitecer(kNoite);
            if (!mCanto) return;
            // Por que quem programa confunde o Halloween com o Natal? 31 em octal e 25 em decimal.
            const auto e = static_cast<float>(palco.EscalaDoCanto());
            const Vector2 meio = Lapide() - Vector2(2.0f * e, 30.0f * e);
            const int letra = static_cast<int>(6.5f * e);
            palco.Texto("31 OCT", meio - Vector2(0.0f, 7.0f * e), letra, 130, kGravado);
            palco.Texto("=", meio, letra, 130, kGravado);
            palco.Texto("25 DEC", meio + Vector2(0.0f, 7.0f * e), letra, 130, kGravado);
        }

        void Desenhar(const double t) override {
            const bool menu = mPalco.Qual() == Palco::Tela::Menu;
            if (menu) {
                const Vector2 lua(1076.0f, 208.0f);
                mPalco.Fundo().Clarear(lua - Vector2(0.0f, 88.0f), 170.0f, kLuar);
                mPalco.Figura(mFolha, kLua, lua, 4);
            }
            // A teia no canto de cima, e a aranha subindo e descendo pelo fio.
            const int escala = menu ? 4 : 2;
            const auto e = static_cast<float>(escala);
            mPalco.Figura(mFolha, kTeia, Vector2(32.0f * e, 56.0f * e), escala, menu ? 1.0f : 0.5f);
            if (menu) {
                const float fio = 250.0f + 46.0f * std::sin(static_cast<float>(std::fmod(t * 0.8, 6.2831853)));
                mPalco.Fundo().Preencher(Vector2(199.0f, 80.0f), Vector2(201.0f, fio - 30.0f), kFio);
                mPalco.Figura(mFolha, kAranha, Vector2(200.0f, fio), 3);
            }
            for (int i = 0; i < kMorcegos; ++i) {
                const Festejo::Voo v = Festejo::Morcego(mPalco.Largura(), mPalco.Altura(), i, t);
                mPalco.Figura(mFolha, kMorcego + v.quadro, Vector2(v.x, v.y), v.perto < 0.5f ? 2 : 3,
                              menu ? 1.0f : 0.7f, v.paraEsquerda);
            }
            if (mCanto) NoCanto(t);
        }

    private:
        [[nodiscard]] Vector2 Lapide() const {
            return mPalco.Canto() + Vector2(9.0f * static_cast<float>(mPalco.EscalaDoCanto()), 0.0f);
        }

        void NoCanto(const double t) {
            const int escala = mPalco.EscalaDoCanto();
            const auto e = static_cast<float>(escala);
            const Vector2 chao = mPalco.Canto();
            mPalco.Figura(mFolha, kLapide, Lapide(), escala);
            // A vela de dentro treme devagar: o quadro claro em umas horas, o escuro noutras.
            const bool acesa = std::sin(std::fmod(t * 3.0, 6.2831853)) + 0.6 * std::sin(std::fmod(t * 7.3, 6.2831853)) > 0.0;
            const Vector2 grande = chao - Vector2(22.0f * e, 0.0f);
            const Vector2 pequena = chao + Vector2(30.0f * e, 0.0f);
            mPalco.Fundo().Clarear(grande - Vector2(0.0f, 14.0f * e), acesa ? 150.0f : 138.0f, kVela);
            mPalco.Figura(mFolha, kAbobora + (acesa ? 1 : 0), grande, escala);
            mPalco.Figura(mFolha, kAboborinha + (acesa ? 0 : 1), pequena, escala - 1);
        }

        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarHalloween(Palco& palco) { return std::make_unique<Halloween>(palco); }
