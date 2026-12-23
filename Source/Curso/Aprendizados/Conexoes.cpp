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
            {Conexao::Await, Id::Hlt, Id::Promise, "await",
             "As Dúvidas atiradas com o clock parado esperam, e saem juntas quando ele volta.",
             "Até 6, duas vezes mais rápidas, todas no professor."},
            {Conexao::TesteDeTuring, Id::Turing, Id::Neuronio, "teste de Turing",
             "Cada disparo do neurônio adianta a cabeça da máquina de Turing.",
             "Quatro casas lidas na hora; um disparo a cada 2 s."},
            {Conexao::TabelaParticionada, Id::Select, Id::Particao, "tabela particionada",
             "Com o corredor da partição aberto, a consulta lê também as duas bordas dele.",
             "Até 8 derrubáveis por corredor; cada um volta como Dúvida no professor."},
            {Conexao::VetorOrdenado, Id::OrderBy, Id::Predicao, "vetor ordenado",
             "Depois de um ORDER BY, as próximas cinco Dúvidas miram onde o professor vai estar.",
             "Com tudo em ordem, a predição acerta. Uma vez a cada 2 s."},
            {Conexao::PopGuloso, Id::Pilha, Id::Guloso, "pop guloso",
             "O que a pilha devolve vai primeiro no derrubável mais perto.",
             "Sem nenhum à vista, no professor."},
            {Conexao::Thrashing, Id::Malloc, Id::Swap, "thrashing",
             "Quando a memória do professor começa a vazar, o swap descarrega na hora, em leque.",
             "Tudo o que está no disco; uma vez a cada 3 s."},
            {Conexao::LimpezaDeDados, Id::Distinct, Id::Outlier, "limpeza de dados",
             "No fim do outlier, os tiros desviados que ficaram juntos são repetidos, e somem.",
             "A menos de 40 px um do outro; até 8."},
            {Conexao::PassoAPasso, Id::Divisao, Id::Breakpoint, "passo a passo",
             "O tiro parado no breakpoint pode ser derrubado, e a Dúvida que o derruba se divide.",
             "Só enquanto ele está parado."},
            {Conexao::Restauracao, Id::Retropropagacao, Id::Snapshot, "restauração",
             "O acerto que o snapshot desfaz também volta para o professor.",
             "Três Dúvidas, de onde ele pegou; uma vez a cada 8 s."},
            {Conexao::AddEventListener, Id::Bolha, Id::Observer, "addEventListener",
             "A bolha que chega ao professor notifica os olhos do observer, e eles atiram.",
             "Uma bolha a cada 1 s."},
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
