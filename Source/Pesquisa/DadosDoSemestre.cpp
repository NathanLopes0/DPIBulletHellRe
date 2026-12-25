//
// Os dados gerais do Modo Semestre: as linhas do arquivo e quem as anota. O resumo e do ResumoDoSemestre.cpp.
//

#include "DadosDoSemestre.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <locale>
#include <map>
#include <sstream>
#include <utility>

#include "../Aluno/Exportacao.h"
#include "../Curso/Aprendizados/Combos.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Regras/Dificuldade.h"
#include "Tentativas.h"

namespace DadosDoSemestre {

namespace {

    constexpr std::array<std::pair<Evento, const char*>, 12> kEventos{{
        {Evento::Comeco, "comeco"}, {Evento::Entrada, "entrada"}, {Evento::Nota, "nota"},
        {Evento::Troca, "troca"}, {Evento::Carta, "carta"}, {Evento::Recusa, "recusa"},
        {Evento::Combo, "combo"}, {Evento::Conexao, "conexao"}, {Evento::ConexaoDaDupla, "conexao_da_dupla"},
        {Evento::Fim, "fim"}, {Evento::Melhoria, "melhoria"}, {Evento::Cosmetico, "cosmetico"},
    }};

    const std::vector<std::string> kColunas = {
        "formato", "versao_do_jogo", "dia", "semestre", "sequencia", "modo", "evento", "prova", "aluno", "materia",
        "dificuldade", "resultado", "nota", "chave", "nome", "oferecidas", "horas", "nivel",
    };

    /// Quantas colunas o formato 1 ja tinha: a linha com menos foi cortada.
    constexpr std::size_t kColunasDoFormato1 = 18;

    /// Entre uma carta oferecida e outra, na mesma coluna.
    constexpr char kEntreCartas = '|';

    std::string Juntar(const std::vector<std::string>& campos) {
        std::string linha;
        for (std::size_t i = 0; i < campos.size(); ++i) {
            if (i > 0) linha += ',';
            linha += Exportacao::Campo(campos[i]);
        }
        return linha;
    }

    /// Sempre com ponto: o locale do processo nao entra.
    std::string Num(const float valor) {
        std::ostringstream saida;
        saida.imbue(std::locale::classic());
        saida.setf(std::ios::fixed);
        saida.precision(2);
        saida << valor;
        return saida.str();
    }

    /// O numero inteiro do campo, e nada alem dele.
    template <typename T>
    std::optional<T> LerNumero(const std::string& texto) {
        std::istringstream entrada(texto);
        entrada.imbue(std::locale::classic());
        T valor{};
        if (!(entrada >> valor) || entrada.peek() != std::istringstream::traits_type::eof()) return std::nullopt;
        return valor;
    }

    std::vector<std::string> Separar(const std::string& texto) {
        std::vector<std::string> partes;
        std::istringstream entrada(texto);
        for (std::string parte; std::getline(entrada, parte, kEntreCartas);) {
            if (!parte.empty()) partes.push_back(parte);
        }
        return partes;
    }

    /// Vazio no zero: a coluna nao vale para este evento.
    std::string SeHouver(const int valor) { return valor != 0 ? std::to_string(valor) : ""; }

