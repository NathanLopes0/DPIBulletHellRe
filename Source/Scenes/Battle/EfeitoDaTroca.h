//
// O desenho do Intercambio: o aviso que cresce ate a troca de lugar, e o efeito no quadro dela.
//

#pragma once

#include <vector>

#include <SDL_pixels.h>

#include "../../Motor/Math.h"

class DrawLinhasComponent;
class Scene;

/// Antes da troca, cada aluno ganha um anel que se fecha e se enche como um relogio, um caminho de
/// pontos ate onde ele vai cair e a mira desse lugar, tudo mais forte e mais depressa quanto mais perto
/// (Intercambio::Proximidade). No quadro da troca, o anel some no lugar de onde ele saiu, um rastro
/// corre pelo caminho e um clarao abre onde ele chegou. So desenho: quem troca os alunos e a Battle.
class EfeitoDaTroca {
public:
    explicit EfeitoDaTroca(Scene& cena);

    /// Os alunos acabaram de trocar: cada um saiu de 'de[i]' e chegou em 'para[i]'.
    void Trocou(const std::vector<Vector2>& de, const std::vector<Vector2>& para);

    /// Um quadro: anda e redesenha tudo. 'proximidade' de 0 (nada a avisar) a 1 (a troca).
    void Atualizar(float deltaTime, float proximidade, const std::vector<Vector2>& alunos,
                   const std::vector<Vector2>& destinos);

private:
    struct Viagem {
        Vector2 de;
        Vector2 para;
        std::size_t quem = 0;
    };

    void DesenharAviso(float proximidade, std::size_t quem, const Vector2& aluno, const Vector2& destino);
    void DesenharViagem(const Viagem& v);
    /// Um arco de 'fracao' de volta em volta de 'centro', a partir de cima, no sentido do relogio.
    void Arco(const Vector2& centro, float raio, float fracao, SDL_Color cor);
    /// Os quatro cantos de uma caixa em volta de 'centro', 'folga' px alem do aluno.
    void Cantos(const Vector2& centro, float folga, SDL_Color cor);
    [[nodiscard]] static float AlturaDoCaminho(std::size_t quem);

    DrawLinhasComponent* mLinhas = nullptr;
    std::vector<Viagem> mViagens;   ///< as da ultima troca
    float mDesdeATroca = 0.0f;
    float mAndar = 0.0f;            ///< quanto os pontos do caminho ja andaram

    /// Embaixo dos projeteis (88 a 92) e dos alunos (100): o desenho nunca esconde um tiro.
    static constexpr int kOrdem = 86;
    static constexpr float kDuracaoDaTroca = 0.7f;
};
