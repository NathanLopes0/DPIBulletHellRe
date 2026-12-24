//
// A INF 250, o cenario: o que se desenha atras dos tiros em cada fase. So desenho - nada aqui colide,
// sorteia ou mexe na luta.
//

#include "Ricardo.h"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "BossesProjectiles/BossProjectile.h"

namespace {
    constexpr int kOrdemDoCenario = 60;   // embaixo do professor e dos tiros (ordemDeDesenho 86 a 91)

    /// O campo por dentro da moldura (MolduraDoCampo): o cenario nao passa por cima dela.
    SDL_FRect PorDentro(const SDL_FRect& campo) {
        constexpr float kMoldura = 32.0f;
        return {campo.x + kMoldura, campo.y, campo.w - 2.0f * kMoldura, campo.h - kMoldura};
    }

    // ---- Fase 1: as trilhas ----
    constexpr SDL_Color kTrilha{150, 165, 190, 34};
    constexpr float kMeiaPorta = 32.0f;

    /// A trilha que sai da porta, da cor da operacao (as mesmas de Ferramentas/gerar_ricardo.py).
    SDL_Color CorDaSaida(const Logica::Operacao operacao) {
        constexpr Uint8 kForca = 58;
        switch (operacao) {
            case Logica::Operacao::E:           return {96, 160, 255, kForca};
            case Logica::Operacao::Ou:          return {184, 134, 255, kForca};
            case Logica::Operacao::OuExclusivo: return {255, 196, 92, kForca};
            case Logica::Operacao::Nao:         return {92, 220, 226, kForca};
        }
        return kTrilha;
    }

    // ---- Fase 2: a onda do clock ----
    constexpr SDL_Color kOnda{90, 230, 120, 95};
    constexpr SDL_Color kEixoDaOnda{90, 230, 120, 26};
    constexpr SDL_Color kPontaDaOnda{120, 255, 150, 120};
    constexpr float kAlto = 82.0f;           ///< o y do nivel alto, logo abaixo do placar
    constexpr float kBaixo = 116.0f;
    constexpr float kPixelsPorSegundo = 110.0f;

    // ---- Fase 3: as setas entre os estagios ----
    constexpr SDL_Color kSeta{120, 146, 184, 120};
    constexpr SDL_Color kPulso{90, 230, 120, 130};
    constexpr float kMeioEstagio = 56.0f;

    // ---- A final: os fios do Arduino ----
    constexpr std::array<SDL_Color, 4> kFios{{{255, 214, 92, 130}, {90, 230, 120, 130}, {96, 160, 255, 130},
                                              {230, 236, 245, 130}}};
    constexpr SDL_Color kLuzDoLed{255, 70, 50, 80};
    /// Do meio da placa ao led do pino 13: 9,5 pixels para o lado e 10,5 para cima, na escala 2,5.
    constexpr float kLedX = 24.0f, kLedY = -26.0f, kRaioDaLuz = 46.0f;
}

void Ricardo::DesenharCenario() {
    if (EhClone() || !mScene) return;
    const auto* fsm = GetComponent<FSMComponent>();
    if (!fsm) return;
    if (!mCenario) {
        auto ator = std::make_unique<Actor>(mScene);
        mCenario = ator->AddComponent<DrawLinhasComponent>(kOrdemDoCenario);
        mScene->AddActor(std::move(ator));
    }
    mCenario->Limpar();

    const std::string fase = fsm->GetStateName();
    DesenharTrilhas();
    if (fase == Relogio::kFaseDoRelogio) {
        DesenharOnda(fsm->GetStateTime());
    } else {
        mBordasDaOnda.clear();
    }
    if (mNoPipeline) DesenharSetas();
    if (fase == Blink::kFaseDoBlink) DesenharFios();
}

void Ricardo::DesenharTrilhas() {
    // Uma trilha por coluna, enquanto ha portas: o bit desce por ela, entra na porta e sai do outro lado.
    const SDL_FRect campo = PorDentro(mScene->GetPlayfieldBounds());
    const SDL_Color saida = CorDaSaida(mPorta.operacao);
    for (const BossProjectile* porta : NoPosto(Logica::kPostoDasPortas)) {
        const Vector2 p = porta->GetPosition();
        mCenario->Acrescentar(Vector2(p.x, campo.y), Vector2(p.x, p.y - kMeiaPorta), kTrilha);
        mCenario->Acrescentar(Vector2(p.x, p.y + kMeiaPorta), Vector2(p.x, campo.y + campo.h), saida);
    }
}

