//
// As zonas da arena. Ver Zonas.h.
//

#include "Zonas.h"

#include <algorithm>

namespace Agravantes {

    bool Zona::Contem(const Vector2 p) const {
        return std::any_of(caixas.begin(), caixas.end(), [&](const Caixa& c) { return c.Contem(p); });
    }

    float Zonas::Periodo(const Id id) {
        switch (id) {
            case Id::Paginacao: return 7.0f;
            default:            return 0.0f;
        }
    }

    std::string Zonas::Nome(const Id id) {
        switch (id) {
            case Id::Paginacao: return "page fault";
            default:            return "";
        }
    }

    std::vector<Zona> Zonas::DaVez(const Id id, const int nivel, const int vez) {
        switch (id) {
            case Id::Paginacao: return Paginacao::PaginasFora(nivel, vez);
            default:            return {};
        }
    }

    // ---- A paginacao ----

    std::vector<Zona> Paginacao::PaginasFora(const int nivel, const int vez) {
        constexpr float kAvisoDaPagina = 1.6f;
        const float fora = Nivel(nivel) == 3 ? 1.8f : 1.2f;
        const int paginas = Nivel(nivel) == 1 ? 1 : 2;
        // As duas voltam juntas: a primeira fica fora enquanto a segunda avisa e enquanto ela vale.
        const float volta = kAvisoDaPagina * static_cast<float>(paginas) + fora;
        std::vector<Zona> zonas;
        for (int k = 0; k < paginas; ++k) {
            // A segunda nunca e vizinha da primeira: entre elas sobra sempre uma pagina inteira.
            const int pagina = Fora(vez + 2 * k);
            const float largura = 1.0f / static_cast<float>(kPaginas);
            Zona z;
            z.caixas.push_back({largura * static_cast<float>(pagina), 0.0f, largura * static_cast<float>(pagina + 1), 1.0f});
            z.avisa = kAvisoDaPagina * static_cast<float>(k);
            z.vale = z.avisa + kAvisoDaPagina;
            z.some = volta;
            zonas.push_back(z);
        }
        return zonas;
    }
}
