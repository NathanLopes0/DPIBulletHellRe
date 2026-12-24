//
// A bolha do Ponto Extra que cai: o que mostra, sem dizer, que ele nao machuca e e para pegar.
//

#pragma once

#include <algorithm>
#include <cmath>

#include "../Motor/Math.h"
#include "../Regras/PontoExtra.h"

/// Os tiros sao secos e andam para fora do professor. A estrela e o contrario: vem numa bolha que respira, os brilhos
/// andam para dentro dela, e perto de um aluno ela se estica para ele e solta um fio de brilhos ate ele. E forma e
/// movimento, e nao so cor. Puro: so contas; quem desenha e o DrawBolhaDaEstrelaComponent.
namespace BolhaDaEstrela {

    /// O raio dela parada (px). Cabe no colisor da estrela (32): quem encosta na bolha ja pegou.
    constexpr float kRaio = 27.0f;
    /// Quanto ela respira, para mais e para menos (px), e em quanto tempo (s).
    constexpr float kRespiro = 2.0f;
    constexpr float kPeriodo = 1.3f;

    inline float Raio(const float t) { return kRaio + kRespiro * std::sin(t * Math::TwoPi / kPeriodo); }

    /// Um brilho: onde ele esta, contado do centro da estrela, e quao aceso (0 a 1).
    struct Brilho {
        Vector2 onde;
        float aceso = 0.0f;
    };

    /// Os brilhos que a bolha junta: nascem apagados em kDeLonge e chegam acesos na borda dela.
    constexpr int kBrilhos = 8;
    constexpr float kDeLonge = 64.0f;
    constexpr float kChegaEm = 1.2f;

    inline Brilho Chegando(const int k, const float t) {
        const float vez = t / kChegaEm + static_cast<float>(k) * 3.0f / static_cast<float>(kBrilhos);
        const float u = vez - std::floor(vez);
        const float angulo = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kBrilhos) + 0.35f * t;
        const float raio = kDeLonge + (kRaio + kRespiro - kDeLonge) * u * u;
        return {Vector2(std::cos(angulo), std::sin(angulo)) * raio, std::min(1.0f, 1.6f * u)};
    }

    /// Quanto ela chama um aluno a 'distancia' px: 0 de kChamaDe para longe, 1 de kChamaToda, onde ela ja e puxada, para perto.
    constexpr float kChamaDe = 260.0f;
    constexpr float kChamaToda = PontoExtra::kPuxaDe;

    inline float Chamado(const float distancia) {
        return std::clamp((kChamaDe - distancia) / (kChamaDe - kChamaToda), 0.0f, 1.0f);
    }

    /// Quanto ela se estica para o aluno (px), com 'chamado' de 0 a 1.
    constexpr float kEstica = 7.0f;

    /// O ponto da borda no 'angulo', com a bolha esticada para 'rumo' (unitario) pelo 'chamado'.
    inline Vector2 Borda(const float t, const float angulo, const Vector2 rumo, const float chamado) {
        const Vector2 lado(std::cos(angulo), std::sin(angulo));
        const float deFrente = std::max(0.0f, Vector2::Dot(lado, rumo));
        return lado * (Raio(t) + kEstica * chamado * deFrente * deFrente * deFrente);
    }

    /// O fio de brilhos ate o aluno: a distancia entre dois e a rapidez (px, px/s). O 'k'-esimo esta a tantos px do
    /// centro da estrela; passou do aluno, nao existe.
    constexpr float kEntreOsDoFio = 26.0f;
    constexpr float kRapidezDoFio = 90.0f;

    inline float NoFio(const int k, const float t) {
        return kRaio + kEstica + std::fmod(t * kRapidezDoFio, kEntreOsDoFio) + static_cast<float>(k) * kEntreOsDoFio;
    }
}
