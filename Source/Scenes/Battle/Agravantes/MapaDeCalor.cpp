//
// O mapa de calor (INF 420, o Julio) como agravante: o professor aprende onde o aluno fica - o calor de
// cada celula da grade e o tempo que ele passou nela, esquecido aos poucos - e, de tempos em tempos, enche
// a celula mais quente de tiros lentos, que caem do alto da coluna dela. E preciso usar a tela inteira.
//

#include "AgravanteEmCampo.h"

#include <algorithm>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace M = MapaDeCalor;

    /// A cor do professor aprendendo: o vermelho dos tiros, apagado.
    constexpr SDL_Color kCalor{235, 110, 80, 255};
    /// Os tiros nascem tanto (px) abaixo do alto do campo; a celula marcada pisca por tanto (s).
    constexpr float kDoAlto = 12.0f;
    constexpr float kMarca = 1.2f;

    class MapaDeCalorEmCampo final : public Agravante {
    public:
        explicit MapaDeCalorEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float deltaTime) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 minimo(f.x, f.y);
            const Vector2 maximo(f.x + f.w, f.y + f.h);
            const auto [c, l] = M::Celula(campo.Centro(), minimo, maximo);
            mMapa.Aquecer(c, l, deltaTime);
            if (mMarcada >= 0.0f) mMarcada += deltaTime;
            const float t = campo.Relogio();
            if (t < M::kAprende || t - mUltimo < M::Periodo(mNivel)) return;
            const auto quente = mMapa.MaisQuente();
            if (!quente) return;
            mUltimo = t;
            mCelula = *quente;
            mMarcada = 0.0f;
            // Os tiros caem do alto da coluna, espalhados na largura da celula.
            const float largura = f.w / static_cast<float>(M::kColunas);
            const float x0 = f.x + largura * static_cast<float>(quente->first);
            const int n = M::Tiros(mNivel);
            for (int k = 0; k < n; ++k) {
                const float x = x0 + largura * (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
                Lancar(campo.batalha, Vector2(x, f.y + kDoAlto), Vector2(0.0f, M::Rapidez(mNivel)), mContagem,
                       Id::MapaDeCalor);
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            if (mMarcada < 0.0f || mMarcada > kMarca) return;
            // A celula que o professor aprendeu, contornada, sumindo.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(M::kColunas);
            const float altura = f.h / static_cast<float>(M::kLinhas);
            const Vector2 de(f.x + largura * static_cast<float>(mCelula.first), f.y + altura * static_cast<float>(mCelula.second));
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kCalor, 1.0f - mMarcada / kMarca);
            PoderesDoAluno::Retangulo(campo.Linhas(), de, de + Vector2(largura, altura), cor);
            // E a coluna de onde os tiros caem, tracejada.
            const float meio = de.x + largura / 2.0f;
            for (float y = f.y; y < de.y; y += 18.0f) {
                campo.Linhas().Acrescentar(Vector2(meio, y), Vector2(meio, std::min(y + 8.0f, de.y)), cor);
            }
        }

    private:
        int mNivel;
        M::Mapa mMapa;
        float mUltimo = 0.0f;
        int mContagem = 0;
        std::pair<int, int> mCelula{0, 0};
        float mMarcada = -1.0f;
    };
}

    std::unique_ptr<Agravante> CriarMapaDeCalor(const int nivel) { return std::make_unique<MapaDeCalorEmCampo>(nivel); }
}
