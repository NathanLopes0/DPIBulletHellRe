//
// O resumo dos dados do Modo Semestre (DadosDoSemestre::Resumo): uma pagina em HTML, sem script nem nada de fora.
//

#include "DadosDoSemestre.h"

#include <algorithm>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "../Curso/Aprendizados/Combos.h"

namespace DadosDoSemestre {

namespace {

    std::string Escapar(const std::string& texto) {
        std::string s;
        for (const char c : texto) {
            switch (c) {
                case '&': s += "&amp;"; break;
                case '<': s += "&lt;"; break;
                case '>': s += "&gt;"; break;
                case '"': s += "&quot;"; break;
                default: s += c;
            }
        }
        return s;
    }

    /// "72,5": a pagina e para gente, e nao para planilha.
    std::string Nota(const float valor) {
        std::ostringstream saida;
        saida.imbue(std::locale::classic());
        saida.setf(std::ios::fixed);
        saida.precision(1);
        saida << valor;
        std::string s = saida.str();
        std::replace(s.begin(), s.end(), '.', ',');
        return s;
    }

    std::string Porcento(const int parte, const int todo) {
        return todo > 0 ? Nota(100.0f * static_cast<float>(parte) / static_cast<float>(todo)) + "%" : "-";
    }

    /// As notas de alguma coisa: quantas, a media, a menor e a maior.
    struct Notas {
        int quantas = 0;
        float soma = 0.0f, menor = 0.0f, maior = 0.0f;
        void Por(const float n) {
            menor = quantas > 0 ? std::min(menor, n) : n;
            maior = quantas > 0 ? std::max(maior, n) : n;
            soma += n;
            ++quantas;
        }
        [[nodiscard]] std::string Media() const { return quantas > 0 ? Nota(soma / static_cast<float>(quantas)) : "-"; }
        [[nodiscard]] std::string Menor() const { return quantas > 0 ? Nota(menor) : "-"; }
        [[nodiscard]] std::string Maior() const { return quantas > 0 ? Nota(maior) : "-"; }
    };

    using Fileira = std::vector<std::string>;

    /// Uma tabela; as 'textos' primeiras colunas sao texto, e as outras, numeros a direita.
    std::string Tabela(const Fileira& titulos, const std::vector<Fileira>& fileiras, const std::size_t textos = 1) {
        if (fileiras.empty()) return "<p class=\"nada\">Nada ainda.</p>\n";
        std::string s = "<table><tr>";
        const auto celula = [&](const char* tag, const std::size_t i, const std::string& texto) {
            s += std::string("<") + tag + (i >= textos ? " class=\"n\">" : ">") + Escapar(texto) + "</" + tag + ">";
        };
        for (std::size_t i = 0; i < titulos.size(); ++i) celula("th", i, titulos[i]);
        s += "</tr>\n";
        for (const Fileira& f : fileiras) {
            s += "<tr>";
            for (std::size_t i = 0; i < f.size(); ++i) celula("td", i, f[i]);
            s += "</tr>\n";
        }
        return s + "</table>\n";
    }

    std::string Secao(const std::string& titulo, const std::string& explica = "") {
        return "<h2>" + Escapar(titulo) + "</h2>\n" + (explica.empty() ? "" : "<p>" + Escapar(explica) + "</p>\n");
    }

    std::string N(const int valor) { return std::to_string(valor); }

    /// Como um semestre andou, juntando as linhas dele.
    struct Andado {
        bool dupla = false;
        bool naProva = false;
        int daVez = 1;             ///< a prova em que ele esta, ou parou
        std::string fim;           ///< vazio: nao acabou
        std::optional<float> cr;
    };

    /// O que se conta por nome: quantas vezes, e com quantas horas.
    struct Conta {
        std::string nome;
        int vezes = 0;
        int horas = 0;
    };

    /// Da que mais aconteceu para a que menos.
    std::vector<Conta> EmOrdem(const std::map<std::string, Conta>& contas) {
        std::vector<Conta> v;
        for (const auto& [chave, c] : contas) v.push_back(c);
        std::stable_sort(v.begin(), v.end(), [](const Conta& a, const Conta& b) {
            return std::tie(b.vezes, b.horas) < std::tie(a.vezes, a.horas);
        });
        return v;
    }

