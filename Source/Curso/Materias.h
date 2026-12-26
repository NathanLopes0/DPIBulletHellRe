//
// As materias do curso, lidas de texto JSON.
//

#pragma once

#include <string>
#include <vector>

#include "../Aluno/Progresso.h"

/// Transforma texto em lista de materias e responde perguntas sobre ela; nao abre arquivo, nao
/// conhece Game nem SDL.
namespace Materias {

    enum class TipoDeDesbloqueio {
        Sempre,              ///< a porta de entrada do curso
        AprovadoEm,          ///< Aprovacao em todas as materias listadas.
        AprovadasNaColuna    ///< N aprovacoes entre as materias de uma coluna
    };

    /// O que uma optativa pede alem da regra: o que o aluno ja conquistou no curso.
    enum class TipoDeRequisito {
        Mencao,      ///< 'quantas' materias com a mencao 'mencao' ("ouro", "dificil", ...: Mencoes::PelaChave)
        Aprovadas    ///< 'quantas' obrigatorias aprovadas no curso
    };

    struct Requisito {
        TipoDeRequisito tipo = TipoDeRequisito::Mencao;
        std::string mencao;   ///< so na Mencao: a chave dela
        int quantas = 1;
        /// So na Mencao: em vez de 'quantas', uma fracao das materias com batalha (0,5: a metade; 1:
        /// todas). O leitor a troca por 'quantas' quando a lista inteira esta lida. 0: nao usa.
        float fracao = 0.0f;
        /// So na Mencao: conta (e exige) so as obrigatorias, sem as optativas.
        bool soObrigatorias = false;
    };

    /// Uma linha da lista do que uma materia pede, para a tela: "Passar em INF 220", com o ja
    /// cumprido e o que falta separados.
    struct ItemDaExigencia {
        std::string texto;
        bool cumprido = false;
        /// O que e o desafio pedido (Mencoes::EmPoucasPalavras); vazio no que se explica sozinho.
        std::string explicacao = {};
    };

    struct Desbloqueio {
        TipoDeDesbloqueio tipo = TipoDeDesbloqueio::Sempre;

        std::vector<std::string> materias;   ///< AprovadoEm: os codigos exigidos
        int quantas = 0;                     ///< AprovadasNaColuna
        int coluna = 0;                      ///< AprovadasNaColuna
        /// AprovadasNaColuna, em vez do numero: a coluna em que esta materia esta ("colunaDe"). O leitor
        /// a troca por 'coluna' quando a grade esta montada, e a regra acompanha a grade se ela mudar.
        std::string colunaDe;

        /// O que mais a regra pede ("requisitos"), todos juntos: "pelo menos 1 mencao de ouro".
        std::vector<Requisito> requisitos;
    };

    /// A chave de uma optativa que o aluno comprou quando elas custavam horas (ate 24/12/2026):
    /// "compra@INF480". Ninguem mais a ganha, mas quem a tem na ficha continua com a optativa aberta.
    std::string ChaveDaCompra(const std::string& codigo);
    /// A chave da festa de uma optativa, depois que o aluno a viu abrir (a selecao de fases a festeja
    /// uma vez so, Curso/FestaDaMatricula.h): "aberta@INF480".
    std::string ChaveDaAbertura(const std::string& codigo);
    /// A chave de uma materia secreta aberta a mao por quem desenvolve (F10 na selecao de fases):
    /// "liberada@INF216". Com ela na ficha, a materia abre sem a regra.
    std::string ChaveDaLiberacao(const std::string& codigo);
    /// A chave da revelacao de uma materia secreta, depois que o aluno a viu aparecer (a selecao de
    /// fases a revela uma vez so, Curso/Revelacao.h): "revelada@INF216".
    std::string ChaveDaRevelacao(const std::string& codigo);
    /// A chave do codigo secreto (Entrada/CodigoSecreto.h) na ficha: "atalho@INF216". Com ela, a
    /// materia secreta abre sem a regra assim que o aluno passa na materia do "atalho" dela.
    std::string ChaveDoAtalho(const std::string& codigo);

    // ---- As musicas (Assets/Sounds, de Ferramentas/gerar_musicas.py) ----

