//
// O numero da nota ganha de perto, ao lado do professor.
//

#pragma once

#include <array>
#include <cstddef>

#include "../../Interface/SomaDePerto.h"
#include "../../Motor/Math.h"

class AudioSystem;
class DrawTextComponent;
class Font;
class Scene;

/// O que a luta mostra a quem pergunta de perto: um "+4.5" dourado que cresce ao lado do professor, com "DE PERTO"
/// embaixo, e um som que fica mais agudo (SomaDePerto). Em dupla, um numero para cada um. So mostra: quem conta a
/// nota e Nota::Conta.
class NumeroDePerto {
public:
    /// 'quantos': os alunos em campo. 'som' pode ser nulo.
    NumeroDePerto(Scene& cena, Font* fonte, AudioSystem* som, std::size_t quantos);

    /// O aluno 'quem' acertou de perto o professor em 'centro', de 'raio' px, e a nota subiu 'ganho'.
    void Acertou(std::size_t quem, float ganho, const Vector2& centro, float raio);

    /// 'quem' perdeu nota: a sequencia dele acaba, e o proximo acerto de perto comeca outra do zero.
    void Errou(std::size_t quem);

    /// Um quadro.
    void Atualizar(float deltaTime);

    /// A luta acabou: os numeros somem.
    void Esconder();

private:
    struct Numero {
        SomaDePerto::Estado soma;
        Vector2 onde;
        Vector2 destino;
        float lado = 1.0f;   ///< de que lado do professor: -1 a esquerda, 1 a direita
        DrawTextComponent* sombra = nullptr;
        DrawTextComponent* valor = nullptr;
        DrawTextComponent* rotuloSombra = nullptr;
        DrawTextComponent* rotulo = nullptr;
    };
    void Mostrar(const Numero& n) const;

    Scene& mCena;
    AudioSystem* mSom;
    std::size_t mQuantos;
    std::array<Numero, 2> mNumeros;
};
