//
// A INF 250, o cenario: o que se desenha atras dos tiros em cada fase. So desenho - nada aqui colide,
// sorteia ou mexe na luta.
//

#include "Ricardo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Motor/Game.h"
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
    // Ele e a ponta do osciloscopio: a onda corre para a esquerda e passa por ele nos dois niveis em que o
    // movimento OndaQuadrada o poe (MovementStrategies.cpp; a amplitude e o "a" da fase em fases.json).
    constexpr float kMeioDaOnda = 0.18f;     ///< da altura da tela
    constexpr float kAmplitude = 60.0f;
    constexpr float kPixelsPorSegundo = 150.0f;
    constexpr float kDoRotulo = 52.0f;       ///< o lugar do "CLK", antes do comeco da onda
    constexpr float kSetaDaSubida = 6.0f;
    constexpr float kSoAteEsta = 4.0f;       ///< Hz: acima dela as setas se encavalam
    constexpr SDL_Color kJaPassou{90, 230, 120, 190};
    constexpr SDL_Color kVemAi{90, 230, 120, 80};
    constexpr SDL_Color kNivel{90, 230, 120, 24};
    constexpr SDL_Color kRotulo{150, 240, 170, 170};
    constexpr SDL_Color kLuzDoAlto{90, 230, 120, 90};
    constexpr float kRaioDoAlto = 84.0f;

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
    if (fase == Relogio::kFaseDoRelogio) DesenharOnda(fsm->GetStateTime());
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
    if (!mScene->GetGame()) return;
    const SDL_FRect campo = PorDentro(mScene->GetPlayfieldBounds());
    const float meio = static_cast<float>(mScene->GetGame()->GetWindowHeight()) * kMeioDaOnda;
    const float alto = meio - kAmplitude / 2.0f, baixo = meio + kAmplitude / 2.0f;
    const float esquerda = campo.x + kDoRotulo, direita = campo.x + campo.w;
    const float aqui = GetPosition().x;

    // "CLK", em tracos, e os dois niveis.
    const auto traco = [&](const float x1, const float y1, const float x2, const float y2) {
        const Vector2 canto(campo.x + 8.0f, meio - 7.0f);
        mCenario->Acrescentar(canto + Vector2(x1, y1), canto + Vector2(x2, y2), kRotulo);
    };
    traco(0, 0, 8, 0);   traco(0, 0, 0, 14);   traco(0, 14, 8, 14);
    traco(13, 0, 13, 14); traco(13, 14, 21, 14);
    traco(26, 0, 26, 14); traco(26, 7, 34, 0);  traco(26, 7, 34, 14);
    for (const float y : {alto, baixo}) mCenario->Acrescentar(Vector2(esquerda, y), Vector2(direita, y), kNivel);

    // No nivel alto ele fica aceso. Quanto mais depressa o clock, mais fraca a luz: ela nao pisca forte.
    if (Relogio::Alto(agora, mFrequencia)) {
        SDL_Color luz = kLuzDoAlto;
        luz.a = static_cast<Uint8>(static_cast<float>(luz.a) / std::max(1.0f, mFrequencia));
        mCenario->Clarear(GetPosition(), kRaioDoAlto, luz);
    }

    // A esquerda dele, o que o clock ja fez; a direita, mais apagado, o que vem ai.
    const auto x = [&](const float t) { return aqui + (t - agora) * kPixelsPorSegundo; };
    const float fimDaTela = agora + (direita - aqui) / kPixelsPorSegundo;
    float t = std::max(0.0f, agora - (aqui - esquerda) / kPixelsPorSegundo);
    std::optional<bool> antes;
    for (const auto& [fim, placar] : EtapasDa(Relogio::kFaseDoRelogio)) {
        const float f = Relogio::LerFrequencia(placar).value_or(1.0f);
        const float ate = std::min(fim, fimDaTela);
        // De meio em meio periodo: o nivel de cada um sai do meio dele, longe das bordas.
        while (t < ate) {
            const float borda = std::min(ate, (std::floor(t * 2.0f * f + 0.01f) + 1.0f) / (2.0f * f));
            const bool nivel = Relogio::Alto((t + borda) / 2.0f, f);
            const float y = nivel ? alto : baixo;
            const SDL_Color cor = t < agora ? kJaPassou : kVemAi;
            if (antes && *antes != nivel) {
                mCenario->Acrescentar(Vector2(x(t), alto), Vector2(x(t), baixo), cor);
                // A borda de subida, a que move os registradores, leva a seta dos livros.
                if (nivel && f <= kSoAteEsta) {
                    mCenario->Triangulo(Vector2(x(t), meio - kSetaDaSubida), Vector2(x(t) - kSetaDaSubida, meio + kSetaDaSubida),
                                        Vector2(x(t) + kSetaDaSubida, meio + kSetaDaSubida), cor);
                }
            }
            if (t < agora && borda > agora) {
                mCenario->Acrescentar(Vector2(x(t), y), Vector2(aqui, y), kJaPassou);
                mCenario->Acrescentar(Vector2(aqui, y), Vector2(x(borda), y), kVemAi);
            } else {
                mCenario->Acrescentar(Vector2(x(t), y), Vector2(x(borda), y), cor);
            }
            antes = nivel;
            t = borda;
        }
    }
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
