//
// O que a tela dos poderes diz.
//

#include "QuadroDosPoderes.h"

#include <algorithm>
#include <utility>

#include "QuadroDoSemestre.h"
#include "../Curso/Aprendizados/Combos.h"

namespace QuadroDosPoderes {

using Aprendizados::Id;
using Aprendizados::Tipo;
namespace Combos = Aprendizados::Combos;
namespace Conexoes = Aprendizados::Conexoes;

namespace {
    /// "tiro": a classe no meio de uma frase.
    std::string NaFrase(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:       return "tiro";
            case Tipo::Raspao:     return "raspão";
            case Tipo::Defesa:     return "defesa";
            case Tipo::Campo:      return "campo";
            case Tipo::PontoExtra: return "Ponto Extra";
            case Tipo::Foco:       return "foco";
        }
        return "";
    }

    Id Par(const Conexoes::Descricao& d, const Id id) { return d.a == id ? d.b : d.a; }
    bool Usa(const Conexoes::Descricao& d, const Id id) { return d.a == id || d.b == id; }

    std::string NomeDaMateria(const Materias::Lista& materias, const std::string& codigo) {
        const Materias::Materia* m = materias.Por(materias.IndiceDe(codigo));
        return m ? m->nome : codigo;
    }

    /// "INF 220 · Prof. Salles": a materia do poder.
    std::string DeOnde(const Aprendizados::Descricao& d, const Materias::Lista& materias) {
        const Materias::Materia* m = materias.Por(materias.IndiceDe(d.materia));
        if (!m) return d.materia;
        return m->nome + (m->professor.empty() ? "" : " · Prof. " + m->professor);
    }

    /// Com o que o poder 'id' do aluno se conecta: o que ja vale primeiro, e depois o que ainda pode valer, so com as
    /// materias 'aFrente'. Do combo, nada: ele e de todos da classe, e quem o conta e a linha dele na lista.
    std::vector<std::string> NotasDo(const Semestre::Andamento& a, const std::size_t quem, const Id id,
                                     const std::vector<std::string>& aFrente, const Materias::Lista& materias) {
        const Aprendizados::Caderno& meu = a.Caderno(quem);
        const Aprendizados::Caderno* parceiro = a.DoParceiro(quem);

        std::vector<std::string> notas;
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
        std::vector<std::string> possiveis;
        for (const std::string& materia : aFrente) {
            for (const Conexoes::Descricao& d : Conexoes::Lista()) {
                if (!Usa(d, id)) continue;
                const Aprendizados::Descricao& par = Aprendizados::Da(Par(d, id));
                if (par.materia != materia || meu.Tem(par.id) || (parceiro && parceiro->Tem(par.id))) continue;
                possiveis.push_back(d.nome + ", com " + par.nome + " (" + NomeDaMateria(materias, materia) + ")");
            }
        }
        if (!possiveis.empty()) notas.push_back("Pode virar conexão neste semestre:");
        notas.insert(notas.end(), possiveis.begin(), possiveis.end());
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
        item.secao = "PODERES";
        itens.push_back(std::move(item));
    }
    for (const Tipo tipo : Aprendizados::kTipos) {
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
        item.secao = "COMBOS";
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
        item.secao = "CONEXÕES";
        itens.push_back(std::move(item));
    };
    for (const Aprendizados::Conexao c : Conexoes::Ativas(meu)) conexao(c, "");
    if (const Aprendizados::Caderno* parceiro = a.DoParceiro(quem)) {
        for (const Aprendizados::Conexao c : Conexoes::EntreOsDois(meu, *parceiro)) conexao(c, QuadroDoSemestre::NomeDoAluno(1 - quem));
    }
    return itens;
}

std::vector<Item> Livres(const Semestre::Andamento& a, const std::size_t quem) {
    const Aprendizados::Caderno& meu = a.Caderno(quem);
    const Aprendizados::Caderno* parceiro = a.DoParceiro(quem);
    struct Livre {
        Item item;
        int secao;     ///< a ordem dela na lista
        int fecha;     ///< quantas coisas ele fecha
    };
    constexpr int kClasses = static_cast<int>(Aprendizados::kTipos.size());
    std::vector<Livre> livres;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        if (Combos::E(d.id) || meu.Tem(d.id)) continue;
        Livre l;
        l.item.nome = d.nome;
        l.item.curto = d.curto;
        l.item.id = d.id;
        l.item.pecas = {d.id};
        const std::size_t conexoes = Conexoes::Fecha(meu, d.id).size() + (parceiro ? Conexoes::FechaComOParceiro(meu, *parceiro, d.id).size() : 0);
        const bool combo = Combos::Fecha(meu, d.id).has_value();
        const int classe = static_cast<int>(d.tipo);
        l.fecha = static_cast<int>(conexoes) + (combo ? 1 : 0);
        if (combo) {
            l.secao = classe;
            l.item.secao = "FECHA O COMBO DE " + Aprendizados::NomeDoTipo(d.tipo);
        } else if (conexoes > 0) {
            l.secao = kClasses;
            l.item.secao = "ATIVA UMA CONEXÃO";
        } else {
            l.secao = kClasses + 1 + classe;
            l.item.secao = Combos::Etiqueta(meu, d.tipo);
        }
        livres.push_back(std::move(l));
    }
    std::stable_sort(livres.begin(), livres.end(), [](const Livre& x, const Livre& y) {
        return x.secao != y.secao ? x.secao < y.secao : x.fecha > y.fecha;
    });
    std::vector<Item> itens;
    for (Livre& l : livres) itens.push_back(std::move(l.item));
    return itens;
}

