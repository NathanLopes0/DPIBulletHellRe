//
// O mapa de calor (INF 420, o Julio) como agravante: o professor aprende onde o aluno fica - o calor de
// cada celula da grade e o tempo que ele passou nela, esquecido aos poucos - e, de tempos em tempos, fecha as
// celulas mais quentes (a zona, MapaDeCalor::OndeFica) e solta tiros lentos do alto da coluna da mais quente.
// E preciso usar a tela inteira. O calor fica pintado no campo: da para ver o que ele ja aprendeu.
// Na dupla, ele aprende onde cada um fica, e fecha as celulas de um de cada vez.
//

#include "AgravanteEmCampo.h"

#include <cstddef>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace M = MapaDeCalor;

    /// A cor do professor aprendendo: o vermelho dos tiros, apagado.
    constexpr SDL_Color kCalor{235, 110, 80, 255};
    /// Os tiros nascem tanto (px) abaixo do alto do campo.
    constexpr float kDoAlto = 12.0f;
    /// A celula mais quente fica pintada com esta opacidade; as outras, com menos.
    constexpr float kPintada = 0.10f;

    class MapaDeCalorEmCampo final : public Agravante {
    public:
        MapaDeCalorEmCampo(const int nivel, std::vector<Player*> alunos)
            : mNivel(Nivel(nivel)), mAlunos(std::move(alunos)), mMapas(mAlunos.size()) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float deltaTime) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 minimo(f.x, f.y);
            const Vector2 maximo(f.x + f.w, f.y + f.h);
            for (std::size_t k = 0; k < mAlunos.size(); ++k) {
                const auto [c, l] = M::Celula(PoderesDoAluno::CentroDoAluno(*mAlunos[k]), minimo, maximo);
                mMapas[k].Aquecer(c, l, deltaTime);
            }
        }

        std::vector<Zona> ZonasDaVez(PoderesDoAluno::Campo& /*campo*/, const int vez, std::vector<Zona> /*padrao*/) override {
            mDaVez = AlunoDaVez(mAlunos, vez + 1);
            return M::OndeFica(mNivel, mMapas[AlunoDaVez(mAlunos, vez)]);
        }

        void AoValer(PoderesDoAluno::Campo& campo, const Zona& z) override {
            // Os tiros caem do alto da coluna da mais quente, espalhados na largura dela.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Caixa& quente = z.caixas.front();
            const int n = M::Tiros(mNivel);
            for (int k = 0; k < n; ++k) {
                const float x = quente.x0 + (quente.x1 - quente.x0) * (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
                Lancar(campo.batalha, Vector2(f.x + f.w * x, f.y + kDoAlto), Vector2(0.0f, M::Rapidez(mNivel)), mContagem,
                       Id::MapaDeCalor);
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            // O que ele aprendeu do proximo da vez: so as celulas que entrariam na zona.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(M::kColunas);
            const float altura = f.h / static_cast<float>(M::kLinhas);
            const M::Mapa& mapa = mMapas[mDaVez];
            const auto quentes = mapa.MaisQuentes(M::Celulas(mNivel), M::kMorna);
            for (const auto& [c, l] : quentes) {
                const float calor = mapa.Calor(c, l) / mapa.Calor(quentes.front().first, quentes.front().second);
                const Vector2 de(f.x + largura * static_cast<float>(c), f.y + altura * static_cast<float>(l));
                campo.Linhas().Preencher(de, de + Vector2(largura, altura), PoderesDoAluno::ComAlfa(kCalor, kPintada * calor));
            }
        }

    private:
        int mNivel;
        std::vector<Player*> mAlunos;
        /// Um por aluno.
        std::vector<M::Mapa> mMapas;
        /// O mapa pintado: o do aluno da proxima vez.
        std::size_t mDaVez = 0;
        int mContagem = 0;
    };
}

    std::unique_ptr<Agravante> CriarMapaDeCalor(const int nivel, std::vector<Player*> alunos) {
        return std::make_unique<MapaDeCalorEmCampo>(nivel, std::move(alunos));
    }
}
