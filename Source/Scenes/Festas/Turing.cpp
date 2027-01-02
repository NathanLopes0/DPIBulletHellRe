//
// 23 de junho, o aniversario de Alan Turing: uma maquina de Turing de verdade no pe da tela, contando em
// binario. Convive com a festa junina, que continua em volta.
//

#include "EnfeiteDeFesta.h"

#include <algorithm>
#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Festejo.h"

namespace {
    constexpr float kCasa = 44.0f;             ///< o lado de uma casa da fita
    constexpr double kPasso = 0.55;            ///< segundos por passo da maquina
    constexpr double kAndando = 0.25;          ///< quanto dele a fita leva para correr uma casa
    /// Onde a fita fica em cada tela, e a cabeca, que nao sai do lugar: a fita e que corre por baixo dela. No
    /// menu, de fora a fora; na atracao, a direita do "jogar"; na selecao de fases, no vao entre os cartoes.
    struct Lugar {
        float de;
        float ate;
        float cabeca;
        int escala;
    };
    constexpr Lugar kNoMenu{0.0f, 1200.0f, 1040.0f, 3};
    constexpr Lugar kNaAtracao{764.0f, 1200.0f, 1016.0f, 3};
    constexpr Lugar kNaSelecao{478.0f, 900.0f, 709.0f, 2};
    constexpr int kEscalaDoMascote = 3;
    constexpr int kEscalaDoAlgarismo = 3;
    constexpr float kMeioAlgarismo = 2.5f * kEscalaDoAlgarismo;
    /// A fita ja abre com um numero de tantos algarismos; quando ele passa deste tamanho, comeca outra vez.
    constexpr size_t kPrimeiroNumero = 4;
    constexpr size_t kMaiorNumero = 7;

    constexpr SDL_Color kPapel{238, 232, 212, 235};
    constexpr SDL_Color kRisco{120, 112, 96, 255};
    constexpr SDL_Color kBeira{26, 24, 38, 255};
    constexpr SDL_Color kDestaque{255, 214, 60, 255};
    constexpr SDL_Color kNumero{26, 24, 38, 255};

    /// Alan Turing, o mascote dos cosmeticos, no canto da direita.
    constexpr float kXDoMascote = 1156.0f;
    constexpr int kQuadroDoMascote = 22;

    class Turing : public EnfeiteDeFesta {
    public:
        explicit Turing(Palco& palco) : EnfeiteDeFesta(palco), mFolha(palco.Abrir("Festas/Turing")) {
            // So a imagem: as folhas dos cosmeticos nao tem JSON.
            mMascote = palco.Abrir("Player/Cosmeticos/turing", {{0, 0, kQuadroDoMascote, kQuadroDoMascote},
                                                                {kQuadroDoMascote, 0, kQuadroDoMascote, kQuadroDoMascote}});
            if (palco.Qual() == Palco::Tela::Atracao) mLugar = kNaAtracao;
            if (palco.Qual() == Palco::Tela::Selecao) mLugar = kNaSelecao;
            // No menu, a fogueira fica em pe na fita.
            if (palco.Qual() == Palco::Tela::Menu) palco.MudarOCanto(Vector2(palco.Canto().x, palco.Chao() - kCasa - 6.0f));
            Recomecar();
        }