    /// A de fundo das batalhas que nao pedem outra ("musica" no materias.json ou no semestre.json).
    constexpr const char* kMusicaPadrao = "batalha.ogg";
    /// A da selecao de fases (Motor/MusicaDasTelas.h).
    constexpr const char* kMusicaDaSelecao = "selecao.ogg";

    /// A musica de fundo de uma batalha: o arquivo de Assets/Sounds, e se ela foi composta para as fases da luta, uma
    /// parte para cada uma, e por isso a acompanha (Scenes/Battle/MusicaDaBatalha.h).
    struct Musica {
        std::string arquivo;
        bool porFase = false;
    };

    struct Materia {
        /// A chave estavel. Vai para o save do aluno e para a exportacao do professor.
        std::string codigo;

        /// O que aparece no botao. Pode mudar sem efeito nenhum sobre os saves.
        std::string nome;

        /// O nome da disciplina: "Banco de Dados". Pode faltar - e so nao mostrar.
        std::string nomeCompleto;

        /// Quem da a materia. Independente de 'chefe': o TCC e do Hugo e nao tem batalha.
        std::string professor;

        /// A coluna na grade da selecao de fases, a partir de 0. Sai dos pre-requisitos: uma depois da
        /// mais adiantada das que ela pede; as optativas, na ala depois das obrigatorias (MapaDaGrade.h).
        /// Quem escreve "coluna" no arquivo a fixa a mao: o periodo de uma materia que nao pede nada.
        int coluna = 0;

        /// Qual chefe esta materia usa. Vazio = batalha ainda nao feita, que e o caso de seis das
        /// onze hoje.
        std::string chefe;
        /// Se a batalha desta materia pede um orientador antes de comecar - o TCC. Quem pode
        /// orientar e quem decide entre eles e Orientacao.h.
        bool orientacao = false;
        /// Disciplina optativa: fica na ala das optativas da selecao de fases (MapaDaGrade.h), nas
        /// colunas depois das obrigatorias, e nao conta no "Aprovadas: N de M".
        bool optativa = false;

        /// Materia secreta: nem aparece na selecao de fases (nem no boletim) enquanto a regra dela
        /// nao estiver cumprida - e entao abre, sem aviso antes.
        bool secreta = false;
        /// A fase tutorial (INF 191): joga-se uma vez, na primeira entrada de uma matricula
        /// (Game::IrParaASelecao), e nada mais. Nunca aparece na selecao nem no boletim, nao entra em
        /// conta nenhuma do curso (as aprovadas, a media, as mencoes, a prova da semana) e a
        /// nota dela nao vai para a ficha.
        bool tutorial = false;
        /// So na secreta: o codigo da materia que, aprovada, a abre para quem digitou o codigo
        /// secreto no menu inicial (ChaveDoAtalho). Vazio: o codigo nao a abre.
        std::string atalho;
        /// A musica de fundo da batalha, em Assets/Sounds ("secreta.ogg"), composta para as
        /// fases dela. Vazio: a de sempre (kMusicaPadrao).
        std::string musica;

        Desbloqueio desbloqueio;
    };

    /// A musica de fundo de uma batalha: a que a prova do semestre pede ('daProva', de Semestre::Etapa;
    /// vazia fora dele), senao a da materia, senao a de sempre. 'materia' pode ser nula.
    Musica MusicaDaBatalha(const Materia* materia, const Musica& daProva);

    /// Quantas das aprovacoes que uma materia pede ja existem: "2 de 3".
    struct Andamento {
        int tem = 0;
        int precisa = 0;   ///< zero: ela nao pede nenhuma
    };

    /// A lista lida, mais as consultas que o jogo faz sobre ela.
    struct Lista {
        std::vector<Materia> materias;
        std::vector<std::string> problemas;

        [[nodiscard]] int Quantas() const { return static_cast<int>(materias.size()); }
        /// Se a materia deste indice e do curso: todas, menos a fase tutorial.
        [[nodiscard]] bool DoCurso(int indice) const;
        /// Quantas sao do curso (DoCurso): o "de 17" da selecao e do boletim.
        [[nodiscard]] int QuantasDoCurso() const;
        /// A primeira materia do curso (a da coluna 0, a INF 110), ou -1 sem nenhuma: quem ainda nao
        /// passou nela pode pular a criacao da personagem (EscolhaDoComeco).
        [[nodiscard]] int Primeira() const;
        /// O indice da fase tutorial, ou -1 sem ela.
        [[nodiscard]] int Tutorial() const;

