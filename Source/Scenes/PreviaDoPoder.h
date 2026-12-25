//
// A previa animada de um poder do semestre, numa tela.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "../Curso/Aprendizados/Previas/Previa.h"
#include "../Motor/Math.h"

class Actor;
class DrawLinhasComponent;
class DrawTextComponent;
class Font;
class Scene;

/// O campo em miniatura com o poder funcionando dentro dele (Aprendizados::Previa): a da carta da escolha e a da tela
/// dos poderes. A moldura em volta e de quem a mostra.
class PreviaDoPoder {
public:
    /// O tamanho do campo na carta (px).
    static constexpr float kLargura = 244.0f;
    static constexpr float kAltura = 176.0f;

    /// Cria as linhas no ator 'campo', na ordem 'ordem', e os rotulos, logo acima delas.
    void Criar(Scene& cena, Actor* campo, Font* fonte, int ordem);
    /// O quadro do poder 'id' aos 'tempo' s, com o canto de cima do campo em 'canto'. O efeito vai na cor do aluno
    /// 'quem', a dos efeitos na batalha.
    void Desenhar(Aprendizados::Id id, float tempo, const Vector2& canto, const Vector2& tamanho, std::size_t quem);
    /// Os atores dos rotulos, que nao sao do 'campo': quem desmonta a tela os leva.
    [[nodiscard]] std::vector<Actor*> Rotulos() const;

private:
    DrawLinhasComponent* mLinhas = nullptr;
    std::array<DrawTextComponent*, Aprendizados::kRotulos> mRotulos{};
    std::array<std::string, Aprendizados::kRotulos> mEscritos{};
};
