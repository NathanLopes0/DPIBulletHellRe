//
// Os dados gerais do Modo Semestre: o que se escolhe, com que nota se passa, onde se para e no que se gastam as horas.
//

#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Aluno/Cosmeticos.h"
#include "../Aluno/HorasDoSemestre.h"
#include "../Curso/Aprendizados/Catalogo.h"
#include "../Curso/Materias.h"
#include "../Curso/Semestre.h"

/// Uma linha por acontecimento, num arquivo que so cresce, e um resumo em HTML refeito a partir dele
/// (Documentacao/dados-do-semestre.md). Anonimo de proposito: nenhuma linha leva matricula, nome, hora nem a semente
/// do semestre, que o ligaria ao tentativas.csv. Puro: quem fala com o disco e o DadosDoSemestreArquivo.
namespace DadosDoSemestre {

    /// A versao do formato, em toda linha. Coluna nova vai sempre no fim (Tentativas::TrocarCabecalho).
    constexpr int kVersaoDoFormato = 1;

    enum class Evento {
        Comeco,           ///< um semestre novo
        Entrada,          ///< foi para a prova: se nada vier depois, o jogo fechou no meio dela
        Nota,             ///< a prova acabou
        Troca,            ///< trocou uma carta por outra
        Carta,            ///< escolheu uma carta
        Recusa,           ///< nao quis nenhuma
        Combo,            ///< a carta fechou uma classe
        Conexao,          ///< a carta ativou uma conexao dele
        ConexaoDaDupla,   ///< a carta ativou uma conexao com o parceiro
        Fim,              ///< concluiu, reprovou ou trancou
        Melhoria,         ///< comprou o proximo nivel de uma melhoria
        Cosmetico         ///< comprou um cosmetico
    };
    const char* Chave(Evento e);

    // O que vai na coluna "resultado".
    constexpr const char* kAprovado = "aprovado";
    constexpr const char* kReprovado = "reprovado";
    constexpr const char* kSubstitutiva = "substitutiva";   ///< reprovou, mas a Prova Substitutiva a refaz
    constexpr const char* kConcluido = "concluido";
    constexpr const char* kTrancadoNaProva = "trancado_na_prova";
    constexpr const char* kTrancadoEntreProvas = "trancado_entre_provas";

    struct Linha {
        std::string versaoDoJogo;
        std::string dia;           ///< "2026-10-28": sem a hora, que diria quem estava jogando
        std::string semestre;      ///< um codigo sorteado, o mesmo em todo o semestre; vazio na compra fora de um
        int sequencia = 0;         ///< a sequencia de provas (Semestre::Regras): separa as dificuldades
        std::string modo;          ///< "solo" ou "dupla"
        Evento evento = Evento::Comeco;
        int prova = 0;             ///< 1, 2, 3...; na carta, a que a deu (0: a do Veterano)
        int aluno = 0;             ///< 1 ou 2, na carta e na compra; 0 no que e dos dois
        std::string materia;       ///< o codigo: "INF213"
        std::string dificuldade;
        std::string resultado;
        std::optional<float> nota; ///< a da prova; no fim, a nota final (o CR)
        std::string chave;         ///< do poder, do combo, da melhoria ou do cosmetico
        std::string nome;          ///< o nome disso na tela; na nota, o da materia
        std::vector<std::string> oferecidas;   ///< na carta e na recusa: todas as que passaram pela mesa
        std::optional<int> horas;  ///< na nota, as que ela rendeu; na compra, as que custou
        int nivel = 0;             ///< da melhoria comprada
    };

    // ---- O arquivo ----

    std::string Cabecalho();
    std::string Escrever(const Linha& l);
    /// O arquivo lido de volta. A linha cortada, estragada ou de um evento que esta versao nao conhece fica de fora.
    /// Nunca lanca.
    std::vector<Linha> Ler(const std::string& csv);
    /// Se o resumo muda bastante com esta linha para ser refeito.
    bool PedeResumo(Evento e);

    /// O resumo inteiro, uma pagina que qualquer navegador abre.
    std::string Resumo(const std::vector<Linha>& linhas);

    // ---- Quem anota ----

    /// Acompanha um semestre e escreve as linhas dele. O Game o avisa; sem destino (a simulacao), nao anota nada.
    class Diario {
    public:
        using Destino = std::function<void(const std::vector<Linha>&)>;
        void Ligar(Destino destino) { mDestino = std::move(destino); }
        [[nodiscard]] bool Ligado() const { return static_cast<bool>(mDestino); }

        /// O codigo do semestre em curso, para o semestre guardado continuar com o mesmo.
        [[nodiscard]] const std::string& Codigo() const { return mCodigo; }

        void Comecou(const std::string& codigo, const Semestre::Andamento& a, int sequencia);
        /// De volta a um semestre guardado: o mesmo semestre, sem linha nova.
        void Continuou(const std::string& codigo, const Semestre::Andamento& a, int sequencia);
        /// O semestre saiu de jogo: as compras daqui em diante nao sao dele.
        void Saiu();

        void EntrouNaProva(const Semestre::Andamento& a, const Materias::Lista& materias);
        /// 'feita': a prova dessa nota, a 'numero' (1, 2, 3...). 'entrou': o que Andamento::Registrar disse.
        void TirouNota(const Semestre::Prova& feita, int numero, float nota, bool entrou, int horas,
                       const Materias::Lista& materias);
        /// As cartas da mesa antes da troca, e a que entrou.
        void Trocou(const Semestre::Andamento& a, std::size_t quem, const std::vector<Aprendizados::Id>& naMesa,
                    Aprendizados::Id nova);
        /// Antes de o andamento aprender 'id': o que ela fecha sai do caderno de agora.
        void VaiAprender(const Semestre::Andamento& a, std::size_t quem, const std::vector<Aprendizados::Id>& naMesa,
                         Aprendizados::Id id);
        /// Antes de o andamento pular a escolha.
        void VaiRecusar(const Semestre::Andamento& a, std::size_t quem, const std::vector<Aprendizados::Id>& naMesa);
        void Acabou(const Semestre::Andamento& a);

        void ComprouMelhoria(std::size_t quem, bool dupla, HorasDoSemestre::Melhoria m, int nivel, int horas);
        void ComprouCosmetico(std::size_t quem, bool dupla, const Cosmeticos::Item& item, int horas);

    private:
        [[nodiscard]] Linha Nova(Evento e) const;
        void Mandar(const std::vector<Linha>& linhas) const;
        void Mostrou(std::size_t quem, const std::vector<Aprendizados::Id>& cartas);
        /// As que passaram pela mesa dele nesta escolha, que acaba aqui.
        std::vector<std::string> TirarMostradas(std::size_t quem);

        Destino mDestino;
        std::string mCodigo;
        int mSequencia = 0;
        std::string mModo;
        bool mNaProva = false;
        std::vector<std::vector<std::string>> mMostradas;
    };
}