    std::string OsSemestres(const std::map<std::string, Andado>& semestres) {
        struct Grupo { int comecados = 0, concluidos = 0, reprovados = 0, trancados = 0, abertos = 0; Notas finais; };
        Grupo grupos[3];   // todos, sozinho, em dupla
        constexpr int kFaixas = 4;
        int porFaixa[kFaixas] = {};
        for (const auto& [codigo, s] : semestres) {
            for (Grupo* g : {&grupos[0], &grupos[s.dupla ? 2 : 1]}) {
                ++g->comecados;
                if (s.fim == kConcluido) {
                    ++g->concluidos;
                    if (s.cr) g->finais.Por(*s.cr);
                } else if (s.fim.empty()) ++g->abertos;
                else if (s.fim == kReprovado) ++g->reprovados;
                else ++g->trancados;
            }
            if (s.fim == kConcluido && s.cr) ++porFaixa[std::clamp(static_cast<int>((*s.cr - 60.0f) / 10.0f), 0, kFaixas - 1)];
        }
        std::vector<Fileira> f;
        const char* const nomes[] = {"Todos", "Sozinho", "Em dupla"};
        for (int i = 0; i < 3; ++i) {
            const Grupo& g = grupos[i];
            f.push_back({nomes[i], N(g.comecados), N(g.concluidos), Porcento(g.concluidos, g.comecados), N(g.reprovados),
                         N(g.trancados), N(g.abertos), g.finais.Media(), g.finais.Menor(), g.finais.Maior()});
        }
        std::string s = Secao("Quantas vezes passaram", "Passar é ser aprovado em todas as provas do semestre. A nota final é o CR, "
                                                         "a média das provas. A dupla conta como um semestre só, e o semestre "
                                                         "trancado antes da primeira prova também conta como começado.");
        s += Tabela({"", "Começados", "Passaram", "% que passou", "Reprovaram", "Trancaram", "Sem fim", "Nota final média",
                     "Menor", "Maior"}, f);
        s += Secao("Com qual nota final passaram");
        s += Tabela({"Nota final", "Semestres"}, {{"60 a 69,9", N(porFaixa[0])}, {"70 a 79,9", N(porFaixa[1])},
                                                  {"80 a 89,9", N(porFaixa[2])}, {"90 a 100", N(porFaixa[3])}});
        return s;
    }

    std::string OndePararam(const std::map<std::string, Andado>& semestres) {
        struct Parada { int reprovou = 0, trancouNela = 0, trancouAntes = 0, fechou = 0, naoVoltou = 0; };
        std::map<int, Parada> paradas;
        for (const auto& [codigo, s] : semestres) {
            if (s.fim == kConcluido) continue;
            Parada& p = paradas[s.daVez];
            if (s.fim == kReprovado) ++p.reprovou;
            else if (s.fim == kTrancadoNaProva) ++p.trancouNela;
            else if (!s.fim.empty()) ++p.trancouAntes;
            else if (s.naProva) ++p.fechou;
            else ++p.naoVoltou;
        }
        std::vector<Fileira> f;
        for (const auto& [prova, p] : paradas) {
            f.push_back({"Prova " + N(prova), N(p.reprovou), N(p.trancouNela), N(p.trancouAntes), N(p.fechou), N(p.naoVoltou),
                         N(p.reprovou + p.trancouNela + p.trancouAntes + p.fechou + p.naoVoltou)});
        }
        return Secao("Onde pararam", "Quem não passou, pela prova em que parou. \"O jogo fechou\" inclui quem está nessa prova "
                                     "agora. Quem parou antes da prova sem trancar ainda pode voltar, se o "
                                     "semestre ficou guardado.") +
               Tabela({"", "Reprovou nela", "Trancou durante ela", "Trancou antes dela", "O jogo fechou nela",
                       "Parou antes dela", "Total"}, f);
    }