        void Desenhar(const double t) override {
            const int passos = static_cast<int>(std::fmod(t / kPasso, 1.0e9));
            for (; mFeitos < passos; ++mFeitos) {
                mCabecaAntes = mMaquina.Cabeca();
                mMaquina.Passo();
                if (mMaquina.Fita().size() > kMaiorNumero) Recomecar();
            }
            // A casa que esta embaixo da cabeca, no meio do caminho entre a de antes e a de agora.
            const double noPasso = t - passos * kPasso;
            const auto andou = static_cast<float>(std::min(1.0, noPasso / kAndando));
            const float casa = static_cast<float>(mCabecaAntes) + static_cast<float>(mMaquina.Cabeca() - mCabecaAntes) * andou;

            DrawLinhasComponent& d = mPalco.Fundo();
            const float pe = mPalco.Chao() - 2.0f;
            const float topo = pe - kCasa;
            d.Preencher(Vector2(mLugar.de - 3.0f, topo - 3.0f), Vector2(mLugar.ate + 3.0f, pe + 3.0f), kBeira);
            d.Preencher(Vector2(mLugar.de, topo), Vector2(mLugar.ate, pe), kPapel);
            const int primeira = static_cast<int>(std::floor(casa - (mLugar.cabeca - mLugar.de) / kCasa)) - 1;
            const int ultima = primeira + static_cast<int>((mLugar.ate - mLugar.de) / kCasa) + 3;
            for (int c = primeira; c <= ultima; ++c) {
                const float meio = std::round(mLugar.cabeca + (static_cast<float>(c) - casa) * kCasa);
                const float risco = meio + kCasa / 2.0f;
                if (risco > mLugar.de && risco < mLugar.ate) d.Preencher(Vector2(risco - 1.0f, topo), Vector2(risco + 1.0f, pe), kRisco);
                // O algarismo cortado pela ponta da fita nao aparece.
                if (meio - kMeioAlgarismo > mLugar.de && meio + kMeioAlgarismo < mLugar.ate) Algarismo(mMaquina.Ler(c), Vector2(meio, (topo + pe) / 2.0f));
            }
            // A casa lida, em destaque, e a cabeca por cima dela.
            const float esquerda = mLugar.cabeca - kCasa / 2.0f;
            for (const float w : {0.0f, 1.0f, 2.0f}) {
                const Vector2 a(esquerda + w, topo + w), b(esquerda + kCasa - w, topo + w), c(esquerda + kCasa - w, pe - w), e(esquerda + w, pe - w);
                mPalco.Frente().Acrescentar(a, b, kDestaque);
                mPalco.Frente().Acrescentar(b, c, kDestaque);
                mPalco.Frente().Acrescentar(c, e, kDestaque);
                mPalco.Frente().Acrescentar(e, a, kDestaque);
            }
            mPalco.Figura(mFolha, 0, Vector2(mLugar.cabeca, topo - 2.0f), mLugar.escala);
            if (mPalco.Qual() != Palco::Tela::Selecao) {
                mPalco.Figura(mMascote, static_cast<int>(std::fmod(t * 1.5, 2.0)), Vector2(kXDoMascote, topo - 2.0f), kEscalaDoMascote, 1.0f, true);
            }
        }

    private:
        void Recomecar() {
            mMaquina = Festejo::MaquinaDeTuring();
            while (mMaquina.Fita().size() < kPrimeiroNumero) mMaquina.Passo();
            mCabecaAntes = mMaquina.Cabeca();
        }

        /// O 0 e o 1 em blocos, no meio da casa.
        void Algarismo(const char letra, const Vector2& meio) {
            constexpr const char* kZero[] = {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."};
            constexpr const char* kUm[] = {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."};
            if (letra != '0' && letra != '1') return;
            constexpr auto kLado = static_cast<float>(kEscalaDoAlgarismo);
            const Vector2 canto(meio.x - 2.5f * kLado, meio.y - 3.5f * kLado);
            for (int j = 0; j < 7; ++j) {
                for (int i = 0; i < 5; ++i) {
                    if ((letra == '0' ? kZero : kUm)[j][i] != '#') continue;
                    const Vector2 de = canto + Vector2(static_cast<float>(i) * kLado, static_cast<float>(j) * kLado);
                    mPalco.Fundo().Preencher(de, de + Vector2(kLado, kLado), kNumero);
                }
            }
        }

        Palco::Folha mFolha;
        Palco::Folha mMascote;
        Festejo::MaquinaDeTuring mMaquina;
        Lugar mLugar = kNoMenu;
        int mFeitos = 0;
        int mCabecaAntes = 0;
    };
}

std::unique_ptr<EnfeiteDeFesta> CriarTuring(Palco& palco) { return std::make_unique<Turing>(palco); }
