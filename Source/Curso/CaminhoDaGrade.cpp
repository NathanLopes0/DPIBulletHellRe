//
// Por onde a luz corre na selecao de fases.
//

#include "CaminhoDaGrade.h"

#include <algorithm>
#include <cmath>

namespace CaminhoDaGrade {

namespace {

    /// 0 a 1, suave nas duas pontas.
    float Suave(const float x) {
        const float u = std::clamp(x, 0.0f, 1.0f);
        return u * u * (3.0f - 2.0f * u);
    }

    const Ramo* RamoDe(const std::vector<Ramo>& ramos, const int botao, const int tronco) {
        for (const Ramo& r : ramos) if (r.botao == botao && r.tronco == tronco) return &r;
        return nullptr;
    }
}

float Fio::Comprimento() const { return std::hypot(ate.x - de.x, ate.y - de.y); }

Ponto Fio::Em(const float distancia) const {
    const float comprimento = Comprimento();
    const float u = comprimento > 0.0f ? std::clamp((distancia - inicio) / comprimento, 0.0f, 1.0f) : 0.0f;
    return {de.x + (ate.x - de.x) * u, de.y + (ate.y - de.y) * u};
}

std::vector<Fio> Rota(const std::vector<Ramo>& ramos, const int anterior, const int novo) {
    std::vector<Fio> caminho;
    if (anterior < 0 || anterior == novo) return caminho;

    // O tronco comum de maior numero: na mesma coluna, o da direita.
    const Ramo* sai = nullptr;
    const Ramo* chega = nullptr;
    for (const Ramo& r : ramos) {
        if (r.botao != novo || (chega && r.tronco <= chega->tronco)) continue;
        if (const Ramo* outro = RamoDe(ramos, anterior, r.tronco)) {
            sai = outro;
            chega = &r;
        }
    }
    if (!chega) return caminho;

    const Ponto entra{sai->xTronco, sai->ponta.y};
    const Ponto deixa{chega->xTronco, chega->ponta.y};
    caminho.reserve(3);
    caminho.push_back({sai->ponta, entra, 0.0f, false, true});
    caminho.push_back({entra, deixa, Alcance(caminho), true, true});
    caminho.push_back({deixa, chega->ponta, Alcance(caminho), true, false});
    return caminho;
}

std::vector<Fio> Adiante(const std::vector<Ramo>& ramos, const int botao, const std::vector<int>& destinos) {
    std::vector<Fio> caminho;
    const auto meu = std::find_if(ramos.begin(), ramos.end(), [&](const Ramo& r) { return r.botao == botao && r.Sai(); });
    if (meu == ramos.end()) return caminho;

    std::vector<const Ramo*> chegam;
    for (const int d : destinos) {
        const Ramo* r = RamoDe(ramos, d, meu->tronco);
        if (r && !r->Sai()) chegam.push_back(r);
    }
    if (chegam.empty()) return caminho;

    const Ponto entra{meu->xTronco, meu->ponta.y};
    caminho.push_back({meu->ponta, entra, 0.0f, false, true});
    const float ateOTronco = Alcance(caminho);
    // O tronco, ate o destino mais alto e o mais baixo.
    float topo = entra.y, fundo = entra.y;
    for (const Ramo* r : chegam) {
        topo = std::min(topo, r->ponta.y);
        fundo = std::max(fundo, r->ponta.y);
    }
    const bool sobe = topo < entra.y, desce = fundo > entra.y;
    if (sobe) caminho.push_back({entra, {entra.x, topo}, ateOTronco, !desce, true});
    if (desce || !sobe) caminho.push_back({entra, {entra.x, fundo}, ateOTronco, !sobe, true});
    for (const Ramo* r : chegam) {
        caminho.push_back({{entra.x, r->ponta.y}, r->ponta, ateOTronco + std::fabs(r->ponta.y - entra.y), true, false});
    }
    return caminho;
}

float Alcance(const std::vector<Fio>& caminho) {
    float alcance = 0.0f;
    for (const Fio& f : caminho) alcance = std::max(alcance, f.inicio + f.Comprimento());
    return alcance;
}

float Ida(const float alcance) { return std::clamp(alcance / kPixelsPorSegundo, kIdaMinima, kIdaMaxima); }

float Duracao(const float alcance) { return Ida(alcance) + kAtrasoDaCauda; }

Pulso PulsoEm(const float t, const float alcance) {
    const float ida = Ida(alcance);
    return {alcance * Suave(t / ida), alcance * Suave((t - kAtrasoDaCauda) / ida)};
}

float Brilho(const Pulso& pulso, const float distancia) {
    if (distancia > pulso.cabeca || distancia < pulso.cauda || pulso.cabeca <= pulso.cauda) return 0.0f;
    return Suave((distancia - pulso.cauda) / (pulso.cabeca - pulso.cauda));
}

float BrilhoAdiante(const float t, const float distancia, const float alcance) {
    if (t <= 0.0f) return 0.0f;
    // A ponta macia ainda precisa passar do fim: a luz para quando o caminho inteiro esta cheio.
    const float frente = (alcance + kPontaMacia) * Suave(t / kCrescer);
    const float cheio = std::clamp((frente - distancia) / kPontaMacia, 0.0f, 1.0f);
    const float respiro = 0.86f + 0.14f * std::cos(std::max(0.0f, t - kCrescer) * 2.6f);
    return cheio * respiro;
}

}
