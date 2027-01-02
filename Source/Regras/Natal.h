//
// O Natal: em dezembro, os professores de gorro, o D do titulo tambem, e neve na selecao de fases.
//

#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <vector>

/// So o enfeite: nada aqui muda uma regra, uma colisao ou um sorteio da prova, e por isso a linha de
/// base nao muda com o mes. Quando ele liga - e as outras datas do ano, que usam os mesmos lugares de
/// chapeu - esta em DatasDoAno.h. Onde o gorro vai sai do proprio desenho (o alfa de cada quadro), e nao de
/// uma tabela por professor: um professor novo, ou uma arte nova, ja chega de gorro. Nao conhece SDL
/// nem disco; quem le a imagem e NatalArquivo.
namespace Natal {

    /// A folha e de um professor? "Teachers/DPIBH<Nome>.png", direto na pasta: as questoes
    /// (Teachers/Projectiles) nao ganham gorro.
    bool FolhaDeProfessor(const std::string& caminho);

    /// O desenho do gorro (Ferramentas/gerar_natal.py), relativo a Assets.
    constexpr const char* kFolhaDoGorro = "Icons/DPIBHGorroDeNatal.png";
    /// Onde a aba do desenho comeca e termina, em pixels da imagem; o pe da aba e a ultima linha.
    constexpr float kAbaDe = 3.0f;
    constexpr float kAbaAte = 28.0f;
    /// A altura da imagem do gorro, para saber quanto ele sobe acima da aba.
    constexpr float kAlturaDaImagem = 27.0f;

    /// O que vai na cabeca: o desenho (em Assets), a faixa dele que fica da largura da cabeca - de que coluna a
    /// que coluna - e a altura da imagem. O pe e a ultima linha: quem senta mais alto (uma maca, uma xicara) tem
    /// linhas vazias embaixo. Cada data do ano tem o seu (DatasDoAno.h), e o gorro e o do Natal.
    struct Chapeu {
        const char* arte = kFolhaDoGorro;
        float abaDe = kAbaDe;
        float abaAte = kAbaAte;
        float altura = kAlturaDaImagem;
    };
    constexpr Chapeu kGorro{};

    /// Onde o gorro vai, em pixels do quadro desenhado: o meio e o pe da aba, a largura da aba e a
    /// inclinacao, em graus no sentido do relogio (o do SDL).
    struct Gorro {
        float centroX = 0.0f;
        float baseY = 0.0f;
        float largura = 0.0f;
        float angulo = 0.0f;
    };

    /// O alfa de um quadro, linha a linha.
    struct Alfa {
        int largura = 0;
        int altura = 0;
        std::vector<std::uint8_t> valores;   ///< largura * altura
        /// O pixel desenhado (alfa de metade para cima)? Fora do quadro, nao.
        [[nodiscard]] bool Cheio(int x, int y) const;
    };

    /// Quantas linhas do alto do desenho contam como a cabeca: um decimo da altura.
    constexpr float kFaixaDaCabeca = 0.10f;
    /// Uma cabeca mais larga que isto (da largura do quadro) e um cartao, a arte provisoria.
    constexpr float kLarguraDeCartao = 0.6f;

    /// O gorro de um professor: na cabeca de quem tem corpo - um pouco mais largo que ela, descendo
    /// um terco dela para cobrir o cabelo -, e no canto de cima, torto, de quem ainda e um cartao.
    /// Vazio num quadro transparente.
    std::optional<Gorro> NaCabeca(const Alfa& quadro);

    /// O gorro do titulo: na primeira letra (o D de "DPI"), no canto de cima, torto para a esquerda.
    /// So a metade de cima da imagem conta - embaixo fica o "Bullet Hell". 'topoVisivel' e a linha da
    /// imagem que fica na borda de cima da tela (negativa quando sobra tela acima dela): sem espaco
    /// acima da letra, o gorro desce sobre ela ate caber inteiro. Sem limite, ele fica em cima. Vazio
    /// sem letra.
    std::optional<Gorro> NaPrimeiraLetra(const Alfa& imagem,
                                         float topoVisivel = -std::numeric_limits<float>::infinity(),
                                         const Chapeu& chapeu = kGorro);

    /// O gorro na tela: o retangulo da imagem dele, o angulo e o pivo (o pe da aba, relativo ao
    /// retangulo), para o SDL_RenderCopyEx.
    struct NaTelaDoGorro {
        int x = 0;
        int y = 0;
        int w = 0;
        int h = 0;
        double angulo = 0.0;
        int pivoX = 0;
        int pivoY = 0;
    };

    /// O desenho de onde o gorro sai: o retangulo dele na tela, a largura do quadro na folha, o angulo
    /// com que ele e desenhado (girando em volta do meio) e se ele vai espelhado.
    struct Desenho {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
        float larguraDoQuadro = 1.0f;
        double angulo = 0.0;
        bool espelhado = false;
    };

    /// Onde a imagem do gorro ('larguraDaImagem' x 'alturaDaImagem') vai, para ficar no lugar 'g' de
    /// um desenho que pode estar ampliado, girado ou espelhado.
    NaTelaDoGorro NaTela(const Gorro& g, const Desenho& desenho, int larguraDaImagem, int alturaDaImagem,
                         const Chapeu& chapeu = kGorro);

    // ---- A neve da selecao de fases ----

    /// Flocos quadrados, de pixel art, caindo e balancando; o maior cai mais rapido e brilha mais,
    /// como se estivesse mais perto. Um sorteador proprio: a neve nao mexe no do jogo.
    class Neve {
    public:
        struct Floco {
            float x = 0.0f;         ///< o meio do balanco
            float y = 0.0f;
            float lado = 3.0f;      ///< pixels
            float queda = 40.0f;    ///< pixels por segundo
            float balanco = 12.0f;  ///< quanto ele vai para os lados
            float fase = 0.0f;
            float luz = 220.0f;     ///< o alfa, de 0 a 255
            /// Onde ele esta agora, com o balanco.
            [[nodiscard]] float X() const;
        };

        Neve(float largura, float altura, int quantos, std::uint32_t semente);

        void Atualizar(float deltaTime);
        [[nodiscard]] const std::vector<Floco>& Flocos() const { return mFlocos; }

        static constexpr float kMenorLado = 3.0f;
        static constexpr float kMaiorLado = 6.0f;
        static constexpr float kQuedaDoMenor = 22.0f;
        static constexpr float kQuedaDoMaior = 70.0f;
        /// Quantas voltas de balanco por segundo.
        static constexpr float kRitmoDoBalanco = 0.35f;

    private:
        /// Um floco novo; 'noAlto': nasce logo acima da tela, e nao em qualquer altura.
        Floco Sortear(bool noAlto);

        float mLargura;
        float mAltura;
        std::mt19937 mSorteio;
        std::vector<Floco> mFlocos;
    };

    /// Quantos flocos uma tela deste tamanho leva: um a cada 6.000 pixels, 160 em 1200x800.
    int FlocosPara(float largura, float altura);
}
