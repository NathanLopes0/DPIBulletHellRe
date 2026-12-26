//
// A fase 3 do Daniel: o overfitting - o modelo que decora o aluno, e o professor que nao gosta disso.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"

/// O professor treina um modelo com os passos do aluno. O modelo grava por onde ele anda (os pontos
/// brancos: os dados de treino) e desenha uma curva que passa EXATAMENTE por todos eles, cheia de
/// voltas - o retrato do overfitting. Dela sai uma regra so, em rodadas:
///   1. a mira segue o aluno: ela fica onde ele vai estar se continuar andando como agora (parado, em
///      cima dele);
///   2. a mira trava, e os nucleos do modelo - so eles - atiram nela;
///   3. quem continuou igual chega la junto com os tiros. Quem virou, freou ou voltou fez o modelo
///      errar, e os nucleos abrem por kAbertosPorErro segundos.
///
/// Os nucleos sao tres, em volta do professor, todos do tipo que vence o do aluno: os tiros deles
/// machucam, e os do aluno tiram a metade deles. Eles chegam nas k-medias e ficam ate a repescagem,
/// atirando, com o dano guardado de uma fase para a outra; o quebrado nao volta. O aberto apanha, o
/// fechado so faz "tim".
namespace Sobreajuste {

    constexpr const char* kFase = "StateThree";

    /// No comeco o modelo so grava; depois vem as rodadas, ate o fim da fase.
    constexpr float kTreino = 4.0f;

    /// A memoria do modelo: um ponto a cada kEntreRegistros segundos, os ultimos kMaisRegistros.
    constexpr float kEntreRegistros = 0.25f;
    constexpr int kMaisRegistros = 24;
    struct Memoria {
        std::vector<Vector2> pontos;
        float proximo = 0.0f;
    };
    void Registrar(Memoria& m, Vector2 aluno, float agora);

    /// Para onde o aluno vai: o ultimo ponto mais a velocidade media dos ultimos 'janela' registros,
    /// 'adiante' segundos a frente. Sem dois pontos, o ultimo (ou o zero).
    Vector2 Previsao(const Memoria& m, float adiante, int janela = 2);

    /// O modelo errou: quando os tiros chegaram na mira, o aluno estava a mais de kFolga px dela.
    constexpr float kFolga = 70.0f;
    bool Errou(Vector2 aluno, Vector2 mira);

    /// A curva sobreajustada: passa por todos os 'pontos', na ordem (Catmull-Rom, 'porTrecho' pedacos
    /// entre dois pontos), e ainda balanca 'exagero' px para os lados entre eles - as voltas de quem
    /// decorou o ruido.
    std::vector<Vector2> Curva(const std::vector<Vector2>& pontos, int porTrecho, float exagero);

    /// Os nucleos: tres, em volta do professor, girando devagar. 'achatado': a altura da orbita sobre a
    /// largura (nas outras fases o professor fica mais no alto, e ela e mais chata).
    constexpr int kNucleos = 3;
    constexpr float kRaioDaOrbita = 110.0f;
    constexpr float kGiroDaOrbita = 28.0f;    ///< graus por segundo
    constexpr float kAchatado = 0.7f;
    constexpr float kAchatadoNoAlto = 0.45f;
    Vector2 OndeDoNucleo(int k, Vector2 professor, float t, float achatado = kAchatado);
    /// O tipo do nucleo 'k': o que vence o do aluno. Em dupla, os nucleos se dividem entre os alunos.
    int TipoDoNucleo(int k, const std::vector<int>& tiposDosAlunos);
    /// Qual atira nas outras fases: um de cada vez, trocando a cada kEntreVezes. Abertos, la, estao todos.
    constexpr float kEntreVezes = 2.5f;
    bool NaVez(int k, float t);
    /// Se estao abertos nesta fase, os tres juntos: so fecham na previsao, ate o modelo errar
    /// ('abertosAte'). Quem engana o modelo rodada atras de rodada nao os ve fechar.
    constexpr float kAbertosPorErro = 2.8f;
    bool Aberto(float t, float abertosAte);
    /// A que distancia do centro o tiro do aluno pega no nucleo aberto: ate o anel do alvo, mais que o
    /// desenho. O fechado para so o que bate nele.
    constexpr float kAlcanceDoNucleo = 32.0f;

    struct Degrau {
        float mirando = 0.9f;               ///< quanto a mira segue o aluno antes de travar
        float velocidade = 340.0f;          ///< a dos tiros na mira
        int tirosNaMira = 5;                ///< de cada nucleo
        float entreRodadas = 0.25f;         ///< do julgamento ate a mira seguinte
        float entreTirosNoAlto = 1.0f;      ///< nas outras fases: o leque do nucleo aberto
        int tirosNoAlto = 3;
        float velocidadeNoAlto = 210.0f;
        float vidaDoNucleo = 13.0f;         ///< o tiro do aluno tira a metade (Tipos::kDesvantagem)
        float premioDoNucleo = 2.5f;
        float entreLeques = 1.7f;           ///< o leque do professor, sem nucleos
        int tirosDoLeque = 9;
    };
    Degrau DegrauDo(Dificuldade::Nivel nivel);
}
