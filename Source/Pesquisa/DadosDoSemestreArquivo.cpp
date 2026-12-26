//
// A ponte entre os dados gerais do Modo Semestre e o disco.
//

#include "DadosDoSemestreArquivo.h"

#include <algorithm>
#include <exception>
#include <string>
#include <SDL_log.h>

#include "PlanilhaNoDisco.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Relogio.h"

namespace DadosDoSemestreArquivo {

namespace {
    /// Quantas linhas esperam o disco voltar: alem disso, ele nao volta, e as mais antigas se perdem.
    constexpr std::size_t kMaximoNaFila = 2000;
}

void Gravar(std::vector<DadosDoSemestre::Linha> linhas, const char* versaoDoJogo) {
    static std::vector<std::string> fila;
    try {
        const std::string hoje = Relogio::Agora().substr(0, 10);
        bool pedeResumo = false;
        for (DadosDoSemestre::Linha& l : linhas) {
            l.dia = hoje;
            l.versaoDoJogo = versaoDoJogo;
            fila.push_back(DadosDoSemestre::Escrever(l));
            pedeResumo = pedeResumo || DadosDoSemestre::PedeResumo(l.evento);
        }
        if (fila.size() > kMaximoNaFila) {
            fila.erase(fila.begin(), fila.end() - static_cast<std::ptrdiff_t>(kMaximoNaFila));
        }
        const std::string caminho = Caminhos::Save("semestre_dados.csv");
        if (!PlanilhaNoDisco::Acrescentar(caminho, DadosDoSemestre::Cabecalho(), fila)) return;
        fila.clear();
        if (pedeResumo) {
            PlanilhaNoDisco::Regravar(Caminhos::Save("semestre_resumo.html"),
                                      DadosDoSemestre::Resumo(DadosDoSemestre::Ler(PlanilhaNoDisco::LerTudo(caminho))));
        }
    } catch (const std::exception& e) {
        SDL_Log("DADOS: o semestre nao foi anotado (%s).", e.what());
    }
}

}
