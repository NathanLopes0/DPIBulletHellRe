//
// O Modo Semestre: as regras.
//

#include "Semestre.h"

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "Aprendizados/Cartas.h"
#include "Aprendizados/Combos.h"
#include "Aprendizados/Conexoes.h"
#include "Aprendizados/Estrelas.h"
#include "../Motor/JsonDeDados.h"
#include "../Regras/Ajuste.h"
#include "../Regras/Nota.h"
#include "../Regras/Variacao.h"

namespace Semestre {

namespace {

    /// Por que esta materia nao entra no semestre; vazio se entra.
    std::string PorQueFicaDeFora(const Materias::Materia& m) {
        if (m.tutorial) return "e a fase tutorial";
        if (m.orientacao) return "pede orientador";
        if (m.chefe.empty()) return "nao tem batalha";
        return "";
    }

    /// As materias que cada etapa pode ter: as do grupo dela, na ordem do grupo.
    std::vector<std::vector<int>> Candidatos(const Regras& r) {
        std::vector<std::vector<int>> candidatos;
        for (const Etapa& e : r.etapas) {
            const Grupo* g = r.GrupoDe(e.grupo);
            candidatos.push_back(g ? g->materias : std::vector<int>{});
        }
        return candidatos;
    }

    /// Uma materia para cada etapa, sem repetir: o emparelhamento de Kuhn. Os candidatos de cada
    /// etapa sao tentados na ordem dada, e uma etapa anterior troca de materia quando e o unico
    /// jeito de a de agora ter uma. Devolve a materia de cada etapa, ou vazio se nao ha como.
    std::vector<int> Emparelhar(const std::vector<std::vector<int>>& candidatos) {
        std::map<int, int> etapaDa;   // materia -> etapa
        std::function<bool(int, std::set<int>&)> tentar = [&](const int etapa, std::set<int>& vistas) {
            for (const int m : candidatos[static_cast<size_t>(etapa)]) {
                if (!vistas.insert(m).second) continue;
                const auto it = etapaDa.find(m);
                if (it == etapaDa.end() || tentar(it->second, vistas)) {
                    etapaDa[m] = etapa;
                    return true;
                }
            }
            return false;
        };
        for (int e = 0; e < static_cast<int>(candidatos.size()); ++e) {
            std::set<int> vistas;
            if (!tentar(e, vistas)) return {};
        }
        std::vector<int> materias(candidatos.size(), -1);
        for (const auto& [m, e] : etapaDa) materias[static_cast<size_t>(e)] = m;
        return materias;
    }

    /// Nas etapas seguidas do mesmo grupo, as materias sorteadas passam para a ordem do grupo: da
    /// mais facil para a mais dificil.
    void OrdenarNoGrupo(std::vector<int>& materias, const Regras& r) {
        size_t i = 0;
        while (i < r.etapas.size()) {
            size_t j = i + 1;
            while (j < r.etapas.size() && r.etapas[j].grupo == r.etapas[i].grupo) ++j;
            if (const Grupo* g = r.GrupoDe(r.etapas[i].grupo); g && j - i > 1) {
                const auto posicao = [g](const int m) {
                    return std::find(g->materias.begin(), g->materias.end(), m) - g->materias.begin();
                };
                std::sort(materias.begin() + static_cast<std::ptrdiff_t>(i),
                          materias.begin() + static_cast<std::ptrdiff_t>(j),
                          [&](const int a, const int b) { return posicao(a) < posicao(b); });
            }
            i = j;
        }
    }

    void LerGrupos(const nlohmann::json& grupos, const Materias::Lista& materias, Regras& r) {
        for (const auto& [nome, lista] : grupos.items()) {
            Grupo g;
            g.nome = nome;
            const std::string oGrupo = "o grupo \"" + nome + "\"";
            if (!lista.is_array() || lista.empty()) {
                r.problemas.push_back(oGrupo + " deveria ser uma lista de codigos, com pelo menos um");
                r.grupos.push_back(std::move(g));
                continue;
            }
            for (const auto& item : lista) {
                if (!item.is_string()) {
                    r.problemas.push_back(oGrupo + " tem um item que nao e um codigo");
                    continue;
                }
                const std::string codigo = item.get<std::string>();
                const int indice = materias.IndiceDe(codigo);
                if (indice < 0) {
                    r.problemas.push_back(oGrupo + " cita \"" + codigo + "\", que nao existe em materias.json");
                    continue;
                }
                if (const std::string porque = PorQueFicaDeFora(*materias.Por(indice)); !porque.empty()) {
                    r.problemas.push_back(oGrupo + " cita \"" + codigo + "\", que " + porque +
                                          ": ela nao entra no semestre");
                    continue;
                }
                if (std::find(g.materias.begin(), g.materias.end(), indice) != g.materias.end()) {
                    r.problemas.push_back(oGrupo + " cita \"" + codigo + "\" duas vezes");
                    continue;
                }
                g.materias.push_back(indice);
            }
            r.grupos.push_back(std::move(g));
        }
    }

