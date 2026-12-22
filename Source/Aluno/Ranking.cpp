//
// A ordem das melhores notas de uma materia.
//

#include "Ranking.h"

#include <algorithm>
#include <map>
#include <utility>

namespace Ranking {

namespace {

    /// Quem vem antes: a nota maior e, entre notas iguais (os 100), a extra maior. Todas as listas
    /// ordenam por aqui.
    template <typename L>
    bool Antes(const L& a, const L& b) {
        if (a.nota != b.nota) return a.nota > b.nota;
        return a.extra > b.extra;
    }

    /// Numera as posicoes de uma lista ja ordenada por Antes. A regra de empate e uma so - a mesma
    /// nota e a mesma extra -, e todas as listas passam por aqui.
    template <typename L>
    void Numerar(std::vector<L>& linhas) {
        for (size_t i = 0; i < linhas.size(); ++i) {
            linhas[i].posicao = (i > 0 && linhas[i].nota == linhas[i - 1].nota && linhas[i].extra == linhas[i - 1].extra)
                                    ? linhas[i - 1].posicao
                                    : static_cast<int>(i) + 1;
        }
    }

    /// Ordena e numera as linhas de um aluno so.
    template <typename NotaDe, typename JogadasDe, typename ExtraDe>
    std::vector<Linha> Ordenar(const std::vector<Exportacao::FichaDeAluno>& fichas,
                               NotaDe notaDe, JogadasDe jogadasDe, ExtraDe extraDe) {

        std::vector<Linha> linhas;
        linhas.reserve(fichas.size());

        for (const auto& f : fichas) {
            // Nao disputou: fora.
            if (const float nota = notaDe(f); nota > 0.0f) {
                linhas.push_back(Linha{1, f.matricula, nota, extraDe(f), jogadasDe(f)});
            }
        }

        std::sort(linhas.begin(), linhas.end(), [](const Linha& a, const Linha& b) {
            if (a.nota != b.nota || a.extra != b.extra) return Antes(a, b);
            return a.matricula < b.matricula;
        });

        Numerar(linhas);
        return linhas;
    }

    /// O ranking de solo le o recorde de solo do nivel, e nao MelhorNota.
    float NotaDeSolo(const Exportacao::FichaDeAluno& f, const int materia, const Dificuldade::Nivel nivel) {
        return f.progresso.Recorde(materia, Progresso::Modo::Solo, nivel).nota;
    }

    std::vector<Linha> Completa(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                const int materia, const Dificuldade::Nivel nivel) {
        return Ordenar(fichas,
            [materia, nivel](const Exportacao::FichaDeAluno& f) { return NotaDeSolo(f, materia, nivel); },
            [](const Exportacao::FichaDeAluno&) { return 1; },
            [materia, nivel](const Exportacao::FichaDeAluno& f) {
                return f.progresso.Recorde(materia, Progresso::Modo::Solo, nivel).extra;
            });
    }

    std::vector<Linha> CompletaGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                     const std::vector<int>& contadas, const Dificuldade::Nivel nivel) {

        if (contadas.empty()) return {};

        // So as notas de solo, pelo mesmo motivo de Completa.
        auto media = [&contadas, nivel](const Exportacao::FichaDeAluno& f) {
            float soma = 0.0f;
            for (const int m : contadas) {
                soma += NotaDeSolo(f, m, nivel);    // materia nao jogada vale zero
            }
            return soma / static_cast<float>(contadas.size());
        };

        auto jogadas = [&contadas, nivel](const Exportacao::FichaDeAluno& f) {
            int n = 0;
            for (const int m : contadas) if (NotaDeSolo(f, m, nivel) > 0.0f) ++n;
            return n;
        };

        // A media nao tem extra: o geral desempata pela matricula, como antes.
        return Ordenar(fichas, media, jogadas, [](const Exportacao::FichaDeAluno&) { return 0.0f; });
    }

    /// Template pelo mesmo motivo de Numerar: "zero devolve todas" e uma regra,
    /// e as duas listas a cumprem igual.
    template <typename L>
    std::vector<L> Cortar(std::vector<L> linhas, const size_t quantas) {
        if (quantas > 0 && linhas.size() > quantas) linhas.resize(quantas);
        return linhas;
    }

    // ---- As duplas ----

