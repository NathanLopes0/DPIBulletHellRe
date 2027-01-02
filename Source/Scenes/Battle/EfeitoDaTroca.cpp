//
// O desenho do Intercambio.
//

#include "EfeitoDaTroca.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "../Scene.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Conforto.h"
#include "../../Interface/Hud.h"
#include "../../Regras/Intercambio.h"

namespace {
    constexpr SDL_Color kClaro{255, 250, 225, 255};

    /// 'cor' com a opacidade 'a', de 0 a 1.
    SDL_Color Com(const SDL_Color cor, const float a) {
        return {cor.r, cor.g, cor.b, static_cast<Uint8>(std::clamp(a, 0.0f, 1.0f) * 255.0f)};
    }

    /// A cor do aluno: em dupla, diz qual dos dois vai para onde.
    SDL_Color CorDe(const std::size_t quem) {
        const Hud::Rgb c = Hud::CorDoAluno(quem);
        return {c.r, c.g, c.b, 255};
    }
}

EfeitoDaTroca::EfeitoDaTroca(Scene& cena) {
    auto dono = std::make_unique<Actor>(&cena);
    mLinhas = dono->AddComponent<DrawLinhasComponent>(kOrdem);
    cena.AddActor(std::move(dono));
}

float EfeitoDaTroca::AlturaDoCaminho(const std::size_t quem) {
    // Em dupla os dois caminhos ligam os mesmos lugares: um passa por cima do outro.
    return 46.0f + 34.0f * static_cast<float>(quem);
}

void EfeitoDaTroca::Trocou(const std::vector<Vector2>& de, const std::vector<Vector2>& para) {
    mViagens.clear();
    for (std::size_t i = 0; i < de.size() && i < para.size(); ++i) mViagens.push_back({de[i], para[i], i});
    mDesdeATroca = 0.0f;
}

void EfeitoDaTroca::Atualizar(const float deltaTime, const float proximidade, const std::vector<Vector2>& alunos,
                              const std::vector<Vector2>& destinos) {
    mLinhas->Limpar();

    if (proximidade > 0.0f) {
        mAndar = std::fmod(mAndar + deltaTime * (0.6f + 2.2f * proximidade), 1.0f);
        for (std::size_t i = 0; i < alunos.size() && i < destinos.size(); ++i) {
            DesenharAviso(proximidade, i, alunos[i], destinos[i]);
        }
    }

    if (mViagens.empty()) return;
    mDesdeATroca += deltaTime;
    if (mDesdeATroca >= kDuracaoDaTroca) {
        mViagens.clear();
        return;
    }
    for (const Viagem& v : mViagens) DesenharViagem(v);
}

void EfeitoDaTroca::DesenharAviso(const float proximidade, const std::size_t quem, const Vector2& aluno,
                                  const Vector2& destino) {
    const SDL_Color cor = CorDe(quem);
    const float pulso = Intercambio::Pulso(proximidade);
    const float forca = 0.3f + 0.5f * proximidade + 0.2f * pulso * proximidade;

    // Em volta do aluno: o anel se fecha sobre ele, e o arco claro se enche ate a troca.
    const float raio = 66.0f - 24.0f * proximidade;
    Arco(aluno, raio, 1.0f, Com(cor, 0.45f * forca));
    for (int k = 0; k < 3; ++k) Arco(aluno, raio - static_cast<float>(k), proximidade, Com(kClaro, forca));

    // O caminho: os pontos andam para onde ele vai cair, e aparecem do aluno para la.
    const float distancia = (destino - aluno).Length();
    constexpr float kEntrePontos = 34.0f;
    const int pontos = static_cast<int>(distancia / kEntrePontos);
    const float ate = std::min(1.0f, 1.8f * proximidade);
    for (int k = 0; k < pontos; ++k) {
        const float u = (static_cast<float>(k) + mAndar) / static_cast<float>(pontos);
        if (u > ate) break;
        const Vector2 p = Intercambio::NoCaminho(aluno, destino, AlturaDoCaminho(quem), u);
        const float lado = 2.0f + 2.0f * proximidade;
        mLinhas->Preencher(p - Vector2(lado, lado), p + Vector2(lado, lado), Com(cor, 0.2f + 0.8f * forca));
    }

    // Onde ele vai cair: os cantos se fecham no tamanho dele.
    const float folga = 4.0f + 26.0f * (1.0f - proximidade) + 4.0f * pulso * proximidade;
    mLinhas->Clarear(destino, 30.0f + 22.0f * proximidade, Com(cor, 0.35f * proximidade * (0.5f + 0.5f * pulso)));
    Cantos(destino, folga, Com(kClaro, forca));
    Cantos(destino, folga + 2.0f, Com(cor, forca));
}

