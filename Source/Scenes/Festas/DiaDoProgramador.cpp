//
// O dia 256 do ano: chuva de 0 e 1, e um computador com o pato de borracha em cima.
//

#include "EnfeiteDeFesta.h"

#include <cmath>
#include <string>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kMonitor, kBits, kBitsDaPonta = 3, kPato = 5 };

    constexpr SDL_Color kNoite{4, 18, 12, 170};
    constexpr SDL_Color kFosforo{110, 245, 150, 255};
    constexpr int kEscalaDoBit = 3;
    constexpr float kLarguraDoBit = 26.0f;
    constexpr float kAlturaDoBit = 32.0f;

    constexpr int kEscalaDoMonitor = 3;
    // Da folha, em pixels da arte: o meio da tela e o alto do monitor, acima do pe.
    constexpr float kMeioDaTela = 37.0f;
    constexpr float kTopoDoMonitor = 58.0f;
    constexpr float kEsquerdaDoMeio = 2.0f;
    /// As linhas vazias debaixo do pato, que no chapeu o poem em cima do cabelo.
    constexpr float kPeDoPato = 5.0f;

    class DiaDoProgramador : public EnfeiteDeFesta {
    public:
        explicit DiaDoProgramador(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Programador")), mCanto(palco.PedirOCanto()) {
            palco.Anoitecer(kNoite);
            if (!mCanto) return;
            const Vector2 tela = Tela();
            palco.Texto("$ ./feliz_dia", tela + Vector2(0.0f, -28.0f), 20, 150, kFosforo);
            const DatasDoAno::Dia ultimo{palco.Hoje().ano, 12, 31};
            palco.Texto("dia 256 de " + std::to_string(DatasDoAno::DoAno(ultimo)), tela + Vector2(0.0f, -2.0f), 20, 150, kFosforo);
            palco.Texto("0 erros, 0 avisos", tela + Vector2(0.0f, 24.0f), 20, 150, kFosforo);
        }

        void Desenhar(const double t) override {
            const bool menu = mPalco.Qual() == Palco::Tela::Menu;
            const int colunas = static_cast<int>(mPalco.Largura() / kLarguraDoBit) + 1;
            const int linhas = static_cast<int>(mPalco.Altura() / kAlturaDoBit) + 1;
            for (const Festejo::Bit& b : Festejo::ChuvaDeBits(colunas, linhas, t)) {
                const Vector2 pe((static_cast<float>(b.coluna) + 0.5f) * kLarguraDoBit, static_cast<float>(b.linha + 1) * kAlturaDoBit);
                // Fora do menu, bem mais fraca: atras dela ha o que ler.
                mPalco.Figura(mFolha, (b.ponta ? kBitsDaPonta : kBits) + b.valor, pe, kEscalaDoBit, b.luz * (menu ? 0.9f : 0.3f));
            }
            if (!mCanto) return;
            const Vector2 chao = mPalco.Canto();
            mPalco.Figura(mFolha, kMonitor, chao, kEscalaDoMonitor);
            mPalco.Figura(mFolha, kPato, chao - Vector2(0.0f, (kTopoDoMonitor - kPeDoPato) * kEscalaDoMonitor), kEscalaDoMonitor);
        }

    private:
        [[nodiscard]] Vector2 Tela() const {
            return mPalco.Canto() - Vector2(kEsquerdaDoMeio * kEscalaDoMonitor, kMeioDaTela * kEscalaDoMonitor);
        }

        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarDiaDoProgramador(Palco& palco) { return std::make_unique<DiaDoProgramador>(palco); }