    /// O inteiro de 0 a 'maximo' do campo 'nome' de uma etapa; ausente, zero. Fora disso, um problema.
    int LerQuantos(const nlohmann::json& j, const char* nome, const int maximo, const std::string& aEtapa,
                   std::vector<std::string>& problemas) {
        if (!j.contains(nome)) return 0;
        const auto& v = j[nome];
        if (v.is_number_integer() && v.get<int>() >= 0 && v.get<int>() <= maximo) return v.get<int>();
        problemas.push_back(aEtapa + ": o \"" + nome + "\" e um inteiro de 0 a " + std::to_string(maximo));
        return 0;
    }

    /// O que toda etapa tem, a da prova final tambem: tudo menos o grupo.
    void LerEtapa(const nlohmann::json& j, const std::string& aEtapa, Etapa& e, std::vector<std::string>& problemas) {
        if (j.contains("nivel")) {
            const std::string nivel = j["nivel"].is_string() ? j["nivel"].get<std::string>() : "";
            if (nivel == "normal") e.nivel = Dificuldade::Nivel::Normal;
            else if (nivel == "dificil") e.nivel = Dificuldade::Nivel::Dificil;
            else problemas.push_back(aEtapa + ": o \"nivel\" e \"normal\" ou \"dificil\"");
        }
        e.agravante = LerQuantos(j, "agravante", kMaiorAgravante, aEtapa, problemas);
        e.fasesExtras = LerQuantos(j, "fasesExtras", kMaximoDeFasesExtras, aEtapa, problemas);
        e.aperto = LerQuantos(j, "aperto", Ajuste::kMaiorAperto, aEtapa, problemas);
        e.apertoDaDupla = LerQuantos(j, "apertoDaDupla", Ajuste::kMaiorApertoDaDupla, aEtapa, problemas);
        if (j.contains("musica")) {
            if (j["musica"].is_string()) e.musica.arquivo = j["musica"].get<std::string>();
            if (e.musica.arquivo.empty()) problemas.push_back(aEtapa + ": a \"musica\" e o nome de um arquivo de Assets/Sounds");
        }
        if (j.contains("musicaPorFase")) {
            if (j["musicaPorFase"].is_boolean()) e.musica.porFase = j["musicaPorFase"].get<bool>();
            else problemas.push_back(aEtapa + ": a \"musicaPorFase\" e true ou false");
            if (e.musica.porFase && e.musica.arquivo.empty()) problemas.push_back(aEtapa + ": a \"musicaPorFase\" pede uma \"musica\"");
        }
    }

    void LerEtapas(const nlohmann::json& etapas, Regras& r) {
        int numero = 0;
        for (const auto& j : etapas) {
            const std::string aEtapa = "a etapa " + std::to_string(++numero);
            if (!j.is_object()) {
                r.problemas.push_back(aEtapa + " deveria ser um objeto");
                continue;
            }
            Etapa e;
            if (j.contains("grupo") && j["grupo"].is_string()) e.grupo = j["grupo"].get<std::string>();
            if (!r.GrupoDe(e.grupo)) {
                r.problemas.push_back(aEtapa + " cita o grupo \"" + e.grupo + "\", que nao existe em \"grupos\"");
            }
            LerEtapa(j, aEtapa, e, r.problemas);
            r.etapas.push_back(std::move(e));
        }
    }

    /// O inteiro de 'minimo' a 'maximo' do campo 'nome'; ausente ou fora disso, um problema.
    int LerInteiro(const nlohmann::json& j, const char* nome, const int minimo, const int maximo, const std::string& onde,
                   std::vector<std::string>& problemas) {
        if (j.is_object() && j.contains(nome) && j[nome].is_number_integer() && j[nome].get<int>() >= minimo &&
            j[nome].get<int>() <= maximo) {
            return j[nome].get<int>();
        }
        problemas.push_back(onde + ": o \"" + nome + "\" e um inteiro de " + std::to_string(minimo) + " a " +
                            std::to_string(maximo));
        return minimo;
    }
    /// O maior numero de horas de um campo: um zero a mais no arquivo nao vira um semestre que compra tudo.
    constexpr int kMaximoDeHoras = 999;