void EfeitoDaTroca::DesenharViagem(const Viagem& v) {
    const SDL_Color cor = CorDe(v.quem);
    const float t = std::clamp(mDesdeATroca / kDuracaoDaTroca, 0.0f, 1.0f);
    const float resto = 1.0f - t;
    const float abre = 1.0f - resto * resto * resto;   // depressa, depois devagar

    // De onde saiu: o anel se fecha ate sumir, e riscos sobem dele.
    for (int k = 0; k < 2; ++k) Arco(v.de, 42.0f * (1.0f - abre) + static_cast<float>(k), 1.0f, Com(cor, resto));
    for (int k = -2; k <= 2; ++k) {
        const float x = v.de.x + 9.0f * static_cast<float>(k);
        const float base = v.de.y + 26.0f - 60.0f * abre;
        const float altura = (k % 2 == 0 ? 46.0f : 30.0f) * resto;
        mLinhas->Acrescentar(Vector2(x, base), Vector2(x, base - altura), Com(k == 0 ? kClaro : cor, 0.9f * resto));
    }

    // O rastro: corre pelo caminho no primeiro terco, e a cauda o alcanca.
    const float cabeca = std::min(1.0f, 3.0f * t);
    const float cauda = std::clamp(1.6f * t - 0.1f, 0.0f, 1.0f);
    constexpr int kTrechos = 28;
    for (int k = 0; k < kTrechos && cauda < cabeca; ++k) {
        const float a = cauda + (cabeca - cauda) * static_cast<float>(k) / kTrechos;
        const float b = cauda + (cabeca - cauda) * static_cast<float>(k + 1) / kTrechos;
        const float brilho = static_cast<float>(k + 1) / kTrechos;
        const Vector2 p = Intercambio::NoCaminho(v.de, v.para, AlturaDoCaminho(v.quem), a);
        const Vector2 q = Intercambio::NoCaminho(v.de, v.para, AlturaDoCaminho(v.quem), b);
        for (int dy = -2; dy <= 2; dy += 2) {
            const Vector2 lado(0.0f, static_cast<float>(dy));
            mLinhas->Acrescentar(p + lado, q + lado, Com(dy == 0 ? kClaro : cor, brilho * (dy == 0 ? 0.9f : 0.6f)));
        }
    }

    // Onde chegou: o clarao, dois aneis que se abrem e os raios.
    mLinhas->Clarear(v.para, 40.0f + 50.0f * abre, Com(cor, Conforto::Clarao(0.6f * resto)));
    const float raio = 26.0f + 62.0f * abre;
    for (int k = 0; k < 3; ++k) Arco(v.para, raio - static_cast<float>(k), 1.0f, Com(kClaro, resto));
    Arco(v.para, 0.7f * raio, 1.0f, Com(cor, resto));
    constexpr int kRaios = 12;
    for (int k = 0; k < kRaios; ++k) {
        const float a = Math::TwoPi * static_cast<float>(k) / kRaios;
        const Vector2 u(Math::Cos(a), Math::Sin(a));
        mLinhas->Acrescentar(v.para + u * (raio + 6.0f), v.para + u * (raio + 6.0f + 18.0f * resto), Com(cor, resto));
    }
}

void EfeitoDaTroca::Arco(const Vector2& centro, const float raio, const float fracao, const SDL_Color cor) {
    if (raio <= 1.0f) return;
    constexpr int kLados = 48;
    const int cheios = static_cast<int>(std::ceil(static_cast<float>(kLados) * std::clamp(fracao, 0.0f, 1.0f)));
    const auto ponto = [&](const float volta) {
        const float a = Math::TwoPi * volta - Math::Pi / 2.0f;
        return centro + Vector2(Math::Cos(a), Math::Sin(a)) * raio;
    };
    for (int k = 0; k < cheios; ++k) {
        const float ate = std::min(fracao, static_cast<float>(k + 1) / kLados);
        mLinhas->Acrescentar(ponto(static_cast<float>(k) / kLados), ponto(ate), cor);
    }
}

void EfeitoDaTroca::Cantos(const Vector2& centro, const float folga, const SDL_Color cor) {
    // O desenho do aluno tem 64 px de altura.
    const float x = 22.0f + folga, y = 32.0f + folga;
    constexpr float kBraco = 14.0f;
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float sy : {-1.0f, 1.0f}) {
            const Vector2 canto = centro + Vector2(sx * x, sy * y);
            mLinhas->Acrescentar(canto, canto - Vector2(sx * kBraco, 0.0f), cor);
            mLinhas->Acrescentar(canto, canto - Vector2(0.0f, sy * kBraco), cor);
        }
    }
}
