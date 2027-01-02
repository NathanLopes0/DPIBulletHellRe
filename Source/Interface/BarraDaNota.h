//
// A barra da nota: o que ela mostra entre um quadro e outro.
//

#pragma once

#include <array>
#include <cstdint>

/// A nota pula; a barra, nao. Um acerto tira pontos de uma vez, e uma barra que pula junto nao
/// conta o que aconteceu - so que o numero mudou.
namespace BarraDaNota {

    struct Estado {
        float mostrada = 0.0f;
        float rastro = 0.0f;
        float rastroParado = 0.0f;   ///< quanto tempo o rastro ainda fica antes de encolher
        float brilho = 0.0f;         ///< 0 a 1
        float tremor = 0.0f;         ///< 0 a 1
        float dourado = 0.0f;        ///< 0 a 1: a ponta acesa pelo acerto de perto (Dourar)
        float nota = 0.0f;           ///< a ultima nota recebida
    };

    /// Quanto da distancia ate a nota o preenchimento anda por segundo.
    constexpr float kPerseguicao = 14.0f;
    /// O rastro fica parado isto antes de encolher...
    constexpr float kRastroParado = 0.35f;
    /// ...e encolhe a isto, em pontos de nota por segundo.
    constexpr float kRastroEncolhe = 45.0f;
    /// O brilho e o tremor se apagam a isto por segundo.
    constexpr float kApagaBrilho = 3.0f;
    constexpr float kApagaTremor = 4.0f;
    /// A luz dourada, mais devagar: entre um acerto de perto e o seguinte ela mal cai, e nao pisca.
    constexpr float kApagaDourado = 1.6f;
    /// Uma queda menor que isto nao sacode (o ganho por segundo do chefe que
    /// oscila nao deve fazer a barra tremer).
    constexpr float kQuedaQueSacode = 0.5f;

    /// A cor do cheio com a nota em 'nota': vermelho ate o exame, amarelo ate a aprovacao, verde dela em diante,
    /// e dourado na nota cheia. Dentro de cada faixa ela vai de um tom ao outro.
    struct Tom {
        std::uint8_t r = 0, g = 0, b = 0;
    };
    Tom Cor(float nota);

    /// A barra parada em 'nota': sem rastro, sem brilho.
    Estado Comecar(float nota);

    /// Um acerto de perto (Nota::FatorDePerto): a ponta da barra acende em dourado.
    void Dourar(Estado& e);

    /// Um quadro de 'dt' segundos com a nota em 'nota'.
    void Avancar(Estado& e, float nota, float dt);

    /// As marcas da barra: 40, a fase final (o exame); 60, a aprovacao.
    constexpr float kMarcaDoExame = 40.0f;
    constexpr float kMarcaDaAprovacao = 60.0f;
    /// E as finas, a cada 10.
    constexpr std::array<float, 9> kMarcasFinas = {10, 20, 30, 40, 50, 60, 70, 80, 90};

    // ---- Os raios da nota cheia ----
    //
    // Com a nota em 100 a barra fica dourada, e uns raiozinhos a atravessam, da esquerda para a
    // direita. Saem so do tempo, sem o sorteio da luta: desenhar nao muda a partida.

    struct Ponto {
        float x = 0.0f;
        float y = 0.0f;
    };
    constexpr int kRaios = 4;
    constexpr int kPontosDoRaio = 10;
    constexpr float kComprimentoDoRaio = 150.0f;
    /// Quantas vezes por segundo o raio muda de forma.
    constexpr float kFormasPorSegundo = 14.0f;
    /// Quanto o raio pode passar da barra, para cima e para baixo.
    constexpr float kSobraDoRaio = 5.0f;
    /// Os pontos do raio 'qual' (0 a kRaios - 1) no instante 'tempo', a partir do canto de cima da
    /// barra. Nas pontas da barra parte dele cai fora dela (x < 0 ou x > largura): isso nao se desenha.
    std::array<Ponto, kPontosDoRaio> Raio(int qual, float tempo, int largura, int altura);

    // ---- O 100 que se perde ----

    /// No acerto que tira o 100 do alcance (Nota::PerdeuACheia), um "100" dourado aparece em cima da
    /// ponta da barra, racha ao meio, e as metades caem.
    constexpr float kDuracaoDaQuebra = 1.1f;
    constexpr float kRachaEm = 0.35f;
    struct Quebra {
        float afastamento = 0.0f;   ///< px que cada metade andou para o lado dela
        float queda = 0.0f;         ///< px que elas cairam
        float giro = 0.0f;          ///< radianos, cada metade para o lado dela
        float cinza = 0.0f;         ///< 0 dourado, 1 apagado
        float opacidade = 0.0f;     ///< 0 a 1
    };
    /// A quebra 't' segundos depois do acerto. Antes de 0 e depois de kDuracaoDaQuebra, invisivel.
    Quebra QuebraDoCem(float t);

    /// Onde, em pixels a partir do comeco da barra, cai a nota 'nota' numa barra de 'largura'.
    float X(float nota, int largura);
}
