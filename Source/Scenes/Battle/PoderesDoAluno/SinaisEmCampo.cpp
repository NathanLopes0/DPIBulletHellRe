//
// Os sinais dos poderes na luta (SinaisEmCampo.h).
//

#include "SinaisEmCampo.h"

#include <algorithm>
#include <iterator>
#include <utility>

#include "Campo.h"
#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace S = Aprendizados::Sinais;

namespace PoderesDoAluno {

    namespace {
        /// O anel em volta da Duvida mudada: por fora do balao dela.
        constexpr float kAnelDaDuvida = PlayerProjectile::kRaioDoTiro + 5.0f;
        constexpr float kForcaDoAnel = 0.4f;
        /// O clarao junto da onda: quantas vezes o raio dela, e quanto da opacidade.
        constexpr float kClarao = 1.3f;
        constexpr float kForcaDoClarao = 0.35f;
    }

    void SinaisEmCampo::Vigiar(const Poder& poder, std::vector<Aprendizados::Tipo> formas, const bool grande,
                               const SDL_Color cor) {
        Vigiado v;
        v.poder = &poder;
        v.formas = std::move(formas);
        v.grande = grande;
        v.cor = cor;
        mVigiados.push_back(std::move(v));
    }

    void SinaisEmCampo::Atualizar(const Campo& campo, const float deltaTime) {
        for (Vigiado& v : mVigiados) {
            v.idade += deltaTime;
            const S::Sinal sinal = v.vigia.Ler({v.poder->Vezes(), v.poder->Recarga(campo)}, deltaTime);
            if (sinal != S::Sinal::Nenhum) {
                v.sinal = sinal;
                v.idade = 0.0f;
            } else if (v.idade >= S::Vida(v.sinal, v.grande)) {
                v.sinal = S::Sinal::Nenhum;
            }
        }
    }

    void SinaisEmCampo::Desenhar(Campo& campo) {
        DesenharAsOndas(campo);
        RiscarAPressa(campo);
        SeguirAsDuvidas(campo);
    }

    void SinaisEmCampo::DesenharAsOndas(Campo& campo) const {
        DrawLinhasComponent& l = campo.Linhas();
        const Vector2 centro = campo.Centro();
        for (const Vigiado& v : mVigiados) {
            if (v.sinal == S::Sinal::Nenhum || v.formas.empty()) continue;
            for (int k = 0; k < S::kOndasDoGrande; ++k) {
                const S::Onda onda = S::OndaDe(v.sinal, v.idade, k, v.grande);
                if (onda.opacidade <= 0.0f) continue;
                // Uma forma por onda: na conexao, elas se revezam.
                const std::vector<S::Risco>& forma = S::Forma(v.formas[static_cast<size_t>(k) % v.formas.size()]);
                const SDL_Color cor = ComAlfa(v.cor, onda.opacidade);
                // O clarao: na onda que fecha, e na primeira das do combo.
                if (k == 0 && (v.grande || v.sinal == S::Sinal::Pronto)) {
                    l.Clarear(centro, kClarao * onda.raio, ComAlfa(v.cor, kForcaDoClarao * onda.opacidade));
                }
                for (const S::Risco& r : forma) {
                    l.Acrescentar(centro + Vector2(r.x0, r.y0) * onda.raio, centro + Vector2(r.x1, r.y1) * onda.raio, cor);
                }
            }
        }
    }

    void SinaisEmCampo::RiscarAPressa(Campo& campo) const {
        const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
        if (!campo.aluno.Impulsionado() || !corpo) return;
        Vector2 rumo = corpo->GetVelocity();
        if (rumo.LengthSq() < 1.0f) return;
        rumo.Normalize();
        const Vector2 lado(-rumo.y, rumo.x);
        const Vector2 centro = campo.Centro();
        for (int k = 0; k < S::kRiscos; ++k) {
            const S::RiscoDaPressa r = S::Pressa(campo.Relogio(), k);
            const Vector2 base = centro + lado * r.lado;
            campo.Linhas().Acrescentar(base - rumo * r.de, base - rumo * r.ate, ComAlfa(Campo::Cor(), r.opacidade));
        }
    }

    void SinaisEmCampo::SeguirAsDuvidas(Campo& campo) {
        ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
        if (!gerente) return;
        for (auto& [id, rastro] : mRastros) rastro.viva = false;

        DrawLinhasComponent& l = campo.Linhas();
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando() || tiro->Dono() != &campo.aluno) continue;
            auto it = mRastros.find(tiro->Id());
            if (it == mRastros.end()) {
                // So as que um poder soltou, ou tirou do rumo: a do gatilho segue sem nada.
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                const Vector2 v = corpo ? corpo->GetVelocity() : Vector2(0.0f, -1.0f);
                if (!tiro->Extra() && !S::ForaDoRumo(v.x, v.y)) continue;
                it = mRastros.emplace(tiro->Id(), Rastro{}).first;
            }
            Rastro& rastro = it->second;
            rastro.viva = true;
            std::move_backward(rastro.lugares.begin(), std::prev(rastro.lugares.end()), rastro.lugares.end());
            rastro.lugares.front() = tiro->GetPosition();
            rastro.quantos = std::min(rastro.quantos + 1, static_cast<int>(rastro.lugares.size()));

            for (int k = 0; k + 1 < rastro.quantos; ++k) {
                const auto i = static_cast<size_t>(k);
                l.Acrescentar(rastro.lugares[i], rastro.lugares[i + 1], ComAlfa(Campo::Cor(), S::OpacidadeDoRastro(k)));
            }
            Circulo(l, rastro.lugares.front(), kAnelDaDuvida, ComAlfa(Campo::Cor(), kForcaDoAnel), 10);
        }
        for (auto it = mRastros.begin(); it != mRastros.end();) it = it->second.viva ? std::next(it) : mRastros.erase(it);
    }
}
