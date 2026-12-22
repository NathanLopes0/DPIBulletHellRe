//
// O Modo Semestre: quem o abre, o plano das seis provas e o andamento.
//

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Aprendizados/Caderno.h"
#include "Materias.h"
#include "../Aluno/Progresso.h"
#include "../Regras/Dificuldade.h"

/// Seis materias seguidas, quase um roguelike: a primeira no Normal, para aquecer, e as outras no
/// Dificil, cada vez mais dificeis, com um aprendizado escolhido depois de cada aprovacao
/// (Documentacao/requisitos-semestre.md). Aqui mora o que e regra - quem abre o modo, as provas do
/// semestre e o andamento dele -; quem joga, mostra e grava e o resto do jogo. Nao conhece Game,
/// Scene nem SDL.
namespace Semestre {

    /// O modo abre para quem ja passou numa materia secreta (a INF 216), sozinho ou em dupla, em
    /// qualquer nivel (D1): e o recorde que conta, e nao a ultima nota.
    bool Liberado(const Materias::Lista& materias, const Progresso& progresso);

    /// O cursor da tela de dificuldade: um dos dois niveis, lado a lado, ou o semestre, na faixa
    /// embaixo deles.
    struct Cursor {
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        bool noSemestre = false;
    };

    /// Um toque do manche nessa tela. 'lado' (-1 esquerda, 1 direita) troca o nivel, e na faixa nao faz
    /// nada; 'altura' (1 baixo, -1 cima) vai para a faixa e volta dela, para o nivel em que estava. Na
    /// diagonal vale a altura.
    Cursor Mover(Cursor c, int lado, int altura);

    /// O maior agravante de uma etapa (D4).
    constexpr int kMaiorAgravante = 3;
    /// O maximo de fases extras de uma etapa (D4): as que FasesExtras::Juntar sabe por na luta.
    constexpr int kMaximoDeFasesExtras = 2;

    /// Um grupo de Assets/semestre.json: os indices das materias (Materias::Lista), da mais facil
    /// para a mais dificil.
    struct Grupo {
        std::string nome;
        std::vector<int> materias;
    };

    /// Uma etapa do semestre: de que grupo sai a materia, em que nivel ela e jogada, com que
    /// agravante (0: a prova de sempre) e com quantas fases a mais do professor (0: as de sempre).
    struct Etapa {
        std::string grupo;
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        int agravante = 0;
        int fasesExtras = 0;
    };

    /// Assets/semestre.json lido.
    struct Regras {
        std::vector<Grupo> grupos;
        std::vector<Etapa> etapas;
        /// Qual sequencia de provas e esta, de 1 para cima. Sobe quando a dificuldade das provas muda:
        /// o recorde de uma sequencia nao se compara com o de outra (RecordeDoSemestre::Melhor).
        int sequencia = 1;
        /// Frases prontas dizendo o que esta errado. Com alguma, nao ha semestre (Plano e vazio).
        std::vector<std::string> problemas;

        /// O grupo de nome 'nome', ou nulo.
        [[nodiscard]] const Grupo* GrupoDe(const std::string& nome) const;
    };

    /// Le o texto de Assets/semestre.json. Toda materia citada tem de existir em 'materias' e ter
    /// uma batalha que se joga sem mais nada: com chefe, sem orientador (o TCC) e fora do tutorial.
    /// E as etapas tem de caber: ha sempre um plano em que nenhuma materia se repete. Nunca lanca.
    Regras LerRegras(const std::string& texto, const Materias::Lista& materias);

    /// Uma prova do semestre.
    struct Prova {
        int materia = -1;   ///< o indice em Materias::Lista
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        int agravante = 0;
        int fasesExtras = 0;
    };

    /// As provas do semestre da semente 'semente', uma por etapa: a materia sorteada do grupo da
    /// etapa, sem repetir nenhuma no semestre. Nas etapas seguidas do mesmo grupo, as sorteadas vao
    /// na ordem do grupo, da mais facil para a mais dificil - a dificuldade sobe ate nas tres
    /// primeiras. A mesma semente da sempre o mesmo semestre. Vazio se as regras tem problema.
    std::vector<Prova> Plano(const Regras& regras, std::uint32_t semente);

    /// A semente da batalha da prova 'etapa' (0 a 5) do semestre 'semente': cada prova com a sua, e
    /// todas presas na do semestre - a mesma semente, o mesmo semestre, luta por luta.
    std::uint32_t SementeDaProva(std::uint32_t semente, int etapa);
    /// A semente do sorteio das cartas da escolha depois da prova 'etapa' (0 a 4) do semestre
    /// 'semente' (Aprendizados::Cartas, D14): o mesmo semestre, as mesmas cartas.
    std::uint32_t SementeDaEscolha(std::uint32_t semente, int etapa);

