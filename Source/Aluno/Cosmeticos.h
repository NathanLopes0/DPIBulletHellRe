//
// Os cosmeticos do aluno: o chapeu, o mascote, a cara da duvida, o rastro, a fala, a moldura do campo e a
// barra da nota, comprados com as horas complementares.
//

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// O catalogo sai de Assets/cosmeticos.json (CosmeticosArquivo), e o que o aluno tem e usa fica na ficha
/// dele. So aparencia: nenhum muda colisao, nota ou sorteio, e por isso valem em qualquer prova, e nao so
/// no semestre. Quem compra e grava e o Game. Puro: nao conhece disco nem SDL.
namespace Cosmeticos {

    /// Onde ele vai. O aluno usa um de cada ao mesmo tempo.
    enum class Lugar { Cabeca, Mascote, Duvida, Rastro, Fala, Moldura, Barra };
    /// Na ordem das colunas da loja.
    constexpr std::array<Lugar, 7> kLugares{Lugar::Cabeca, Lugar::Mascote, Lugar::Duvida, Lugar::Rastro,
                                            Lugar::Fala,   Lugar::Moldura, Lugar::Barra};
    /// Se ele vai na personagem. A moldura e a barra sao da tela da prova, que em dupla e dos dois (PorLado).
    constexpr bool NaPersonagem(const Lugar lugar) { return lugar != Lugar::Moldura && lugar != Lugar::Barra; }

    /// A chave, no catalogo e na ficha: "cabeca", "mascote", "duvida", "rastro", "fala", "moldura", "barra".
    const char* Chave(Lugar lugar);
    std::optional<Lugar> LugarPelaChave(const std::string& chave);
    /// O nome, na loja: "Cabeça", "Mascote"...
    const char* Nome(Lugar lugar);

    /// Como um rastro solta os pedacos dele.
    struct Rastro {
        float passo = 0.0f;      ///< quantos pixels o aluno anda entre um pedaco e outro; zero, so pelo tempo
        float aCada = 0.0f;      ///< de quantos em quantos segundos sai um, mesmo parado; zero, so pelo passo
        float vida = 1.0f;       ///< quanto um pedaco dura (s)
        float sobe = 0.0f;       ///< quanto ele sobe (px/s)
        bool naCabeca = false;   ///< sai da cabeca, e nao do pe
        bool bola = false;       ///< nao solta nada: e uma bola no pe dele (Enfeites::Bola)
    };

    /// Como uma barra da nota se veste. A cor do cheio nao e dela: e a da nota (BarraDaNota::Cor).
    struct Barra {
        int ponta = 0;           ///< a largura do desenho que anda na ponta (px da arte); zero, nenhum
        int alem = 0;            ///< quanto dele passa a frente da nota (px da arte)
        bool anda = false;       ///< o desenho do cheio anda com a ponta, e nao fica parado na barra
        std::array<unsigned, 2> metal{0x606888, 0x282C3E};   ///< o contorno, em cima e embaixo (0xRRGGBB)
    };

    struct Item {
        std::string chave;       ///< e tambem o nome da arte dele (Arte, Icone)
        Lugar lugar = Lugar::Cabeca;
        int preco = 0;           ///< em horas complementares
        std::string nome;
        std::string piada;       ///< o que a loja diz dele (PiadaEm)
        std::string antes;       ///< a chave que ele substituiu no catalogo; vazia, nenhuma
        int contagem = 0;        ///< o "{n}" da piada no ano 'anoDaContagem'; zero, sem contagem
        int anoDaContagem = 0;
        float pe = 0.0f;         ///< da cabeca: a altura, no quadro do aluno (px), em que o pe da arte encosta
        int quadros = 1;         ///< do rastro, da moldura e da ponta da barra: quantos desenhos a arte tem, lado a lado
        float porSegundo = 0.0f; ///< da moldura e da ponta da barra: quantos desses desenhos passam por segundo
        Rastro rastro;
        Barra barra;
        std::vector<std::string> frases;   ///< da fala
        bool aoSerAcertado = false;        ///< da fala: quando o professor o acerta, e nao de tempos em tempos
    };

