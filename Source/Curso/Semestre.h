//
// O Modo Semestre: quem o abre, o plano das provas e o andamento.
//

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "Aprendizados/Caderno.h"
#include "Materias.h"
#include "../Aluno/HorasDoSemestre.h"
#include "../Aluno/Progresso.h"
#include "../Aluno/RecordeDoSemestre.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/PontoExtra.h"

/// Oito materias seguidas, quase um roguelike: a primeira no Normal, para aquecer, e as outras no
/// Dificil, cada vez mais dificeis, com um aprendizado escolhido depois de cada aprovacao
/// (Documentacao/requisitos-semestre.md). Aqui mora o que e regra - quem abre o modo, as provas do
/// semestre e o andamento dele -; quem joga, mostra e grava e o resto do jogo. Nao conhece Game,
/// Scene nem SDL. Depois da oitava, quem joga com tudo o que ha para comprar e ja passou na INF 216 pode
/// fazer mais uma, a prova final (D21).
namespace Semestre {

    /// O modo abre para quem ja passou no TCC (a materia com Materia::orientacao), sozinho ou em dupla,
    /// em qualquer nivel (D1): e o recorde que conta, e nao a ultima nota.
    bool Liberado(const Materias::Lista& materias, const Progresso& progresso);
    /// Na dupla (S11), basta um dos dois: quem ja abriu o modo o mostra a um amigo.
    bool Liberado(const Materias::Lista& materias, const std::vector<const Progresso*>& daDupla);

    /// A atividade de quem ja viu o modo aparecer (Interface/SemestreAparece.h): vai para a ficha, como a
    /// da materia secreta (Materias::ChaveDaRevelacao).
    constexpr const char* kChaveDaRevelacao = "revelado@semestre";
    /// A de quem passou na prova final (Andamento::PassouNaFinal).
    constexpr const char* kChaveDaFinal = "passou@prova-final";
    /// Se este aluno abriu o modo e ainda nao o viu aparecer. So conta quem abriu por conta propria: o
    /// amigo da dupla tem a revelacao dele no dia em que passar no TCC.
    bool FaltaRevelar(const Materias::Lista& materias, const Progresso& progresso);

    /// O cursor da tela de dificuldade, de cima para baixo: um dos dois niveis, lado a lado, o semestre, na
    /// faixa embaixo deles, ou o botao das horas complementares (Aluno/HorasDoSemestre.h).
    struct Cursor {
        enum class Em { Niveis, Semestre, Horas };
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        Em onde = Em::Niveis;
    };

    /// Um toque do manche nessa tela. 'lado' (-1 esquerda, 1 direita) troca o nivel, e fora dos niveis nao
    /// faz nada; 'altura' (1 baixo, -1 cima) anda um lugar, e os niveis voltam no que estava. Na diagonal
    /// vale a altura. Sem 'comHoras', a faixa do semestre e o ultimo lugar.
    Cursor Mover(Cursor c, int lado, int altura, bool comHoras = true);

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
    /// agravante (0: a prova de sempre), com quantas fases a mais do professor (0: as de sempre) e com que
    /// aperto (0: nenhum; Ajuste::Apertada), se em dupla ela aperta mais (0: nao; Ajuste::ComADupla), e a
    /// musica dela (vazia: a da materia; Materias::MusicaDaBatalha).
    struct Etapa {
        std::string grupo;
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        int agravante = 0;
        int fasesExtras = 0;
        int aperto = 0;
        int apertoDaDupla = 0;
        Materias::Musica musica;
    };

    /// A prova final do semestre (requisitos-semestre.md, D21): a materia dela e a etapa, sem grupo - ela nao e
    /// sorteada. O que ela rende esta nas horas (HorasDoSemestre::Tabela::daFinal).
    struct Final {
        int materia = -1;   ///< o indice em Materias::Lista; negativo, o semestre nao tem prova final
        Etapa etapa;

        [[nodiscard]] bool Existe() const { return materia >= 0; }
    };

