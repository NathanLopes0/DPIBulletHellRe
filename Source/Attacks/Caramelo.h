//
// As balas de caramelo do Mauro (INF 281): quem pergunta ganha uma.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Nota.h"

/// Na aula dele, quem faz pergunta ganha uma bala de caramelo. Na prova, so elas dao nota: acertar o professor
/// nao sobe nada (Boss::SoPagaNoQueEntrega), mas a cada tantas Duvidas que ele ouve ele joga uma em algum lugar
/// do campo, e e preciso ir busca-la. Cada fase esconde outras onde a conta daquele dia manda. Toda bala abre
/// uma onda curta em volta de quem a pegou. O Ponto Extra que ele solta e uma bala tambem.
namespace Caramelo {

    /// O gatilho dela em fases.json - em todas as fases, as extras do semestre tambem -, e a cara.
    constexpr const char* kGatilhoDaBala = "caramelo";
    constexpr const char* kCaraDaBala = "Bala";

    /// A cada quantas Duvidas ouvidas ele joga uma, e quanto isso e no que elas pagariam (bruto): e nessa moeda
    /// que ele conta. Assim a Duvida de perto, a mais pesada, o raspao e a fase limpa tambem apressam a bala.
    constexpr int kPerguntas = 12;
    constexpr float kCusto = static_cast<float>(kPerguntas) * Nota::kGanhoPorAcerto;
    /// Entre uma jogada e a seguinte (s), e quantas das jogadas cabem no campo: com mais, ele espera.
    constexpr float kEntreJogadas = 0.9f;
    constexpr int kNoCampo = 3;
    /// O que cada uma paga (bruto, Nota::Conta::Entregar) - a do Ponto Extra, menos -, e ate onde a onda dela
    /// limpa (px).
    constexpr float kNota = 4.0f;
    constexpr float kNotaDoPontoExtra = 2.0f;
    constexpr float kOnda = 80.0f;
    /// De que distancia se pega (px, do centro do aluno).
    constexpr float kAlcance = 34.0f;

    /// O arremesso: quanto a bala leva no ar, a altura do arco (px), e quanto espera no chao - os ultimos
    /// kPisca segundos piscando.
    constexpr float kVoo = 0.9f;
    constexpr float kArco = 130.0f;
    constexpr float kEspera = 4.5f;
    constexpr float kPisca = 1.3f;

    /// A que distancia de quem joga ela cai, ao menos (px): e preciso andar ate ela.
    constexpr float kLongeDoAluno = 190.0f;
    /// O lugar da jogada: dos 'candidatos', o primeiro a kLongeDoAluno de todos os 'alunos'; sem nenhum, o que
    /// fica mais longe do aluno mais perto dele. Sem candidatos, a origem.
    Vector2 Lugar(const std::vector<Vector2>& candidatos, const std::vector<Vector2>& alunos);
    /// Nas fases extras do semestre (Assets/Attacks/mauro/fases-semestre.json), as etapas de kEtapaDaExtra s, e a
    /// bala que cada uma deixa onde a conta manda, em fracao do campo: no transporte, no destino ja atendido; na
    /// dualidade, entre as linhas do primal e entre as colunas do dual. Vazio fora delas.
    constexpr const char* kFaseDoTransporte = "StateFour";
    constexpr const char* kFaseDaDualidade = "StateFive";
    constexpr float kEtapaDaExtra = 4.0f;
    std::optional<Vector2> DaExtra(const std::string& fase, int etapa);

    /// Quantas vale a bala jogada com 'guardado' de bruto: a recheada junta ate kRecheada, quando os alunos
    /// ganham mais depressa do que ele joga (os cadernos de ataque do semestre). Zero, ainda nao da para jogar.
    constexpr int kRecheada = 2;
    int Vale(float guardado);
    /// Quanto falta para a proxima, de 0 (nada ouvido) a 1 (ja pode jogar), com 'guardado' de bruto.
    float Quanto(float guardado);

    /// Onde esta a bala jogada de 'de' para 'para', 't' segundos depois.
    Vector2 NoAr(Vector2 de, Vector2 para, float t);
    /// Se ela aparece aos 't' s de no chao, de 'espera' que ela tem (pisca antes de sumir).
    bool Aparece(float t, float espera);
}
