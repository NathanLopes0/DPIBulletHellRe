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
    };
    /// Os poderes do aluno 'quem', na ordem em que ele os aprendeu; os combos, fechados ou pela metade, na ordem das
    /// classes; e as conexoes, as dele e as que ele fecha com o parceiro.
    std::vector<Item> Itens(const Semestre::Andamento& a, std::size_t quem);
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
    /// Quantas notas cabem no detalhe: uma por conexao do poder, e a que apresenta as que ainda podem.
    constexpr std::size_t kNotas = 5;
}