    /// A piada nesse ano: o "{n}" desce um a cada ano que passa, ate 1. Um relogio atrasado nao o aumenta.
    std::string PiadaEm(const Item& item, int ano);

    /// Os caminhos, em Assets, da arte em jogo, do icone da loja e, da moldura, da arte embaixo da barra da nota.
    std::string Arte(const Item& item);
    std::string Icone(const Item& item);
    /// O do emote no fim de uma frase (Enfeites::SepararOEmote).
    std::string Emote(const std::string& nome);
    std::string Rodape(const Item& item);

    struct Catalogo {
        std::vector<Item> itens;
        std::vector<std::string> problemas;

        /// O item dessa chave; nulo se nao ha.
        [[nodiscard]] const Item* Por(const std::string& chave) const;
        /// Os de um lugar, na ordem do arquivo.
        [[nodiscard]] std::vector<const Item*> Do(Lugar lugar) const;
    };

    /// Le o catalogo. O item com problema fica de fora, e o motivo vai em 'problemas'. Nunca lanca.
    Catalogo LerCatalogo(const std::string& texto);

    /// Uma chave que cabe no catalogo, na ficha e num nome de arquivo: minusculas, algarismos e tracos.
    bool ChaveServe(const std::string& chave);

    /// O que o aluno tem, e o que ele usa em cada lugar. Nao confere nada contra o catalogo: um cosmetico
    /// que saiu dele continua na ficha, e so nao aparece.
    class Armario {
    public:
        [[nodiscard]] bool Vazio() const { return mTem.empty(); }
        [[nodiscard]] const std::set<std::string>& Tudo() const { return mTem; }
        [[nodiscard]] bool Tem(const std::string& chave) const { return mTem.count(chave) > 0; }
        /// A chave do que ele usa no lugar; vazia, nada.
        [[nodiscard]] const std::string& Usando(const Lugar lugar) const { return mUsa[static_cast<std::size_t>(lugar)]; }

        void Ganhar(const std::string& chave) { mTem.insert(chave); }
        /// 'nova' no lugar de 'antiga', guardada e em uso. Sem a antiga, nada.
        void Trocar(const std::string& antiga, const std::string& nova);
        /// Poe 'chave' no lugar, no lugar do que estava la. So o que ele tem; vazia, tira.
        void Usar(Lugar lugar, const std::string& chave);

    private:
        std::set<std::string> mTem;
        std::array<std::string, kLugares.size()> mUsa{};
    };

    /// Compra 'item' e ja o poe. Devolve quantas horas custou; zero, sem mudar nada, se elas nao pagam ou se
    /// ele ja o tem.
    int Comprar(const Item& item, int& horas, Armario& armario);
    /// Poe o item que ele tem, ou o tira se ja o usa. Devolve se mudou alguma coisa.
    bool Alternar(const Item& item, Armario& armario);

    /// O que ele usa, de cada lugar em que usa algo que existe.
    std::vector<const Item*> Usando(const Catalogo& catalogo, const Armario& armario);

    /// Um cosmetico da tela da prova, no lado esquerdo e no direito: em dupla o esquerdo e do primeiro aluno, e o
    /// direito, do segundo. Com um so dos dois usando (o outro e nulo), os dois lados sao dele.
    std::array<const Item*, 2> PorLado(const Item* doPrimeiro, const Item* doSegundo);

    /// O mesmo armario com as chaves de hoje: quem tinha um item substituido (Item::antes) fica com o novo, e o
    /// usa se usava o antigo.
    Armario ComAsChavesDeHoje(const Catalogo& catalogo, const Armario& armario);

    /// "pato,capivara": o armario de quem tem e usa esses (o --cosmeticos da simulacao). "todos" da tudo,
    /// sem por nada. O que nao existe vai para 'desconhecidos'.
    Armario LerChaves(const Catalogo& catalogo, const std::string& texto, std::vector<std::string>* desconhecidos = nullptr);
}
