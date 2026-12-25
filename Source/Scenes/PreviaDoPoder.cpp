//
// A previa animada de um poder do semestre, numa tela.
//

#include "PreviaDoPoder.h"

#include <SDL_pixels.h>

#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/SimboloDaClasse.h"
#include "../Interface/Hud.h"

namespace {
    /// Os tracos em pixels, como os poderes na luta (AprendizadosEmCampo), na escala da previa.
    constexpr int kPixel = 2;
    constexpr float kForcaDoBrilho = 0.25f;
    constexpr int kLetraDoRotulo = 14;
    const SDL_Color kBranco{255, 255, 255, 255};

    /// As marcas da previa, nas cores da batalha: o aluno branco, o professor lilas, o tiro dele
    /// vermelho, a Duvida branca, a estrela e a onda dela amarelas, e o efeito na cor do aluno 'quem' - a
    /// dos efeitos na batalha.
    SDL_Color CorDaMarca(const Aprendizados::Marca marca, const std::size_t quem) {
        switch (marca) {
            case Aprendizados::Marca::Aluno:           return kBranco;
            case Aprendizados::Marca::Professor:       return SDL_Color{178, 150, 250, 255};
            case Aprendizados::Marca::TiroDoProfessor: return SDL_Color{240, 96, 96, 255};
            case Aprendizados::Marca::Duvida:          return SDL_Color{235, 240, 255, 255};
            case Aprendizados::Marca::Apagado:         return SDL_Color{120, 128, 150, 255};
            case Aprendizados::Marca::Estrela:         return SimboloDaClasse::Cor(Aprendizados::Tipo::PontoExtra);
            case Aprendizados::Marca::Foco:            return SimboloDaClasse::Cor(Aprendizados::Tipo::Foco);
            case Aprendizados::Marca::Efeito: {
                const Hud::Rgb c = Hud::CorDoAluno(quem);
                return SDL_Color{c.r, c.g, c.b, 255};
            }
        }
        return kBranco;
    }
}

void PreviaDoPoder::Criar(Scene& cena, Actor* campo, Font* fonte, const int ordem) {
    mLinhas = campo->AddComponent<DrawLinhasComponent>(ordem);
    mLinhas->DefinirPixels(kPixel, kForcaDoBrilho);
    for (DrawTextComponent*& r : mRotulos) {
        r = CriarTexto(cena, fonte, " ", campo->GetPosition(), kLetraDoRotulo, 150, kLetraDoRotulo + 8, ordem + 2);
        r->SetIsVisible(false);
    }
}

std::vector<Actor*> PreviaDoPoder::Rotulos() const {
    std::vector<Actor*> atores;
    for (const DrawTextComponent* r : mRotulos) atores.push_back(r->GetOwner());
    return atores;
}

void PreviaDoPoder::Desenhar(const Aprendizados::Id id, const float tempo, const Vector2& canto, const Vector2& tamanho,
                             const std::size_t quem) {
    mLinhas->Limpar();
    const Aprendizados::Quadro quadro = Aprendizados::Previa(id, tempo);
    const auto noCampo = [&](const float x, const float y) { return canto + Vector2(x * tamanho.x, y * tamanho.y); };
    const auto corDa = [quem](const Aprendizados::Marca marca) { return CorDaMarca(marca, quem); };
    DrawLinhasComponent& l = *mLinhas;

    for (const Aprendizados::Traco& t : quadro.tracos) {
        l.Acrescentar(noCampo(t.x0, t.y0), noCampo(t.x1, t.y1), corDa(t.cor));
    }
    for (const Aprendizados::Ponto& p : quadro.pontos) {
        const Vector2 c = noCampo(p.x, p.y);
        const SDL_Color cor = corDa(p.marca);
        const auto poligono = [&](const std::vector<Vector2>& cantos) {
            for (std::size_t k = 0; k < cantos.size(); ++k) l.Acrescentar(c + cantos[k], c + cantos[(k + 1) % cantos.size()], cor);
        };
        switch (p.marca) {
            case Aprendizados::Marca::Aluno:       // um triangulo, de ponta para cima
            case Aprendizados::Marca::Apagado:     // o mesmo, apagado: a copia, o contorno
                poligono({Vector2(0.0f, -7.0f), Vector2(6.0f, 5.0f), Vector2(-6.0f, 5.0f)});
                break;
            case Aprendizados::Marca::Professor:   // o cartao do professor
                poligono({Vector2(-9.0f, -7.0f), Vector2(9.0f, -7.0f), Vector2(9.0f, 7.0f), Vector2(-9.0f, 7.0f)});
                poligono({Vector2(-5.0f, -3.0f), Vector2(5.0f, -3.0f), Vector2(5.0f, 3.0f), Vector2(-5.0f, 3.0f)});
                break;
            case Aprendizados::Marca::Duvida:      // o balao, com a ponta embaixo
                poligono({Vector2(-4.0f, -3.5f), Vector2(4.0f, -3.5f), Vector2(4.0f, 2.5f), Vector2(-1.0f, 2.5f),
                          Vector2(-3.0f, 5.0f), Vector2(-3.0f, 2.5f), Vector2(-4.0f, 2.5f)});
                break;
            case Aprendizados::Marca::Estrela: {   // a do item: quatro pontas, cheia
                std::vector<Vector2> pontas;
                for (int k = 0; k < 8; ++k) {
                    const float a = 0.25f * Math::Pi * static_cast<float>(k);
                    pontas.push_back(Vector2(Math::Cos(a), Math::Sin(a)) * (k % 2 == 0 ? 8.0f : 3.0f));
                }
                for (std::size_t k = 0; k < pontas.size(); ++k) {
                    l.Triangulo(c, c + pontas[k], c + pontas[(k + 1) % pontas.size()], cor);
                }
                poligono(pontas);
                break;
            }
            case Aprendizados::Marca::TiroDoProfessor:
            case Aprendizados::Marca::Efeito:
            case Aprendizados::Marca::Foco:
                poligono({Vector2(0.0f, -3.0f), Vector2(3.0f, 0.0f), Vector2(0.0f, 3.0f), Vector2(-3.0f, 0.0f)});
                poligono({Vector2(0.0f, -1.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), Vector2(-1.0f, 0.0f)});
                break;
        }
    }

    // Os rotulos so sao reescritos quando mudam.
    for (std::size_t k = 0; k < mRotulos.size(); ++k) {
        DrawTextComponent* r = mRotulos[k];
        if (k >= quadro.rotulos.size()) {
            r->SetIsVisible(false);
            continue;
        }
        const Aprendizados::Rotulo& rotulo = quadro.rotulos[k];
        if (rotulo.texto != mEscritos[k]) {
            mEscritos[k] = rotulo.texto;
            r->SetText(rotulo.texto);
        }
        r->GetOwner()->SetPosition(noCampo(rotulo.x, rotulo.y));
        r->SetIsVisible(true);
    }
}