    /// Assets/semestre.json lido.
    struct Regras {
        std::vector<Grupo> grupos;
        std::vector<Etapa> etapas;
        /// Fora das etapas: o semestre se conclui sem ela.
        Final aFinal;
        /// Qual sequencia de provas e esta, de 1 para cima. Sobe quando a dificuldade das provas muda:
        /// o recorde de uma sequencia nao se compara com o de outra (RecordeDoSemestre::Melhor).
        int sequencia = 1;
        /// A mesma, de quem joga em dupla: sobe tambem quando so a dupla muda. Sem ela no arquivo, a de cima.
        int sequenciaDaDupla = 1;
        /// O que o semestre rende e o que se compra com isso. Vazia num arquivo sem "horas" e "melhorias".
        HorasDoSemestre::Tabela horas;
        /// Frases prontas dizendo o que esta errado. Com alguma, nao ha semestre (Plano e vazio).
        std::vector<std::string> problemas;

        /// O grupo de nome 'nome', ou nulo.
        [[nodiscard]] const Grupo* GrupoDe(const std::string& nome) const;

        /// A etapa da prova 'prova' (0, 1, 2...), ou nulo. A prova final vem depois da ultima.
        [[nodiscard]] const Etapa* EtapaDe(int prova) const;
    };

    /// Le o texto de Assets/semestre.json. Toda materia citada tem de existir em 'materias' e ter
    /// uma batalha que se joga sem mais nada: com chefe, sem orientador (o TCC) e fora do tutorial.
    /// E as etapas tem de caber: ha sempre um plano em que nenhuma materia se repete. Nunca lanca.
    Regras LerRegras(const std::string& texto, const Materias::Lista& materias);

    /// Uma prova do semestre. A musica nao esta aqui: ela e a que a etapa tem hoje (Regras::EtapaDe), tambem num
    /// semestre guardado antes de ela mudar.
    struct Prova {
        int materia = -1;   ///< o indice em Materias::Lista
        Dificuldade::Nivel nivel = Dificuldade::Nivel::Normal;
        int agravante = 0;
        int fasesExtras = 0;
        int aperto = 0;
        int apertoDaDupla = 0;
        bool aFinal = false;   ///< a prova final, depois do semestre concluido (Andamento::AbrirAFinal)
    };

    /// A prova final das 'regras', como Prova. Sem ela no arquivo, a materia dela e negativa.
    Prova DaFinal(const Regras& regras);

    /// Quem pode fazer a prova final: quem ja passou na materia dela, em qualquer nivel, e jogou este semestre com
    /// todas as melhorias no ultimo nivel ('melhorias': as dele, Andamento::Melhorias).
    bool AbreAFinal(const Regras& regras, const Progresso& progresso, const HorasDoSemestre::Efeitos& melhorias);

    /// As provas do semestre da semente 'semente', uma por etapa: a materia sorteada do grupo da
    /// etapa, sem repetir nenhuma no semestre. Nas etapas seguidas do mesmo grupo, as sorteadas vao
    /// na ordem do grupo, da mais facil para a mais dificil - a dificuldade sobe ate nas tres
    /// primeiras. A mesma semente da sempre o mesmo semestre. Vazio se as regras tem problema.
    std::vector<Prova> Plano(const Regras& regras, std::uint32_t semente);

    /// A semente da batalha da prova 'etapa' (0, 1, 2...) do semestre 'semente': cada prova com a sua, e
    /// todas presas na do semestre - a mesma semente, o mesmo semestre, luta por luta. A 'substitutiva'
    /// da mesma prova e outra luta.
    std::uint32_t SementeDaProva(std::uint32_t semente, int etapa, bool substitutiva = false);
    /// A semente do sorteio das cartas da escolha depois da prova 'etapa' (0, 1, 2...) do semestre
    /// 'semente' (Aprendizados::Cartas, D14): o mesmo semestre, as mesmas cartas. Na dupla, cada aluno
    /// tem o sorteio dele ('quem', 0 ou 1; S11): o do primeiro e o de quem joga sozinho.
    std::uint32_t SementeDaEscolha(std::uint32_t semente, int etapa, std::size_t quem = 0);
    /// O mesmo para o poder 'poder' (0, 1...) que o Veterano escolhe antes da primeira prova.
    std::uint32_t SementeDoVeterano(std::uint32_t semente, int poder, std::size_t quem = 0);
    /// De que materia sai cada poder do Veterano, na ordem: uma que tem aprendizado e que nao cai neste
    /// semestre ('codigos': as que caem). E o que ele ja tinha cursado.
    std::vector<std::string> MateriasDoVeterano(const std::vector<std::string>& codigos, std::uint32_t semente,
                                                std::size_t quem = 0);
    /// Quantas cartas o aluno pode trocar por outra da mesma materia (Aprendizados::CartaDaTroca), e se elas
    /// voltam a cada escolha; com 'false', sao tantas no semestre inteiro. As da Monitoria sao a mais, e
    /// nao voltam.
    constexpr int kTrocas = 1;
    constexpr bool kTrocasVoltamACadaEscolha = true;
    /// A semente da carta que entra na troca, presa na da escolha: outra a cada troca ('resta': quantas o
    /// aluno ainda tinha).
    std::uint32_t SementeDaTroca(std::uint32_t daEscolha, int resta);

