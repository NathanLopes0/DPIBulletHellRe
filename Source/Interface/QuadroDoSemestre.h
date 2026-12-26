//
// O que a tela do semestre diz: o titulo, a linha de baixo dele e o cartao de cada prova.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../Curso/Aprendizados/Conexoes.h"
#include "../Curso/Materias.h"
#include "../Curso/Semestre.h"

/// Os textos da tela entre as provas e da tela do fim do semestre (TelaDoSemestre), sem SDL: o que
/// a cena desenha sai daqui, e os testes leem o mesmo.
namespace QuadroDoSemestre {

    /// "SEMESTRE" enquanto ele corre; no fim, "SEMESTRE CONCLUÍDO" (todas aprovadas), "FIM DO
    /// SEMESTRE" (reprovou numa) ou "SEMESTRE TRANCADO" (desistiu).
    std::string Titulo(const Semestre::Andamento& a);

    /// O titulo da faixa do modo, na tela de dificuldade: "MODO SEMESTRE" - ou, com um semestre guardado na prova
    /// 'prova' (1, 2, 3...) de 'quantas', "CONTINUAR O SEMESTRE: PROVA 4 DE 8". Zero, sem nenhum.
    std::string DaFaixa(int prova, int quantas);

    /// A linha de baixo do titulo: a materia da vez, "INF 250 - Organização de Computadores"; no fim, como acabou.
    std::string Subtitulo(const Semestre::Andamento& a, const Materias::Lista& materias);

    /// A regra do modo, embaixo dos cartoes, enquanto ele corre: reprovar encerra o semestre. Vazia na prova que a
    /// Prova Substitutiva ainda alcanca (HorasDoSemestre.h): quem reprova nela ve a substitutiva chegar
    /// (SubstitutivaChega.h).
    std::string Regra(const Semestre::Andamento& a);

    /// Como esta a prova 'prova' (0, 1, 2...), para o cartao dela.
    enum class Estado {
        Aprovada,    ///< feita, com 60 ou mais
        Reprovada,   ///< feita, abaixo de 60: o semestre acabou nela
        DaVez,       ///< a proxima a fazer
        Futura,      ///< ainda vem
        Fora,        ///< o semestre acabou antes dela
    };
    Estado EstadoDa(const Semestre::Andamento& a, int prova);

    /// A ultima linha do cartao: a nota da feita, "PRÓXIMA" na da vez - "DE NOVO" na substitutiva -, "-" na
    /// que ficou de fora e nada na que ainda vem.
    std::string FimDoCartao(const Semestre::Andamento& a, int prova);

    /// "1 aprovação", "3 aprovações".
    std::string Aprovacoes(int n);

    /// A linha dos aprendizados: "Aprendizados: overclock, árvore de busca."; sem nenhum, o que se
    /// ganha.
    std::string Caderno(const Aprendizados::Caderno& caderno);
    /// A linha das conexoes que o caderno fecha, com as duas pecas de cada (Aprendizados::Conexoes):
    /// "Conexão: desvio 301 (301 + guardrails)."; vazia sem nenhuma.
    /// Com tres ou mais, so os nomes: as pecas nao cabem na linha.
    std::string Conexoes(const Aprendizados::Caderno& caderno);
    /// Os nomes das 'conexoes': "desvio 301", "desvio 301 e retry", "a, b e c".
    std::string Nomes(const std::vector<Aprendizados::Conexao>& conexoes);
    /// Com que cartas das provas 'aFrente' (os codigos) a 'carta' ainda se conecta, ate 'quantas':
    /// "Pode virar conexão: desvio 301, com guardrails (INF 420)."; vazia sem nenhuma. As mais proximas primeiro.
    /// Com 'parceiro' (o nome dele), a outra peca pode ser de qualquer um dos dois: "desvio 301, se você ou J2 pegar
    /// guardrails (INF 420).".
    std::string Plano(const Aprendizados::Caderno& caderno, Aprendizados::Id carta, const std::vector<std::string>& aFrente,
                      const Materias::Lista& materias, std::size_t quantas, const std::string& parceiro = {});
    /// O da mesa do aluno 'quem': sozinho, ate duas; em dupla, uma, que e o que cabe na metade dele, e de qualquer um
    /// dos dois - menos quando o parceiro ja tem a 'carta': com o par, a conexao seria so dele.
    std::string Plano(const Semestre::Andamento& a, std::size_t quem, Aprendizados::Id carta,
                      const std::vector<std::string>& aFrente, const Materias::Lista& materias);
    /// As duas linhas do aluno 'quem' nas telas do semestre. Sozinho, as de cima. Em dupla cada um tem
    /// metade da tela: a do caderno diz de quem ele e, "J2: overclock, árvore de busca.", e a das conexoes
    /// so da os nomes, "Conexão: desvio 301.", com as da dupla depois: "Com J2: await.".
    std::string Caderno(const Semestre::Andamento& a, std::size_t quem);
    std::string Conexoes(const Semestre::Andamento& a, std::size_t quem);

