//
// Ano-Novo: fogos dos dois lados do titulo e o ano em baloes dourados.
//

#include "EnfeiteDeFesta.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    constexpr SDL_Color kNoite{8, 10, 38, 150};
    constexpr SDL_Color kCores[Festejo::kCoresDosFogos] = {
        {255, 90, 90, 255}, {255, 214, 90, 255}, {110, 200, 255, 255}, {140, 240, 140, 255}, {240, 140, 255, 255}};
    constexpr SDL_Color kBarbante{230, 226, 240, 190};
    constexpr float kLadoDaFaisca = 6.0f;
    /// A base dos baloes, acima do chao do canto: dali para baixo, os barbantes.
    constexpr float kAlturaDosBaloes = 84.0f;
    constexpr int kAlgarismo = 15;   ///< a largura de um, em pixels da arte, com o vizinho encostado

    class AnoNovo : public EnfeiteDeFesta {
    public:
        explicit AnoNovo(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/AnoNovo")), mCanto(palco.PedirOCanto()),
              mAno(std::to_string(DatasDoAno::AnoQueComeca(palco.Hoje()))) {
            palco.Anoitecer(kNoite);
        }

        void Desenhar(const double t) override {
            // Fora do menu, mais fracos: atras dos fogos ha nomes e notas.
            const float forca = mPalco.Qual() == Palco::Tela::Menu ? 1.0f : 0.6f;
            for (const Festejo::Faisca& f : Festejo::Fogos(mPalco.Largura(), mPalco.Altura(), t)) {
                SDL_Color cor = kCores[f.cor];
                cor.a = static_cast<Uint8>(255.0f * forca * std::clamp(f.luz, 0.0f, 1.0f));
                const Vector2 canto(std::round(f.x), std::round(f.y));
                mPalco.Fundo().Preencher(canto, canto + Vector2(kLadoDaFaisca, kLadoDaFaisca), cor);
            }
            if (mCanto) OAno(t);
        }

    private:
        void OAno(const double t) {
            const int escala = mPalco.EscalaDoCanto();
            const auto passo = static_cast<float>(kAlgarismo * escala);
            const Vector2 chao = mPalco.Canto();
            const float primeiro = chao.x - passo * static_cast<float>(mAno.size() - 1) / 2.0f;
            for (size_t i = 0; i < mAno.size(); ++i) {
                const auto fi = static_cast<float>(i);
                const float x = primeiro + passo * fi;
                const float y = chao.y - kAlturaDosBaloes + 5.0f * std::sin(static_cast<float>(std::fmod(t * 1.6, 6.2831853)) + fi);
                mPalco.Fundo().Acrescentar(Vector2(x, y - 4.0f), Vector2(chao.x + (x - chao.x) * 0.15f, chao.y), kBarbante);
                mPalco.Figura(mFolha, mAno[i] - '0', Vector2(x, y), escala);
            }
        }

        Palco::Folha mFolha;
        bool mCanto;
        std::string mAno;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarAnoNovo(Palco& palco) { return std::make_unique<AnoNovo>(palco); }
