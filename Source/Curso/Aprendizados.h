//
// Os aprendizados do Modo Semestre: o catalogo, o caderno do aluno, as cartas de cada escolha e as
// regras puras de cada poder.
//

#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Motor/Math.h"

/// O que o aluno leva de cada materia aprovada no semestre (Documentacao/requisitos-semestre.md,
/// secao 5): um poder com um conceito dela, em tres niveis, que muda o jeito de jogar e tem a sua
/// cara. Aqui mora o que e regra - quais existem, o que o aluno ja tem, as cartas de cada escolha e
/// as contas de cada poder -; quem joga e o AprendizadosEmCampo, na batalha, e quem mostra as
/// cartas e a EscolhaDoAprendizado. Nao conhece Game, Scene nem SDL.
namespace Aprendizados {

    /// O que o poder mexe no jogo: as cartas de uma escolha variam de tipo quando da (S4).
    enum class Tipo { Tiro, Movimento, Defesa, Campo };

    /// Os aprendizados do catalogo. Por enquanto, os tres do passo 3 da ordem: um de cada tipo.
    enum class Id { ArvoreDeBusca, Overclock, Snapshot };

    constexpr int kNivelMaximo = 3;

    struct Descricao {
        Id id = Id::Overclock;
        std::string chave;     ///< "overclock": o nome na linha de comando (--aprendizados)
        std::string materia;   ///< "INF250": o codigo da materia de onde ele vem
        std::string nome;      ///< "overclock": o nome na carta
        std::string curto;     ///< "árvore": o nome na grade do canto da luta (S8), que tem pouco lugar
        Tipo tipo = Tipo::Movimento;
        std::string linha;     ///< o que ele faz, numa frase
        /// O que cada nivel traz: o 1 e o poder; o 2 e o 3, o que eles somam.
        std::array<std::string, kNivelMaximo> niveis;
    };

    /// Todos, na ordem do catalogo (requisitos-semestre.md, secao 5.2).
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// O aprendizado da materia de codigo 'codigo' ("INF250"), se ela tem um.
    std::optional<Id> DaMateria(const std::string& codigo);
    /// O aprendizado de chave 'chave' ("overclock"), se existe.
    std::optional<Id> DaChave(const std::string& chave);
    /// "TIRO", "MOVIMENTO", "DEFESA", "CAMPO": a etiqueta da carta.
    std::string NomeDoTipo(Tipo tipo);

    /// O caderno do aluno: o que ele aprendeu no semestre, na ordem, e em que nivel.
    class Caderno {
    public:
        /// 0: ainda nao tem.
        [[nodiscard]] int Nivel(Id id) const;
        [[nodiscard]] bool NoMaximo(Id id) const { return Nivel(id) >= kNivelMaximo; }
        /// Aprende 'id', ou sobe um nivel dele (D9). No maximo, nada muda. Devolve o nivel de agora.
        int Aprender(Id id);
        [[nodiscard]] const std::vector<std::pair<Id, int>>& Itens() const { return mItens; }
        [[nodiscard]] bool Vazio() const { return mItens.empty(); }

    private:
        std::vector<std::pair<Id, int>> mItens;
    };

