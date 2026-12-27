//
// O que a tela dos poderes diz: a lista do que o aluno tem no semestre, e o detalhe de cada um.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../Curso/Aprendizados/Catalogo.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Curso/Materias.h"
#include "../Curso/Semestre.h"

/// Os textos da tela que se abre entre as provas do semestre (TelaDosPoderes) e o cursor dela, sem SDL: o que a
/// cena desenha sai daqui, e os testes leem o mesmo.
namespace QuadroDosPoderes {

    enum class Grupo { Poder, Combo, Conexao };

    /// Uma coisa da lista.
    struct Item {
        Grupo grupo = Grupo::Poder;
        std::string nome;
        std::string curto;     ///< para a lista de meia tela
        std::string nota;      ///< a direita do nome: "2/3" no combo, "J2" na conexao com o parceiro; vazia no resto
        bool ativo = true;     ///< falso no combo que ainda nao fechou
        Aprendizados::Id id = Aprendizados::Id::Overclock;                       ///< o poder, ou o combo
        Aprendizados::Conexao conexao = Aprendizados::Conexao::Desvio;           ///< so na Conexao
        /// De quem a tela mostra a previa: o proprio poder; os da classe que o aluno tem, no combo; as duas pecas, na
        /// conexao.
        std::vector<Aprendizados::Id> pecas;
        std::string secao;     ///< o titulo da parte da lista em que ele esta
    };
    /// Os poderes do aluno 'quem', na ordem em que ele os aprendeu; os combos, fechados ou pela metade, na ordem das
    /// classes; e as conexoes, as dele e as que ele fecha com o parceiro.
    std::vector<Item> Itens(const Semestre::Andamento& a, std::size_t quem);
    /// Os que ele ainda nao tem, de todas as materias, para a escolha livre de antes da prova final
    /// (EscolhaLivre.h). Primeiro o que fecha alguma coisa: os combos em que so falta um, os que mais fecham na
    /// frente; depois as conexoes, as dele e as com o parceiro; e o resto por classe, com quantos dela ele tem. Cada
    /// um aparece uma vez so.
    std::vector<Item> Livres(const Semestre::Andamento& a, std::size_t quem);
    /// Algum aluno ja tem um poder para ver.
    bool TemOQueVer(const Semestre::Andamento& a);
    /// O aluno 'quem' ja tem.
    bool TemOQueVer(const Semestre::Andamento& a, std::size_t quem);

    /// Uma linha da lista: um item, ou o titulo de um grupo ("PODERES").
    struct Linha {
        int item = -1;         ///< -1 no titulo
        std::string titulo;
    };
    std::vector<Linha> Linhas(const std::vector<Item>& itens);
    /// O item 'passo' casas depois de 'atual', dando a volta.
    int Mover(int atual, int passo, int quantos);
    /// O comeco da secao seguinte a do item 'atual' ('passo' 1), ou o da anterior (-1), dando a volta.
    int MoverSecao(const std::vector<Item>& itens, int atual, int passo);
    /// A primeira linha na tela, com 'cabem' de cada vez: a lista so rola quando o item do cursor sai dela, e o
    /// titulo logo acima dele vem junto.
    int Topo(const std::vector<Linha>& linhas, int cursor, int topo, int cabem);

    struct Detalhe {
        std::string etiqueta;  ///< "TIRO", "COMBO DE TIRO 2/3", "CONEXÃO COM J2"
        std::string deOnde;    ///< a materia do poder, ou as pecas da conexao
        std::string frase;     ///< o que faz
        std::string conta;     ///< os limites da conexao, ou o que falta para o combo; vazia no poder
        std::vector<Aprendizados::Numero> numeros;   ///< so no poder
        std::vector<std::string> notas;              ///< com o que o poder se conecta, ou ainda pode se conectar
    };
    /// 'aFrente': os codigos das materias em que ainda se escolhe carta neste semestre (Semestre::MateriasAFrente).
    Detalhe Detalhar(const Semestre::Andamento& a, std::size_t quem, const Item& item, const std::vector<std::string>& aFrente,
                     const Materias::Lista& materias);
    /// O detalhe de um dos Livres: a etiqueta com quantos da classe o aluno tem ("TIRO 2/3"), e nas notas o que ele
    /// fecha - o combo e as conexoes -, com o que cada um faz se couber. 'curto': sem dizer o que fazem (em dupla).
    Detalhe DetalharLivre(const Semestre::Andamento& a, std::size_t quem, const Item& item, const Materias::Lista& materias, bool curto);
    /// Quantas notas cabem no detalhe: uma por conexao do poder, e a que apresenta as que ainda podem.
    constexpr std::size_t kNotas = 5;
}