    /// A chave de uma dupla: as duas matriculas, a menor primeiro. E o que faz a dupla ser a mesma
    /// dupla nas duas fichas.
    using Chave = std::pair<std::string, std::string>;

    Chave ChaveDa(const std::string& a, const std::string& b) {
        return a < b ? Chave{a, b} : Chave{b, a};
    }

    /// As duplas que jogaram uma materia, e a nota de cada uma.
    /// A nota de uma dupla numa materia, e a extra dela.
    struct NotaDaDupla { float nota = 0.0f; float extra = 0.0f; };

    std::map<Chave, NotaDaDupla> DuplasDe(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                          const int materia, const Dificuldade::Nivel nivel) {

        std::map<Chave, NotaDaDupla> porDupla;

        for (const auto& f : fichas) {

            // Nao jogou acompanhado nesta materia: fora, pelo mesmo motivo de Ordenar.
            const Progresso::Marca& recorde = f.progresso.Recorde(materia, Progresso::Modo::Dupla, nivel);
            const float nota = recorde.nota;
            if (nota <= 0.0f) continue;

            // Visitante nao entra: sem matricula nao ha linha que diga quem jogou.
            const std::string& parceiro = recorde.parceiro;
            if (parceiro.empty()) continue;

            // Parceiro igual ao proprio aluno so sai de ficha editada a mao.
            if (parceiro == f.matricula) continue;

            const Chave chave = ChaveDa(f.matricula, parceiro);
            // As duas fichas guardam a mesma prova; vale a melhor, pela mesma regra do ranking.
            const NotaDaDupla esta{nota, recorde.extra};
            const auto [it, nova] = porDupla.try_emplace(chave, esta);
            if (!nova && (esta.nota > it->second.nota || (esta.nota == it->second.nota && esta.extra > it->second.extra))) {
                it->second = esta;
            }
        }

        return porDupla;
    }

    std::vector<LinhaDeDupla> OrdenarDuplas(std::vector<LinhaDeDupla> linhas) {

        // Quem reparte a posicao entre empatados e Numerar.
        std::sort(linhas.begin(), linhas.end(), [](const LinhaDeDupla& a, const LinhaDeDupla& b) {
            if (a.nota != b.nota || a.extra != b.extra) return Antes(a, b);
            if (a.um != b.um) return a.um < b.um;
            return a.dois < b.dois;
        });

        Numerar(linhas);
        return linhas;
    }
}

std::vector<Linha> DaMateria(const std::vector<Exportacao::FichaDeAluno>& fichas,
                             const int materia, const Dificuldade::Nivel nivel, const size_t quantas) {
    return Cortar(Completa(fichas, materia, nivel), quantas);
}

std::vector<Linha> Geral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                         const std::vector<int>& contadas, const Dificuldade::Nivel nivel, const size_t quantas) {
    return Cortar(CompletaGeral(fichas, contadas, nivel), quantas);
}

int PosicaoDe(const std::vector<Exportacao::FichaDeAluno>& fichas,
              const int materia, const Dificuldade::Nivel nivel, const std::string& matricula) {

    for (const auto& l : Completa(fichas, materia, nivel)) {
        if (l.matricula == matricula) return l.posicao;
    }
    return 0;
}

int PosicaoNoGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                   const std::vector<int>& contadas, const Dificuldade::Nivel nivel, const std::string& matricula) {

    for (const auto& l : CompletaGeral(fichas, contadas, nivel)) {
        if (l.matricula == matricula) return l.posicao;
    }
    return 0;
}

std::vector<LinhaDeDupla> DuplasDaMateria(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                          const int materia, const Dificuldade::Nivel nivel,
                                          const size_t quantas) {

    std::vector<LinhaDeDupla> linhas;

    for (const auto& [chave, d] : DuplasDe(fichas, materia, nivel)) {
        linhas.push_back(LinhaDeDupla{1, chave.first, chave.second, d.nota, d.extra, 1});
    }

    return Cortar(OrdenarDuplas(std::move(linhas)), quantas);
}

namespace {

