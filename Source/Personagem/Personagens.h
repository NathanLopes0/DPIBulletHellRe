//
// O catalogo de pecas da personagem, e a aparencia escolhida por um aluno.
//

#pragma once

#include <array>
#include <map>
#include <cstdint>
#include <string>
#include <vector>

/// Transforma texto em catalogo, responde o que e uma aparencia valida e diz quais camadas compoem
/// uma personagem.
namespace Personagens {

    /// Vermelho, verde e azul, de 0 a 255.
    using Rgb = std::array<unsigned char, 3>;

    struct Cor {
        std::string id;      ///< A chave estavel, o que vai para o save.
        std::string nome;    ///< o que aparece na tela
        unsigned char r = 255, g = 255, b = 255;
        /// As cores de quem tem mais de uma (o cabelo colorido), em faixas na diagonal. Vazia, a cor
        /// e uma so: r, g, b.
        std::vector<Rgb> faixas;
    };

    struct Peca {
        std::string id;      ///< A chave estavel.
        std::string nome;
        /// Caminho a partir de Assets/, sem extensao: quem carrega acrescenta .png para a imagem e
        /// .json para o atlas.
        std::string arte;
    };

    struct Categoria {
        std::string id;
        std::string nome;

        /// Ordem de desenho, do fundo para a frente.
        int ordem = 0;

        std::vector<Peca> pecas;
        std::vector<Cor> cores;

        /// O que vale para quem nao escolheu (o visitante, a ficha de antes de a categoria existir):
        /// o "padrao" do arquivo. Vazio, a primeira peca e a primeira cor. Separado da ordem das
        /// listas, que e a ordem em que a tela as mostra - as cores vao em ordem de tom, e o padrao
        /// nao precisa ser a primeira delas.
        std::string pecaPadrao;
        std::string corPadrao;

        [[nodiscard]] const Peca* PecaPor(const std::string& id) const;
        [[nodiscard]] const Cor*  CorPor(const std::string& id) const;
        /// O id da peca e o da cor padrao. So chamadas numa categoria com peca e cor (o leitor
        /// descarta as que ficam sem).
        [[nodiscard]] const std::string& PecaPadrao() const;
        [[nodiscard]] const std::string& CorPadrao() const;
    };

    /// Camada que todo mundo tem e ninguem escolhe, em cor final.
    struct CamadaFixa {
        std::string arte;
        int ordem = 0;
    };

    /// A camada de quem se formou: passou na materia 'materia' (o codigo em materias.json) e ganha
    /// 'arte', em cor final, por cima de tudo - o capelo. Para sempre, porque o recorde so sobe.
    struct Formatura {
        std::string materia;
        std::string arte;
        int ordem = 0;
        [[nodiscard]] bool Existe() const { return !materia.empty() && !arte.empty(); }
    };

    /// O que o aluno escolheu numa categoria.
    struct Escolha {
        std::string peca;
        std::string cor;
    };

    /// A aparencia de um aluno: uma escolha por categoria.
    struct Aparencia {
        std::map<std::string, Escolha> escolhas;

        [[nodiscard]] const Escolha* Por(const std::string& categoria) const;
        void Definir(const std::string& categoria, const Escolha& escolha);

        [[nodiscard]] bool Vazia() const { return escolhas.empty(); }
    };

    struct Predefinida {
        std::string id;
        std::string nome;
        Aparencia aparencia;
    };

    /// Uma camada ja resolvida, pronta para ser desenhada.
    struct Camada {
        std::string arte;
        int ordem = 0;

        /// False para as camadas fixas (olho, sapato), que saem na cor em que foram desenhadas.
        bool tingida = false;
        unsigned char r = 255, g = 255, b = 255;
        std::vector<Rgb> faixas;   ///< As de Cor::faixas.

        /// A cor que tinge o pixel (x, y) da folha: a unica, ou a da faixa em que ele cai. As faixas
        /// recomecam em cada quadro, para nao andarem pela peca durante a animacao.
        [[nodiscard]] Rgb CorEm(int x, int y) const;
    };

    struct Catalogo {
        std::vector<Categoria> categorias;
        std::vector<CamadaFixa> fixas;
        /// Vazia quando o arquivo nao diz.
        Formatura formatura;
        std::vector<Predefinida> predefinidas;

        /// Frases prontas dizendo o que estava errado no arquivo.
        std::vector<std::string> problemas;

        [[nodiscard]] const Categoria* Por(const std::string& id) const;

        /// Uma aparencia sorteada: uma peca e uma cor de cada categoria, da 'semente' (a mesma semente,
        /// a mesma aparencia). E o "jogar agora" de quem nao quer montar a personagem.
        [[nodiscard]] Aparencia Aleatoria(std::uint32_t semente) const;

        /// Conserta uma aparencia vinda de um save.
        [[nodiscard]] Aparencia Resolver(const Aparencia& pedida,
                                         std::vector<std::string>* trocas = nullptr) const;

        /// As camadas a compor, ja em ordem de desenho. Com 'formado', a camada da formatura vai junto.
        [[nodiscard]] std::vector<Camada> Camadas(const Aparencia& aparencia, bool formado = false) const;
    };

    /// O lado de um quadro da folha das pecas (ha teste travando isso) e a largura de uma faixa, em
    /// pixels da arte.
    inline constexpr int kLadoDoQuadro = 64;
    inline constexpr int kLarguraDaFaixa = 6;

    /// Interpreta o texto de personagens.json. Nunca lanca.
    Catalogo LerCatalogo(const std::string& textoJson);

    /// Se o texto serve como identificador (letras, numeros, - e _).
    bool IdServe(const std::string& id);

    /// Um canal de cor tingido por outro. A conta inteira do tingimento: a peca e desenhada em
    /// luminancia, e a cor escolhida multiplica cada canal.
    unsigned char Multiplicar(unsigned char valor, unsigned char cor);

    /// Um nome unico e estavel para uma aparencia - com o capelo ou sem ele.
    std::string ChaveDaAparencia(const Aparencia& aparencia, bool formado = false);

    /// Le "rrggbb" em componentes. False quando o texto nao serve.
    bool LerCorHex(const std::string& hex, unsigned char& r, unsigned char& g, unsigned char& b);
}
