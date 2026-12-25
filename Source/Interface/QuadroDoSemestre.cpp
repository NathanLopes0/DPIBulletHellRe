//
// O que a tela do semestre diz.
//

#include "QuadroDoSemestre.h"

#include <algorithm>
#include <cmath>

#include "../Aluno/Boletim.h"
#include "../Curso/Aprendizados/Combos.h"
#include "../Curso/Aprendizados/Conexoes.h"

namespace QuadroDoSemestre {

namespace {
    /// "INF 340": o nome curto da materia da prova 'prova', ou "?" sem ela.
    std::string NomeDa(const Semestre::Andamento& a, const Materias::Lista& materias, const int prova) {
        if (prova < 0 || prova >= static_cast<int>(a.Provas().size())) return "?";
        const Materias::Materia* m = materias.Por(a.Provas()[static_cast<size_t>(prova)].materia);
        return m ? m->nome : "?";
    }

    /// "340": so o numero dela, o fim do nome curto.
    std::string NumeroDa(const Semestre::Andamento& a, const Materias::Lista& materias, const int prova) {
        const std::string nome = NomeDa(a, materias, prova);
        const std::size_t espaco = nome.rfind(' ');
        return espaco == std::string::npos ? nome : nome.substr(espaco + 1);
    }

    std::string NomeCompletoDa(const Semestre::Andamento& a, const Materias::Lista& materias, const int prova) {
        if (prova < 0 || prova >= static_cast<int>(a.Provas().size())) return "";
        const Materias::Materia* m = materias.Por(a.Provas()[static_cast<size_t>(prova)].materia);
        return m ? m->nomeCompleto : "";
    }

    /// "INF 340 (Banco de Dados)": o nome curto e o inteiro.
    std::string NomeInteiro(const Materias::Materia& m) {
        return m.nomeCompleto.empty() ? m.nome : m.nome + " (" + m.nomeCompleto + ")";
    }

    /// "overclock, árvore de busca, compilação (combo)", na ordem do caderno.
    std::string Itens(const Aprendizados::Caderno& caderno) {
        std::string itens;
        for (const Aprendizados::Id id : caderno.Itens()) {
            if (!itens.empty()) itens += ", ";
            itens += Aprendizados::Da(id).nome;
            // O combo veio junto com a terceira da classe, sem carta (S12).
            if (Aprendizados::Combos::E(id)) itens += " (combo)";
        }
        return itens;
    }

    /// As conexoes do caderno, com as pecas de cada uma ou so com o nome.
    std::string LinhaDasConexoes(const Aprendizados::Caderno& caderno, const bool comAsPecas) {
        const std::vector<Aprendizados::Conexao> conexoes = Aprendizados::Conexoes::Ativas(caderno);
        if (conexoes.empty()) return "";
        std::string linha = conexoes.size() == 1 ? "Conexão: " : "Conexões: ";
        for (size_t k = 0; k < conexoes.size(); ++k) {
            const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(conexoes[k]);
            if (k > 0) linha += ", ";
            linha += d.nome;
            if (comAsPecas && conexoes.size() <= 2) linha += " (" + Aprendizados::Da(d.a).nome + " + " + Aprendizados::Da(d.b).nome + ")";
        }
        return linha + ".";
    }

