//
// Festa junina: varais de bandeirinhas, a fogueira e as fagulhas dela.
//

#include "EnfeiteDeFesta.h"

#include <algorithm>
#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kFogueira, kBandeirinhas = 4, kMilho = 10 };
    constexpr int kQuadrosDaFogueira = 4;
    constexpr int kCoresDasBandeirinhas = 6;

    constexpr SDL_Color kNoite{14, 8, 40, 125};
    constexpr SDL_Color kBarbante{240, 230, 210, 220};
    constexpr SDL_Color kClarao{255, 130, 40, 46};
    constexpr SDL_Color kFagulha{255, 190, 80, 255};

    /// Os varais, de borda a borda: onde se prendem e quanto caem no meio.
    struct Varal {
        float deY;
        float ateY;
        float barriga;
        int escala;
    };
    constexpr Varal kNoMenu[] = {{150.0f, 110.0f, 70.0f, 2}, {6.0f, 26.0f, 84.0f, 3}};
    /// Nas outras telas, um so, menor e mais no alto: o resto e dos textos.
    constexpr Varal kNasOutras[] = {{2.0f, 2.0f, 8.0f, 2}};
    constexpr float kVaoDaBandeirinha = 17.0f;   ///< em pixels da arte
    constexpr int kTrechosDoBarbante = 40;

    constexpr Festejo::Queda kFagulhas{50.0f, 110.0f, 4.0f, 8.0f, 16.0f, 0.0f};
    constexpr int kQuantasFagulhas = 30;
    constexpr float kAlturaDasFagulhas = 320.0f;

    class FestaJunina : public EnfeiteDeFesta {
    public:
        explicit FestaJunina(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/FestaJunina")), mCanto(palco.PedirOCanto()) {
            palco.Anoitecer(kNoite);
        }

        void Desenhar(const double t) override {
            if (mPalco.Qual() == Palco::Tela::Menu) {
                for (const Varal& v : kNoMenu) Bandeirinhas(v, t);
            } else {
                for (const Varal& v : kNasOutras) Bandeirinhas(v, t);
            }
            if (mCanto) Fogueira(t);
        }

    private:
        void Bandeirinhas(const Varal& v, const double t) {
            const Festejo::Ponto de{-12.0f, v.deY};
            const Festejo::Ponto ate{mPalco.Largura() + 12.0f, v.ateY};
            Festejo::Ponto antes = de;
            for (int k = 1; k <= kTrechosDoBarbante; ++k) {
                const Festejo::Ponto p = Festejo::NoVaral(de, ate, v.barriga, static_cast<float>(k) / kTrechosDoBarbante, t);
                mPalco.Fundo().Acrescentar(Vector2(antes.x, antes.y), Vector2(p.x, p.y), kBarbante);
                mPalco.Fundo().Acrescentar(Vector2(antes.x, antes.y + 1.0f), Vector2(p.x, p.y + 1.0f), kBarbante);
                antes = p;
            }
            const auto escala = static_cast<float>(v.escala);
            const int quantas = static_cast<int>((ate.x - de.x) / (kVaoDaBandeirinha * escala));
            const auto altura = static_cast<float>(mFolha.quadros.size() > kBandeirinhas ? mFolha.quadros[kBandeirinhas].h : 0);
            for (int k = 0; k < quantas; ++k) {
                const float u = (static_cast<float>(k) + 0.5f) / static_cast<float>(quantas);
                const Festejo::Ponto p = Festejo::NoVaral(de, ate, v.barriga, u, t);
                mPalco.Figura(mFolha, kBandeirinhas + k % kCoresDasBandeirinhas, Vector2(p.x, p.y + altura * escala), v.escala);
            }
        }

        void Fogueira(const double t) {
            const int escala = mPalco.EscalaDoCanto();
            const Vector2 chao = mPalco.Canto();
            const Vector2 fogo = chao - Vector2(0.0f, 30.0f * static_cast<float>(escala));
            // O clarao respira, e nao pisca.
            const float raio = 210.0f + 12.0f * std::sin(static_cast<float>(std::fmod(t * 5.0, 6.2831853)));
            mPalco.Fundo().Clarear(fogo, raio, kClarao);
            for (int i = 0; i < kQuantasFagulhas; ++i) {
                // Uma coisa que cai, de cabeca para baixo: sobe do fogo, abrindo e apagando.
                const Festejo::Pedaco p = Festejo::Caindo(kFagulhas, 110.0f, kAlturaDasFagulhas, i, t);
                const float subiu = p.y / kAlturaDasFagulhas;
                SDL_Color cor = kFagulha;
                cor.a = static_cast<Uint8>(255.0f * std::clamp(1.0f - subiu, 0.0f, 1.0f));
                const Vector2 canto(std::round(fogo.x + (p.x - 55.0f) * (0.5f + subiu)), std::round(fogo.y - p.y));
                mPalco.Fundo().Preencher(canto, canto + Vector2(std::round(p.lado), std::round(p.lado)), cor);
            }
            mPalco.Figura(mFolha, kFogueira + static_cast<int>(std::fmod(t * 8.0, kQuadrosDaFogueira)), chao, escala);
            for (const float lado : {-1.0f, 1.0f}) {
                mPalco.Figura(mFolha, kMilho, chao + Vector2(lado * 34.0f * static_cast<float>(escala), 0.0f), escala - 1, 1.0f, lado < 0.0f);
            }
        }

        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarFestaJunina(Palco& palco) { return std::make_unique<FestaJunina>(palco); }