    /// "porNota": as faixas da nota da prova aprovada, em ordem. Opcional: sem ela, toda aprovada rende igual.
    void LerFaixas(const nlohmann::json& faixas, HorasDoSemestre::Tabela& t, std::vector<std::string>& problemas) {
        if (!faixas.is_array()) {
            problemas.push_back("o \"porNota\" das \"horas\" deveria ser uma lista de faixas");
            return;
        }
        for (const auto& j : faixas) {
            const std::string onde = "o \"porNota\", faixa " + std::to_string(t.porNota.size() + 1);
            HorasDoSemestre::Faixa f;
            f.de = static_cast<float>(LerInteiro(j, "de", static_cast<int>(Nota::kNotaAprovacao),
                                                 static_cast<int>(Nota::kNotaMaxima), onde, problemas));
            f.horas = LerInteiro(j, "horas", -kMaximoDeHoras, kMaximoDeHoras, onde, problemas);
            // Nota maior nunca rende menos.
            if (!t.porNota.empty() && (f.de <= t.porNota.back().de || f.horas < t.porNota.back().horas)) {
                problemas.push_back(onde + ": as faixas vao da menor nota para a maior, e nenhuma rende menos que a de antes");
            }
            t.porNota.push_back(f);
        }
    }

    /// "horas": quanto rende cada uma das 'provas' do semestre.
    void LerHoras(const nlohmann::json& horas, const size_t provas, HorasDoSemestre::Tabela& t,
                  std::vector<std::string>& problemas) {
        const auto serve = [](const nlohmann::json& h) {
            return h.is_number_integer() && h.get<int>() >= 1 && h.get<int>() <= kMaximoDeHoras;
        };
        if (!horas.is_object() || !horas.contains("porProva") || !horas["porProva"].is_array() || horas["porProva"].empty() ||
            horas["porProva"].size() != provas || !std::all_of(horas["porProva"].begin(), horas["porProva"].end(), serve)) {
            problemas.push_back("as \"horas\" deveriam ter uma lista \"porProva\", com as horas de cada uma das " +
                                std::to_string(provas) + " provas");
            return;
        }
        t.porProva = horas["porProva"].get<std::vector<int>>();
        // Reprovar rende menos que passar em qualquer uma.
        const int menor = *std::min_element(t.porProva.begin(), t.porProva.end());
        t.reprovada = LerInteiro(horas, "reprovada", 0, menor - 1, "as \"horas\"", problemas);
        if (horas.contains("porNota")) LerFaixas(horas["porNota"], t, problemas);
    }

    /// "final": a prova depois do semestre concluido, e quanto ela rende.
    void LerAFinal(const nlohmann::json& j, const Materias::Lista& materias, Regras& r) {
        const std::string aFinal = "a \"final\"";
        if (!j.is_object()) {
            r.problemas.push_back(aFinal + " deveria ser um objeto");
            return;
        }
        const std::string codigo = j.contains("materia") && j["materia"].is_string() ? j["materia"].get<std::string>() : "";
        const int indice = materias.IndiceDe(codigo);
        if (indice < 0) {
            r.problemas.push_back(aFinal + " cita \"" + codigo + "\", que nao existe em materias.json");
        } else if (const std::string porque = PorQueFicaDeFora(*materias.Por(indice)); !porque.empty()) {
            r.problemas.push_back(aFinal + " cita \"" + codigo + "\", que " + porque + ": ela nao se joga assim");
        } else {
            r.aFinal.materia = indice;
        }
        LerEtapa(j, aFinal, r.aFinal.etapa, r.problemas);
        const bool temHoras = j.contains("horas") && j["horas"].is_object();
        const nlohmann::json horas = temHoras ? j["horas"] : nlohmann::json::object();
        r.horas.daFinal = LerInteiro(horas, "aprovada", 1, kMaximoDeHoras, aFinal + ", nas \"horas\"", r.problemas);
    }