    std::string AsMaterias(const std::vector<Linha>& linhas) {
        struct DaMateria { std::string nome; int vezes = 0, aprovadas = 0, substitutivas = 0; Notas notas; };
        std::map<std::pair<std::string, std::string>, DaMateria> materias;
        for (const Linha& l : linhas) {
            if (l.evento != Evento::Nota || !l.nota) continue;
            DaMateria& m = materias[{l.materia, l.dificuldade}];
            m.nome = l.nome;
            ++m.vezes;
            if (l.resultado == kAprovado) ++m.aprovadas;
            if (l.resultado == kSubstitutiva) ++m.substitutivas;
            m.notas.Por(*l.nota);
        }
        std::vector<Fileira> f;
        for (const auto& [qual, m] : materias) {
            f.push_back({qual.first, m.nome, qual.second == "normal" ? "Normal" : "Difícil", N(m.vezes), N(m.aprovadas),
                         Porcento(m.aprovadas, m.vezes), m.notas.Media(), m.notas.Menor(), m.notas.Maior(), N(m.substitutivas)});
        }
        return Secao("Notas por matéria", "Toda prova que acabou entra, inclusive a reprovada. A Prova Substitutiva é outra prova: "
                                          "a nota que ela refez também conta aqui.") +
               Tabela({"Matéria", "", "Nível", "Provas", "Aprovadas", "% aprovadas", "Nota média", "Menor", "Maior",
                       "Refeitas na Substitutiva"}, f, 3);
    }

    std::string OsPoderes(const std::vector<Linha>& linhas) {
        std::map<std::string, std::pair<int, int>> poderes;   // oferecidas e escolhidas
        std::map<std::string, std::string> nomes;             // o do arquivo, se o catalogo ja nao o tem
        int recusas = 0, trocas = 0;
        for (const Linha& l : linhas) {
            if (l.evento == Evento::Troca) ++trocas;
            if (l.evento == Evento::Recusa) ++recusas;
            if (l.evento != Evento::Carta && l.evento != Evento::Recusa) continue;
            for (const std::string& o : l.oferecidas) ++poderes[o].first;
            if (l.evento != Evento::Carta) continue;
            ++poderes[l.chave].second;
            nomes[l.chave] = l.nome;
        }
        std::vector<std::pair<std::string, std::pair<int, int>>> v(poderes.begin(), poderes.end());
        std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) {
            // Empatado nas escolhas, o que foi oferecido menos vezes e o preferido.
            return a.second.second != b.second.second ? a.second.second > b.second.second : a.second.first < b.second.first;
        });
        std::vector<Fileira> f;
        for (const auto& [chave, c] : v) {
            const auto id = Aprendizados::DaChave(chave);
            const auto nome = nomes.find(chave);
            f.push_back({id ? Aprendizados::Da(*id).nome : nome != nomes.end() ? nome->second : chave,
                         id ? Aprendizados::NomeDoTipo(Aprendizados::Da(*id).tipo) : "",
                         id ? Aprendizados::Da(*id).materia : "", N(c.second), N(c.first), Porcento(c.second, c.first)});
        }
        return Secao("Poderes mais escolhidos", "\"Quando apareceu\" é a comparação justa: das vezes em que a carta esteve na mesa, "
                                                "em quantas ela foi a escolhida.") +
               Tabela({"Poder", "Classe", "Matéria", "Escolhido", "Apareceu", "Quando apareceu"}, f, 3) +
               "<p>Cartas trocadas: " + N(trocas) + ". Vezes em que recusaram todas: " + N(recusas) + ".</p>\n";
    }

    std::string PorVezes(const std::vector<Linha>& linhas, const std::set<Evento>& quais, std::map<std::string, Conta> contas,
                         const std::string& titulo) {
        for (const Linha& l : linhas) {
            if (quais.count(l.evento) == 0) continue;
            Conta& c = contas[l.chave];
            c.nome = l.nome;
            ++c.vezes;
        }
        std::vector<Fileira> f;
        for (const Conta& c : EmOrdem(contas)) f.push_back({c.nome, N(c.vezes)});
        return Tabela({titulo, "Vezes"}, f);
    }

    std::string OsCombos(const std::vector<Linha>& linhas) {
        // Os seis combos aparecem sempre: o que ninguem fechou tambem e resposta.
        std::map<std::string, Conta> combos;
        for (const Aprendizados::Tipo t : Aprendizados::kTipos) {
            const Aprendizados::Descricao& d = Aprendizados::Da(Aprendizados::Combos::Do(t));
            combos[d.chave].nome = d.nome;
        }
        return Secao("Combos mais completados", "Três poderes da mesma classe.") +
               PorVezes(linhas, {Evento::Combo}, combos, "Combo") +
               Secao("Conexões mais ativadas", "Dois poderes que combinam, do mesmo aluno ou um de cada aluno da dupla.") +
               PorVezes(linhas, {Evento::Conexao, Evento::ConexaoDaDupla}, {}, "Conexão");
    }

    std::string AsHoras(const std::vector<Linha>& linhas) {
        std::map<std::string, Conta> contas;
        int melhorias = 0, cosmeticos = 0;
        for (const Linha& l : linhas) {
            if (l.evento != Evento::Melhoria && l.evento != Evento::Cosmetico) continue;
            const bool melhoria = l.evento == Evento::Melhoria;
            const int horas = l.horas.value_or(0);
            // Cada nivel da melhoria e uma compra, com o preco dele.
            Conta& c = contas[std::string(Chave(l.evento)) + l.chave + N(l.nivel)];
            c.nome = l.nome + (melhoria ? ", nível " + N(l.nivel) : "");
            ++c.vezes;
            c.horas += horas;
            (melhoria ? melhorias : cosmeticos) += horas;
        }
        std::vector<Fileira> f;
        for (const Conta& c : EmOrdem(contas)) f.push_back({c.nome, N(c.vezes), N(c.horas)});
        const int total = melhorias + cosmeticos;
        return Secao("No que gastaram as Horas Complementares") +
               "<p>Horas gastas: " + N(total) + ". Em melhorias: " + N(melhorias) + " (" + Porcento(melhorias, total) +
               "). Em cosméticos: " + N(cosmeticos) + " (" + Porcento(cosmeticos, total) + ").</p>\n" +
               Tabela({"Compra", "Vezes", "Horas"}, f);
    }
}

