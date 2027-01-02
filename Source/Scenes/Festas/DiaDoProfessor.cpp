//
// Dia do Professor: a lousa limpa, a maca em cima dos livros, e estrelinhas e notas 10 caindo.
//

#include "EnfeiteDeFesta.h"

#include "../../Interface/Festejo.h"

namespace {
    enum Quadro { kLousa, kLivros, kEstrela, kNota10, kMaca };

    constexpr Festejo::Queda kPremios{34.0f, 78.0f, 2.0f, 4.0f, 18.0f, 60.0f};
    constexpr int kQuantosPremios = 26;

    // Em pixels da arte, acima do chao do canto.
    constexpr float kPeDaLousa = 12.0f;
    constexpr float kAlturaDosLivros = 23.0f;
    /// As linhas vazias debaixo da maca, que no chapeu a poem em cima do cabelo.
    constexpr float kPeDaMaca = 4.0f;

    class DiaDoProfessor : public EnfeiteDeFesta {
    public:
        explicit DiaDoProfessor(Palco& palco)
            : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Professor")), mCanto(palco.PedirOCanto()) {}

        void Desenhar(const double t) override {
            const float luz = mPalco.Qual() == Palco::Tela::Menu ? 1.0f : 0.55f;
            for (int i = 0; i < kQuantosPremios; ++i) {
                const Festejo::Pedaco p = Festejo::Caindo(kPremios, mPalco.Largura(), mPalco.Altura(), i, t);
                mPalco.Figura(mFolha, i % 3 == 0 ? kNota10 : kEstrela, Vector2(p.x, p.y), p.lado < 3.0f ? 2 : 3, luz);
            }
            if (!mCanto) return;
            const int escala = mPalco.EscalaDoCanto();
            const auto e = static_cast<float>(escala);
            const Vector2 chao = mPalco.Canto();
            mPalco.Figura(mFolha, kLousa, chao - Vector2(0.0f, kPeDaLousa * e), escala);
            const Vector2 livros = chao + Vector2(20.0f * e, 0.0f);
            mPalco.Figura(mFolha, kLivros, livros, escala - 1);
            mPalco.Figura(mFolha, kMaca, livros - Vector2(0.0f, (kAlturaDosLivros - kPeDaMaca) * (e - 1.0f)), escala - 1);
        }

    private:
        Palco::Folha mFolha;
        bool mCanto;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarDiaDoProfessor(Palco& palco) { return std::make_unique<DiaDoProfessor>(palco); }