    /// "melhorias": o preco e o efeito de cada nivel. O efeito de cada uma tem o nome dela, e um limite.
    void LerMelhorias(const nlohmann::json& melhorias, const int provas, HorasDoSemestre::Tabela& t,
                      std::vector<std::string>& problemas) {
        using HorasDoSemestre::Melhoria;
        const auto campo = [provas](const Melhoria m) -> std::pair<const char*, int> {
            switch (m) {
                case Melhoria::Monitoria:    return {"trocas", 9};
                case Melhoria::Substitutiva: return {"ateAProva", provas};
                case Melhoria::Bolsa:        return {"porCento", 100};
                case Melhoria::Atestado:     return {"acertos", 9};
                case Melhoria::Veterano:     return {"poderes", 3};
            }
            return {"", 0};
        };
        for (const Melhoria m : HorasDoSemestre::kTodas) {
            const std::string chave = HorasDoSemestre::Chave(m);
            const std::string aMelhoria = "a melhoria \"" + chave + "\"";
            if (!melhorias.is_object() || !melhorias.contains(chave) || !melhorias[chave].is_array() ||
                static_cast<int>(melhorias[chave].size()) != HorasDoSemestre::kNiveis) {
                problemas.push_back(aMelhoria + " deveria ser uma lista de " + std::to_string(HorasDoSemestre::kNiveis) + " niveis");
                continue;
            }
            for (int k = 0; k < HorasDoSemestre::kNiveis; ++k) {
                const auto& j = melhorias[chave][static_cast<size_t>(k)];
                const std::string onde = aMelhoria + ", nivel " + std::to_string(k + 1);
                HorasDoSemestre::Nivel n;
                n.preco = LerInteiro(j, "preco", 1, kMaximoDeHoras, onde, problemas);
                n.valor = LerInteiro(j, campo(m).first, 1, campo(m).second, onde, problemas);
                if (m == Melhoria::Veterano) n.cartas = LerInteiro(j, "cartas", 1, Aprendizados::kCartas, onde, problemas);
                // Um nivel comprado nunca da menos que o de antes.
                const HorasDoSemestre::Nivel antes = t.De(m, k);
                if (n.valor < antes.valor || n.cartas < antes.cartas) problemas.push_back(onde + " da menos que o de antes");
                t.niveis[static_cast<size_t>(m)][static_cast<size_t>(k)] = n;
            }
        }
        for (const auto& [chave, niveis] : melhorias.items()) {
            if (!HorasDoSemestre::PelaChave(chave)) problemas.push_back("nao ha melhoria \"" + chave + "\"");
        }
    }
}

bool Liberado(const Materias::Lista& materias, const Progresso& progresso) {
    for (int i = 0; i < materias.Quantas(); ++i) {
        const Materias::Materia* m = materias.Por(i);
        if (m && m->orientacao && progresso.Aprovado(i)) return true;
    }
    return false;
}

bool Liberado(const Materias::Lista& materias, const std::vector<const Progresso*>& daDupla) {
    return std::any_of(daDupla.begin(), daDupla.end(),
                       [&](const Progresso* p) { return p && Liberado(materias, *p); });
}

bool FaltaRevelar(const Materias::Lista& materias, const Progresso& progresso) {
    return Liberado(materias, progresso) && progresso.Atividades().count(kChaveDaRevelacao) == 0;
}

Cursor Mover(Cursor c, const int lado, const int altura, const bool comHoras) {
    using Em = Cursor::Em;
    if (altura != 0) {
        const int ultimo = static_cast<int>(comHoras ? Em::Horas : Em::Semestre);
        c.onde = static_cast<Em>(std::clamp(static_cast<int>(c.onde) + (altura > 0 ? 1 : -1), 0, ultimo));
    } else if (c.onde == Em::Niveis) {
        c.nivel = Dificuldade::Mover(c.nivel, lado);
    }
    return c;
}

const Grupo* Regras::GrupoDe(const std::string& nome) const {
    for (const Grupo& g : grupos) {
        if (g.nome == nome) return &g;
    }
    return nullptr;
}

const Etapa* Regras::EtapaDe(const int prova) const {
    if (aFinal.Existe() && prova == static_cast<int>(etapas.size())) return &aFinal.etapa;
    return prova >= 0 && prova < static_cast<int>(etapas.size()) ? &etapas[static_cast<size_t>(prova)] : nullptr;
}

Regras LerRegras(const std::string& texto, const Materias::Lista& materias) {
    Regras r;
    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(texto);
    } catch (const std::exception& e) {
        r.problemas.push_back(std::string("o arquivo nao e JSON valido: ") + e.what());
        return r;
    }
    if (!raiz.is_object() || !raiz.contains("grupos") || !raiz["grupos"].is_object()) {
        r.problemas.emplace_back("o arquivo deveria ter um objeto \"grupos\"");
        return r;
    }
    if (!raiz.contains("etapas") || !raiz["etapas"].is_array() || raiz["etapas"].empty()) {
        r.problemas.emplace_back("o arquivo deveria ter uma lista \"etapas\", com pelo menos uma");
        return r;
    }
    LerGrupos(raiz["grupos"], materias, r);
    LerEtapas(raiz["etapas"], r);
    const auto lerSequencia = [&raiz, &r](const std::string& nome, int& sequencia) {
        if (!raiz.contains(nome)) return;
        if (raiz[nome].is_number_integer() && raiz[nome].get<int>() >= 1) sequencia = raiz[nome].get<int>();
        else r.problemas.push_back("a \"" + nome + "\" e um inteiro de 1 para cima");
    };
    lerSequencia("sequencia", r.sequencia);
    r.sequenciaDaDupla = r.sequencia;
    lerSequencia("sequenciaDaDupla", r.sequenciaDaDupla);
    // As horas e o que elas compram vem juntas: uma sem a outra nao serve para nada.
    if (raiz.contains("horas") != raiz.contains("melhorias")) {
        r.problemas.emplace_back("\"horas\" e \"melhorias\" andam juntas: falta uma das duas");
    } else if (raiz.contains("horas")) {
        LerHoras(raiz["horas"], r.etapas.size(), r.horas, r.problemas);
        LerMelhorias(raiz["melhorias"], static_cast<int>(r.etapas.size()), r.horas, r.problemas);
    }
    if (raiz.contains("final")) {
        // Ela pede todas as melhorias: sem elas no arquivo, ninguem a abre.
        if (r.horas.Vazia()) r.problemas.emplace_back("a \"final\" pede as \"horas\" e as \"melhorias\"");
        LerAFinal(raiz["final"], materias, r);
    }
    if (r.problemas.empty() && Emparelhar(Candidatos(r)).empty()) {
        r.problemas.emplace_back("as etapas nao cabem: os grupos nao tem materias diferentes para todas as "
                                 "etapas que os usam");
    }
    return r;
}