    /// As materias que ainda vao dar carta depois da escolha da prova 'etapa' (0, 1, 2...): as das provas
    /// seguintes, menos a ultima, que nao deixa escolha. O sorteio olha para elas (Aprendizados::Cartas).
    std::vector<std::string> MateriasAFrente(const std::vector<std::string>& codigos, int etapa);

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
    /// prova nao deixa escolha. 'quem': o aluno da dupla, que tem as cartas dele (SementeDaEscolha).
    Aprendizados::Caderno CadernoDoPiloto(const std::vector<std::string>& codigos, int aprovadas, std::uint32_t semente,
                                          Escolha escolha = Escolha::Rodizio, std::size_t quem = 0);

    /// Um semestre em curso por inteiro, para guardar e continuar depois (SemestreGuardado.h).
    struct Retrato {
        /// O que e de cada aluno: os campos de Andamento de mesmo nome.
        struct Aluno {
            Aprendizados::Caderno caderno;
            HorasDoSemestre::Efeitos melhorias;
            int escolhas = 0;
            int poderes = 0;
            int trocas = kTrocas;
            int trocasDaMonitoria = 0;
            bool sobrouTroca = false;
            int estrelas = 0;
        };
        std::vector<Prova> provas;
        std::vector<float> notas;
        int substituida = -1;
        std::vector<Aluno> alunos;
    };

    /// O semestre em curso: as provas, as notas tiradas, a prova da vez e o caderno do aluno. Na dupla
    /// (S11), as provas e as notas sao dos dois, e cada um tem o caderno e a escolha dele.
    class Andamento {
    public:
        /// 'caderno': o que o aluno ja sabe ao comecar - vazio, menos na simulacao (--aprendizados).
        explicit Andamento(std::vector<Prova> provas, Aprendizados::Caderno caderno = {});
        /// Um caderno por aluno, na ordem das sessoes. Vazio vale por um aluno so, sem nada. 'melhorias': o
        /// que as horas complementares de cada um compraram; quem falta nela nao tem nenhuma.
        Andamento(std::vector<Prova> provas, std::vector<Aprendizados::Caderno> cadernos,
                  std::vector<HorasDoSemestre::Efeitos> melhorias = {});

        /// Como ele esta agora. So de um semestre em curso: o que acabou nao se continua.
        [[nodiscard]] Retrato Tirar() const;
        /// O semestre continua de onde o retrato foi tirado, com as mesmas escolhas por fazer.
        static Andamento De(const Retrato& r);

        [[nodiscard]] std::size_t Alunos() const { return mCadernos.size(); }

        [[nodiscard]] const std::vector<Prova>& Provas() const { return mProvas; }
        /// A prova da vez, ou nula se o semestre acabou.
        [[nodiscard]] const Prova* Atual() const;
        /// Quantas provas o aluno ja fez: a da vez e a deste indice.
        [[nodiscard]] int Feitas() const { return static_cast<int>(mNotas.size()); }

        /// A nota da prova da vez. Reprovar encerra o semestre (D5) - menos na prova que a Prova Substitutiva
        /// alcanca: essa nota nao entra, e a mesma prova volta a ser a da vez. Devolve se a nota entrou.
        /// Depois do fim, nada muda.
        bool Registrar(float nota);

        /// O aluno desistiu no meio (a pausa da batalha, ou a tela entre as provas): o semestre
        /// acaba com as notas que tinha. Depois do fim, nada muda.
        void Trancar();
        [[nodiscard]] bool Trancado() const { return mTrancado; }

        /// Reprovou numa prova, trancou, ou fez todas.
        [[nodiscard]] bool Acabou() const;
        /// Passou em todas. A prova final e opcional, e quem a recusa continua com o semestre concluido; quem perde
        /// nela (PerdeuNaFinal), nao.
        [[nodiscard]] bool Concluido() const;
        /// Quantas, sem contar a prova final.
        [[nodiscard]] int Aprovadas() const;
        /// O coeficiente de rendimento: a media das notas tiradas, a da reprovada inclusive (D7), e sem a da prova
        /// final. Zero sem nenhuma.
        [[nodiscard]] float CR() const;
        [[nodiscard]] const std::vector<float>& Notas() const { return mNotas; }

