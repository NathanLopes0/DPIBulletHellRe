//
// A ordem das melhores notas de uma materia.
//

#pragma once

#include <string>
#include <vector>

#include "Exportacao.h"
#include "Progresso.h"
#include "../Regras/Dificuldade.h"

/// So a ordenacao; nao conhece disco, tela nem SDL.
namespace Ranking {

    struct Linha {
        int posicao = 1;            ///< 1 para o primeiro. Empate repete a posicao.
        std::string matricula;
        float nota = 0.0f;
        /// A nota extra do recorde 100 (Progresso::Marca::extra): desempata os 100. Zero no geral.
        float extra = 0.0f;

        /// Quantas materias do curso o aluno jogou.
        int materiasJogadas = 1;
    };

    /// As melhores notas de uma materia, da maior para a menor. Quem nunca jogou a materia nao
    /// entra.
    std::vector<Linha> DaMateria(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                 int materia, Dificuldade::Nivel nivel, size_t quantas = 0);

    /// A media do aluno sobre as materias contadas (os indices, como Materias::Lista::DoGeral os
    /// da), da maior para a menor. A media divide por todas as contadas, e nao pelas que o aluno
    /// jogou.
    std::vector<Linha> Geral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                             const std::vector<int>& contadas, Dificuldade::Nivel nivel, size_t quantas = 0);

    /// A posicao de uma matricula no ranking geral. Zero se ela nao jogou nada.
    int PosicaoNoGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                       const std::vector<int>& contadas, Dificuldade::Nivel nivel, const std::string& matricula);

    /// Em que posicao esta uma matricula, na lista completa da materia. Devolve 0 quando ela nao
    /// jogou.
    int PosicaoDe(const std::vector<Exportacao::FichaDeAluno>& fichas,
                  int materia, Dificuldade::Nivel nivel, const std::string& matricula);

    // ---- O ranking de duplas (requisitos-coop, D9) ----

    /// Uma linha do ranking de duplas.
    struct LinhaDeDupla {
        int posicao = 1;        ///< 1 para a primeira. Empate repete a posicao.
        std::string um;         ///< a matricula que vem antes
        std::string dois;       ///< a outra
        float nota = 0.0f;
        float extra = 0.0f;     ///< como em Linha::extra

        /// Quantas materias esta dupla jogou junta. So tem sentido no geral,
        /// pelo mesmo motivo de Linha::materiasJogadas.
        int materiasJogadas = 1;
    };

    /// As melhores notas de dupla numa materia, da maior para a menor. Sai das mesmas fichas.
    std::vector<LinhaDeDupla> DuplasDaMateria(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                              int materia, Dificuldade::Nivel nivel, size_t quantas = 0);

    /// A media das duplas sobre as materias contadas, como em Geral.
    std::vector<LinhaDeDupla> DuplasGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                          const std::vector<int>& contadas, Dificuldade::Nivel nivel,
                                          size_t quantas = 0);

    /// Em que posicao esta uma dupla, na lista completa da materia. Devolve 0 quando os dois nunca
    /// jogaram esta materia juntos.
    int PosicaoDaDupla(const std::vector<Exportacao::FichaDeAluno>& fichas, int materia,
                       Dificuldade::Nivel nivel, const std::string& um, const std::string& dois);

    /// A posicao de uma dupla no geral. Zero se eles nunca jogaram juntos.
    int PosicaoDaDuplaNoGeral(const std::vector<Exportacao::FichaDeAluno>& fichas,
                              const std::vector<int>& contadas, Dificuldade::Nivel nivel,
                              const std::string& um, const std::string& dois);

    // ---- O ranking de semestres (requisitos-semestre.md, S9) ----

    /// Uma linha do ranking de semestres: o melhor semestre de cada aluno (Progresso::MelhorSemestre).
    struct LinhaDeSemestre {
        int posicao = 1;        ///< 1 para o primeiro. Empate (as mesmas aprovadas e o mesmo CR) repete.
        std::string matricula;
        RecordeDoSemestre::Marca marca;
    };
    /// Os melhores semestres, do melhor para o pior (RecordeDoSemestre::Melhor). Quem nunca terminou um
    /// nao entra, nem a marca de uma sequencia de provas mais velha que a do primeiro: elas nao se
    /// comparam.
    std::vector<LinhaDeSemestre> DeSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas, size_t quantas = 0);
    /// Em que posicao esta uma matricula no ranking de semestres. Zero se ela nunca terminou um.
    int PosicaoNosSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas, const std::string& matricula);

    /// O mesmo para as duplas, a parte: um semestre a dois nao se compara com um sozinho. As duas matriculas
    /// na ordem de LinhaDeDupla; a dupla aparece uma vez, com o melhor semestre dela nas duas fichas, e quem
    /// jogou com um visitante fica fora.
    struct LinhaDeSemestreEmDupla {
        int posicao = 0;
        std::string um;
        std::string dois;
        RecordeDoSemestre::Marca marca;
    };
    std::vector<LinhaDeSemestreEmDupla> DuplasNosSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas,
                                                           size_t quantas = 0);
    /// A posicao de uma dupla. Zero se os dois nunca terminaram um semestre juntos.
    int PosicaoDaDuplaNosSemestres(const std::vector<Exportacao::FichaDeAluno>& fichas, const std::string& um,
                                   const std::string& dois);

    // ---- As listas ----

    /// Uma lista: o modo e o nivel em que as notas foram feitas; ou a dos melhores semestres daquele
    /// modo, em que o nivel nao conta.
    struct Lista {
        Progresso::Modo modo;
        Dificuldade::Nivel nivel;
        bool semestre = false;
    };

    /// As quatro das notas, na ordem das abas da tela: primeiro os dois niveis do solo,
    /// depois os da dupla.
    constexpr Lista kListas[] = {
        {Progresso::Modo::Solo,  Dificuldade::Nivel::Normal},
        {Progresso::Modo::Solo,  Dificuldade::Nivel::Dificil},
        {Progresso::Modo::Dupla, Dificuldade::Nivel::Normal},
        {Progresso::Modo::Dupla, Dificuldade::Nivel::Dificil},
    };
    constexpr int kQuantasListas = static_cast<int>(sizeof(kListas) / sizeof(kListas[0]));

    /// As abas da tela: as quatro das notas, se 'dasNotas', e depois as duas dos semestres (sozinho e em
    /// dupla), se 'dosSemestres'.
    std::vector<Lista> Abas(bool dasNotas, bool dosSemestres);

    /// "Normal", "Dificil", "Normal em dupla", "Dificil em dupla" - com o i
    /// agudo, em UTF-8. As dos semestres: "Semestre" e "Semestre em dupla".
    std::string NomeDaLista(Lista l);

    /// A posicao da lista de um modo e nivel em kListas.
    int IndiceDaLista(Progresso::Modo modo, Dificuldade::Nivel nivel);

    /// A aba 'passo' depois da 'atual', entre 'quantas', dando a volta nas pontas.
    int MoverLista(int atual, int passo, int quantas = kQuantasListas);
}
