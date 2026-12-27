//
// A conferencia dos desenhos (ConferenciaDosDesenhos.h).
//

#include "ConferenciaDosDesenhos.h"

#include <cstdio>

#include "Campo.h"
#include "../../../Actors/Actor.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"

namespace PoderesDoAluno {

    void ConferenciaDosDesenhos::Acrescentar(const std::string& quem, const Campo& campo) {
        mDonos.push_back({quem, {mLugares, campo.Reservas().size()}, {mProprios, campo.Proprios().size()},
                          {mTextos, campo.Textos().size()}, {}});
        mLugares = campo.Reservas().size();
        mProprios = campo.Proprios().size();
        mTextos = campo.Textos().size();
    }

    void ConferenciaDosDesenhos::Desenhou(const std::size_t k, const Campo& campo, const DrawLinhasComponent::Marca& marca) {
        Dono& d = mDonos.at(k);
        std::vector<Aprendizados::DesenhosPresos::Traco> tracos;
        campo.Linhas().Desde(marca, [&tracos](const Vector2& de, const Vector2& ate) { tracos.push_back({de, ate}); });
        for (std::size_t t = d.textos[0]; t < d.textos[1]; ++t) {
            const DrawTextComponent& texto = *campo.Textos()[t];
            if (!texto.IsVisible()) continue;
            const Vector2 meio = texto.GetOwner()->GetPosition(), metade = texto.Ocupa() * 0.5f;
            tracos.push_back({meio - metade, meio + metade});
        }
        std::vector<Aprendizados::DesenhosPresos::Traco> lugares(campo.Proprios().begin() + static_cast<std::ptrdiff_t>(d.proprios[0]),
                                                                 campo.Proprios().begin() + static_cast<std::ptrdiff_t>(d.proprios[1]));
        for (std::size_t r = d.lugares[0]; r < d.lugares[1]; ++r) {
            if (const auto l = campo.Ocupa(campo.Reservas()[r])) lugares.push_back(*l);
        }

        const bool tinhaVisto = d.presos.Viu(), tinhaFora = d.presos.Fora().has_value();
        d.presos.Ver(campo.Centro(), tracos, lugares);
        if (d.presos.Viu() && !tinhaVisto) std::printf("DESENHO visto %s\n", d.quem.c_str());
        if (d.presos.Fora() && !tinhaFora) {
            const auto& [de, ate] = *d.presos.Fora();
            std::printf("DESENHO fora %s de=%.0f,%.0f ate=%.0f,%.0f\n", d.quem.c_str(), static_cast<double>(de.x),
                        static_cast<double>(de.y), static_cast<double>(ate.x), static_cast<double>(ate.y));
        }
        std::fflush(stdout);
    }
}
