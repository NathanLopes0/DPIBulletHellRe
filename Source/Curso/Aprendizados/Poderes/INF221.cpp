//
// As regras puras dos poderes da INF 221 (a Maria Lucia). Ver INF221.h.
//

#include "INF221.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Aprendizados {

    int Observer::Olhos(const int acertos) { return std::clamp(acertos / kCadaQuantos, 0, kMaximo); }

    bool Observer::Mudou(const Vector2 antes, const Vector2 agora) {
        const float a = antes.Length();
        const float b = agora.Length();
        if (a < kParado || b < kParado) return false;
        const float cosseno = std::clamp(Vector2::Dot(antes, agora) / (a * b), -1.0f, 1.0f);
        return std::acos(cosseno) > Math::ToRadians(kVirada);
    }

    // ---- A bala de prata ----

    void BalaDePrata::Carga::Acertou() { acertos = std::min(kCarga, acertos + 1); }

    bool BalaDePrata::Carga::Sair() {
        if (acertos < kCarga) return false;
        acertos = 0;
        return true;
    }

    float BalaDePrata::Carga::Fracao() const { return static_cast<float>(acertos) / static_cast<float>(kCarga); }

    // ---- A sprint ----

    void Sprint::Time::Acertou(const float valor) {
        if (Correndo()) pontos = std::max(0.0f, pontos - 1.0f);
        else pontos = std::min(meta, pontos + valor);
    }

    void Sprint::Time::Apanhou() {
        if (!Correndo()) pontos = 0.0f;
    }

    Sprint::Time::Fato Sprint::Time::Andar(const float dt, const bool livre) {
        if (!Correndo()) {
            if (pontos < meta || !livre) return Fato::Nada;
            resta = kPrazo;
            pontos = kPontos;
            return Fato::Comecou;
        }
        resta -= dt;
        if (Correndo()) return Fato::Nada;
        resta = 0.0f;
        const bool entregou = pontos <= 0.0f;
        meta = entregou ? kNoRitmo : kPontos;
        pontos = 0.0f;
        return entregou ? Fato::Entregou : Fato::Atrasou;
    }

    Recarga Sprint::Time::NaGrade() const {
        if (Correndo()) return {true, resta / kPrazo};
        return {false, pontos / meta};
    }

    // ---- Os testes ----

    void Testes::Suite::Andar(const float dt) {
        if (passando >= kMaximo) {
            semTiro = 0.0f;
            return;
        }
        semTiro += dt;
        while (semTiro >= kEspera && passando < kMaximo) {
            semTiro -= kEspera;
            ++passando;
        }
        if (passando >= kMaximo) semTiro = 0.0f;
    }

    bool Testes::Suite::Quebrar() {
        if (passando <= 0) return false;
        --passando;
        semTiro = 0.0f;
        return true;
    }

    float Testes::Suite::Fracao() const {
        if (passando >= kMaximo) return 1.0f;
        return std::clamp(semTiro / kEspera, 0.0f, 1.0f);
    }

    void Kanban::Quadro::Acertou() {
        // Com o quadro cheio, o trabalho para: o acerto nao se guarda para depois.
        if (cartoes >= kMaximo || ++acertos < kAcertos) return;
        acertos = 0;
        ++cartoes;
    }

    void Kanban::Quadro::Derrubou() { cartoes = std::min(cartoes + 1, kMaximo); }

    bool Kanban::Quadro::Puxar() {
        if (cartoes <= 0) return false;
        --cartoes;
        return true;
    }

    std::vector<std::size_t> Kanban::Cancelados(const std::vector<float>& idades, const int limite, const int quantos) {
        std::vector<std::size_t> cancelados;
        const int sobra = std::min(static_cast<int>(idades.size()) - std::max(0, limite), quantos);
        if (sobra <= 0) return cancelados;
        std::vector<std::size_t> ordem(idades.size());
        std::iota(ordem.begin(), ordem.end(), std::size_t{0});
        std::stable_sort(ordem.begin(), ordem.end(),
                         [&](const std::size_t a, const std::size_t b) { return idades[a] > idades[b]; });
        cancelados.assign(ordem.begin(), ordem.begin() + sobra);
        return cancelados;
    }

    const char* EntregaContinua::Etapa(const int k) {
        static const char* const kNomes[kEtapas] = {"build", "test", "deploy"};
        return kNomes[std::clamp(k, 0, kEtapas - 1)];
    }

    int EntregaContinua::EtapaEm(const float sem) {
        return std::clamp(static_cast<int>(sem / kEntre * static_cast<float>(kEtapas)), 0, kEtapas - 1);
    }

    Vector2 EntregaContinua::Lugar(const Vector2 aluno, const float esquerda, const float direita) {
        const float lado = aluno.x < (esquerda + direita) / 2.0f ? 1.0f : -1.0f;
        return aluno + Vector2(lado * kAoLado, -kAcima);
    }
}
