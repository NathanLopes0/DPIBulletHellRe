//
// O que a tela dos poderes diz.
//

#include "QuadroDosPoderes.h"

#include <algorithm>

#include "QuadroDoSemestre.h"
#include "../Curso/Aprendizados/Combos.h"

namespace QuadroDosPoderes {

using Aprendizados::Id;
using Aprendizados::Tipo;
namespace Combos = Aprendizados::Combos;
namespace Conexoes = Aprendizados::Conexoes;

namespace {
    constexpr Tipo kClasses[] = {Tipo::Tiro, Tipo::Raspao, Tipo::Defesa, Tipo::Campo, Tipo::PontoExtra};

    /// "tiro": a classe no meio de uma frase.
    std::string NaFrase(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:       return "tiro";
            case Tipo::Raspao:     return "raspão";
            case Tipo::Defesa:     return "defesa";
            case Tipo::Campo:      return "campo";
            case Tipo::PontoExtra: return "Ponto Extra";
        }
        return "";
    }

    Id Par(const Conexoes::Descricao& d, const Id id) { return d.a == id ? d.b : d.a; }
    bool Usa(const Conexoes::Descricao& d, const Id id) { return d.a == id || d.b == id; }

    std::string NomeDaMateria(const Materias::Lista& materias, const std::string& codigo) {
        const Materias::Materia* m = materias.Por(materias.IndiceDe(codigo));
        return m ? m->nome : codigo;
    }

    /// Com o que o poder 'id' do aluno combina e se conecta: o que ja vale primeiro.
    std::vector<std::string> NotasDo(const Semestre::Andamento& a, const std::size_t quem, const Id id,
                                     const std::vector<std::string>& aFrente, const Materias::Lista& materias) {
        const Aprendizados::Caderno& meu = a.Caderno(quem);
        const Aprendizados::Caderno* parceiro = a.DoParceiro(quem);
        const Tipo tipo = Aprendizados::Da(id).tipo;
        const std::string combo = Aprendizados::Da(Combos::Do(tipo)).nome;

        std::vector<std::string> notas;
        notas.push_back(meu.Tem(Combos::Do(tipo))
                            ? "Faz parte do combo " + combo + "."
                            : "Combo " + combo + ": " + std::to_string(Combos::DaClasse(meu, tipo)) + " de " +
                                  std::to_string(Combos::kParaCombo) + " poderes de " + NaFrase(tipo) + ".");
        for (const Aprendizados::Conexao c : Conexoes::Ativas(meu)) {
            const Conexoes::Descricao& d = Conexoes::Da(c);
            if (Usa(d, id)) notas.push_back("Conexão " + d.nome + ", com " + Aprendizados::Da(Par(d, id)).nome + ".");
        }
        if (parceiro) {
            const std::string outro = QuadroDoSemestre::NomeDoAluno(1 - quem);
            for (const Aprendizados::Conexao c : Conexoes::EntreOsDois(meu, *parceiro)) {
                const Conexoes::Descricao& d = Conexoes::Da(c);
                if (Usa(d, id)) notas.push_back("Conexão " + d.nome + ", com " + Aprendizados::Da(Par(d, id)).nome + " de " + outro + ".");
            }
        }
        std::size_t possiveis = 0;
        for (const std::string& materia : aFrente) {
            for (const Conexoes::Descricao& d : Conexoes::Lista()) {
                if (!Usa(d, id) || possiveis >= kPossiveis) continue;
                const Aprendizados::Descricao& par = Aprendizados::Da(Par(d, id));
                if (par.materia != materia || meu.Tem(par.id) || (parceiro && parceiro->Tem(par.id))) continue;
                notas.push_back("Pode virar conexão: " + d.nome + ", com " + par.nome + " (" + NomeDaMateria(materias, materia) + ").");
                ++possiveis;
            }
        }
        if (notas.size() > kNotas) notas.resize(kNotas);
        return notas;
    }
}

std::vector<Item> Itens(const Semestre::Andamento& a, const std::size_t quem) {
    const Aprendizados::Caderno& meu = a.Caderno(quem);
    std::vector<Item> itens;
    for (const Id id : meu.Itens()) {
        if (Combos::E(id)) continue;
        const Aprendizados::Descricao& d = Aprendizados::Da(id);
        Item item;
        item.nome = d.nome;
        item.curto = d.curto;
        item.id = id;
        item.pecas = {id};
        itens.push_back(std::move(item));
    }
    for (const Tipo tipo : kClasses) {
        const int tem = std::min(Combos::DaClasse(meu, tipo), Combos::kParaCombo);
        const Aprendizados::Descricao& d = Aprendizados::Da(Combos::Do(tipo));
        const bool fechado = meu.Tem(d.id);
        if (tem == 0 && !fechado) continue;
        Item item;
        item.grupo = Grupo::Combo;
        item.nome = d.nome;
        item.curto = d.nome;
        item.nota = std::to_string(tem) + "/" + std::to_string(Combos::kParaCombo);
        item.ativo = fechado;
        item.id = d.id;
        for (const Id id : meu.Itens()) {
            if (!Combos::E(id) && Aprendizados::Da(id).tipo == tipo) item.pecas.push_back(id);
        }
        itens.push_back(std::move(item));
    }
    const auto conexao = [&itens](const Aprendizados::Conexao c, const std::string& nota) {
        const Conexoes::Descricao& d = Conexoes::Da(c);
        Item item;
        item.grupo = Grupo::Conexao;
        item.nome = d.nome;
        item.curto = d.nome;
        item.nota = nota;
        item.conexao = c;
        item.pecas = {d.a, d.b};
        itens.push_back(std::move(item));
    };
    for (const Aprendizados::Conexao c : Conexoes::Ativas(meu)) conexao(c, "");
    if (const Aprendizados::Caderno* parceiro = a.DoParceiro(quem)) {
        for (const Aprendizados::Conexao c : Conexoes::EntreOsDois(meu, *parceiro)) conexao(c, QuadroDoSemestre::NomeDoAluno(1 - quem));
    }
    return itens;
}