std::string Resumo(const std::vector<Linha>& linhas) {
    std::map<std::string, Andado> semestres;
    std::string primeiro, ultimo;
    for (const Linha& l : linhas) {
        if (!l.dia.empty()) {
            if (primeiro.empty() || l.dia < primeiro) primeiro = l.dia;
            ultimo = std::max(ultimo, l.dia);
        }
        if (l.semestre.empty()) continue;
        Andado& s = semestres[l.semestre];
        s.dupla = l.modo == "dupla";
        switch (l.evento) {
            case Evento::Comeco:
                s.daVez = std::max(1, l.prova);
                break;
            case Evento::Entrada:
                s.daVez = l.prova;
                s.naProva = true;
                break;
            case Evento::Nota:
                s.daVez = l.resultado == kAprovado ? l.prova + 1 : l.prova;
                s.naProva = false;
                break;
            case Evento::Fim:
                s.fim = l.resultado;
                s.daVez = l.prova;
                s.cr = l.nota;
                break;
            default: break;
        }
    }

    std::string s = "<!DOCTYPE html>\n<html lang=\"pt-BR\"><head><meta charset=\"utf-8\">"
                    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
                    "<title>Dados do Modo Semestre</title>\n<style>"
                    "body{font:16px/1.5 system-ui,sans-serif;max-width:62rem;margin:2rem auto;padding:0 1rem;color:#222;background:#fff}"
                    "h1{margin-bottom:0}h2{margin:2.2rem 0 .3rem}p{margin:.3rem 0 .6rem}.nada{color:#666}"
                    "table{border-collapse:collapse}th,td{padding:.3rem .7rem;border-bottom:1px solid #ddd;text-align:left}"
                    "th{border-bottom:2px solid #888;vertical-align:bottom}.n{text-align:right;font-variant-numeric:tabular-nums}"
                    "tr:hover td{background:#f4f4f4}</style></head><body>\n"
                    "<h1>Dados do Modo Semestre</h1>\n";
    s += primeiro.empty() ? "<p>Nada anotado ainda.</p>\n"
                          : "<p>De " + Escapar(primeiro) + " a " + Escapar(ultimo) + ". Refeito a cada prova, a cada compra e no "
                            "fim de cada semestre, a partir de semestre_dados.csv.</p>\n";
    s += OsSemestres(semestres) + OndePararam(semestres) + AsMaterias(linhas) + OsPoderes(linhas) + OsCombos(linhas) + AsHoras(linhas);
    return s + "</body></html>\n";
}

}
