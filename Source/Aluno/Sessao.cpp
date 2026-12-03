//
// Quem esta jogando, de cada lado do painel.
//

#include "Sessao.h"

#include "Matricula.h"

namespace Sessao {

size_t Quantos(const Modo modo) {
    switch (modo) {
        case Modo::Um:   return 1;
        case Modo::Dois: return 2;
    }
    return 1;
}

bool JaEstaEmUso(const std::vector<Dados>& sessoes, const size_t posicao,
                 const std::string& matricula) {

    // Visitante nao grava, entao nao colide com ninguem - nem consigo mesmo.
    if (matricula.empty() || matricula == Matricula::kVisitante) return false;

    for (size_t i = 0; i < sessoes.size(); ++i) {
        if (i == posicao) continue;
        if (sessoes[i].matricula == matricula) return true;
    }
    return false;
}

bool PrecisaDoTutorialDaDupla(const std::vector<Dados>& sessoes, const std::string& atividade) {
    if (sessoes.size() < 2) return false;
    bool alguemComMatricula = false;
    for (const Dados& s : sessoes) {
        if (!Matricula::Validar(s.matricula).valida) continue;   // o visitante nao conta
        if (s.progresso.Atividades().count(atividade) > 0) return false;
        alguemComMatricula = true;
    }
    return alguemComMatricula;
}

std::string ParceiroDe(const std::vector<Dados>& sessoes, const size_t posicao) {

    // So uma dupla tem parceiro.
    if (sessoes.size() != 2 || posicao >= sessoes.size()) return {};

    const std::string& outra = sessoes[1 - posicao].matricula;

    // O mesmo teste de Game::ProgressoEGravado.
    return Matricula::Validar(outra).valida ? outra : std::string{};
}

Passo Proximo(const Modo modo, const size_t posicaoQueTerminou) {
    return posicaoQueTerminou + 1 < Quantos(modo) ? Passo::OutroJogador : Passo::Jogar;
}

Volta VoltarDaMatricula(const size_t posicaoDaVez) {
    return posicaoDaVez == 0 ? Volta::Menu : Volta::JogadorAnterior;
}

} // namespace Sessao
