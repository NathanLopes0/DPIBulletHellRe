//
// O que cada professor do semestre faz no atualizar(dt) da Fase Final.
//

#pragma once

#include <string>
#include <vector>

#include "MotorDoJogo.h"
#include "../Regras/Variacao.h"

/// No segundo ato da Fase Final (MotorDoJogo.h) nada anda entre um passo do laco e o outro. O mouse traz um professor
/// das provas do semestre, e ele sobrescreve o passo - "Thiago::atualizar(dt)": enquanto esta em campo, quem poe os
/// blocos na grade e ele, com um padrao da materia dele. A linguagem e a do ato: tudo pula de casa em casa, e todo
/// bloco aparece em contorno, pelo menos um passo antes de valer.
/// Aqui ficam os padroes; quem os poe em campo e o Ferreira (FerreiraTruques.cpp e AtualizarOPasso).
namespace AulasDaFinal {

    using JogosDigitais::Campo;
    using MotorDoJogo::Casa;

    /// Um pedaco do caminho de um bloco: 'passos' passos de (dc, dl) casas; com 0, ate sair do campo.
    struct Trecho {
        int dc = 0;
        int dl = 1;
        int passos = 0;
    };
    /// Um bloco. Onde ele esta e se machuca saem so da idade dele, em passos: por isso o dt negativo o desfaz, e o de
    /// tres passos o adianta.
    struct Bloco {
        Casa onde;
        int rascunho = 1;               ///< quantos passos ele e so o contorno, parado em 'onde'
        std::vector<Trecho> caminho;    ///< e o que anda depois
        int dura = 0;                   ///< quantos passos vale antes de sumir; 0, ate sair do campo
        Casa liga;                      ///< o risco ate outro bloco, a 'liga' casas deste: a aresta da arvore
    };
    bool Valendo(const Bloco& b, int idade);
    Casa Onde(const Bloco& b, int idade);
    /// Quanto ele anda no passo seguinte a 'idade'.
    Trecho Andando(const Bloco& b, int idade);
    /// Se nao ha mais o que esperar dele: o tempo acabou, ele saiu do campo e nao volta, ou o dt negativo o desfez.
    bool Acabou(const Bloco& b, int idade, const Campo& c);
    /// O que o proprio motor poe na grade: ja nasce valendo.
    Bloco DoMotor(const MotorDoJogo::Andante& a);

    /// O que um padrao guarda de um passo para o outro.
    struct Memoria {
        int a = 0;
        int b = 0;
        bool comecou = false;
        Casa antes;                     ///< onde quem joga estava no passo anterior; na dupla, o mesmo dos dois
        std::vector<int> fila;
    };
    /// Os blocos novos do passo 'passo' (de 0 em diante) da aula do professor 'chefe', que esta na casa 'professor',
    /// com quem joga na casa 'aluno'. Um chefe sem aula, nada.
    std::vector<Bloco> NoPasso(const std::string& chefe, int passo, Casa professor, Casa aluno, Memoria& m, Variacao::Sorteio& s, const Campo& c);
    bool TemAula(const std::string& chefe);
    /// A linha de codigo da materia dele, que aparece quando ele comeca.
    const char* LemaDa(const std::string& chefe);
    /// Todos os que tem aula.
    std::vector<std::string> Quem();

    /// Onde ele entra: do lado em que quem joga nao esta - na dupla, o primeiro, a menos que o outro esteja la. E, dai em
    /// diante, um passeio devagar de um lado ao outro, na mesma linha: ele anda uma casa a cada kPassosDoPasseio, e nunca
    /// para mais perto de alguem que kLongeDeQuemJoga casas.
    constexpr int kLinhaDoProfessor = 8;
    constexpr int kPassosDoPasseio = 3;
    constexpr int kLongeDeQuemJoga = 3;
    Casa EntradaDa(const std::vector<Casa>& alunos, const Campo& c);
    Casa Passear(Casa onde, int& rumo, const std::vector<Casa>& alunos, const Campo& c);
    /// Quantos passos ele fica em campo antes de comecar: o que ja estava la ainda anda.
    constexpr int kPassosAntesDaAula = 2;
    /// Quanto resta dele, de 1 a 0, depois de levar 'levou' de 'vida' perguntas. Antes de 'minimo' passos de aula ele nao
    /// cai: da para ver o padrao inteiro. No laco, mais curto, menos.
    constexpr float kVidaDoProfessor = 60.0f;
    constexpr float kVidaNoLaco = 34.0f;
    constexpr int kMinimoDaAula = 13;
    constexpr int kMinimoNoLaco = 6;
    float RestaDele(float levou, float vida, int passos, int minimo);
}
