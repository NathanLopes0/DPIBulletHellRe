//
// O aniversario da UFV: o bolo com a idade nas velas, na frente das Quatro Pilastras, e baloes subindo.
//

#include "EnfeiteDeFesta.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kBolo, kBaloes, kVelas = 4 };
    constexpr int kCoresDosBaloes = 3;

    constexpr Festejo::Queda kBalao{32.0f, 62.0f, 2.0f, 3.0f, 18.0f, 130.0f};
    constexpr int kQuantosBaloes = 13;
    constexpr SDL_Color kBarbante{240, 236, 244, 170};
    constexpr float kBarbanteDoBalao = 54.0f;

    /// As pilastras da formatura, de dia: a fileira de cima da folha, do tamanho do canto do menu.
    constexpr SDL_Rect kPilastrasDeDia{0, 0, 336, 264};
    constexpr int kAlturaDoTopoDoBolo = 46;   ///< onde as velas pisam, em pixels da arte acima do pe do bolo
    constexpr int kVaoDasVelas = 9;

    class AniversarioDaUfv : public EnfeiteDeFesta {
    public:
        explicit AniversarioDaUfv(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Ufv")),
              mPilastras(palco.Abrir("Formatura/pilastras", {kPilastrasDeDia})), mCanto(palco.PedirOCanto()),
              mIdade(std::to_string(std::max(0, palco.Hoje().ano - DatasDoAno::kAnoDaUfv))) {}

        void Desenhar(const double t) override {
            // Os baloes de longe primeiro: os maiores, e mais rapidos, passam na frente.
            for (const bool perto : {false, true}) {
                for (int i = 0; i < kQuantosBaloes; ++i) {
                    const Festejo::Pedaco p = Festejo::Caindo(kBalao, mPalco.Largura(), mPalco.Altura(), i, t);
                    if ((p.lado >= 2.5f) != perto) continue;
                    const Vector2 no(p.x, mPalco.Altura() - p.y);
                    mPalco.Fundo().Acrescentar(no, no + Vector2(6.0f * std::sin(p.giro * 6.2831853f), kBarbanteDoBalao), kBarbante);
                    mPalco.Figura(mFolha, kBaloes + i % kCoresDosBaloes, no, perto ? 3 : 2,
                                  mPalco.Qual() == Palco::Tela::Menu ? 1.0f : 0.8f);
                }
            }
            if (!mCanto) return;
            const bool menu = mPalco.Qual() == Palco::Tela::Menu;
            const Vector2 chao = mPalco.Canto();
            if (menu) mPalco.Figura(mPilastras, 0, chao + Vector2(0.0f, 4.0f), 1);
            const int escala = menu ? 2 : 3;
            mPalco.Figura(mFolha, kBolo, chao, escala);
            const auto vao = static_cast<float>(kVaoDasVelas * escala);
            for (size_t i = 0; i < mIdade.size(); ++i) {
                const float x = chao.x + vao * (static_cast<float>(i) - static_cast<float>(mIdade.size() - 1) / 2.0f);
                mPalco.Figura(mFolha, kVelas + (mIdade[i] - '0'), Vector2(x, chao.y - static_cast<float>(kAlturaDoTopoDoBolo * escala)), escala);
            }
        }

    private:
        Palco::Folha mFolha;
        Palco::Folha mPilastras;
        bool mCanto;
        std::string mIdade;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarAniversarioDaUfv(Palco& palco) { return std::make_unique<AniversarioDaUfv>(palco); }