std::vector<Prova> Plano(const Regras& regras, const std::uint32_t semente) {
    if (!regras.problemas.empty() || regras.etapas.empty()) return {};

    // O rotulo separa o sorteio do semestre do das batalhas, que podem usar a mesma semente.
    Variacao::Sorteio sorteio(Variacao::Misturar(semente, Variacao::Rotulo("semestre")));
    std::vector<std::vector<int>> candidatos = Candidatos(regras);
    for (std::vector<int>& c : candidatos) sorteio.Embaralhar(c);

    std::vector<int> materias = Emparelhar(candidatos);
    if (materias.empty()) return {};
    OrdenarNoGrupo(materias, regras);

    std::vector<Prova> provas;
    for (size_t k = 0; k < regras.etapas.size(); ++k) {
        const Etapa& e = regras.etapas[k];
        provas.push_back(Prova{materias[k], e.nivel, e.agravante, e.fasesExtras, e.aperto, e.apertoDaDupla});
    }
    return provas;
}

Prova DaFinal(const Regras& regras) {
    const Etapa& e = regras.aFinal.etapa;
    return Prova{regras.aFinal.materia, e.nivel, e.agravante, e.fasesExtras, e.aperto, e.apertoDaDupla, true};
}

bool AbreAFinal(const Regras& regras, const Progresso& progresso, const HorasDoSemestre::Efeitos& melhorias) {
    return regras.problemas.empty() && regras.aFinal.Existe() && progresso.Aprovado(regras.aFinal.materia) &&
           HorasDoSemestre::TemTodas(HorasDoSemestre::NiveisDe(regras.horas, melhorias));
}

std::uint32_t SementeDaProva(const std::uint32_t semente, const int etapa, const bool substitutiva) {
    return Variacao::Misturar(semente, Variacao::Rotulo("semestre, prova " + std::to_string(etapa) +
                                                        (substitutiva ? ", substitutiva" : "")));
}

std::uint32_t SementeDaEscolha(const std::uint32_t semente, const int etapa, const std::size_t quem) {
    // O primeiro aluno fica com o rotulo de quem joga sozinho: o sorteio dele nao muda.
    const std::string dele = quem > 0 ? ", aluno " + std::to_string(quem + 1) : "";
    return Variacao::Misturar(semente, Variacao::Rotulo("semestre, escolha " + std::to_string(etapa) + dele));
}