    // ---- As conexoes entre os dois alunos (Aprendizados::Conexoes::EntreOsDois) ----

    /// "J1", "J2".
    std::string NomeDoAluno(std::size_t quem);
    /// A etiqueta no pe da carta, uma so: as conexoes que ela fecha com o que o aluno tem ('minhas') e com o que o
    /// parceiro tem. "ATIVA CONEXÃO: desvio 301", "CONEXÃO COM J2: desvio 301", "ATIVA 2 CONEXÕES, 1 COM J2"; vazia
    /// sem nenhuma.
    std::string EtiquetaDasConexoes(const std::vector<Aprendizados::Conexao>& minhas,
                                    const std::vector<Aprendizados::Conexao>& comOParceiro, std::size_t parceiro);
    /// O que a carta do cursor faz alem do poder dela, embaixo da mesa.
    struct Recado {
        std::string linha;      ///< "finally: Quando o try/catch salva você, ..."
        std::string lembrete;   ///< "Você já tem return: ...": o que faz a outra peca da conexao; vazio nos outros
    };
    /// Um recado por conexao que a 'carta' fecha: as 'minhas', e as que ela fecha com o caderno do parceiro, que e o
    /// aluno 'parceiro' ("J2 tem guardrails: ..."). Que ela ativa a conexao, e com quem, ja o diz a etiqueta da carta.
    std::vector<Recado> RecadosDasConexoes(Aprendizados::Id carta, const std::vector<Aprendizados::Conexao>& minhas,
                                           const std::vector<Aprendizados::Conexao>& comOParceiro, std::size_t parceiro);
    /// Com mais de um recado, eles se revezam, cada um por kTempoDoRecado (s): qual dos 'quantos' aparece depois de
    /// 'segundos' com o cursor na carta.
    constexpr float kTempoDoRecado = 7.0f;
    std::size_t RecadoDaVez(std::size_t quantos, float segundos);
    /// O que o aluno le enquanto o parceiro, o aluno 'parceiro', olha a 'carta': "J1 pode pegar guardrails:
    /// conecta com a sua carta 301 (desvio 301).". Vazia sem nenhuma.
    std::string Convite(Aprendizados::Id carta, const std::vector<Aprendizados::Conexao>& conexoes, std::size_t parceiro);

    // ---- A escolha do aprendizado (EscolhaDoAprendizado) ----

    /// O que vem embaixo do titulo dela: "Aprovade em INF 340 (Banco de Dados): o que você leva para as
    /// próximas provas?". Na do Veterano, 'materias' diz de que materia (o codigo) sai o poder de cada aluno,
    /// vazio em quem nao escolhe agora: "Veterane: você já cursou INF 340 (Banco de Dados). O que lembra dela?"
    std::string DaEscolha(const Semestre::Andamento& a, const Materias::Lista& lista, const std::vector<std::string>& materias);
    /// Quantas trocas de carta restam ao aluno, e quantas delas sao da Monitoria: "Restam 3 trocas, 2 delas da
    /// Monitoria.".
    std::string Trocas(int quantas, int daMonitoria);

    /// No gabinete a escolha tem tempo (D13), para a maquina nao ficar parada na tela de quem foi embora:
    /// segundos desde que ela abriu, folgados o bastante para uma dupla ler as cartas e conversar.
    constexpr float kTempoDaEscolha = 90.0f;
    /// Nos ultimos segundos a contagem chama a atencao.
    constexpr float kTempoAcabando = 15.0f;
    /// O tempo acabou, e quem ainda nao escolheu fica com a carta do cursor. Fora do gabinete, nunca.
    bool EscolheSozinha(bool arcade, float segundosNaTela);
    bool TempoAcabando(float segundosNaTela);
    /// O que falta, como a tela o mostra: "Tempo: 1:30", "Tempo: 0:09".
    std::string TempoDaEscolha(float segundosNaTela);

    // ---- A grade no canto da luta (S8, GradeDoSemestre) ----

    /// Uma das provas na grade: como ela esta, o que a celula diz e se e no Dificil.
    struct Celula {
        Estado estado = Estado::Futura;
        /// A nota da feita ("74.34"); na da vez e nas outras, o numero da materia ("420"): "INF 420" nao cabe
        /// numa das oito celulas.
        std::string texto;
        bool dificil = false;
    };
    /// As celulas, uma por prova, na ordem do semestre.
    std::vector<Celula> Grade(const Semestre::Andamento& a, const Materias::Lista& materias);

    /// Um aprendizado na linha de baixo da grade, na ordem do caderno: o nome curto, e qual e - a
    /// barra da recarga dele vem da luta (AprendizadosEmCampo::Recarga).
    struct Anotacao {
        std::string nome;
        Aprendizados::Id id = Aprendizados::Id::Overclock;
    };
    std::vector<Anotacao> Anotacoes(const Aprendizados::Caderno& caderno);
}