void Ricardo::DesenharOnda(const float agora) {
    const bool alto = Relogio::Alto(agora, mFrequencia);
    // Cada mudanca de nivel fica anotada: a onda guarda as frequencias por que ja passou.
    if (mBordasDaOnda.empty()) {
        mOndaComecouAlta = alto;
        mOndaAlta = alto;
        mBordasDaOnda.push_back(agora);
    } else if (alto != mOndaAlta) {
        mOndaAlta = alto;
        mBordasDaOnda.push_back(agora);
    }

    const SDL_FRect campo = PorDentro(mScene->GetPlayfieldBounds());
    const float direita = campo.x + campo.w;
    const auto x = [&](const float t) { return std::max(campo.x, direita - (agora - t) * kPixelsPorSegundo); };
    mCenario->Acrescentar(Vector2(campo.x, kBaixo), Vector2(direita, kBaixo), kEixoDaOnda);
    bool nivel = mOndaComecouAlta;
    for (std::size_t k = 0; k < mBordasDaOnda.size(); ++k, nivel = !nivel) {
        const float de = x(mBordasDaOnda[k]);
        const float ate = k + 1 < mBordasDaOnda.size() ? x(mBordasDaOnda[k + 1]) : direita;
        if (ate <= campo.x) continue;   // ja saiu pela esquerda
        const float y = nivel ? kAlto : kBaixo;
        mCenario->Acrescentar(Vector2(de, y), Vector2(ate, y), kOnda);
        if (k > 0 && de > campo.x) mCenario->Acrescentar(Vector2(de, kAlto), Vector2(de, kBaixo), kOnda);
    }
    mCenario->Clarear(Vector2(direita, mOndaAlta ? kAlto : kBaixo), 16.0f, kPontaDaOnda);
}

void Ricardo::DesenharSetas() {
    const auto centros = CentrosDosEstagios();
    if (centros.empty()) return;
    // Quanto do ciclo ja passou: o pulso vai de um estagio ao seguinte, e chega na borda do clock.
    const float falta = std::clamp((mProximoCiclo - mTempoNoPipeline) / mDegrauDoPipeline.ciclo, 0.0f, 1.0f);
    for (std::size_t s = 0; s + 1 < centros.size(); ++s) {
        const Vector2 de(centros[s].x + kMeioEstagio, centros[s].y);
        const Vector2 ate(centros[s + 1].x - kMeioEstagio, centros[s + 1].y);
        mCenario->Acrescentar(de, ate, kSeta);
        mCenario->Triangulo(ate, Vector2(ate.x - 12.0f, ate.y - 7.0f), Vector2(ate.x - 12.0f, ate.y + 7.0f), kSeta);
        mCenario->Clarear(de + (ate - de) * (1.0f - falta), 14.0f, kPulso);
    }
}

void Ricardo::DesenharFios() {
    std::vector<BossProjectile*> placas = NoPosto(Blink::kPostoDasPlacas);
    const std::vector<BossProjectile*> acesas = NoPosto(Blink::kPostoDasAcesas);
    placas.insert(placas.end(), acesas.begin(), acesas.end());
    // Da esquerda para a direita, para cada placa ficar com a mesma cor de fio.
    std::sort(placas.begin(), placas.end(),
              [](const BossProjectile* a, const BossProjectile* b) { return a->GetPosition().x < b->GetPosition().x; });
    const Vector2 mao = GetPosition();
    for (std::size_t k = 0; k < placas.size(); ++k) {
        const Vector2 p = placas[k]->GetPosition();
        const SDL_Color cor = kFios[k % kFios.size()];
        // O fio desce do professor com folga, e sobe ate a placa.
        const Vector2 folga((mao.x + p.x) / 2.0f, std::max(mao.y, p.y) + 26.0f);
        Vector2 antes = mao;
        constexpr int kTrechos = 10;
        for (int i = 1; i <= kTrechos; ++i) {
            const float u = static_cast<float>(i) / kTrechos;
            const Vector2 aqui = mao * ((1.0f - u) * (1.0f - u)) + folga * (2.0f * u * (1.0f - u)) + p * (u * u);
            mCenario->Acrescentar(antes, aqui, cor);
            antes = aqui;
        }
    }
    for (const BossProjectile* acesa : acesas) {
        mCenario->Clarear(acesa->GetPosition() + Vector2(kLedX, kLedY), kRaioDaLuz, kLuzDoLed);
    }
}