bool TemOQueVer(const Semestre::Andamento& a) {
    for (std::size_t quem = 0; quem < a.Alunos(); ++quem) {
        if (TemOQueVer(a, quem)) return true;
    }
    return false;
}

bool TemOQueVer(const Semestre::Andamento& a, const std::size_t quem) { return !a.Caderno(quem).Vazio(); }

std::vector<Linha> Linhas(const std::vector<Item>& itens) {
    std::vector<Linha> linhas;
    for (std::size_t k = 0; k < itens.size(); ++k) {
        if (k == 0 || itens[k].secao != itens[k - 1].secao) linhas.push_back({-1, itens[k].secao});
        linhas.push_back({static_cast<int>(k), ""});
    }
    return linhas;
}

int Mover(const int atual, const int passo, const int quantos) {
    return quantos <= 0 ? 0 : ((atual + passo) % quantos + quantos) % quantos;
}

int MoverSecao(const std::vector<Item>& itens, const int atual, const int passo) {
    std::vector<int> comecos;
    int minha = 0;
    for (int k = 0; k < static_cast<int>(itens.size()); ++k) {
        const std::size_t i = static_cast<std::size_t>(k);
        if (k == 0 || itens[i].secao != itens[i - 1].secao) comecos.push_back(k);
        if (k == atual) minha = static_cast<int>(comecos.size()) - 1;
    }
    if (comecos.empty()) return 0;
    return comecos[static_cast<std::size_t>(Mover(minha, passo, static_cast<int>(comecos.size())))];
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
    detalhe.deOnde = DeOnde(d, materias);
    detalhe.numeros = d.numeros;
    detalhe.notas = NotasDo(a, quem, item.id, aFrente, materias);
    return detalhe;
}

Detalhe DetalharLivre(const Semestre::Andamento& a, const std::size_t quem, const Item& item, const Materias::Lista& materias,
                      const bool curto) {
    const Aprendizados::Descricao& d = Aprendizados::Da(item.id);
    const Aprendizados::Caderno& meu = a.Caderno(quem);
    Detalhe detalhe;
    detalhe.etiqueta = Combos::Etiqueta(meu, d.tipo);
    detalhe.deOnde = DeOnde(d, materias);
    detalhe.frase = d.linha;
    detalhe.numeros = d.numeros;

    // O que ele fecha, e o que isso faz.
    std::vector<std::pair<std::string, std::string>> fecha;
    if (const auto combo = Combos::Fecha(meu, item.id)) {
        const Aprendizados::Descricao& c = Aprendizados::Da(*combo);
        fecha.emplace_back("Fecha o combo de " + NaFrase(d.tipo) + ": " + c.nome + ".", c.linha);
    }
    const auto conexoes = [&](const std::vector<Aprendizados::Conexao>& quais, const std::string& deQuem) {
        for (const Aprendizados::Conexao c : quais) {
            const Conexoes::Descricao& conexao = Conexoes::Da(c);
            fecha.emplace_back("Ativa a conexão " + conexao.nome + ", com " + Aprendizados::Da(Par(conexao, item.id)).nome + deQuem + ".",
                               conexao.linha);
        }
    };
    conexoes(Conexoes::Fecha(meu, item.id), "");
    if (const Aprendizados::Caderno* parceiro = a.DoParceiro(quem)) {
        conexoes(Conexoes::FechaComOParceiro(meu, *parceiro, item.id), " de " + QuadroDoSemestre::NomeDoAluno(1 - quem));
    }
    // Uma linha para cada, e a do que faz enquanto sobrar lugar.
    std::size_t sobram = curto || fecha.size() >= kNotas ? 0 : kNotas - fecha.size();
    for (const auto& [oQue, faz] : fecha) {
        if (detalhe.notas.size() >= kNotas) break;
        detalhe.notas.push_back(oQue);
        if (sobram == 0) continue;
        detalhe.notas.push_back(faz);
        --sobram;
    }
    return detalhe;
}

}
