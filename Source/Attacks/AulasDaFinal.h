//
// O que cada professor do semestre faz no atualizar(dt) da Fase Final.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "MotorDoJogo.h"
#include "../Regras/Variacao.h"

/// No segundo ato da Fase Final (MotorDoJogo.h) nada anda entre um passo do laco e o outro. O mouse traz um professor
/// das provas do semestre, e ele sobrescreve o passo - "Thiago::atualizar(dt)": enquanto esta em campo, quem poe os
/// blocos na grade e ele, com um padrao da materia dele. A linguagem e a do ato: tudo pula de casa em casa, e todo
/// bloco aparece em contorno, pelo menos um passo antes de valer.
/// E o mouse nao para: de tempos em tempos vem outro, e quem nao derruba o que ja esta la fica com os dois, ou com tres,
/// cada um com os blocos de uma cor. Cada aula deixa por onde passar; juntas, quem garante isso e ComSaida.
/// Aqui ficam os padroes; quem os poe em campo e o Ferreira (FerreiraProfessores.cpp e AtualizarOPasso).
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

    // ---- Mais de um ----

    /// Quantos cabem em campo. Com ele cheio, o que o pico de dt traz tira o mais antigo.
    constexpr std::size_t kDeUmaVez = 3;
    /// De quantos em quantos passos vem outro. O pico tambem traz um: antes dele, por kAntesDoPico segundos, ninguem mais
    /// entra, nem depois de kUltimoProfessor do ato.
    constexpr int kEntreProfessores = 8;
    constexpr float kAntesDoPico = 1.9f;
    constexpr float kUltimoProfessor = 36.0f;
    bool VemOutro(int passosDesdeOUltimo, std::size_t emCampo, float te);
    /// No laco eles vem mais depressa, e na segunda volta mais ainda; e, sem ninguem em campo, na hora - se ainda faltarem
    /// kCabeNoLaco segundos do trecho, em que da para o derrubar.
    constexpr std::array<int, 2> kEntreProfessoresNoLaco = {6, 4};
    constexpr float kCabeNoLaco = 2.4f;
    bool VemOutroNoLaco(int passosDesdeOUltimo, std::size_t emCampo, int volta, float falta);

    /// Cada um dos que estao em campo tem uma vaga, de 0 em diante, e os blocos dele a cara dela, uma por cor; os que
    /// ninguem sobrescreveu sao do motor.
    constexpr int kDoMotor = -1;
    const char* CaraDaVaga(int vaga);

    /// Um bloco que ja esta na grade, e a idade dele.
    struct NaGrade {
        const Bloco* b;
        int idade;
    };
    /// O pico de dt: por 'parado' casas de quem anda nada se mexe, e o passo seguinte vale 'vale', mais ou menos que um.
    /// Enquanto o laco trava da para andar kParadoNoPico, a metade do que se anda.
    struct Pulo {
        int parado = 0;
        int vale = 1;
        /// A idade do que agora tem 'idade', 'passo' passos adiante.
        [[nodiscard]] int Idade(const int idade, const int passo) const { return passo <= parado ? idade : idade + vale + passo - parado - 1; }
    };
    constexpr int kParadoNoPico = 3;
    /// Por onde passar nos proximos kAdiante passos, andando metade do que se anda: duas casas de largura - a que ele diz
    /// e a da direita dela -, uma por passo, abaixo dos professores. E o caminho que esbarra em menos blocos, e,
    /// entre os iguais, o que anda menos e fica mais perto da coluna 'quer', se houver uma.
    constexpr int kAdiante = 22;
    std::vector<Casa> Caminho(const std::vector<NaGrade>& naGrade, Casa aluno, const Campo& c, const Pulo& pulo = {}, int quer = -1);
    /// Cada aula deixa por onde passar, mas duas juntas podem fechar o caminho. Antes de os 'novos' entrarem procura-se o
    /// de cada um dos que jogam, por entre o que ja esta na grade e esbarrando em menos deles; e os que ainda assim ficam
    /// no meio dele nao entram. Se ja ha por onde ir, entram todos.
    std::vector<Bloco> ComSaida(std::vector<Bloco> novos, const std::vector<NaGrade>& naGrade, const std::vector<Casa>& alunos, const Campo& c);
    /// O pico adianta ou atrasa tudo de uma vez, e o caminho de antes pode nao valer mais: quais dos que estao na grade
    /// fechariam o de alguem, por posicao em 'naGrade'. Quase sempre, nenhum.
    std::vector<std::size_t> QuemFecha(const std::vector<NaGrade>& naGrade, const std::vector<Casa>& alunos, const Campo& c, const Pulo& pulo);

    /// Onde ele entra: do lado em que quem joga nao esta - na dupla, o primeiro, a menos que o outro esteja la -, ou onde
    /// houver lugar entre os 'outros' professores. E, dai em diante, um passeio devagar de um lado ao outro, na mesma
    /// linha: ele anda uma casa a cada kPassosDoPasseio, nunca para mais perto de alguem que kLongeDeQuemJoga casas, e da
    /// meia-volta antes de esbarrar noutro.
    constexpr int kLinhaDoProfessor = 8;
    constexpr int kPassosDoPasseio = 3;
    constexpr int kLongeDeQuemJoga = 3;
    constexpr int kEntreEles = 4;
    Casa EntradaDa(const std::vector<Casa>& alunos, const Campo& c, const std::vector<Casa>& outros = {});
    Casa Passear(Casa onde, int& rumo, const std::vector<Casa>& alunos, const Campo& c, const std::vector<Casa>& outros = {});
    /// Quantos passos ele fica em campo antes de comecar: o que ja estava la ainda anda.
    constexpr int kPassosAntesDaAula = 2;
    /// Quanto resta dele, de 1 a 0, depois de levar 'levou' de 'vida' perguntas. Antes de 'minimo' passos de aula ele nao
    /// cai: da para ver o padrao inteiro. No laco, mais curto, menos.
    constexpr float kVidaDoProfessor = 45.0f;
    constexpr float kVidaNoLaco = 34.0f;
    constexpr int kMinimoDaAula = 13;
    constexpr int kMinimoNoLaco = 6;
    float RestaDele(float levou, float vida, int passos, int minimo);
}