        // ---- A prova final (D21) ----

        /// Quantas provas o semestre tem, sem contar a final.
        [[nodiscard]] int Regulares() const { return static_cast<int>(mProvas.size()) - (TemAFinal() ? 1 : 0); }
        /// Com o semestre concluido, mais uma prova: ele volta a andar, com a escolha da ultima e a final por fazer.
        /// Devolve se abriu: so depois de concluido, e uma vez.
        bool AbrirAFinal(Prova prova);
        /// Quem joga nao quis: a prova final por fazer some, e o semestre fica como tinha acabado. Quem ja reprovou nela
        /// uma vez, e larga a substitutiva, perdeu nela.
        void RecusarAFinal();
        /// Ha uma prova final neste semestre, por fazer ou feita.
        [[nodiscard]] bool TemAFinal() const { return !mProvas.empty() && mProvas.back().aFinal; }
        /// A prova da vez e ela.
        [[nodiscard]] bool NaFinal() const { return TemAFinal() && !Acabou() && Feitas() == Regulares(); }
        /// Ela foi feita, e com nota para passar.
        [[nodiscard]] bool PassouNaFinal() const;
        /// Reprovou nela, ou desistiu no meio: o semestre acaba em derrota, como em qualquer prova, e metade das horas
        /// dele se perde (HorasDoSemestre::Perdidas).
        [[nodiscard]] bool PerdeuNaFinal() const { return TemAFinal() && (mReprovou || mTrancado); }

        // ---- As horas complementares (Aluno/HorasDoSemestre.h) ----

        /// A primeira prova ainda esta por fazer: o semestre nao comecou de verdade.
        [[nodiscard]] bool AntesDaPrimeiraProva() const { return !Acabou() && mNotas.empty() && !GastouASubstitutiva(); }
        /// O que as melhorias de cada aluno passam a valer. So antes da primeira prova: dela em diante, nada muda, e o
        /// que se compra fica para o proximo semestre. As trocas da Monitoria ja gastas continuam gastas.
        void PorMelhorias(const std::vector<HorasDoSemestre::Efeitos>& melhorias);
        /// O que as melhorias do aluno 'quem' valem neste semestre: as que ele tinha ao ir para a primeira prova.
        [[nodiscard]] const HorasDoSemestre::Efeitos& Melhorias(const std::size_t quem = 0) const { return mMelhorias[quem]; }
        /// Reprovar na prova da vez ainda nao encerra o semestre: a Prova Substitutiva a alcanca, e nao foi
        /// gasta. E uma por semestre; em dupla basta a de um, e as dos dois sao a mesma.
        [[nodiscard]] bool TemSubstitutiva() const;
        /// A prova da vez e a substitutiva: ele ja a fez uma vez.
        [[nodiscard]] bool NaSubstitutiva() const { return !Acabou() && mSubstituida == Feitas(); }
        /// A substitutiva deste semestre ja foi gasta, nesta prova ou numa de antes.
        [[nodiscard]] bool GastouASubstitutiva() const { return mSubstituida >= 0; }
        /// Ela foi gasta na primeira prova.
        [[nodiscard]] bool SubstituiuAPrimeira() const { return mSubstituida == 0; }

        // ---- Os aprendizados (Aprendizados/Caderno.h) ----

