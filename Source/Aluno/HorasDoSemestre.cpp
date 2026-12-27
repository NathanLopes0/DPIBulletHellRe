//
// As horas complementares do Modo Semestre.
//

#include "HorasDoSemestre.h"

#include <algorithm>
#include <numeric>
#include <sstream>

#include "../Regras/Nota.h"

namespace HorasDoSemestre {

const char* Chave(const Melhoria m) {
    switch (m) {
        case Melhoria::Monitoria:    return "monitoria";
        case Melhoria::Substitutiva: return "substitutiva";
        case Melhoria::Bolsa:        return "bolsa";
        case Melhoria::Atestado:     return "atestado";
        case Melhoria::Veterano:     return "veterano";
    }
    return "";
}

std::optional<Melhoria> PelaChave(const std::string& chave) {
    for (const Melhoria m : kTodas) {
        if (chave == Chave(m)) return m;
    }
    return std::nullopt;
}

const char* Nome(const Melhoria m) {
    switch (m) {
        case Melhoria::Monitoria:    return "Monitoria";
        case Melhoria::Substitutiva: return "Prova Substitutiva";
        case Melhoria::Bolsa:        return "Bolsa de Pesquisa";
        case Melhoria::Atestado:     return "Atestado";
        case Melhoria::Veterano:     return "Veterane";
    }
    return "";
}

void Niveis::Por(const Melhoria m, const int nivel) {
    mNiveis[static_cast<std::size_t>(m)] = std::clamp(nivel, 0, kNiveis);
}

int Niveis::Soma() const { return std::accumulate(mNiveis.begin(), mNiveis.end(), 0); }

bool TemTodas(const Niveis& niveis) { return niveis.Soma() == static_cast<int>(kTodas.size()) * kNiveis; }

Nivel Tabela::De(const Melhoria m, const int nivel) const {
    if (nivel < 1 || nivel > kNiveis) return {};
    return niveis[static_cast<std::size_t>(m)][static_cast<std::size_t>(nivel - 1)];
}

int DaProva(const Tabela& tabela, const int prova, const float nota) {
    if (!tabela.Vazia() && prova == static_cast<int>(tabela.porProva.size())) {
        return nota >= Nota::kNotaAprovacao ? tabela.daFinal : 0;
    }
    if (prova < 0 || prova >= static_cast<int>(tabela.porProva.size()) || nota <= Nota::kNotaMinima) return 0;
    if (nota < Nota::kNotaAprovacao) return tabela.reprovada;
    int daNota = 0;
    for (const Faixa& f : tabela.porNota) {
        if (nota >= f.de) daNota = f.horas;
    }
    // Passar raspando ainda rende mais que reprovar.
    return std::max(tabela.porProva[static_cast<std::size_t>(prova)] + daNota, tabela.reprovada + 1);
}

int DoSemestre(const Tabela& tabela, const std::vector<float>& notas) {
    int horas = 0;
    for (std::size_t k = 0; k < notas.size(); ++k) horas += DaProva(tabela, static_cast<int>(k), notas[k]);
    return horas;
}

int Perdidas(const Tabela& tabela, const std::vector<float>& notas) { return DoSemestre(tabela, notas) / 2; }

int Preco(const Tabela& tabela, const Niveis& niveis, const Melhoria m) {
    return tabela.De(m, niveis.De(m) + 1).preco;
}

bool PodeComprar(const Tabela& tabela, const Carteira& carteira, const Melhoria m) {
    const int preco = Preco(tabela, carteira.niveis, m);
    return preco > 0 && carteira.horas >= preco;
}

bool PodeComprarAlguma(const Tabela& tabela, const Carteira& carteira) {
    return std::any_of(kTodas.begin(), kTodas.end(), [&](const Melhoria m) { return PodeComprar(tabela, carteira, m); });
}

int Comprar(const Tabela& tabela, Carteira& carteira, const Melhoria m) {
    if (!PodeComprar(tabela, carteira, m)) return 0;
    const int preco = Preco(tabela, carteira.niveis, m);
    carteira.horas -= preco;
    carteira.niveis.Por(m, carteira.niveis.De(m) + 1);
    return preco;
}

Efeitos EfeitosDe(const Tabela& tabela, const Niveis& niveis) {
    const auto nivel = [&](const Melhoria m) { return tabela.De(m, niveis.De(m)); };
    Efeitos e;
    e.trocas = nivel(Melhoria::Monitoria).valor;
    e.substitutivaAte = nivel(Melhoria::Substitutiva).valor;
    e.bolsa = nivel(Melhoria::Bolsa).valor;
    e.perdoados = nivel(Melhoria::Atestado).valor;
    e.poderes = nivel(Melhoria::Veterano).valor;
    e.cartas = nivel(Melhoria::Veterano).cartas;
    return e;
}

Niveis NiveisDe(const Tabela& tabela, const Efeitos& efeitos) {
    Niveis niveis;
    const auto por = [&](const Melhoria m, const int valor, const int cartas = 0) {
        for (int nivel = kNiveis; nivel > 0; --nivel) {
            const Nivel n = tabela.De(m, nivel);
            if (n.valor <= 0 || n.valor > valor || n.cartas > cartas) continue;
            niveis.Por(m, nivel);
            return;
        }
    };
    por(Melhoria::Monitoria, efeitos.trocas);
    por(Melhoria::Substitutiva, efeitos.substitutivaAte);
    por(Melhoria::Bolsa, efeitos.bolsa);
    por(Melhoria::Atestado, efeitos.perdoados);
    por(Melhoria::Veterano, efeitos.poderes, efeitos.cartas);
    return niveis;
}

std::string OQueFaz(const Tabela& tabela, const Melhoria m, const int nivel) {
    const Nivel n = tabela.De(m, nivel);
    const std::string quanto = std::to_string(n.valor);
    switch (m) {
        case Melhoria::Monitoria:
            return (n.valor == 1 ? "Mais 1 troca" : "Mais " + quanto + " trocas") + " de carta por semestre.";
        case Melhoria::Substitutiva:
            return "Uma vez por semestre, refaz a prova em que reprovar" +
                   (n.valor >= static_cast<int>(tabela.porProva.size()) ? ", qualquer uma." : ", até a " + quanto + "ª.");
        case Melhoria::Bolsa:
            return "Cada Dúvida respondida vale " + quanto + "% a mais.";
        case Melhoria::Atestado:
            return n.valor == 1 ? "O primeiro acerto sofrido em cada prova não tira nota."
                                : "Os " + quanto + " primeiros acertos sofridos em cada prova não tiram nota.";
        case Melhoria::Veterano: {
            const std::string entre = "entre " + std::to_string(n.cartas) + " cartas.";
            return n.valor == 1 ? "Começa o semestre com um poder, escolhido " + entre
                                : "Começa o semestre com " + quanto + " poderes, cada um escolhido " + entre;
        }
    }
    return "";
}

const char* OQueMuda(const Melhoria m) {
    switch (m) {
        case Melhoria::Monitoria:    return "Trocas de carta a mais por semestre";
        case Melhoria::Substitutiva: return "Refaz uma prova por semestre";
        case Melhoria::Bolsa:        return "Valor de cada Dúvida respondida";
        case Melhoria::Atestado:     return "Acertos sofridos sem perder nota, por prova";
        case Melhoria::Veterano:     return "Poderes no começo do semestre";
    }
    return "";
}

std::string Quanto(const Tabela& tabela, const Melhoria m, const int nivel) {
    const Nivel n = tabela.De(m, nivel);
    const std::string quanto = std::to_string(n.valor);
    switch (m) {
        case Melhoria::Monitoria:
            return n.valor <= 0 ? "nenhuma" : quanto;
        case Melhoria::Substitutiva:
            if (n.valor <= 0) return "nenhuma";
            return n.valor >= static_cast<int>(tabela.porProva.size()) ? "qualquer uma" : "até a " + quanto + "ª";
        case Melhoria::Bolsa:
            return n.valor <= 0 ? "normal" : "+" + quanto + "%";
        case Melhoria::Atestado:
            return n.valor <= 0 ? "nenhum" : quanto;
        case Melhoria::Veterano:
            return n.valor <= 0 ? "nenhum" : quanto + " (entre " + std::to_string(n.cartas) + " cartas)";
    }
    return "";
}

std::string Chaves(const Niveis& niveis) {
    std::string texto;
    for (const Melhoria m : kTodas) {
        if (niveis.De(m) == 0) continue;
        if (!texto.empty()) texto += ",";
        texto += std::string(Chave(m)) + ":" + std::to_string(niveis.De(m));
    }
    return texto;
}

Niveis LerChaves(const std::string& texto, std::vector<std::string>* desconhecidas) {
    Niveis niveis;
    std::istringstream itens(texto);
    std::string item;
    while (std::getline(itens, item, ',')) {
        if (item.empty()) continue;
        if (item == "todas") {
            for (const Melhoria m : kTodas) niveis.Por(m, kNiveis);
            continue;
        }
        const std::size_t dois = item.find(':');
        const std::optional<Melhoria> m = PelaChave(item.substr(0, dois));
        const std::string numero = dois == std::string::npos ? "1" : item.substr(dois + 1);
        if (!m || numero.size() != 1 || numero[0] < '0' || numero[0] > '0' + kNiveis) {
            if (desconhecidas) desconhecidas->push_back(item);
            continue;
        }
        niveis.Por(*m, numero[0] - '0');
    }
    return niveis;
}

std::string EmHoras(const int horas) { return std::to_string(horas) + " h"; }

}
