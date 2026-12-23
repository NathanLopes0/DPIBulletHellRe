//
// O Modo Semestre aparecendo na tela de dificuldade, no dia em que o aluno o libera.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"

/// Quem passa na materia secreta volta da luta direto para a tela de dificuldade, e ela mostra o modo
/// novo aparecendo, em cinco tempos:
///   - o escuro: a tela de sempre, so com o Normal e o Dificil, apaga em poucos degraus;
///   - as provas: caem uma a uma do alto, no meio da tela, cada uma com a nota dela, subindo a escala;
///   - o capelo: cai por ultimo e abre a faixa, como uma janela de RPG, com um clarao, ondas e confete;
///   - o anuncio: o titulo desce, e o botao passa a valer;
///   - a ida: a faixa desce para o lugar dela, embaixo dos dois cartoes, ja com o cursor.
/// Tudo e funcao do tempo, em pixels de Destaque::kPixel e poucos quadros. 'quantas' e quantas provas o
/// semestre tem. Puro: so numeros. Quem desenha e a cena (Scenes/RevelacaoDoSemestre.h).
namespace SemestreAparece {

    // ---- Os tempos (segundos desde que a tela abriu) ----
    constexpr float kComecaOEscuro = 0.6f;    ///< os dois cartoes ja entraram
    constexpr float kEscuro = 1.0f;           ///< o veu termina de cobrir
    constexpr float kPrimeiraProva = 1.3f;    ///< a primeira pousa
    constexpr float kEntreProvas = 0.24f;
    constexpr float kRespiro = 0.5f;          ///< da ultima prova ao capelo
    constexpr float kQueda = 0.2f;            ///< cada uma leva isto para cair
    constexpr float kAnuncio = 0.45f;         ///< da faixa aberta ao titulo
    constexpr float kPodeSeguir = 1.5f;       ///< da faixa aberta ao botao valer
    constexpr float kSegueSozinha = 9.0f;     ///< da faixa aberta a ida, se ninguem apertar
    constexpr float kIda = 0.4f;

    /// Quando a prova 'k' pousa. A de numero 'quantas' e o capelo.
    float Pousa(int k, int quantas);
    /// Quando a faixa abre: com o capelo.
    float Abre(int quantas);

    /// A opacidade do veu (0 a 1), em degraus. 'naIda' (0 a 1, Ida): ele clareia ate 'comAFaixa', o de
    /// quando a faixa esta em foco.
    float Veu(float t, float naIda, float comAFaixa);
    constexpr float kVeuCheio = 0.95f;

    /// Uma prova, ou o capelo, chegando.
    struct Chegada {
        bool entrou = false;
        bool pousou = false;
        float altura = 0.0f;   ///< quanto ela ainda esta acima do lugar (px)
        float estalo = 0.0f;   ///< 1 no instante em que pousa, 0 pouco depois
    };
    Chegada ChegadaDe(int k, float t, int quantas);
    constexpr float kAlturaDaQueda = 480.0f;

    /// Quanto a faixa se desloca com cada pouso (px): um tranco para baixo e a volta, maior com o capelo.
    float Tranco(float t, int quantas);

    /// A janela da faixa abrindo: um risco que se alonga, e depois ganha altura. Fracoes da faixa inteira;
    /// largura 0, ela ainda nao existe.
    struct Janela {
        float largura = 0.0f;
        float altura = 0.0f;
    };
    Janela JanelaEm(float t, int quantas);
    /// A janela inteira: os textos da faixa ja cabem nela.
    bool Aberta(float t, int quantas);

    /// O clarao do capelo (0 a 1), em tres quadros.
    float Clarao(float t, int quantas);

    /// Um pixel solto: o meio dele, o lado e qual das tres cores.
    struct Pixel {
        Vector2 onde;
        int lado = 4;
        int cor = 0;
    };
    /// A poeira que cada pouso levanta, 'desde' segundos depois dele, dos dois lados de 'pe'.
    std::vector<Pixel> Poeira(const Vector2& pe, float desde);
    constexpr float kVidaDaPoeira = 0.3f;
    /// O confete do capelo: 'quantos' pixels que sobem de uma faixa de 'largura' px centrada em 'meio', e
    /// caem.
    std::vector<Pixel> Confete(const Vector2& meio, float largura, float desde, int quantos);
    constexpr float kVidaDoConfete = 1.8f;

    /// O titulo: a quantos pixels acima do lugar ele esta. Negativo, ele ainda nao apareceu.
    float AlturaDoTitulo(float t, int quantas);
    /// O aviso do botao, piscando.
    bool Aviso(float t, int quantas);

    /// A ida (0 a 1, em degraus), 'desde' segundos depois do botao; antes dele ('desde' < 0), 0.
    float Ida(float desde);
    /// Quanto depois de chegar ao lugar a faixa ainda levanta poeira, antes de a tela voltar ao aluno.
    constexpr float kAssenta = 0.3f;
}