std::uint32_t SementeDoVeterano(const std::uint32_t semente, const int poder, const std::size_t quem) {
    return Variacao::Misturar(semente, Variacao::Rotulo("semestre, veterano " + std::to_string(quem + 1) + ", poder " +
                                                        std::to_string(poder)));
}

std::vector<std::string> MateriasDoVeterano(const std::vector<std::string>& codigos, const std::uint32_t semente,
                                            const std::size_t quem) {
    std::vector<std::string> cursadas;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        // O combo nao e de materia nenhuma, e as cartas de cada materia vem juntas no catalogo.
        if (d.materia.empty() || (!cursadas.empty() && cursadas.back() == d.materia)) continue;
        if (std::find(codigos.begin(), codigos.end(), d.materia) == codigos.end()) cursadas.push_back(d.materia);
    }
    Variacao::Sorteio sorteio(Variacao::Misturar(semente, Variacao::Rotulo("semestre, veterano " + std::to_string(quem + 1))));
    sorteio.Embaralhar(cursadas);
    return cursadas;
}

std::uint32_t SementeDaTroca(const std::uint32_t daEscolha, const int resta) {
    return Variacao::Misturar(daEscolha, Variacao::Rotulo("semestre, troca " + std::to_string(resta)));
}

std::vector<std::string> MateriasAFrente(const std::vector<std::string>& codigos, const int etapa) {
    std::vector<std::string> aFrente;
    for (size_t k = static_cast<size_t>(std::max(0, etapa + 1)); k + 1 < codigos.size(); ++k) aFrente.push_back(codigos[k]);
    return aFrente;
}

int CartaDoPiloto(const int etapa, const int cartas) {
    if (cartas <= 0) return -1;
    return std::min(std::max(0, etapa) % Aprendizados::kCartas, cartas - 1);
}

int CartaDoMontador(const Aprendizados::Caderno& caderno, const std::vector<Aprendizados::Id>& cartas) {
    int melhor = -1;
    int mais = -1;
    for (size_t k = 0; k < cartas.size(); ++k) {
        const int tem = Aprendizados::Combos::DaClasse(caderno, Aprendizados::Da(cartas[k]).tipo);
        if (tem > mais) {
            melhor = static_cast<int>(k);
            mais = tem;
        }
    }
    return melhor;
}

Aprendizados::Caderno CadernoDoPiloto(const std::vector<std::string>& codigos, const int aprovadas,
                                      const std::uint32_t semente, const Escolha escolha, const std::size_t quem) {
    Aprendizados::Caderno caderno;
    const int escolhas = std::min(aprovadas, static_cast<int>(codigos.size()) - 1);
    for (int k = 0; k < escolhas; ++k) {
        // As mesmas cartas sorteadas da tela (Game::CartasDoSemestre), e a de quem escolhe. Em dupla, sem o peso
        // das conexoes com o parceiro: aqui cada um monta o caderno sozinho.
        const std::vector<Aprendizados::Id> cartas =
            Aprendizados::Cartas(caderno, codigos[static_cast<size_t>(k)], SementeDaEscolha(semente, k, quem),
                                 MateriasAFrente(codigos, k));
        const int qual = escolha == Escolha::Montador ? CartaDoMontador(caderno, cartas)
                                                      : CartaDoPiloto(k, static_cast<int>(cartas.size()));
        if (qual >= 0) Aprendizados::Combos::Aprender(caderno, cartas[static_cast<size_t>(qual)]);
    }
    return caderno;
}

Andamento::Andamento(std::vector<Prova> provas, Aprendizados::Caderno caderno)
    : Andamento(std::move(provas), std::vector<Aprendizados::Caderno>{std::move(caderno)}) {}

Andamento::Andamento(std::vector<Prova> provas, std::vector<Aprendizados::Caderno> cadernos,
                     std::vector<HorasDoSemestre::Efeitos> melhorias)
    : mProvas(std::move(provas)), mCadernos(std::move(cadernos)), mMelhorias(std::move(melhorias)) {
    if (mCadernos.empty()) mCadernos.emplace_back();
    mMelhorias.resize(mCadernos.size());
    mEscolhas.assign(mCadernos.size(), 0);
    mPoderes.assign(mCadernos.size(), 0);
    mTrocas.assign(mCadernos.size(), kTrocas);
    for (const HorasDoSemestre::Efeitos& e : mMelhorias) mTrocasDaMonitoria.push_back(e.trocas);
    mSobrouTroca.assign(mCadernos.size(), false);
    mEstrelas.assign(mCadernos.size(), 0);
}