    const char* Modo(const bool dupla) { return dupla ? "dupla" : "solo"; }
}

const char* Chave(const Evento e) {
    for (const auto& [evento, chave] : kEventos) {
        if (evento == e) return chave;
    }
    return "";
}

std::string Cabecalho() { return Juntar(kColunas); }

std::string Escrever(const Linha& l) {
    std::string oferecidas;
    for (const std::string& o : l.oferecidas) oferecidas += (oferecidas.empty() ? "" : std::string(1, kEntreCartas)) + o;
    const bool daCarta = l.evento == Evento::Carta || l.evento == Evento::Recusa || l.evento == Evento::Troca ||
                         l.evento == Evento::Combo || l.evento == Evento::Conexao || l.evento == Evento::ConexaoDaDupla;
    return Juntar({
        std::to_string(kVersaoDoFormato), l.versaoDoJogo, l.dia, l.semestre, SeHouver(l.sequencia), l.modo,
        Chave(l.evento), daCarta ? std::to_string(l.prova) : SeHouver(l.prova), SeHouver(l.aluno), l.materia,
        l.dificuldade, l.resultado, l.nota ? Num(*l.nota) : "", l.chave, l.nome, oferecidas,
        l.horas ? std::to_string(*l.horas) : "", SeHouver(l.nivel),
    });
}

std::vector<Linha> Ler(const std::string& csv) {
    std::vector<Linha> linhas;
    std::istringstream entrada(csv);
    std::string texto;
    if (!std::getline(entrada, texto)) return linhas;

    // O cabecalho diz onde esta cada coluna: um arquivo com colunas a mais tambem se le.
    const std::vector<std::string> nomes = Tentativas::Campos(texto);
    std::map<std::string, std::size_t> coluna;
    for (std::size_t i = 0; i < nomes.size(); ++i) coluna[nomes[i]] = i;
    for (std::size_t i = 0; i < kColunasDoFormato1; ++i) {
        if (coluna.count(kColunas[i]) == 0) return linhas;
    }

    while (std::getline(entrada, texto)) {
        const std::vector<std::string> c = Tentativas::Campos(texto);
        if (c.size() < kColunasDoFormato1 || c.size() > nomes.size()) continue;
        // A linha de um formato anterior nao tem as colunas novas.
        const auto campo = [&](const char* nome) {
            const std::size_t i = coluna.at(nome);
            return i < c.size() ? c[i] : std::string();
        };
        const auto evento = std::find_if(kEventos.begin(), kEventos.end(),
                                         [&](const auto& e) { return campo("evento") == e.second; });
        if (evento == kEventos.end()) continue;

        Linha l;
        l.evento = evento->first;
        l.versaoDoJogo = campo("versao_do_jogo");
        l.dia = campo("dia");
        l.semestre = campo("semestre");
        l.sequencia = LerNumero<int>(campo("sequencia")).value_or(0);
        l.modo = campo("modo");
        l.prova = LerNumero<int>(campo("prova")).value_or(0);
        l.aluno = LerNumero<int>(campo("aluno")).value_or(0);
        l.materia = campo("materia");
        l.dificuldade = campo("dificuldade");
        l.resultado = campo("resultado");
        l.nota = LerNumero<float>(campo("nota"));
        l.chave = campo("chave");
        l.nome = campo("nome");
        l.oferecidas = Separar(campo("oferecidas"));
        l.horas = LerNumero<int>(campo("horas"));
        l.nivel = LerNumero<int>(campo("nivel")).value_or(0);
        linhas.push_back(std::move(l));
    }
    return linhas;
}

bool PedeResumo(const Evento e) {
    // As cartas entram no da proxima prova: refazer a cada uma seria reler o arquivo a toa.
    return e == Evento::Comeco || e == Evento::Nota || e == Evento::Fim || e == Evento::Melhoria || e == Evento::Cosmetico;
}

// ---- O diario ----

Linha Diario::Nova(const Evento e) const {
    Linha l;
    l.evento = e;
    l.semestre = mCodigo;
    l.sequencia = mSequencia;
    l.modo = mModo;
    return l;
}

void Diario::Mandar(const std::vector<Linha>& linhas) const {
    if (mDestino) mDestino(linhas);
}

void Diario::Continuou(const std::string& codigo, const Semestre::Andamento& a, const int sequencia) {
    mCodigo = codigo;
    mSequencia = sequencia;
    mModo = Modo(a.Alunos() > 1);
    mNaProva = false;
    mMostradas.assign(a.Alunos(), {});
}

void Diario::Comecou(const std::string& codigo, const Semestre::Andamento& a, const int sequencia) {
    Continuou(codigo, a, sequencia);
    Linha l = Nova(Evento::Comeco);
    // Passa de 1 no semestre guardado por uma versao que ainda nao anotava.
    l.prova = a.Feitas() + 1;
    Mandar({l});
}

void Diario::Saiu() {
    mCodigo.clear();
    mSequencia = 0;
    mNaProva = false;
    mMostradas.clear();
}

void Diario::EntrouNaProva(const Semestre::Andamento& a, const Materias::Lista& materias) {
    const Semestre::Prova* prova = a.Atual();
    if (!prova) return;
    mNaProva = true;
    Linha l = Nova(Evento::Entrada);
    l.prova = a.Feitas() + 1;
    l.materia = materias.CodigoDe(prova->materia);
    l.dificuldade = Dificuldade::Chave(prova->nivel);
    Mandar({l});
}

void Diario::TirouNota(const Semestre::Prova& feita, const int numero, const float nota, const bool entrou,
                       const int horas, const Materias::Lista& materias) {
    mNaProva = false;
    Linha l = Nova(Evento::Nota);
    l.prova = numero;
    l.materia = materias.CodigoDe(feita.materia);
    if (const Materias::Materia* m = materias.Por(feita.materia)) l.nome = m->nomeCompleto.empty() ? m->nome : m->nomeCompleto;
    l.dificuldade = Dificuldade::Chave(feita.nivel);
    l.resultado = !entrou ? kSubstitutiva : nota >= Progresso::kNotaDeAprovacao ? kAprovado : kReprovado;
    l.nota = nota;
    l.horas = horas;
    Mandar({l});
}

void Diario::Mostrou(const std::size_t quem, const std::vector<Aprendizados::Id>& cartas) {
    if (quem >= mMostradas.size()) mMostradas.resize(quem + 1);
    std::vector<std::string>& dele = mMostradas[quem];
    for (const Aprendizados::Id id : cartas) {
        const std::string& chave = Aprendizados::Da(id).chave;
        if (std::find(dele.begin(), dele.end(), chave) == dele.end()) dele.push_back(chave);
    }
}

std::vector<std::string> Diario::TirarMostradas(const std::size_t quem) {
    return quem < mMostradas.size() ? std::exchange(mMostradas[quem], {}) : std::vector<std::string>{};
}

void Diario::Trocou(const Semestre::Andamento& a, const std::size_t quem, const std::vector<Aprendizados::Id>& naMesa,
                    const Aprendizados::Id nova) {
    Mostrou(quem, naMesa);
    Mostrou(quem, {nova});
    const Aprendizados::Descricao& d = Aprendizados::Da(nova);
    Linha l = Nova(Evento::Troca);
    l.prova = a.Feitas();
    l.aluno = static_cast<int>(quem) + 1;
    l.materia = d.materia;
    l.chave = d.chave;
    l.nome = d.nome;
    Mandar({l});
}

void Diario::VaiAprender(const Semestre::Andamento& a, const std::size_t quem,
                         const std::vector<Aprendizados::Id>& naMesa, const Aprendizados::Id id) {
    if (!a.EscolhaPendente(quem)) return;
    Mostrou(quem, naMesa);
    const Aprendizados::Caderno& caderno = a.Caderno(quem);
    const Aprendizados::Descricao& carta = Aprendizados::Da(id);
    std::vector<Linha> linhas;
    const auto por = [&](const Evento e, const std::string& materia, const std::string& chave, const std::string& nome) {
        Linha l = Nova(e);
        l.prova = a.Feitas();
        l.aluno = static_cast<int>(quem) + 1;
        l.materia = materia;
        l.chave = chave;
        l.nome = nome;
        linhas.push_back(std::move(l));
    };
    por(Evento::Carta, carta.materia, carta.chave, carta.nome);
    linhas.back().oferecidas = TirarMostradas(quem);
    if (const auto combo = Aprendizados::Combos::Fecha(caderno, id)) {
        por(Evento::Combo, "", Aprendizados::Da(*combo).chave, Aprendizados::Da(*combo).nome);
    }
    const auto conexoes = [&](const Evento e, const std::vector<Aprendizados::Conexao>& quais) {
        for (const Aprendizados::Conexao c : quais) {
            const auto& d = Aprendizados::Conexoes::Da(c);
            // A conexao nao tem chave: as duas pecas dizem qual e, mesmo que o nome mude.
            por(e, "", Aprendizados::Da(d.a).chave + "+" + Aprendizados::Da(d.b).chave, d.nome);
        }
    };
    conexoes(Evento::Conexao, Aprendizados::Conexoes::Fecha(caderno, id));
    if (const Aprendizados::Caderno* parceiro = a.DoParceiro(quem)) {
        conexoes(Evento::ConexaoDaDupla, Aprendizados::Conexoes::FechaComOParceiro(caderno, *parceiro, id));
    }
    Mandar(linhas);
}

void Diario::VaiRecusar(const Semestre::Andamento& a, const std::size_t quem,
                        const std::vector<Aprendizados::Id>& naMesa) {
    if (!a.EscolhaPendente(quem)) return;
    Mostrou(quem, naMesa);
    Linha l = Nova(Evento::Recusa);
    l.prova = a.Feitas();
    l.aluno = static_cast<int>(quem) + 1;
    l.oferecidas = TirarMostradas(quem);
    Mandar({l});
}

void Diario::Acabou(const Semestre::Andamento& a) {
    Linha l = Nova(Evento::Fim);
    // A da vez, para quem trancou; a ultima feita, para quem reprovou nela ou fez todas.
    l.prova = a.Trancado() ? a.Feitas() + 1 : a.Feitas();
    l.resultado = a.Concluido() ? kConcluido : !a.Trancado() ? kReprovado : mNaProva ? kTrancadoNaProva : kTrancadoEntreProvas;
    if (a.Feitas() > 0) l.nota = a.CR();
    mNaProva = false;
    Mandar({l});
}

void Diario::ComprouMelhoria(const std::size_t quem, const bool dupla, const HorasDoSemestre::Melhoria m,
                             const int nivel, const int horas) {
    Linha l = Nova(Evento::Melhoria);
    l.modo = Modo(dupla);
    l.aluno = static_cast<int>(quem) + 1;
    l.chave = HorasDoSemestre::Chave(m);
    l.nome = HorasDoSemestre::Nome(m);
    l.nivel = nivel;
    l.horas = horas;
    Mandar({l});
}

void Diario::ComprouCosmetico(const std::size_t quem, const bool dupla, const Cosmeticos::Item& item, const int horas) {
    Linha l = Nova(Evento::Cosmetico);
    l.modo = Modo(dupla);
    l.aluno = static_cast<int>(quem) + 1;
    l.chave = item.chave;
    l.nome = item.nome;
    l.horas = horas;
    Mandar({l});
}

}