        /// O indice de um codigo, ou -1 se nao existe.
        [[nodiscard]] int IndiceDe(const std::string& codigo) const;

        /// A materia nesse indice, ou nullptr se estiver fora da lista.
        [[nodiscard]] const Materia* Por(int indice) const;

        /// O codigo nesse indice, ou vazio.
        [[nodiscard]] std::string CodigoDe(int indice) const;

        /// Os indices das materias de uma coluna, na ordem da lista - sem a fase tutorial.
        [[nodiscard]] std::vector<int> DaColuna(int coluna) const;

        /// Quantas colunas a grade tem (a maior coluna usada, mais um).
        [[nodiscard]] int QuantasColunas() const;
        /// Quantas colunas as obrigatorias ocupam (a maior coluna de uma obrigatoria, mais um). As
        /// optativas vem depois delas.
        [[nodiscard]] int QuantasColunasObrigatorias() const;
        /// Quantas materias obrigatorias o curso tem.
        [[nodiscard]] int QuantasObrigatorias() const;
        /// As materias que a media do curso (o ranking geral) conta, na ordem do curso: todas, a
        /// secreta inclusive. De proposito: os numeros do jogo contam a secreta, e quem conta as
        /// materias da grade acha uma a menos - a pulga atras da orelha.
        [[nodiscard]] std::vector<int> DoGeral() const;

        /// Esta materia esta liberada para este progresso? Nao recorre: "aprovado em X" olha a nota
        /// de X, e nao se X esta desbloqueada. A optativa comprada quando custava horas continua aberta.
        [[nodiscard]] bool Desbloqueada(int indice, const Progresso& progresso) const;
        /// So a regra: as aprovacoes e os requisitos.
        [[nodiscard]] bool RegraCumprida(int indice, const Progresso& progresso) const;
        /// Se o aluno cumpre este requisito.
        [[nodiscard]] bool Cumpre(const Requisito& r, const Progresso& progresso) const;
        /// Quanto o aluno ja tem do que o requisito conta (as mencoes, as aprovacoes).
        [[nodiscard]] int Contagem(const Requisito& r, const Progresso& progresso) const;
        /// A lista do que a materia pede, item por item, cada um cumprido ou nao: a regra (uma linha
        /// por materia exigida, ou a das aprovacoes na coluna) e os requisitos.
        [[nodiscard]] std::vector<ItemDaExigencia> Itens(int indice, const Progresso& progresso) const;
        /// A materia secreta que este aluno ainda nao abriu, e a fase tutorial: nao se mostram.
        [[nodiscard]] bool Escondida(int indice, const Progresso& progresso) const;

        /// Liberada para todos estes alunos - a dupla: a materia so abre se estiver aberta para os
        /// dois, e o mapa e o de quem esta mais atras. Sem ninguem, fechada.
        [[nodiscard]] bool DesbloqueadaParaTodos(int indice, const std::vector<const Progresso*>& progressos) const;

        /// O que falta para esta materia abrir, numa frase para o aluno: a regra e os requisitos.
        /// Vazio quando a materia abre sempre - nao ha o que explicar.
        [[nodiscard]] std::string ExigenciaDe(int indice) const;
        /// So a frase da regra (as aprovacoes), sem os requisitos.
        [[nodiscard]] std::string FraseDaRegra(int indice) const;

        /// Quanto da regra ja esta cumprido, na conta do mais atrasado destes alunos. So as aprovacoes: os
        /// requisitos ficam de fora.
        [[nodiscard]] Andamento AndamentoDe(int indice, const std::vector<const Progresso*>& progressos) const;

        /// Se a regra de 'quem' passa por 'qual': pede a aprovacao nela, ou conta a coluna dela. E o que
        /// as linhas da selecao de fases mostram.
        [[nodiscard]] bool Pede(int quem, int qual) const;
    };

    /// Interpreta o texto de materias.json. Nunca lanca.
    Lista LerMaterias(const std::string& textoJson);

    /// Se o texto serve como codigo de materia (letras e numeros, sem espaco).
    bool CodigoServe(const std::string& codigo);
}