    /// O caderno escrito como na linha de comando (--aprendizados): a chave de cada um, repetida uma
    /// vez por nivel, na ordem em que foi aprendido ("arvore,overclock,overclock"); vazio sem nenhum.
    std::string Chaves(const Caderno& caderno);
    /// O contrario de Chaves: cada chave aprende um nivel. As que nao existem ficam de fora, e vao para
    /// 'desconhecidas' quando ele vem.
    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas = nullptr);

    /// Uma carta da escolha: o aprendizado e o nivel que o aluno tera se a escolher.
    struct Carta {
        Id id = Id::Overclock;
        int nivel = 1;
        /// O da materia que acabou de ser aprovada: a primeira carta, quando existe.
        bool daMateria = false;
    };

    constexpr int kCartas = 3;

    /// As cartas da escolha depois de aprovar a materia 'materia' (o codigo), para quem tem 'caderno'
    /// (D8, S4): a da materia primeiro, se ela tem aprendizado e ele nao esta no maximo; depois as do
    /// resto do catalogo, de tipos que ainda nao sairam quando der, nunca as do nivel maximo. Ate
    /// kCartas, e vazio se o aluno ja tem tudo no maximo. A mesma semente da sempre as mesmas cartas.
    std::vector<Carta> Sortear(const Caderno& caderno, const std::string& materia, std::uint32_t semente);

    // ---- O overclock (INF 250, o Ricardo): segurar o foco carrega o clock; soltar arranca ----
    namespace Overclock {
        /// Quanto foco segurado leva o clock de 1 a 8 GHz (o clock da fase do Ricardo vai de 1 a 8 Hz).
        constexpr float kCargaCheia = 1.4f;
        constexpr float kClockMinimo = 1.0f;
        constexpr float kClockMaximo = 8.0f;
        /// O clock depois de segurar o foco por 'segurado' segundos.
        float Clock(float segurado);
        /// Abaixo deste clock, soltar o foco nao arranca: quem so tocou no foco para desviar nao sai
        /// disparado.
        constexpr float kClockParaArrancar = 2.0f;
        /// O arranque: por quanto tempo, e quantas vezes a velocidade de sempre.
        struct Arranque {
            float segundos = 0.0f;
            float fator = 1.0f;
        };
        /// O arranque de quem solta o foco com 'clock' GHz: mais forte e mais longo quanto mais carregou.
        Arranque DoClock(float clock);
        /// O nivel 2 solta uma Duvida a mais em cada borda do clock, durante o arranque: o tempo entre
        /// duas bordas (s), com o clock de 'clock' GHz.
        float EntreBordas(float clock);
        /// O primeiro ciclo do arranque, em que o nivel 3 atravessa os tiros (s).
        constexpr float kPrimeiroCiclo = 0.22f;
    }

    // ---- A arvore de busca (INF 213, o Salles): a Duvida desce ate o professor comparando ----
    namespace ArvoreDeBusca {
        /// A subida entre duas comparacoes (px).
        constexpr float kAlturaDoPasso = 70.0f;
        /// O alcance da busca para o lado (px): o primeiro passo vai a metade, e cada um a metade do
        /// anterior - a busca binaria, no espaco.
        constexpr float kAlcance = 480.0f;
        /// Depois de tantas comparacoes a Duvida ja chegou: segue reto.
        constexpr int kPassos = 7;
        /// A rapidez da Duvida que busca (px/s): mais lenta que a de sempre, para o galho se ver.
        constexpr float kRapidez = 1050.0f;
        /// Quanto a Duvida vai para o lado no passo 'k' (0, 1, 2...): a metade do anterior.
        float Lado(int k);
        /// Se a Duvida de numero 'n' (0, 1, 2... na luta) busca, no nivel 'nivel': no 1, uma em
        /// cada tres; do 2 em diante, todas.
        bool Busca(int nivel, int n);
        /// A comparacao da Duvida em 'x' com o professor em 'alvo': -1 ('<', ele a esquerda), +1 ('>'),
        /// e 0 quando ele ja esta na frente (achou).
        int Comparar(float x, float alvo);
        /// Mais perto que isto (px), a comparacao acha.
        constexpr float kAchou = 6.0f;
        /// O rumo (unitario, para cima) do passo 'k' para o lado 'sinal' (-1, 0 ou +1).
        Vector2 Rumo(int k, int sinal);
        /// O nivel 3: nas primeiras comparacoes nasce tambem o outro filho, menor, para o outro lado.
        constexpr int kPassosComOutroFilho = 2;
        constexpr float kEscalaDoOutroFilho = 0.6f;
        /// Quanto o galho fica na tela (s).
        constexpr float kVidaDoGalho = 0.5f;
    }

    // ---- O snapshot (INF 451, o Goulart): a VM guarda um ponto; o acerto restaura ----
    namespace Snapshot {
        /// De quanto em quanto tempo a VM tira um snapshot, com o aluno sao: sem levar tiro nesse
        /// tempo e sem tiro colado nele.
        constexpr float kIntervalo = 5.0f;
        /// Tiro do professor mais perto que isto (px) quer dizer que o aluno nao esta sao.
        constexpr float kColado = 60.0f;
        /// Depois de restaurar, quanto a VM leva para tirar outro: 12 s, e 8 do nivel 2 em diante.
        float Espera(int nivel);
        /// A volta pelo rastro ate o snapshot (s).
        constexpr float kRestaurar = 0.35f;
        /// Depois de chegar, um pouco sem levar tiro (s): o snapshot era seguro, o campo agora talvez nao.
        constexpr float kGraca = 0.5f;
        /// O nivel 3: o reboot apaga os tiros a esta distancia do snapshot (px) quando o aluno chega.
        constexpr float kRaioDoReboot = 90.0f;
        /// De quanto em quanto tempo o rastro guarda um ponto (s), e quantos no maximo.
        constexpr float kPassoDoRastro = 0.05f;
        constexpr int kPontosDoRastro = 240;
    }

    // ---- A previa das cartas ----

    /// O poder em miniatura, para a carta da escolha: um campo de 1 x 1 (o professor em cima, o
    /// aluno embaixo) em pontos, tracos e rotulos curtos, com a legenda do passo - como a previa dos
    /// poderes de orientador (Poder::Previa). Volta ao comeco a cada kCicloDaPrevia.
    enum class Marca { Aluno, Professor, TiroDoProfessor, Duvida, Efeito, Apagado };
    struct Ponto {
        Marca marca = Marca::Duvida;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Traco {
        Marca cor = Marca::Efeito;
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };
    struct Rotulo {
        std::string texto;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Quadro {
        std::vector<Ponto> pontos;
        std::vector<Traco> tracos;
        /// No maximo kRotulos, para a carta guardar o texto de cada um.
        std::vector<Rotulo> rotulos;
        std::string legenda;
    };
    constexpr float kCicloDaPrevia = 3.2f;
    constexpr int kRotulos = 2;
    /// O quadro do aprendizado 'id' no nivel 'nivel', 'tempo' segundos depois do comeco.
    Quadro Previa(Id id, int nivel, float tempo);
}
