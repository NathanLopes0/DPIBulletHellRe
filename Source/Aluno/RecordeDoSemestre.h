//
// O recorde do Modo Semestre: o melhor semestre do aluno e as mencoes dele.
//

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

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

    // ---- As mencoes do semestre ----
    // As das materias (Mencoes.h) sao de cada materia; estas sao do semestre inteiro, e a ficha guarda
    // as chaves das ganhas ("mencoesDoSemestre").

    enum class Mencao {
        Concluido,       ///< passou nas provas todas
        Distincao,       ///< concluido com CR de kCRDaDistincao para cima
        UmAprendizado,   ///< concluido com um aprendizado so, ou nenhum
        // ---- Pela build ----
        TurmaFechada,    ///< fechou o combo de uma classe, mesmo sem concluir
        TudoSeConecta,   ///< concluido com kConexoes conexoes ativas
        PassouRaspando,  ///< concluido com o combo de raspao
        CacaDecimos,     ///< concluido com o combo de Ponto Extra
        // ---- Pelo desafio ----
        Autodidata,      ///< concluido sem pegar nenhuma carta
        DosSonhos,       ///< concluido com kNotaDosSonhos ou mais em todas as provas
        EuRecupero,      ///< concluido depois de ir mal na primeira prova (Jeito::FoiMalNaPrimeira)
        // ---- Pela graca ----
        EmGrupo,         ///< concluido em dupla
        Indecise,        ///< usou todas as trocas de carta do semestre, mesmo reprovando na ultima prova
        Estilo,          ///< concluido usando um cosmetico
        LookCompleto,    ///< concluido usando um cosmetico em cada lugar da personagem (Cosmeticos::NaPersonagem)
        // ---- A versao dourada da TurmaFechada: o mesmo broche, noutra cor ----
        TurmaDourada,    ///< fechou o combo das kClasses classes, somando os semestres
    };
    constexpr std::array<Mencao, 15> kTodas{
        Mencao::Concluido,      Mencao::Distincao,   Mencao::UmAprendizado, Mencao::TurmaFechada, Mencao::TudoSeConecta,
        Mencao::PassouRaspando, Mencao::CacaDecimos, Mencao::Autodidata,    Mencao::DosSonhos,    Mencao::EuRecupero,
        Mencao::EmGrupo,        Mencao::Indecise,    Mencao::Estilo,        Mencao::LookCompleto, Mencao::TurmaDourada};
    /// Os broches do boletim, na ordem de kTodas: um por mencao, menos a dourada, que e a cor de outro.
    constexpr std::size_t kBroches = kTodas.size() - 1;

    constexpr float kCRDaDistincao = 90.0f;
    constexpr float kNotaDosSonhos = 90.0f;
    /// Ir mal na primeira prova: passar com menos que isto, ou precisar da Prova Substitutiva nela.
    constexpr float kNotaRuim = 70.0f;
    constexpr int kConexoes = 3;
    /// Os lugares de cosmetico na personagem (Cosmeticos::NaPersonagem).
    constexpr int kLugaresDoLook = 5;

    /// As classes dos aprendizados, na ordem de Aprendizados::Tipo: as chaves na ficha ("classesFechadas").
    constexpr std::array<const char*, 6> kClasses{"tiro", "raspao", "defesa", "campo", "pontoExtra", "foco"};
    constexpr std::size_t kRaspao = 1;
    constexpr std::size_t kPontoExtra = 4;

    /// Como o semestre foi jogado: o que as mencoes perguntam e a Marca nao guarda.
    struct Jeito {
        std::vector<float> notas;              ///< a de cada prova, na ordem
        bool refezAPrimeira = false;           ///< a Prova Substitutiva foi gasta na primeira prova
        std::array<bool, kClasses.size()> fechou{};   ///< o combo de cada classe, na ordem de kClasses
        int conexoes = 0;                      ///< as ativas no fim, com as da dupla
        bool emDupla = false;
        bool usouAsTrocas = false;             ///< todas as trocas de todas as escolhas do semestre
        int cosmeticos = 0;                    ///< em quantos lugares ele usa algum
        int naPersonagem = 0;                  ///< e em quantos deles na personagem

        [[nodiscard]] bool FoiMalNaPrimeira() const;
    };

    /// As que este semestre ganhou, na ordem de kTodas. A dourada soma semestres: quem a da e o Progresso.
    std::vector<Mencao> Ganhas(const Marca& m, const Jeito& jeito = {});

    /// A chave na ficha: "concluido", "distincao", "umAprendizado", "turmaFechada"...
    const char* Chave(Mencao m);
    /// A mencao dessa chave; vazio se nenhuma tem esse nome.
    std::optional<Mencao> PelaChave(const std::string& chave);
    /// O nome, para a frase do fim e o broche: "Semestre Concluído", "Turma Fechada"...
    const char* Nome(Mencao m);
    /// Como se ganha, numa frase curta.
    const char* ComoGanhar(Mencao m);

    /// O que falta para a dourada, com as classes ja fechadas: "Para a versão dourada, falta fechar: campo, defesa."
    std::string FaltaParaADourada(const std::set<std::string>& fechadas);

    /// A frase do fim do semestre: "Novo recorde de semestre! Nova menção: Semestre Concluído". Vazio
    /// sem recorde e sem mencao nova. Com mais de kNomesNaFrase, as outras viram conta: "e mais 2 (no boletim)".
    constexpr std::size_t kNomesNaFrase = 3;
    std::string FraseDoFim(bool recorde, const std::vector<Mencao>& novas);
}
