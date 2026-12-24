//
// A INF 216, a prova final: os creditos.
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../../Regras/Juntos.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    /// As cores do confete: o ouro do obrigado e as do glitch.
    constexpr std::array<SDL_Color, 5> kCoresDoConfete = {SDL_Color{255, 214, 90, 255}, SDL_Color{255, 60, 230, 255},
                                                          SDL_Color{60, 240, 255, 255}, SDL_Color{120, 255, 120, 255},
                                                          SDL_Color{245, 245, 250, 255}};
}

// ---- A prova final: os creditos, sem perigo nenhum ----

void Ferreira::EstourarConfete(const Vector2 onde, const int quantos) {
    for (int i = 0; i < quantos; ++i) {
        const int k = mConfetesFeitos++;
        const float a = Math::ToRadians(-90.0f + (Sorte(k * 5 + 1) - 0.5f) * 140.0f);
        const float v = 220.0f + 260.0f * Sorte(k * 5 + 2);
        mConfete.push_back(Confete{onde + Vector2((Sorte(k * 5 + 3) - 0.5f) * 420.0f, 0.0f), Vector2(Math::Cos(a), Math::Sin(a)) * v,
                                   kCoresDoConfete[static_cast<size_t>(k) % kCoresDoConfete.size()], 4.0f});
    }
}

void Ferreira::AtualizarConfete(const float deltaTime) {
    const SDL_FRect c = Campo();
    for (Confete& f : mConfete) {
        f.v.y += 220.0f * deltaTime;
        f.v.x *= std::max(0.0f, 1.0f - 0.9f * deltaTime);
        f.p = f.p + f.v * deltaTime;
        f.vida -= deltaTime;
        // Cada papel gira: ora de lado, ora de frente.
        const bool deLado = Math::Sin(mRelogio * 9.0f + f.p.x * 0.05f) > 0.0f;
        const Vector2 meia = deLado ? Vector2(4.0f, 1.5f) : Vector2(2.5f, 3.5f);
        Preencher(f.p - meia, f.p + meia, f.cor);
    }
    mConfete.erase(std::remove_if(mConfete.begin(), mConfete.end(),
                                  [&c](const Confete& f) { return f.vida <= 0.0f || f.p.y > c.y + c.h + 10.0f; }),
                   mConfete.end());
}

void Ferreira::AtualizarCreditos(const float te, const float deltaTime) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    const JogosDigitais::Campo cp = CampoPuro();
    const float meio = c.x + c.w / 2.0f;

    // Ele fica de lado, num canto do alto, sem levar tiro - e volta pelo lado, se estava fora.
    if (!DentroDoCampo(GetPosition(), 60.0f)) SetPosition(Vector2(c.x + c.w + 60.0f, c.y + 84.0f));
    mAlvo = Vector2(c.x + c.w - 96.0f, c.y + 84.0f);
    mSemLevarTiro = true;

    // As linhas sobem juntas; cada uma vira letras quando entra no campo.
    if (mCreditos.size() != kCreditos.size()) mCreditos.assign(kCreditos.size(), LinhaDeCredito{});
    const float parada = ParadaDosCreditos(g.subida, cp);
    for (size_t i = 0; i < kCreditos.size(); ++i) {
        LinhaDeCredito& l = mCreditos[i];
        const int linha = static_cast<int>(i);
        const float y = YDaLinha(linha, te, g.subida, cp);
        const bool obrigado = UltimaLinha(linha);
        if (!l.montada) {
            if (y > c.y + c.h + 6.0f) continue;
            l.montada = true;
            const std::vector<char32_t> letras = Letras(kCreditos[i]);
            const int n = static_cast<int>(letras.size());
            for (int j = 0; j < n; ++j) {
                const char32_t letra = letras[static_cast<size_t>(j)];
                const std::string cara = CaraDaLetra(letra, obrigado);
                if (cara.empty()) continue;
                const float x = XDaLetra(j, n, meio);
                BossProjectile* p = Peca(kGatilhoDaLetra, Vector2(x, y), cara);
                if (!p) continue;
                // De enfeite: ninguem se machuca, e o tiro do aluno so a acende (AcenderAsLetras).
                p->DefinirEnfeite(true);
                l.letras.push_back(p);
                l.xs.push_back(x);
                l.codigos.push_back(letra);
                // O obrigado ja nasce dourado: nao ha o que acender nele.
                l.acesas.push_back(obrigado);
            }
        }
        for (size_t j = 0; j < l.letras.size(); ++j) {
            if (!l.letras[j]) continue;
            // O obrigado, parado, respira.
            const float onda = obrigado && te >= parada ? 4.0f * Math::Sin(mRelogio * 3.0f + static_cast<float>(j) * 0.45f) : 0.0f;
            l.letras[j]->SetPosition(Vector2(l.xs[j], y + onda));
            l.letras[j]->RenovarTempoDeVida();
            Parar(l.letras[j]);
        }
    }
    // O obrigado chegou: os creditos param inteiros na tela, com um clarao dourado e o confete.
    if (te >= parada && !mCreditosParados) {
        mCreditosParados = true;
        mClarao = 0.25f;
        mCorDoClarao = kOuro;
        EstourarConfete(Vector2(meio, YDaLinha(static_cast<int>(kCreditos.size()) - 1, te, g.subida, cp)), 70);
        SomDoDisparo();
    }
    // Parados, o confete cai do alto, de leve.
    if (mCreditosParados && te >= mProximoConfete) {
        mProximoConfete = te + 0.07f;
        const int k = mConfetesFeitos++;
        mConfete.push_back(Confete{Vector2(c.x + c.w * Sorte(k * 7 + 1), c.y - 4.0f),
                                   Vector2((Sorte(k * 7 + 2) - 0.5f) * 60.0f, 30.0f + 50.0f * Sorte(k * 7 + 3)),
                                   kCoresDoConfete[static_cast<size_t>(k) % kCoresDoConfete.size()], 6.0f});
    }
    AtualizarConfete(deltaTime);
    AcenderAsLetras();
}