bool TemOQueVer(const Semestre::Andamento& a) {
    for (std::size_t quem = 0; quem < a.Alunos(); ++quem) {
        if (!a.Caderno(quem).Vazio()) return true;
    }
    return false;
}

std::vector<Linha> Linhas(const std::vector<Item>& itens) {
    std::vector<Linha> linhas;
    for (std::size_t k = 0; k < itens.size(); ++k) {
        if (k == 0 || itens[k].grupo != itens[k - 1].grupo) {
            const Grupo g = itens[k].grupo;
            linhas.push_back({-1, g == Grupo::Poder ? "PODERES" : g == Grupo::Combo ? "COMBOS" : "CONEXÕES"});
        }
        linhas.push_back({static_cast<int>(k), ""});
    }
    return linhas;
}

int Mover(const int atual, const int passo, const int quantos) {
    return quantos <= 0 ? 0 : ((atual + passo) % quantos + quantos) % quantos;
}

int Topo(const std::vector<Linha>& linhas, const int cursor, const int topo, const int cabem) {
    int dele = 0;
    for (std::size_t k = 0; k < linhas.size(); ++k) {
        if (linhas[k].item == cursor) dele = static_cast<int>(k);
    }
    const int primeira = dele > 0 && linhas[static_cast<std::size_t>(dele - 1)].item < 0 ? dele - 1 : dele;
    const int ultimo = std::max(0, static_cast<int>(linhas.size()) - cabem);
    return std::clamp(std::max(std::min(topo, primeira), dele - cabem + 1), 0, ultimo);
}

Detalhe Detalhar(const Semestre::Andamento& a, const std::size_t quem, const Item& item, const std::vector<std::string>& aFrente,
                 const Materias::Lista& materias) {
    Detalhe detalhe;
    if (item.grupo == Grupo::Conexao) {
        const Conexoes::Descricao& d = Conexoes::Da(item.conexao);
        const Aprendizados::Caderno& meu = a.Caderno(quem);
        detalhe.etiqueta = item.nota.empty() ? "CONEXÃO" : "CONEXÃO COM " + item.nota;
        // Na da dupla, de quem e cada peca.
        const auto peca = [&](const Id id) {
            const std::string nome = Aprendizados::Da(id).nome;
            return item.nota.empty() ? nome : nome + (meu.Tem(id) ? " (" + QuadroDoSemestre::NomeDoAluno(quem) + ")" : " (" + item.nota + ")");
        };
        detalhe.deOnde = peca(d.a) + " + " + peca(d.b);
        detalhe.frase = d.linha;
        detalhe.conta = d.conta;
        return detalhe;
    }

    const Aprendizados::Descricao& d = Aprendizados::Da(item.id);
    detalhe.frase = d.linha;
    if (item.grupo == Grupo::Combo) {
        detalhe.etiqueta = "COMBO DE " + Aprendizados::NomeDoTipo(d.tipo) + " " + item.nota;
        for (const Id id : item.pecas) detalhe.deOnde += (detalhe.deOnde.empty() ? "" : " + ") + Aprendizados::Da(id).nome;
        const int faltam = Combos::kParaCombo - static_cast<int>(item.pecas.size());
        detalhe.conta = item.ativo ? "Combo fechado: já vale nas próximas provas."
                                   : (faltam == 1 ? "Falta 1 poder de " : "Faltam " + std::to_string(faltam) + " poderes de ") +
                                         NaFrase(d.tipo) + " para fechar.";
        return detalhe;
    }

    detalhe.etiqueta = Aprendizados::NomeDoTipo(d.tipo);
    const Materias::Materia* m = materias.Por(materias.IndiceDe(d.materia));
    detalhe.deOnde = m ? m->nome : d.materia;
    if (m && !m->professor.empty()) detalhe.deOnde += " · Prof. " + m->professor;
    detalhe.numeros = d.numeros;
    detalhe.notas = NotasDo(a, quem, item.id, aFrente, materias);
    return detalhe;
}

}