    /// A regra fixa do piloto da simulacao (requisitos-semestre.md, S10): na escolha depois da prova
    /// 'etapa' (0, 1, 2...), o rodizio - a primeira das cartas sorteadas depois da 1a prova, a segunda
    /// depois da 2a, a terceira depois da 3a, e de novo -, ou a ultima, quando a materia tem menos. O
    /// indice dela entre as 'cartas' da escolha; -1 sem nenhuma.
    int CartaDoPiloto(int etapa, int cartas);
    /// A regra do piloto que monta build (S10, S12): a carta da classe de que 'caderno' mais tem - para
    /// fechar um combo -, e no empate a primeira das 'cartas'. O indice dela; -1 sem nenhuma.
    int CartaDoMontador(const Aprendizados::Caderno& caderno, const std::vector<Aprendizados::Id>& cartas);
    /// Quem escolhe na simulacao: o rodizio (CartaDoPiloto) ou o que monta build (CartaDoMontador).
    enum class Escolha { Rodizio, Montador };
    /// O caderno do piloto depois de passar nas 'aprovadas' primeiras provas do plano do semestre
    /// 'semente' ('codigos': o codigo da materia de cada prova, na ordem): as mesmas cartas sorteadas
    /// da tela, e a de quem escolhe. A carta que fecha uma classe traz o combo junto (S12). A ultima
    /// prova nao deixa escolha.
    Aprendizados::Caderno CadernoDoPiloto(const std::vector<std::string>& codigos, int aprovadas, std::uint32_t semente,
                                          Escolha escolha = Escolha::Rodizio);

    /// O semestre em curso: as provas, as notas tiradas, a prova da vez e o caderno do aluno.
    class Andamento {
    public:
        /// 'caderno': o que o aluno ja sabe ao comecar - vazio, menos na simulacao (--aprendizados).
        explicit Andamento(std::vector<Prova> provas, Aprendizados::Caderno caderno = {});

        [[nodiscard]] const std::vector<Prova>& Provas() const { return mProvas; }
        /// A prova da vez, ou nula se o semestre acabou.
        [[nodiscard]] const Prova* Atual() const;
        /// Quantas provas o aluno ja fez: a da vez e a deste indice.
        [[nodiscard]] int Feitas() const { return static_cast<int>(mNotas.size()); }

        /// A nota da prova da vez. Reprovar encerra o semestre (D5). Depois do fim, nada muda.
        void Registrar(float nota);

        /// O aluno desistiu no meio (a pausa da batalha, ou a tela entre as provas): o semestre
        /// acaba com as notas que tinha. Depois do fim, nada muda.
        void Trancar();
        [[nodiscard]] bool Trancado() const { return mTrancado; }

        /// Reprovou numa prova, trancou, ou fez todas.
        [[nodiscard]] bool Acabou() const;
        /// Passou em todas.
        [[nodiscard]] bool Concluido() const;
        [[nodiscard]] int Aprovadas() const;
        /// O coeficiente de rendimento: a media das notas tiradas, a da reprovada inclusive (D7).
        /// Zero sem nenhuma.
        [[nodiscard]] float CR() const;
        [[nodiscard]] const std::vector<float>& Notas() const { return mNotas; }

        // ---- Os aprendizados (Aprendizados/Caderno.h) ----

        /// O que o aluno aprendeu no semestre, na ordem.
        [[nodiscard]] const Aprendizados::Caderno& Caderno() const { return mCaderno; }
        /// Se ha uma escolha de aprendizado por fazer: uma por prova aprovada, com o semestre ainda
        /// andando - a ultima prova nao tem mais para onde levar o que se aprendeu (D8).
        [[nodiscard]] bool EscolhaPendente() const;
        /// A prova que deu a escolha pendente (a ultima feita), ou nula sem escolha pendente.
        [[nodiscard]] const Prova* ProvaDaEscolha() const;
        /// O aluno escolheu 'id' na escolha pendente: ele o aprende - e, se ela fecha a classe, o combo
        /// junto (S12). Sem escolha pendente, nada muda.
        void Escolher(Aprendizados::Id id);
        /// A escolha pendente nao tinha carta (a materia ainda nao tem aprendizado, ou o aluno ja tem
        /// todos os dela): passa sem nada.
        void PularEscolha();

    private:
        std::vector<Prova> mProvas;
        std::vector<float> mNotas;
        bool mReprovou = false;
        bool mTrancado = false;
        Aprendizados::Caderno mCaderno;
        /// As escolhas feitas ou puladas: uma por prova aprovada.
        int mEscolhas = 0;
    };
}
