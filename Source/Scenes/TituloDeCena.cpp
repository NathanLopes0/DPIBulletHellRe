//
// O titulo "DPI Bullet Hell" das telas de menu, em pecas.
//

#include "TituloDeCena.h"

#include <algorithm>
#include <memory>
#include <string>

#include "Scene.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawSpriteComponent.h"
#include "../Interface/Titulo.h"
#include "../Regras/NatalArquivo.h"

std::vector<DrawComponent*> CriarTitulo(Scene& cena, const Vector2& centro, const int ordem) {
    Game* game = cena.GetGame();
    const std::string imagem = Caminhos::Asset("DPIBHTitleMainMenu.png");
    const std::string folha = Caminhos::Asset("DPIBHTitleMainMenu.json");

    std::vector<DrawComponent*> desenhos;
    const std::vector<SDL_Rect>& quadros = game->QuadrosDaFolha(folha);
    int largura = 0, altura = 0;
    if (SDL_Texture* textura = game->LoadTexture(imagem)) SDL_QueryTexture(textura, nullptr, nullptr, &largura, &altura);

    // Sem os quadros, a imagem inteira, num ator so.
    if (quadros.empty() || largura <= 0 || altura <= 0) {
        auto ator = std::make_unique<Actor>(&cena);
        ator->SetPosition(centro);
        desenhos.push_back(ator->AddComponent<DrawSpriteComponent>(imagem, ordem));
        cena.AddActor(std::move(ator));
        return desenhos;
    }

    std::vector<Titulo::Retangulo> retangulos;
    for (const SDL_Rect& q : quadros) {
        retangulos.push_back({static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.w),
                              static_cast<float>(q.h)});
    }
    const bool natal = game->EmNatal();
    const std::vector<Titulo::Colocada> lugares =
        Titulo::Montar(retangulos, static_cast<float>(largura), static_cast<float>(altura), natal);
    const size_t primeira = Titulo::PrimeiraLetra(retangulos, static_cast<float>(altura));

    // O canto da imagem inteira cai no mesmo pixel em que o desenho dela caia (o DrawSpriteComponent
    // trunca): sem Natal, cada peca fica exatamente onde estava.
    const Vector2 meio(static_cast<float>(static_cast<int>(centro.x - static_cast<float>(largura) / 2.0f)) +
                           static_cast<float>(largura) / 2.0f,
                       static_cast<float>(static_cast<int>(centro.y - static_cast<float>(altura) / 2.0f)) +
                           static_cast<float>(altura) / 2.0f);

    for (size_t i = 0; i < quadros.size(); ++i) {
        auto ator = std::make_unique<Actor>(&cena);
        ator->SetPosition(meio + Vector2(lugares[i].x, lugares[i].y));
        ator->SetScale(lugares[i].escala);
        auto* desenho = ator->AddComponent<DrawAnimatedComponent>(imagem, folha, ordem);
        desenho->AddAnimation("peca", {static_cast<int>(i)});
        desenho->SetAnimation("peca");

        // O gorro do D (Natal.h), em pixels do quadro. Se a letra passar da borda de cima da tela, o
        // gorro desce ate caber; com a linha do DPI mais baixa, ele fica em cima dela.
        if (natal && i == primeira) {
            const SDL_Rect& q = quadros[i];
            const float topoNaTela = ator->GetPosition().y - static_cast<float>(q.h) * lugares[i].escala / 2.0f;
            const float topoVisivel = -topoNaTela / lugares[i].escala;   // negativo: sobra tela acima
            if (const auto gorro = NatalArquivo::NaLetra(imagem, q.x, q.y, q.w, q.h, topoVisivel)) {
                desenho->DefinirGorro(*gorro);
            }
        }
        desenhos.push_back(desenho);
        cena.AddActor(std::move(ator));
    }
    return desenhos;
}
