//
// A ponte entre o registro das tentativas e o disco.
//

#include "TentativasArquivo.h"

#include <exception>
#include <SDL_log.h>

#include "PlanilhaNoDisco.h"
#include "../Motor/CaminhosArquivo.h"

namespace TentativasArquivo {

using PlanilhaNoDisco::Acrescentar;
using PlanilhaNoDisco::LerTudo;
using PlanilhaNoDisco::Regravar;

bool GravarToque(const Tentativas::Tentativa& tentativa, const int toque, const float segundos) {
    try {
        return Acrescentar(Caminhos::Save("tentativas_toques.csv"), Tentativas::CabecalhoDosToques(),
                           {Tentativas::LinhaDoToque(tentativa, toque, segundos)});
    } catch (const std::exception& e) {
        SDL_Log("TENTATIVAS: o toca aqui nao foi gravado (%s).", e.what());
        return false;
    }
}

bool Gravar(const Tentativas::Tentativa& tentativa) {
    try {
        const std::string caminho = Caminhos::Save("tentativas.csv");
        auto linhas = Tentativas::Ler(LerTudo(caminho));

        std::vector<int> vezes;
        for (const auto& j : tentativa.jogadores) {
            // A vez e do curso: a prova do semestre fica com 0, como a do visitante (D11).
            const bool semVez = j.visitante || tentativa.etapa > 0;
            vezes.push_back(semVez ? 0 : Tentativas::ProximaVez(linhas, j.matricula, tentativa.materia));
        }
        const auto novas = Tentativas::LinhasDaTentativa(tentativa, vezes);

        bool ok = Acrescentar(caminho, Tentativas::CabecalhoDasTentativas(), novas);
        ok = Acrescentar(Caminhos::Save("tentativas_fases.csv"), Tentativas::CabecalhoDasFases(),
                         Tentativas::LinhasDasFases(tentativa)) && ok;

        // O resumo le de volta o que acabou de ser gravado.
        linhas = Tentativas::Ler(LerTudo(caminho));
        ok = Regravar(Caminhos::Save("tentativas_resumo.csv"), Tentativas::Resumo(linhas)) && ok;

        SDL_Log("TENTATIVAS: %s %s (%s), nota %.2f, gravada em %s.", tentativa.materia.c_str(),
                Tentativas::Nome(tentativa.resultado), tentativa.modo.c_str(),
                static_cast<double>(tentativa.notaFinal), caminho.c_str());
        return ok;
    } catch (const std::exception& e) {
        SDL_Log("TENTATIVAS: a tentativa nao foi gravada (%s).", e.what());
        return false;
    }
}

}