Retrato Andamento::Tirar() const {
    Retrato r;
    r.provas = mProvas;
    r.notas = mNotas;
    r.substituida = mSubstituida;
    for (std::size_t quem = 0; quem < Alunos(); ++quem) {
        r.alunos.push_back({mCadernos[quem], mMelhorias[quem], mEscolhas[quem], mPoderes[quem], mTrocas[quem],
                            mTrocasDaMonitoria[quem], mSobrouTroca[quem], mEstrelas[quem]});
    }
    return r;
}

Andamento Andamento::De(const Retrato& r) {
    std::vector<Aprendizados::Caderno> cadernos;
    std::vector<HorasDoSemestre::Efeitos> melhorias;
    for (const Retrato::Aluno& a : r.alunos) {
        cadernos.push_back(a.caderno);
        melhorias.push_back(a.melhorias);
    }
    Andamento volta(r.provas, std::move(cadernos), std::move(melhorias));
    volta.mNotas = r.notas;
    volta.mSubstituida = r.substituida;
    for (std::size_t quem = 0; quem < r.alunos.size(); ++quem) {
        const Retrato::Aluno& a = r.alunos[quem];
        volta.mEscolhas[quem] = a.escolhas;
        volta.mPoderes[quem] = a.poderes;
        volta.mTrocas[quem] = a.trocas;
        volta.mTrocasDaMonitoria[quem] = a.trocasDaMonitoria;
        volta.mSobrouTroca[quem] = a.sobrouTroca;
        volta.mEstrelas[quem] = a.estrelas;
    }
    return volta;
}

const Prova* Andamento::Atual() const {
    return Acabou() ? nullptr : &mProvas[mNotas.size()];
}

bool Andamento::Registrar(const float nota) {
    if (Acabou()) return false;
    const bool reprovou = nota < Progresso::kNotaDeAprovacao;
    if (reprovou && TemSubstitutiva()) {
        mSubstituida = Feitas();
        return false;
    }
    mNotas.push_back(nota);
    mReprovou = reprovou;
    return true;
}

bool Andamento::AbrirAFinal(Prova prova) {
    if (!Concluido() || TemAFinal() || prova.materia < 0) return false;
    prova.aFinal = true;
    mProvas.push_back(prova);
    return true;
}

void Andamento::RecusarAFinal() {
    if (!NaFinal()) return;
    if (NaSubstitutiva()) Trancar();
    else mProvas.pop_back();
}

bool Andamento::PassouNaFinal() const {
    return TemAFinal() && Feitas() > Regulares() && mNotas.back() >= Progresso::kNotaDeAprovacao;
}

void Andamento::PorMelhorias(const std::vector<HorasDoSemestre::Efeitos>& melhorias) {
    if (!AntesDaPrimeiraProva()) return;
    for (std::size_t quem = 0; quem < Alunos() && quem < melhorias.size(); ++quem) {
        mTrocasDaMonitoria[quem] = std::max(0, mTrocasDaMonitoria[quem] + melhorias[quem].trocas - mMelhorias[quem].trocas);
        mMelhorias[quem] = melhorias[quem];
    }
}

bool Andamento::TemSubstitutiva() const {
    if (Acabou() || GastouASubstitutiva()) return false;
    // A que alcanca qualquer prova do semestre alcanca a final tambem.
    const int daVez = std::min(Feitas(), Regulares() - 1);
    return std::any_of(mMelhorias.begin(), mMelhorias.end(), [daVez](const HorasDoSemestre::Efeitos& e) {
        return daVez < e.substitutivaAte;
    });
}

void Andamento::Trancar() {
    if (Acabou()) return;
    mTrancado = true;
}

bool Andamento::Acabou() const {
    return mReprovou || mTrancado || mNotas.size() >= mProvas.size();
}

bool Andamento::Concluido() const {
    // Trancar so acontece com prova por fazer: com todas as outras feitas, e a final.
    return !mReprovou && !mTrancado && !mProvas.empty() && Feitas() >= Regulares();
}

int Andamento::Aprovadas() const {
    return static_cast<int>(std::count_if(mNotas.begin(), mNotas.begin() + std::min(Feitas(), Regulares()),
                                          [](const float n) { return n >= Progresso::kNotaDeAprovacao; }));
}

float Andamento::CR() const {
    const int contam = std::min(Feitas(), Regulares());
    if (contam <= 0) return 0.0f;
    float soma = 0.0f;
    for (int k = 0; k < contam; ++k) soma += mNotas[static_cast<std::size_t>(k)];
    return soma / static_cast<float>(contam);
}