    /// O nome da peca da conexao que nao e a 'carta'.
    std::string NomeDoPar(const Aprendizados::Conexoes::Descricao& d, const Aprendizados::Id carta) {
        return Aprendizados::Da(d.a == carta ? d.b : d.a).nome;
    }
}

std::vector<Celula> Grade(const Semestre::Andamento& a, const Materias::Lista& materias) {
    std::vector<Celula> grade;
    for (int prova = 0; prova < static_cast<int>(a.Provas().size()); ++prova) {
        Celula c;
        c.estado = EstadoDa(a, prova);
        const bool feita = c.estado == Estado::Aprovada || c.estado == Estado::Reprovada;
        c.texto = feita ? Boletim::Nota(a.Notas()[static_cast<size_t>(prova)]) : NumeroDa(a, materias, prova);
        c.dificil = a.Provas()[static_cast<size_t>(prova)].nivel == Dificuldade::Nivel::Dificil;
        grade.push_back(std::move(c));
    }
    return grade;
}

std::vector<Anotacao> Anotacoes(const Aprendizados::Caderno& caderno) {
    std::vector<Anotacao> anotacoes;
    for (const Aprendizados::Id id : caderno.Itens()) anotacoes.push_back({Aprendizados::Da(id).curto, id});
    return anotacoes;
}

std::string Caderno(const Aprendizados::Caderno& caderno) {
    if (caderno.Vazio()) return "Cada prova aprovada vale um aprendizado.";
    return "Aprendizados: " + Itens(caderno) + ".";
}

std::string Conexoes(const Aprendizados::Caderno& caderno) { return LinhaDasConexoes(caderno, true); }

std::string Nomes(const std::vector<Aprendizados::Conexao>& conexoes) {
    std::string nomes;
    for (size_t k = 0; k < conexoes.size(); ++k) {
        if (k > 0) nomes += k + 1 == conexoes.size() ? " e " : ", ";
        nomes += Aprendizados::Conexoes::Da(conexoes[k]).nome;
    }
    return nomes;
}

std::string Plano(const Aprendizados::Caderno& caderno, const Aprendizados::Id carta, const std::vector<std::string>& aFrente,
                  const Materias::Lista& materias, const std::size_t quantas, const std::string& parceiro) {
    const std::vector<Aprendizados::Conexao> prepara = Aprendizados::Conexoes::Prepara(caderno, carta, aFrente);
    std::string linha;
    std::size_t ditas = 0;
    for (const std::string& materia : aFrente) {
        for (const Aprendizados::Conexao c : prepara) {
            const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(c);
            const Aprendizados::Descricao& par = Aprendizados::Da(d.a == carta ? d.b : d.a);
            if (par.materia != materia || ditas >= quantas) continue;
            const Materias::Materia* m = materias.Por(materias.IndiceDe(materia));
            linha += (ditas++ == 0 ? "Pode virar conexão: " : "; ") + d.nome +
                     (parceiro.empty() ? ", com " : ", se você ou " + parceiro + " pegar ") + par.nome + " (" + (m ? m->nome : materia) + ")";
        }
    }
    return linha.empty() ? linha : linha + ".";
}

std::string Plano(const Semestre::Andamento& a, const std::size_t quem, const Aprendizados::Id carta,
                  const std::vector<std::string>& aFrente, const Materias::Lista& materias) {
    const Aprendizados::Caderno* parceiro = a.DoParceiro(quem);
    const bool dosDois = parceiro && !parceiro->Tem(carta);
    return Plano(a.Caderno(quem), carta, aFrente, materias, parceiro ? 1 : 2, dosDois ? NomeDoAluno(1 - quem) : "");
}

std::string Caderno(const Semestre::Andamento& a, const std::size_t quem) {
    const Aprendizados::Caderno& dele = a.Caderno(quem);
    if (a.Alunos() == 1) return Caderno(dele);
    return NomeDoAluno(quem) + ": " + (dele.Vazio() ? "nenhum aprendizado ainda" : Itens(dele)) + ".";
}

std::string Conexoes(const Semestre::Andamento& a, const std::size_t quem) {
    std::string linha = LinhaDasConexoes(a.Caderno(quem), a.Alunos() == 1);
    const Aprendizados::Caderno* parceiro = a.DoParceiro(quem);
    if (!parceiro) return linha;
    const std::vector<Aprendizados::Conexao> juntos = Aprendizados::Conexoes::EntreOsDois(a.Caderno(quem), *parceiro);
    if (juntos.empty()) return linha;
    if (!linha.empty()) linha += " ";
    return linha + "Com " + NomeDoAluno(1 - quem) + ": " + Nomes(juntos) + ".";
}

std::string NomeDoAluno(const std::size_t quem) { return "J" + std::to_string(quem + 1); }

std::string EtiquetaDasConexoes(const std::vector<Aprendizados::Conexao>& minhas,
                                const std::vector<Aprendizados::Conexao>& comOParceiro, const std::size_t parceiro) {
    const std::string com = " COM " + NomeDoAluno(parceiro);
    const std::size_t todas = minhas.size() + comOParceiro.size();
    if (todas == 0) return "";
    if (comOParceiro.empty()) {
        return todas == 1 ? "ATIVA CONEXÃO: " + Aprendizados::Conexoes::Da(minhas.front()).nome : "ATIVA " + std::to_string(todas) + " CONEXÕES";
    }
    if (minhas.empty()) {
        return todas == 1 ? "CONEXÃO" + com + ": " + Aprendizados::Conexoes::Da(comOParceiro.front()).nome
                          : std::to_string(todas) + " CONEXÕES" + com;
    }
    return "ATIVA " + std::to_string(todas) + " CONEXÕES, " + std::to_string(comOParceiro.size()) + com;
}

std::string ComOParceiro(const Aprendizados::Id carta, const std::vector<Aprendizados::Conexao>& conexoes,
                         const std::size_t parceiro) {
    if (conexoes.empty()) return "";
    const std::string outro = NomeDoAluno(parceiro);
    if (conexoes.size() > 1) return "CONEXÕES COM " + outro + ": " + Nomes(conexoes) + ".";
    const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(conexoes.front());
    return "CONEXÃO COM " + outro + ", " + d.nome + " (" + NomeDoPar(d, carta) + " de " + outro + "): " + d.linha;
}

std::string Convite(const Aprendizados::Id carta, const std::vector<Aprendizados::Conexao>& conexoes,
                    const std::size_t parceiro) {
    if (conexoes.empty()) return "";
    const std::string comeco = NomeDoAluno(parceiro) + " pode pegar " + Aprendizados::Da(carta).nome + ": conecta com ";
    if (conexoes.size() > 1) return comeco + "as suas cartas (" + Nomes(conexoes) + ").";
    const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(conexoes.front());
    return comeco + "a sua carta " + NomeDoPar(d, carta) + " (" + d.nome + ").";
}

std::string Aprovacoes(const int n) {
    return std::to_string(n) + (n == 1 ? " aprovação" : " aprovações");
}

std::string Titulo(const Semestre::Andamento& a) {
    if (!a.Acabou()) return "SEMESTRE";
    if (a.Concluido()) return "SEMESTRE CONCLUÍDO";
    if (a.Trancado()) return "SEMESTRE TRANCADO";
    return "FIM DO SEMESTRE";
}

std::string DaFaixa(const int prova, const int quantas) {
    if (prova <= 0) return "MODO SEMESTRE";
    return "CONTINUAR O SEMESTRE: PROVA " + std::to_string(prova) + " DE " + std::to_string(quantas);
}

std::string Guardado() {
    return "Semestre guardado: dá para sair agora e voltar nesta prova. No meio dela, não.";
}

std::string Subtitulo(const Semestre::Andamento& a, const Materias::Lista& materias) {
    const int total = static_cast<int>(a.Provas().size());
    const std::string cr = "CR " + Boletim::Nota(a.CR());
    if (!a.Acabou()) {
        const int k = a.Feitas();
        const std::string completo = NomeCompletoDa(a, materias, k);
        const std::string qual = NomeDa(a, materias, k) + (completo.empty() ? "" : ", " + completo);
        if (k == 0 && !a.NaSubstitutiva()) return std::to_string(total) + " matérias seguidas. A primeira: " + qual + ".";
        return "Prova " + std::to_string(k + 1) + " de " + std::to_string(total) + (a.NaSubstitutiva() ? ", a substitutiva: " : ": ") +
               qual + "." + (k == 0 ? "" : "  " + cr + " até aqui.");
    }
    if (a.Concluido()) return std::to_string(total) + " de " + std::to_string(total) + ", com " + cr + ".";
    if (a.Trancado()) {
        if (a.Feitas() == 0) return "Trancado antes da primeira prova.";
        return "Trancado depois de " + std::to_string(a.Feitas()) + (a.Feitas() == 1 ? " prova" : " provas") +
               ": " + Aprovacoes(a.Aprovadas()) + ", " + cr + ".";
    }
    const int reprovada = a.Feitas() - 1;
    return NomeDa(a, materias, reprovada) + " ficou abaixo de 60, na prova " + std::to_string(reprovada + 1) +
           ": " + Aprovacoes(a.Aprovadas()) + ", " + cr + ".";
}

std::string Regra(const Semestre::Andamento& a) {
    if (a.NaSubstitutiva()) return "É a Prova Substitutiva: reprovar de novo encerra o semestre.";
    if (!a.TemSubstitutiva()) return "Reprovar numa matéria encerra o semestre.";
    return std::string("Reprovar nesta prova ainda não encerra o semestre: ") + (a.Alunos() > 1 ? "vocês têm" : "você tem") +
           " a Prova Substitutiva.";
}

Estado EstadoDa(const Semestre::Andamento& a, const int prova) {
    const int feitas = a.Feitas();
    if (prova < feitas) {
        return a.Notas()[static_cast<size_t>(prova)] >= Progresso::kNotaDeAprovacao ? Estado::Aprovada
                                                                                      : Estado::Reprovada;
    }
    if (a.Acabou()) return Estado::Fora;
    return prova == feitas ? Estado::DaVez : Estado::Futura;
}

std::string FimDoCartao(const Semestre::Andamento& a, const int prova) {
    switch (EstadoDa(a, prova)) {
        case Estado::Aprovada:
        case Estado::Reprovada:
            return Boletim::Nota(a.Notas()[static_cast<size_t>(prova)]);
        case Estado::DaVez:
            return a.NaSubstitutiva() ? "DE NOVO" : "PRÓXIMA";
        case Estado::Fora:
            return "-";
        case Estado::Futura:
            break;
    }
    return "";
}

std::string DaEscolha(const Semestre::Andamento& a, const Materias::Lista& lista, const std::vector<std::string>& materias) {
    const bool emDupla = a.Alunos() > 1;
    if (const Semestre::Prova* prova = a.ProvaDaEscolha()) {
        const Materias::Materia* m = lista.Por(prova->materia);
        const std::string qual = m ? NomeInteiro(*m) : "?";
        return emDupla ? "Aprovades em " + qual + ": o que cada pessoa leva para as próximas provas?"
                       : "Aprovade em " + qual + ": o que você leva para as próximas provas?";
    }

    // Os que escolhem agora: na dupla, so um dos dois pode ter o Veterano, ou mais de um poder dele.
    std::vector<std::size_t> quemEscolhe;
    for (std::size_t quem = 0; quem < std::min(materias.size(), a.Alunos()); ++quem) {
        if (!materias[quem].empty()) quemEscolhe.push_back(quem);
    }
    if (quemEscolhe.empty()) return emDupla ? "O que cada pessoa leva para as provas?" : "O que você leva para as provas?";
    if (quemEscolhe.size() > 1) return "Veterane: o que cada pessoa lembra de uma matéria que já cursou?";
    const std::size_t quem = quemEscolhe.front();
    const Materias::Materia* m = lista.Por(lista.IndiceDe(materias[quem]));
    const int poderes = a.Melhorias(quem).poderes;
    std::string linha = "Veterane";
    if (poderes > 1) linha += " (" + std::to_string(a.PoderesDoVeterano(quem) + 1) + " de " + std::to_string(poderes) + ")";
    linha += emDupla ? ": J" + std::to_string(quem + 1) + " já cursou " : ": você já cursou ";
    return linha + (m ? NomeInteiro(*m) : materias[quem]) + ". O que lembra dela?";
}

std::string Trocas(const int quantas, const int daMonitoria) {
    std::string linha = quantas == 1 ? "Resta 1 troca" : "Restam " + std::to_string(quantas) + " trocas";
    if (daMonitoria >= quantas) linha += ", da Monitoria";
    else if (daMonitoria > 0) linha += ", " + std::to_string(daMonitoria) + " delas da Monitoria";
    return linha + ".";
}

bool EscolheSozinha(const bool arcade, const float segundosNaTela) {
    return arcade && segundosNaTela >= kTempoDaEscolha;
}

bool TempoAcabando(const float segundosNaTela) { return kTempoDaEscolha - segundosNaTela <= kTempoAcabando; }

std::string TempoDaEscolha(const float segundosNaTela) {
    // Para cima: o zero so aparece quando o tempo acabou mesmo.
    const int faltam = static_cast<int>(std::ceil(std::max(0.0f, kTempoDaEscolha - segundosNaTela)));
    const int segundos = faltam % 60;
    return "Tempo: " + std::to_string(faltam / 60) + (segundos < 10 ? ":0" : ":") + std::to_string(segundos);
}

}
