//
// O idioma do jogo: o texto em portugues, trocado pelo do idioma na hora de ir para a tela.
//

#pragma once

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/// O codigo e os JSON continuam em portugues: a frase em portugues e a chave da traducao, como no gettext.
/// Quem traduz e a Font, por onde passa todo texto que se desenha ou se mede; nenhuma tela precisa saber
/// do idioma. As traducoes moram em Assets/Idiomas/<idioma>/ (Documentacao/idiomas.md).
namespace Idioma {

    enum class Lingua { Portugues, Ingles };
    constexpr int kLinguas = 2;

    /// O nome na tela de opcoes (cada um no proprio idioma), e no arquivo de opcoes - que e tambem o da
    /// pasta em Assets/Idiomas.
    const char* Nome(Lingua l);
    const char* NomeNoArquivo(Lingua l);
    /// A lingua de nome 'nome' no arquivo; false quando nao ha.
    bool DoArquivo(const std::string& nome, Lingua& saida);
    /// A lingua 'passo' casas depois, dando a volta.
    Lingua Mover(Lingua l, int passo);

    /// As traducoes de um idioma.
    ///
    /// Uma chave com marcas vale para todas as frases daquele molde, e a traducao diz onde cada pedaco
    /// entra, pelo numero dele:
    ///     "Recorde: {n}"                 -> "Best: {1}"
    ///     "Rival: {v} ({n}º) · faltam {n}" -> "Rival: {1} (#{2}) · {3} to go"
    ///   {n}  um numero (digitos, com ponto, virgula ou sinal)
    ///   {t}  um texto, que tambem se traduz
    ///   {l}  uma lista separada por ", ", traduzida item por item
    ///   {p}  uma palavra, que fica como esta
    ///   {v}  qualquer coisa, que fica como esta (um nome, uma matricula)
    class Dicionario {
    public:
        /// Junta as traducoes de um arquivo: grupos ("Menu": {...}) de frases "portugues": "traducao". O
        /// que nao se entende vira uma frase em 'problemas', com 'onde' na frente, e o resto vale.
        void Juntar(const std::string& json, const std::string& onde, std::vector<std::string>& problemas);

        /// A traducao de 'texto', ou false. Tenta a frase inteira; depois cada pedaco entre quebras de linha,
        /// " · " e espacos dobrados; e por fim os moldes, do que tem mais letra fixa para o que tem menos.
        /// Os pedacos que ficaram em portugues no meio de uma frase traduzida vao para 'faltas'.
        [[nodiscard]] bool Traduzir(const std::string& texto, std::string& saida,
                                    std::vector<std::string>* faltas = nullptr) const;

        [[nodiscard]] std::size_t Quantas() const { return mFrases.size() + mMoldes.size(); }

    private:
        struct Molde {
            std::vector<std::string> letras;   ///< o que fica antes de cada marca, e depois da ultima
            std::string marcas;                ///< 'n', 't', 'l', 'p' ou 'v', na ordem
            std::string traducao;
            std::size_t peso = 0;              ///< quantas letras fixas ele tem
        };
        [[nodiscard]] bool PeloMolde(const Molde& molde, const std::string& texto, std::string& saida,
                                     std::vector<std::string>* faltas) const;
        [[nodiscard]] bool AosPedacos(const std::string& texto, std::string& saida, std::vector<std::string>* faltas) const;
        [[nodiscard]] static bool LerMolde(const std::string& chave, Molde& molde);

        std::unordered_map<std::string, std::string> mFrases;
        std::vector<Molde> mMoldes;
    };

    /// A lingua em que o jogo escreve agora - uma so, da maquina, como as outras opcoes -, e as traducoes
    /// dela (vazias no portugues). Quem le o arquivo e o IdiomaArquivo.
    Lingua Atual();
    void Definir(Lingua l, Dicionario traducoes);

    /// Muda a cada Definir: quem guarda uma textura de texto a refaz quando ela muda.
    int Versao();

    /// O texto como vai para a tela: traduzido, ou o proprio quando o jogo esta em portugues ou a
    /// traducao falta.
    std::string NaTela(const std::string& texto);

    /// Anota cada texto que foi para a tela sem traducao, uma vez (--idioma). Retirar devolve os novos.
    void AnotarFaltas(bool anotar);
    std::vector<std::string> RetirarFaltas();
}