void Ferreira::AcenderAsLetras() {
    using namespace Lancamento;
    Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    if (!gerente) return;
    // O tiro do aluno passa pelas letras (sao de enfeite): aqui, o que encosta numa apagada a acende,
    // e o tiro gasta. Cada letra paga uma vez.
    for (const auto& tiro : gerente->GetPlayerProjectiles()) {
        if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
        bool gastou = false;
        for (LinhaDeCredito& l : mCreditos) {
            for (size_t j = 0; j < l.letras.size() && j < l.acesas.size() && !gastou; ++j) {
                BossProjectile* p = l.letras[j];
                if (!p || l.acesas[j]) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                if (!tiro->AlcancaCirculo(p->GetPosition(), colisor ? colisor->GetRadius() : 8.0f)) continue;
                l.acesas[j] = true;
                ++mLetrasAcesas;
                Cara(p, CaraDaLetra(l.codigos[j], true));
                b->Faiscar(p->GetPosition(), Hud::Faisca::Coleta);
                b->Conquistar(kPremioPorLetra);
                tiro->Gastar();
                gastou = true;
            }
            if (gastou) break;
        }
    }
    // Na dupla, o fio da explicacao acende o que cruza, como o tiro: os creditos sobem pelo campo
    // inteiro, e os dois juntos, em foco, acendem a linha que passa. Cada letra paga uma vez, e enche
    // o medidor da dupla como um corte.
    if (const auto fio = b->FioAgora()) {
        for (LinhaDeCredito& l : mCreditos) {
            for (size_t j = 0; j < l.letras.size() && j < l.acesas.size(); ++j) {
                BossProjectile* p = l.letras[j];
                if (!p || l.acesas[j]) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                if (!Juntos::Cruza(fio->first, fio->second, p->GetPosition(), colisor ? colisor->GetRadius() : 8.0f)) continue;
                l.acesas[j] = true;
                ++mLetrasAcesas;
                Cara(p, CaraDaLetra(l.codigos[j], true));
                b->Faiscar(p->GetPosition(), Hud::Faisca::Coleta);
                b->Conquistar(kPremioPorLetra);
                b->AcendeuComOFio(p->GetPosition());
            }
        }
    }
}

// ---- O piloto da simulacao ----

std::optional<float> Ferreira::MiraDoPiloto(const Vector2 aluno) const {
    if (mFase != Lancamento::kFase) return std::nullopt;
    // Os creditos: a letra apagada mais perto, no x.
    std::optional<float> melhor;
    for (const LinhaDeCredito& l : mCreditos) {
        for (size_t j = 0; j < l.letras.size() && j < l.acesas.size(); ++j) {
            if (!l.letras[j] || l.acesas[j]) continue;
            const float x = l.letras[j]->GetPosition().x;
            if (!melhor || std::fabs(x - aluno.x) < std::fabs(*melhor - aluno.x)) melhor = x;
        }
    }
    return melhor;
}
