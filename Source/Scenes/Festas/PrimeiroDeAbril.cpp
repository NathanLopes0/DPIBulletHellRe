//
// 1o de abril: o menu "bugado". O DPI do titulo vira "???" (TituloDeCena), blocos de defeito piscam e uma janela
// avisa de um erro que nao existe.
//

#include "EnfeiteDeFesta.h"

#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Conforto.h"
#include "../../Interface/Festejo.h"

namespace {
    // A janela, de um sistema de outro seculo.
    constexpr float kLargura = 300.0f;
    constexpr float kLarguraNaAtracao = 252.0f;   ///< a chamada do meio comeca logo depois dela
    constexpr float kAltura = 172.0f;
    constexpr float kTitulo = 30.0f;
    constexpr float kBorda = 4.0f;
    constexpr SDL_Color kCinza{200, 202, 214, 255};
    constexpr SDL_Color kClaro{250, 250, 255, 255};
    constexpr SDL_Color kEscuro{96, 98, 120, 255};
    constexpr SDL_Color kAzul{24, 66, 160, 255};
    constexpr SDL_Color kTinta{26, 24, 38, 255};
    constexpr SDL_Color kVermelho{224, 44, 52, 255};

    constexpr SDL_Color kDefeito[] = {{255, 0, 200, 210}, {0, 240, 255, 210}, {20, 20, 26, 235}, {250, 250, 250, 190}};
    constexpr int kBlocos = 28;
    /// Quantas vezes por segundo os blocos mudam: poucas, para nao virar um pisca-pisca.
    constexpr double kTrocasPorSegundo = 6.0;

    class PrimeiroDeAbril : public EnfeiteDeFesta {
    public:
        explicit PrimeiroDeAbril(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/PrimeiroDeAbril")), mCanto(palco.PedirOCanto()) {
            if (!mCanto) return;
            const bool menu = palco.Qual() == Palco::Tela::Menu;
            if (!menu) mLargura = kLarguraNaAtracao;
            const int letra = menu ? 19 : 17;
            const Vector2 meio = Meio();
            const float topo = meio.y - kAltura / 2.0f;
            palco.Texto("DPIBulletHellRe.exe", Vector2(meio.x - 24.0f, topo + kBorda + kTitulo / 2.0f), 17, 220, kClaro);
            palco.Texto("Erro 0x0401:", meio + Vector2(34.0f, -32.0f), letra, 160, kTinta);
            palco.Texto("este erro é mentira.", meio + Vector2(34.0f, -8.0f), letra, 170, kTinta);
            palco.Texto("OK", meio + Vector2(-56.0f, kAltura / 2.0f - 30.0f), 17, 80, kTinta);
            palco.Texto("OK também", meio + Vector2(56.0f, kAltura / 2.0f - 30.0f), 17, 90, kTinta);
        }

        void Desenhar(const double t) override {
            if (mCanto) Janela();
            if (!Festejo::Bugado(t)) return;
            const int vez = static_cast<int>(std::fmod(t * static_cast<double>(Conforto::TrocasPorSegundo(static_cast<float>(kTrocasPorSegundo))), 1.0e6));
            for (int i = 0; i < kBlocos; ++i) {
                const int k = i + kBlocos * vez;
                // Num quadriculado grosso, como memoria de video estragada.
                const float x = std::floor(Festejo::Sorte(k, 40) * mPalco.Largura() / 24.0f) * 24.0f;
                const float y = std::floor(Festejo::Sorte(k, 41) * mPalco.Altura() / 12.0f) * 12.0f;
                const float w = 24.0f * (1.0f + std::floor(Festejo::Sorte(k, 42) * 7.0f));
                mPalco.Frente().Preencher(Vector2(x, y), Vector2(x + w, y + 12.0f), kDefeito[i % 4]);
            }
        }

    private:
        [[nodiscard]] Vector2 Meio() const {
            return Vector2(mPalco.Canto().x, mPalco.Canto().y - 14.0f - kAltura / 2.0f);
        }

        void Janela() {
            DrawLinhasComponent& d = mPalco.Fundo();
            const Vector2 a = Meio() - Vector2(mLargura / 2.0f, kAltura / 2.0f);
            const auto caixa = [&d](const Vector2& de, const float w, const float h, const SDL_Color& face, const bool alto) {
                // O relevo de antigamente: a luz em cima e a esquerda, a sombra embaixo e a direita.
                d.Preencher(de - Vector2(2.0f, 2.0f), de + Vector2(w + 2.0f, h + 2.0f), kTinta);
                d.Preencher(de, de + Vector2(w, h), alto ? kEscuro : kClaro);
                d.Preencher(de, de + Vector2(w - 2.0f, h - 2.0f), alto ? kClaro : kEscuro);
                d.Preencher(de + Vector2(2.0f, 2.0f), de + Vector2(w - 2.0f, h - 2.0f), face);
            };
            caixa(a, mLargura, kAltura, kCinza, true);
            d.Preencher(a + Vector2(kBorda, kBorda), a + Vector2(mLargura - kBorda, kBorda + kTitulo), kAzul);
            // O botao de fechar, com o X.
            const Vector2 fechar = a + Vector2(mLargura - kBorda - 26.0f, kBorda + 4.0f);
            caixa(fechar, 22.0f, 22.0f, kVermelho, true);
            for (int k = 0; k < 5; ++k) {
                const auto f = static_cast<float>(k) * 2.0f;
                d.Preencher(fechar + Vector2(6.0f + f, 6.0f + f), fechar + Vector2(8.0f + f, 8.0f + f), kClaro);
                d.Preencher(fechar + Vector2(14.0f - f, 6.0f + f), fechar + Vector2(16.0f - f, 8.0f + f), kClaro);
            }
            // Os dois botoes que concordam.
            const float yDosBotoes = a.y + kAltura - 46.0f;
            caixa(Vector2(Meio().x - 104.0f, yDosBotoes), 96.0f, 32.0f, kCinza, true);
            caixa(Vector2(Meio().x + 8.0f, yDosBotoes), 96.0f, 32.0f, kCinza, true);
            mPalco.Figura(mFolha, 0, a + Vector2(44.0f, 98.0f), 3);
        }

        Palco::Folha mFolha;
        bool mCanto;
        float mLargura = kLargura;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarPrimeiroDeAbril(Palco& palco) { return std::make_unique<PrimeiroDeAbril>(palco); }
