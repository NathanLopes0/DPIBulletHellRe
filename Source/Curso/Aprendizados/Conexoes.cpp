//
// As conexoes (Conexoes.h).
//

#include "Conexoes.h"

#include <algorithm>

namespace Aprendizados {

    const std::vector<Conexoes::Descricao>& Conexoes::Lista() {
        static const std::vector<Descricao> lista = {
            {Conexao::Desvio, Id::Redirecionado, Id::Guardrails, "desvio 301",
             "Cada tiro que os guardrails barram volta como Dúvida contra o professor.",
             "Até 3 a cada 5 s: uma por tiro barrado."},
            {Conexao::DadosDeTreino, Id::Rejeita, Id::Retropropagacao, "dados de treino",
             "Cada tiro que o autômato rejeita reforça a próxima retropropagação.",
             "Uma Dúvida a mais por tiro rejeitado, até 3 a mais; gastas na próxima volta."},
        };
        return lista;
    }

    const Conexoes::Descricao& Conexoes::Da(const Conexao id) {
        return Lista()[static_cast<size_t>(id)];
    }

    std::vector<Conexao> Conexoes::Ativas(const Caderno& caderno) {
        std::vector<Conexao> ativas;
        for (const Descricao& d : Lista()) {
            if (caderno.Tem(d.a) && caderno.Tem(d.b)) ativas.push_back(d.id);
        }
        return ativas;
    }

    std::vector<Conexao> Conexoes::Fecha(const Caderno& caderno, const Id carta) {
        std::vector<Conexao> fecha;
        if (caderno.Tem(carta)) return fecha;
        for (const Descricao& d : Lista()) {
            if ((d.a == carta && caderno.Tem(d.b)) || (d.b == carta && caderno.Tem(d.a))) fecha.push_back(d.id);
        }
        return fecha;
    }

    bool Conexoes::Peca(const Id id) {
        const std::vector<Descricao>& lista = Lista();
        return std::any_of(lista.begin(), lista.end(), [id](const Descricao& d) { return d.a == id || d.b == id; });
    }

    bool Conexoes::Cota::Gastar(const float t) {
        // As que ja sairam da janela nao contam mais: saem da fila, que fica com no maximo 'maximo'.
        while (!mVezes.empty() && t - mVezes.front() >= mJanela) mVezes.pop_front();
        if (Restam(t) <= 0) return false;
        mVezes.push_back(t);
        return true;
    }

    int Conexoes::Cota::Restam(const float t) const {
        // As vezes que ja sairam da janela nao contam.
        const auto dentro = std::count_if(mVezes.begin(), mVezes.end(), [this, t](const float v) { return t - v < mJanela; });
        return std::max(0, mMaximo - static_cast<int>(dentro));
    }

    int Conexoes::DadosDeTreino::Guardar(const int tem, const int novos) {
        return std::clamp(tem + std::max(0, novos), 0, kTeto);
    }
}
