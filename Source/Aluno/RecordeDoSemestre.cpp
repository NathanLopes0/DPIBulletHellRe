//
// O recorde do Modo Semestre: o melhor semestre do aluno e as mencoes dele.
//

#include "RecordeDoSemestre.h"

#include <algorithm>

namespace RecordeDoSemestre {

bool Melhor(const Marca& a, const Marca& b) {
    if (a.sequencia != b.sequencia) return a.sequencia > b.sequencia;
    if (a.aprovadas != b.aprovadas) return a.aprovadas > b.aprovadas;
    return a.cr > b.cr;
}

int QuantosAprendizados(const Marca& m) {
    if (m.aprendizados.empty()) return 0;
    return 1 + static_cast<int>(std::count(m.aprendizados.begin(), m.aprendizados.end(), ','));
}

const char* Asterisco(const Marca& m) { return m.melhorias.Soma() > 0 ? " *" : ""; }

std::vector<Mencao> Ganhas(const Marca& m) {
    std::vector<Mencao> ganhas;
    if (!m.concluido) return ganhas;
    ganhas.push_back(Mencao::Concluido);
    if (m.cr >= kCRDaDistincao) ganhas.push_back(Mencao::Distincao);
    if (QuantosAprendizados(m) <= 1) ganhas.push_back(Mencao::UmAprendizado);
    return ganhas;
}

const char* Chave(const Mencao m) {
    switch (m) {
        case Mencao::Concluido:     return "concluido";
        case Mencao::Distincao:     return "distincao";
        case Mencao::UmAprendizado: return "umAprendizado";
    }
    return "concluido";
}

std::optional<Mencao> PelaChave(const std::string& chave) {
    for (const Mencao m : kTodas) {
        if (chave == Chave(m)) return m;
    }
    return std::nullopt;
}

const char* Nome(const Mencao m) {
    switch (m) {
        case Mencao::Concluido:     return "semestre concluído";
        case Mencao::Distincao:     return "com distinção";
        case Mencao::UmAprendizado: return "com um aprendizado só";
    }
    return "";
}

std::string FraseDoFim(const bool recorde, const std::vector<Mencao>& novas) {
    std::string frase = recorde ? "Novo recorde de semestre!" : "";
    if (novas.empty()) return frase;
    if (!frase.empty()) frase += " ";
    frase += novas.size() == 1 ? "Nova menção: " : "Novas menções: ";
    for (size_t i = 0; i < novas.size(); ++i) {
        if (i > 0) frase += ", ";
        frase += Nome(novas[i]);
    }
    return frase;
}

}