bool Andamento::EscolhaPendente() const {
    for (std::size_t quem = 0; quem < Alunos(); ++quem) {
        if (EscolhaPendente(quem)) return true;
    }
    return false;
}

bool Andamento::EscolhaPendente(const std::size_t quem) const {
    return quem < Alunos() && !Acabou() && (mEscolhas[quem] < Aprovadas() || EscolhaDoVeterano(quem));
}

bool Andamento::EscolhaDoVeterano(const std::size_t quem) const {
    return quem < Alunos() && !Acabou() && mNotas.empty() && mPoderes[quem] < mMelhorias[quem].poderes;
}

const Prova* Andamento::ProvaDaEscolha() const {
    return EscolhaPendente() && !mNotas.empty() ? &mProvas[mNotas.size() - 1] : nullptr;
}

void Andamento::Escolher(const Aprendizados::Id id, const std::size_t quem) {
    if (!EscolhaPendente(quem)) return;
    // A carta que fecha a classe traz o combo junto (S12).
    Aprendizados::Combos::Aprender(mCadernos[quem], id);
    Escolheu(quem);
}

void Andamento::PularEscolha(const std::size_t quem) {
    if (EscolhaPendente(quem)) Escolheu(quem);
}

void Andamento::Escolheu(const std::size_t quem) {
    if (EscolhaLivre(quem)) {
        ++mEscolhas[quem];
        return;
    }
    ++(EscolhaDoVeterano(quem) ? mPoderes : mEscolhas)[quem];
    if (mTrocas[quem] > 0) mSobrouTroca[quem] = true;
    if (kTrocasVoltamACadaEscolha) mTrocas[quem] = kTrocas;
}

int Andamento::Trocas(const std::size_t quem) const {
    return EscolhaPendente(quem) && !EscolhaLivre(quem) ? mTrocas[quem] + mTrocasDaMonitoria[quem] : 0;
}

void Andamento::Trocar(const std::size_t quem) {
    if (Trocas(quem) <= 0) return;
    --(mTrocas[quem] > 0 ? mTrocas : mTrocasDaMonitoria)[quem];
}

bool Andamento::UsouAsTrocas(const std::size_t quem) const {
    // A ultima prova nao deixa escolha.
    return quem < Alunos() && Regulares() > 1 && mEscolhas[quem] + 1 >= Regulares() &&
           !mSobrouTroca[quem] && mTrocasDaMonitoria[quem] == 0;
}

void Andamento::GuardarEstrelas(const int quantas, const std::size_t quem) {
    if (quem < Alunos()) mEstrelas[quem] = std::max(0, quantas);
}

PontoExtra::Bolso Andamento::BolsoDe(const std::size_t quem) const {
    return Aprendizados::Estrelas::BolsoDe(mCadernos[quem], mEstrelas[quem]);
}

RecordeDoSemestre::Jeito JeitoDe(const Andamento& a, const std::size_t quem, const int cosmeticos, const int naPersonagem) {
    using Aprendizados::Tipo;
    static_assert(static_cast<std::size_t>(Tipo::Raspao) == RecordeDoSemestre::kRaspao &&
                  static_cast<std::size_t>(Tipo::PontoExtra) == RecordeDoSemestre::kPontoExtra &&
                  Aprendizados::kTipos.size() == RecordeDoSemestre::kClasses.size());
    RecordeDoSemestre::Jeito j;
    // A prova final fica de fora, como no CR.
    j.notas.assign(a.Notas().begin(), a.Notas().begin() + std::min(a.Feitas(), a.Regulares()));
    j.refezAPrimeira = a.SubstituiuAPrimeira();
    const Aprendizados::Caderno& caderno = a.Caderno(quem);
    for (std::size_t i = 0; i < j.fechou.size(); ++i) {
        j.fechou[i] = caderno.Tem(Aprendizados::Combos::Do(static_cast<Tipo>(i)));
    }
    j.conexoes = static_cast<int>(Aprendizados::Conexoes::Ativas(caderno).size());
    if (const Aprendizados::Caderno* parceiro = a.DoParceiro(quem)) {
        j.conexoes += static_cast<int>(Aprendizados::Conexoes::EntreOsDois(caderno, *parceiro).size());
    }
    j.emDupla = a.Alunos() > 1;
    j.usouAsTrocas = a.UsouAsTrocas(quem);
    j.cosmeticos = cosmeticos;
    j.naPersonagem = naPersonagem;
    return j;
}

}