        /// O que o aluno 'quem' aprendeu no semestre, na ordem.
        [[nodiscard]] const Aprendizados::Caderno& Caderno(const std::size_t quem = 0) const { return mCadernos[quem]; }
        /// O caderno do outro aluno da dupla; nulo para quem joga sozinho.
        [[nodiscard]] const Aprendizados::Caderno* DoParceiro(const std::size_t quem) const {
            return mCadernos.size() == 2 && quem < 2 ? &mCadernos[1 - quem] : nullptr;
        }
        /// Se ha uma escolha de aprendizado por fazer: uma por prova aprovada, com o semestre ainda
        /// andando - a ultima prova nao tem mais para onde levar o que se aprendeu (D8) -, e as do Veterano.
        /// Na dupla, enquanto um dos dois nao escolheu.
        [[nodiscard]] bool EscolhaPendente() const;
        /// A de um aluno so.
        [[nodiscard]] bool EscolhaPendente(std::size_t quem) const;
        /// A escolha pendente dele e do Veterano: de antes da primeira prova, e nao de uma aprovacao.
        [[nodiscard]] bool EscolhaDoVeterano(std::size_t quem) const;
        /// A escolha pendente dele e a de antes da prova final: um aprendizado qualquer dos que ele ainda nao tem, e nao
        /// uma carta da ultima prova. Ela nao tem trocas.
        [[nodiscard]] bool EscolhaLivre(const std::size_t quem) const { return NaFinal() && EscolhaPendente(quem); }
        /// Quantos poderes do Veterano ele ja escolheu: o da escolha pendente e o deste indice.
        [[nodiscard]] int PoderesDoVeterano(const std::size_t quem) const { return mPoderes[quem]; }
        /// A prova que deu a escolha pendente (a ultima feita), ou nula sem escolha pendente e nas do Veterano.
        [[nodiscard]] const Prova* ProvaDaEscolha() const;
        /// O aluno 'quem' escolheu 'id' na escolha pendente dele: ele o aprende - e, se ela fecha a classe,
        /// o combo junto (S12). Sem escolha pendente, nada muda.
        void Escolher(Aprendizados::Id id, std::size_t quem = 0);
        /// O aluno recusou as cartas, ou a escolha pendente nao tinha nenhuma (a materia ainda nao tem
        /// aprendizado, ou ele ja tem todos os dela): passa sem nada.
        void PularEscolha(std::size_t quem = 0);
        /// Quantas cartas o aluno 'quem' ainda pode trocar na escolha pendente dele, com as da Monitoria;
        /// nenhuma sem escolha.
        [[nodiscard]] int Trocas(std::size_t quem = 0) const;
        /// Quantas dessas sao da Monitoria: as que nao voltam na proxima escolha.
        [[nodiscard]] int TrocasDaMonitoria(const std::size_t quem = 0) const { return mTrocasDaMonitoria[quem]; }
        /// Ele trocou uma: a da escolha, e so depois dela uma da Monitoria. Sem troca para fazer, nada muda.
        void Trocar(std::size_t quem = 0);
        /// Ele fez todas as escolhas do semestre, e nelas gastou todas as trocas, as da Monitoria tambem.
        [[nodiscard]] bool UsouAsTrocas(std::size_t quem = 0) const;

        // ---- O Ponto Extra (Aprendizados/Estrelas.h) ----

        /// As estrelas que sobraram no bolso do aluno 'quem' no fim da prova.
        void GuardarEstrelas(int quantas, std::size_t quem = 0);
        /// O bolso com que o aluno 'quem' comeca a proxima prova: o do caderno dele, com as que sobraram para
        /// quem as guarda.
        [[nodiscard]] PontoExtra::Bolso BolsoDe(std::size_t quem = 0) const;

    private:
        std::vector<Prova> mProvas;
        std::vector<float> mNotas;
        bool mReprovou = false;
        bool mTrancado = false;
        /// Um por aluno, nunca vazio.
        std::vector<Aprendizados::Caderno> mCadernos;
        /// As melhorias de cada aluno, e a prova que a substitutiva refez (0, 1, 2...; -1 sem usar).
        std::vector<HorasDoSemestre::Efeitos> mMelhorias;
        int mSubstituida = -1;
        /// As escolhas que cada aluno fez ou pulou: uma por prova aprovada, e as do Veterano a parte.
        std::vector<int> mEscolhas;
        std::vector<int> mPoderes;
        /// As trocas que cada aluno ainda tem (kTrocas), e as da Monitoria.
        std::vector<int> mTrocas;
        std::vector<int> mTrocasDaMonitoria;
        /// Se alguma escolha dele ficou para tras com a troca dela por fazer.
        std::vector<bool> mSobrouTroca;
        /// A escolha de 'quem' acabou.
        void Escolheu(std::size_t quem);
        /// As estrelas que sobraram da ultima prova, por aluno.
        std::vector<int> mEstrelas;
    };

    /// Como o aluno 'quem' jogou o semestre 'a', para as mencoes dele (RecordeDoSemestre::Ganhas).
    /// 'cosmeticos': em quantos lugares ele usa algum; 'naPersonagem': em quantos deles nela.
    RecordeDoSemestre::Jeito JeitoDe(const Andamento& a, std::size_t quem, int cosmeticos, int naPersonagem);
}
