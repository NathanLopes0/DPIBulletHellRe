//
// O recorde do Modo Semestre: o melhor semestre do aluno e as mencoes dele.
//

#include "RecordeDoSemestre.h"

#include <algorithm>

namespace RecordeDoSemestre {

bool Melhor(const Marca& a, const Marca& b) {
    if (a.sequencia != b.sequencia) return a.sequencia > b.sequencia;
    if (a.aprovadas != b.aprovadas) return a.aprovadas > b.aprovadas;
    // Com as mesmas aprovadas, so quem perdeu na prova final nao concluiu.
    if (a.concluido != b.concluido) return a.concluido;
    return a.cr > b.cr;
}

int QuantosAprendizados(const Marca& m) {
    if (m.aprendizados.empty()) return 0;
    return 1 + static_cast<int>(std::count(m.aprendizados.begin(), m.aprendizados.end(), ','));
}

bool Jeito::FoiMalNaPrimeira() const {
    return refezAPrimeira || (!notas.empty() && notas.front() < kNotaRuim);
}

namespace {
    bool Ganhou(const Mencao qual, const Marca& m, const Jeito& jeito) {
        switch (qual) {
            // As duas que nao pedem o semestre concluido.
            case Mencao::TurmaFechada:
                return std::any_of(jeito.fechou.begin(), jeito.fechou.end(), [](const bool f) { return f; });
            case Mencao::Indecise:       return jeito.usouAsTrocas;
            case Mencao::Concluido:      return m.concluido;
            case Mencao::Distincao:      return m.concluido && m.cr >= kCRDaDistincao;
            case Mencao::UmAprendizado:  return m.concluido && QuantosAprendizados(m) <= 1;
            case Mencao::TudoSeConecta:  return m.concluido && jeito.conexoes >= kConexoes;
            case Mencao::PassouRaspando: return m.concluido && jeito.fechou[kRaspao];
            case Mencao::CacaDecimos:    return m.concluido && jeito.fechou[kPontoExtra];
            case Mencao::Autodidata:     return m.concluido && QuantosAprendizados(m) == 0;
            case Mencao::DosSonhos:
                return m.concluido && !jeito.notas.empty() &&
                       std::all_of(jeito.notas.begin(), jeito.notas.end(), [](const float n) { return n >= kNotaDosSonhos; });
            case Mencao::EuRecupero:     return m.concluido && jeito.FoiMalNaPrimeira();
            case Mencao::EmGrupo:        return m.concluido && jeito.emDupla;
            case Mencao::Estilo:         return m.concluido && jeito.cosmeticos > 0;
            case Mencao::LookCompleto:   return m.concluido && jeito.naPersonagem >= kLugaresDoLook;
            case Mencao::TurmaDourada:   return false;
        }
        return false;
    }
}

std::vector<Mencao> Ganhas(const Marca& m, const Jeito& jeito) {
    std::vector<Mencao> ganhas;
    for (const Mencao qual : kTodas) {
        if (Ganhou(qual, m, jeito)) ganhas.push_back(qual);
    }
    return ganhas;
}

const char* Chave(const Mencao m) {
    switch (m) {
        case Mencao::Concluido:     return "concluido";
        case Mencao::Distincao:     return "distincao";
        case Mencao::UmAprendizado: return "umAprendizado";
        case Mencao::TurmaFechada:   return "turmaFechada";
        case Mencao::TudoSeConecta:  return "tudoSeConecta";
        case Mencao::PassouRaspando: return "passouRaspando";
        case Mencao::CacaDecimos:    return "cacaDecimos";
        case Mencao::Autodidata:     return "autodidata";
        case Mencao::DosSonhos:      return "dosSonhos";
        case Mencao::EuRecupero:     return "euRecupero";
        case Mencao::EmGrupo:        return "emGrupo";
        case Mencao::Indecise:       return "indecise";
        case Mencao::Estilo:         return "estilo";
        case Mencao::LookCompleto:   return "lookCompleto";
        case Mencao::TurmaDourada:   return "turmaDourada";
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
        case Mencao::Concluido:      return "Semestre Concluído";
        case Mencao::Distincao:      return "Com Distinção";
        case Mencao::UmAprendizado:  return "Um Aprendizado Só";
        case Mencao::TurmaFechada:   return "Turma Fechada";
        case Mencao::TudoSeConecta:  return "Tudo se Conecta";
        case Mencao::PassouRaspando: return "Passou Raspando";
        case Mencao::CacaDecimos:    return "Caçador de Décimos";
        case Mencao::Autodidata:     return "Autodidata";
        case Mencao::DosSonhos:      return "Semestre dos Sonhos";
        case Mencao::EuRecupero:     return "Na Prova Final Eu Recupero";
        case Mencao::EmGrupo:        return "Trabalho em Grupo";
        case Mencao::Indecise:       return "Indecise";
        case Mencao::Estilo:         return "Estilo Acima de Tudo";
        case Mencao::LookCompleto:   return "Look Completo";
        case Mencao::TurmaDourada:   return "Turma Fechada Dourada";
    }
    return "";
}

const char* ComoGanhar(const Mencao m) {
    switch (m) {
        case Mencao::Concluido:      return "Passe em todas as provas de um semestre.";
        case Mencao::Distincao:      return "Conclua o semestre com CR de 90 para cima.";
        case Mencao::UmAprendizado:  return "Conclua o semestre com uma carta só, ou nenhuma.";
        case Mencao::TurmaFechada:   return "Complete o combo de uma classe: três cartas dela no mesmo semestre.";
        case Mencao::TudoSeConecta:  return "Conclua o semestre com três conexões ativas.";
        case Mencao::PassouRaspando: return "Conclua o semestre com o combo de Raspão.";
        case Mencao::CacaDecimos:    return "Conclua o semestre com o combo de Ponto Extra.";
        case Mencao::Autodidata:     return "Conclua o semestre sem pegar nenhuma carta: recuse todas.";
        case Mencao::DosSonhos:      return "Tire 90 ou mais em todas as provas de um semestre.";
        case Mencao::EuRecupero:     return "Tire menos de 70 na primeira prova, ou refaça ela, e conclua o semestre.";
        case Mencao::EmGrupo:        return "Conclua um semestre em dupla.";
        case Mencao::Indecise:       return "Use todas as trocas de carta de um semestre.";
        case Mencao::Estilo:         return "Conclua o semestre usando um cosmético.";
        case Mencao::LookCompleto:   return "Conclua o semestre usando cabeça, mascote, dúvida, rastro e fala.";
        case Mencao::TurmaDourada:   return "Complete o combo das seis classes, somando os semestres.";
    }
    return "";
}

std::string FaltaParaADourada(const std::set<std::string>& fechadas) {
    constexpr std::array<const char*, kClasses.size()> kNomes{"Tiro", "Raspão", "Defesa", "Campo", "Ponto Extra", "Foco"};
    std::string faltam;
    for (std::size_t i = 0; i < kClasses.size(); ++i) {
        if (fechadas.count(kClasses[i]) > 0) continue;
        faltam += (faltam.empty() ? "" : ", ") + std::string(kNomes[i]);
    }
    return faltam.empty() ? "" : "Para a versão dourada, falta fechar: " + faltam + ".";
}

std::string FraseDoFim(const bool recorde, const std::vector<Mencao>& novas) {
    std::string frase = recorde ? "Novo recorde de semestre!" : "";
    if (novas.empty()) return frase;
    if (!frase.empty()) frase += " ";
    frase += novas.size() == 1 ? "Nova menção: " : "Novas menções: ";
    // Uma a mais que o limite ainda vai pelo nome: "e mais 1" nao poupa lugar.
    const size_t nomes = novas.size() <= kNomesNaFrase + 1 ? novas.size() : kNomesNaFrase;
    for (size_t i = 0; i < nomes; ++i) {
        if (i > 0) frase += ", ";
        frase += Nome(novas[i]);
    }
    if (nomes < novas.size()) frase += " e mais " + std::to_string(novas.size() - nomes) + " (no boletim)";
    return frase;
}

}
