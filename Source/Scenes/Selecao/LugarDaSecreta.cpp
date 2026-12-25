//
// O lugar separado da materia secreta, na ala das optativas.
//

#include "LugarDaSecreta.h"

#include <algorithm>
#include <memory>
#include <vector>

#include "CameraDaGrade.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

namespace {
    /// O rosa do neon do cartao dela.
    constexpr SDL_Color kMoldura{255, 77, 230, 200};
    constexpr SDL_Color kFundo{40, 8, 48, 150};
    /// Por baixo das linhas da grade e dos losangos.
    constexpr int kOrdem = 58;

    /// Do centro do losango ate cada beira: em cima cabe o titulo, e embaixo, o nome ou a nota.
    constexpr float kAcima = 60.0f;
    constexpr float kAbaixo = 56.0f;
    constexpr float kDoLado = 116.0f;
    constexpr float kTitulo = 46.0f;
}

void LugarDaSecreta::Criar(Scene& cena, Font* fonte, CameraDaGrade& camera) {
    std::vector<MapaDaGrade::Ponto> lugares;
    for (const MapaDaGrade::Coluna& c : camera.Colunas()) {
        if (c.secreta) lugares.insert(lugares.end(), c.lugares.begin(), c.lugares.end());
    }
    if (lugares.empty()) return;

    float esquerda = lugares.front().x, direita = esquerda, topo = lugares.front().y, fundo = topo;
    for (const MapaDaGrade::Ponto& p : lugares) {
        esquerda = std::min(esquerda, p.x);
        direita = std::max(direita, p.x);
        topo = std::min(topo, p.y);
        fundo = std::max(fundo, p.y);
    }
    const float meio = (esquerda + direita) / 2.0f;

    auto moldura = std::make_unique<Actor>(&cena);
    moldura->SetPosition(Vector2(meio, (topo - kAcima + fundo + kAbaixo) / 2.0f));
    moldura->AddComponent<DrawCaixaComponent>(static_cast<int>(direita - esquerda + 2.0f * kDoLado),
                                              static_cast<int>(fundo - topo + kAcima + kAbaixo), kMoldura, kFundo, 2, kOrdem);
    camera.Levar(cena.AddActor(std::move(moldura)));

    auto* titulo = CriarTexto(cena, fonte, "FASE SECRETA", Vector2(meio, topo - kTitulo), 15, 200, 22);
    titulo->SetColor(Vector3(1.0f, 0.3f, 0.9f));
    camera.Levar(titulo->GetOwner());
}
