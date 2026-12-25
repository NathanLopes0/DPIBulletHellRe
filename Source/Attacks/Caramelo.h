//
// As balas de caramelo do Mauro (INF 281): quem pergunta ganha uma.
//

#pragma once

#include "../Motor/Math.h"

/// Na aula dele, quem faz pergunta ganha uma bala de caramelo. Na prova tambem: a cada tantas Duvidas que ele
/// ouve, joga uma para a turma, e cada fase esconde outras onde a conta daquele dia manda. Toda bala paga
/// nota e abre uma onda curta em volta de quem a pegou. O Ponto Extra que ele solta e uma bala tambem.
namespace Caramelo {

    /// O gatilho dela em fases.json - em todas as fases, as extras do semestre tambem -, e a cara.
    constexpr const char* kGatilhoDaBala = "caramelo";
    constexpr const char* kCaraDaBala = "Bala";

    /// A cada quantas Duvidas ouvidas ele joga uma.
    constexpr int kPerguntas = 22;
    /// O que cada uma paga (bruto, Nota::Conta::Subir), e ate onde a onda dela limpa (px).
    constexpr float kNota = 0.8f;
    constexpr float kOnda = 110.0f;
    /// De que distancia se pega (px, do centro do aluno).
    constexpr float kAlcance = 34.0f;

    /// O arremesso: quanto a bala leva no ar, a altura do arco (px), e quanto espera no chao - os ultimos
    /// kPisca segundos piscando.
    constexpr float kVoo = 0.9f;
    constexpr float kArco = 130.0f;
    constexpr float kEspera = 5.0f;
    constexpr float kPisca = 1.3f;

    /// Onde esta a bala jogada de 'de' para 'para', 't' segundos depois.
    Vector2 NoAr(Vector2 de, Vector2 para, float t);
    /// Se ela aparece aos 't' s de no chao, de 'espera' que ela tem (pisca antes de sumir).
    bool Aparece(float t, float espera);
}