    /// Acha a dupla numa lista ja pronta. As duas buscas passam por aqui, pelo mesmo motivo de
    /// Numerar: "e esta a minha dupla?" tem uma resposta so.
    int Onde(const std::vector<LinhaDeDupla>& linhas, const std::string& um,
             const std::string& dois) {

        // Ordenada, como a chave: assim (A,B) e (B,A) acham a mesma linha.
        const Chave procurada = ChaveDa(um, dois);

        for (const auto& l : linhas) {
            if (l.um == procurada.first && l.dois == procurada.second) return l.posicao;
        }
        return 0;
    }
}

int PosicaoDaDupla(const std::vector<Exportacao::FichaDeAluno>& fichas, const int materia,
                   const Dificuldade::Nivel nivel, const std::string& um, const std::string& dois) {

    // Sem corte (quantas = 0): e a lista completa que responde "onde estamos".
    return Onde(DuplasDaMateria(fichas, materia, nivel), um, dois);
}

int PosicaoDaDuplaNoGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                          const std::vector<int>& contadas, const Dificuldade::Nivel nivel,
                          const std::string& um, const std::string& dois) {
    return Onde(DuplasGeral(fichas, contadas, nivel), um, dois);
}

std::vector<LinhaDeDupla> DuplasGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                      const std::vector<int>& contadas, const Dificuldade::Nivel nivel,
                                      const size_t quantas) {

    if (contadas.empty()) return {};

    // Soma e conta materia por materia.
    struct Acumulado { float soma = 0.0f; int jogadas = 0; };
    std::map<Chave, Acumulado> porDupla;

    for (const int m : contadas) {
        for (const auto& [chave, d] : DuplasDe(fichas, m, nivel)) {
            Acumulado& a = porDupla[chave];
            a.soma += d.nota;
            ++a.jogadas;
        }
    }

    std::vector<LinhaDeDupla> linhas;
    linhas.reserve(porDupla.size());

    for (const auto& [chave, a] : porDupla) {
        linhas.push_back(LinhaDeDupla{1, chave.first, chave.second,
                                      a.soma / static_cast<float>(contadas.size()), 0.0f,
                                      a.jogadas});
    }

    return Cortar(OrdenarDuplas(std::move(linhas)), quantas);
}

std::string NomeDaLista(const Lista l) {
    const std::string nivel = l.nivel == Dificuldade::Nivel::Dificil ? "Difícil" : "Normal";
    return l.modo == Progresso::Modo::Dupla ? nivel + " em dupla" : nivel;
}

int IndiceDaLista(const Progresso::Modo modo, const Dificuldade::Nivel nivel) {
    for (int i = 0; i < kQuantasListas; ++i) {
        if (kListas[i].modo == modo && kListas[i].nivel == nivel) return i;
    }
    return 0;
}

int MoverLista(const int atual, const int passo) {
    const int r = (atual + passo) % kQuantasListas;
    return r < 0 ? r + kQuantasListas : r;
}

std::vector<LinhaDeSemestre> DeSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas, const size_t quantas) {
    std::vector<LinhaDeSemestre> linhas;
    for (const auto& f : fichas) {
        if (const auto& m = f.progresso.MelhorSemestre()) linhas.push_back(LinhaDeSemestre{1, f.matricula, *m});
    }
    // O melhor primeiro; no empate inteiro, pela matricula, para a ordem nao depender do disco.
    std::sort(linhas.begin(), linhas.end(), [](const LinhaDeSemestre& a, const LinhaDeSemestre& b) {
        if (RecordeDoSemestre::Melhor(a.marca, b.marca)) return true;
        if (RecordeDoSemestre::Melhor(b.marca, a.marca)) return false;
        return a.matricula < b.matricula;
    });
    // A sequencia mais nova vem na frente (Melhor), e so ela entra: as marcas de outra nao se comparam.
    while (!linhas.empty() && linhas.back().marca.sequencia != linhas.front().marca.sequencia) linhas.pop_back();
    for (size_t i = 0; i < linhas.size(); ++i) {
        const bool empata = i > 0 && !RecordeDoSemestre::Melhor(linhas[i - 1].marca, linhas[i].marca);
        linhas[i].posicao = empata ? linhas[i - 1].posicao : static_cast<int>(i) + 1;
    }
    if (quantas > 0 && linhas.size() > quantas) linhas.resize(quantas);
    return linhas;
}

int PosicaoNosSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas, const std::string& matricula) {
    for (const auto& l : DeSemestres(fichas)) {
        if (l.matricula == matricula) return l.posicao;
    }
    return 0;
}

}
