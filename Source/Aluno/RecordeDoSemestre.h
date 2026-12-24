//
// O recorde do Modo Semestre: o melhor semestre do aluno e as mencoes dele.
//

#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "HorasDoSemestre.h"

/// O que a ficha guarda do semestre (requisitos-semestre.md, S9; versao 13 da ficha). Puro: nao
/// conhece o andamento do semestre (Curso/Semestre.h), disco nem SDL - quem monta a marca e o Game,
/// no fim do semestre.
namespace RecordeDoSemestre {

    /// Um semestre que acabou.
    struct Marca {
        int provas = 0;        ///< as feitas, a reprovada inclusive
        int aprovadas = 0;
        float cr = 0.0f;       ///< Semestre::Andamento::CR
        bool concluido = false;
        std::string quando;    ///< "2026-12-22 14:30:00"
        /// O caderno do aluno no fim, como o --aprendizados o escreve ("arvore,overclock"); vazio sem nenhum.
        std::string aprendizados;
        /// As melhorias que ele tinha ao comecar o semestre (HorasDoSemestre.h); em dupla, as dos dois
        /// (AsMaiores). Com alguma, o ranking o marca. A marca que nao diz e de antes delas, e nao tinha nenhuma.
        HorasDoSemestre::Niveis melhorias;
        /// Em dupla, a matricula de quem jogou junto; vazia com um visitante. Sozinho, vazia.
        std::string parceiro;
        /// De que sequencia de provas ele e (Semestre::Regras::sequencia). A marca que nao diz e da
        /// primeira, a de antes de as provas ficarem mais dificeis.
        int sequencia = 1;
    };

    /// 'a' passa 'b': mais provas aprovadas e, no empate, o CR maior. Empate inteiro nao passa: o
    /// recorde de antes fica. So se compara a mesma sequencia de provas; entre duas, passa a mais
    /// nova, com qualquer nota: a dificuldade de antes nao vale mais como recorde.
    bool Melhor(const Marca& a, const Marca& b);

    /// Quantos aprendizados a marca juntou (as chaves de 'aprendizados').
    int QuantosAprendizados(const Marca& m);

    /// O que vai ao lado do CR no ranking: " *" no semestre feito com alguma melhoria, que ajuda quem a tem, e
    /// nada nos outros. A legenda sai junto da lista em que ha algum.
    const char* Asterisco(const Marca& m);
    constexpr const char* kLegendaDoAsterisco = "* com melhorias";

    // ---- As mencoes do semestre ----
    // As das materias (Mencoes.h) sao de cada materia; estas sao do semestre inteiro, e a ficha guarda
    // as chaves das ganhas ("mencoesDoSemestre").

    enum class Mencao {
        Concluido,       ///< passou nas provas todas
        Distincao,       ///< concluido com CR de kCRDaDistincao para cima
        UmAprendizado,   ///< concluido com um aprendizado so, ou nenhum
    };
    constexpr std::array<Mencao, 3> kTodas{Mencao::Concluido, Mencao::Distincao, Mencao::UmAprendizado};
    constexpr float kCRDaDistincao = 90.0f;

    /// As que este semestre ganhou, na ordem de kTodas.
    std::vector<Mencao> Ganhas(const Marca& m);

    /// A chave na ficha: "concluido", "distincao", "umAprendizado".
    const char* Chave(Mencao m);
    /// A mencao dessa chave; vazio se nenhuma tem esse nome.
    std::optional<Mencao> PelaChave(const std::string& chave);
    /// O nome, para a frase do fim: "semestre concluído", "com distinção", "com um aprendizado só".
    const char* Nome(Mencao m);

    /// A frase do fim do semestre: "Novo recorde de semestre! Nova menção: semestre concluído". Vazio
    /// sem recorde e sem mencao nova.
    std::string FraseDoFim(bool recorde, const std::vector<Mencao>& novas);
}
