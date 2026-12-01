//
// O medidor da dupla na tela: a barra fina sobre a faixa da nota, os "+" que voam ate ela e o
// estudo em grupo.
//

#pragma once

#include <cstddef>
#include <vector>

#include "../../Motor/Math.h"

class DrawLinhasComponent;
class Player;
class Scene;

/// So desenha (requisitos-coop-2.md, D18): quem conta e Ajuda::Medidor, na batalha. O lado do aluno
/// 1 cresce da esquerda, na cor dele, e o do aluno 2 da direita, na dele; cada ajuda leva um "+" do
/// lugar dela ate a ponta do lado de quem ajudou. No estudo em grupo a barra fica dourada e encolhe
/// para o meio - o tempo que falta -, e os dois alunos ganham um anel dourado. Sozinho, nada nasce.
class MedidorDaDupla {
public:
    MedidorDaDupla(Scene& cena, int larguraDaTela, int alturaDaTela);

    /// Uma ajuda do aluno 'quem' (0 ou 1) em 'onde': o "+" voa ate o lado dele. 'miuda': uma ajuda de
    /// toda hora (a turma acerta varias vezes por segundo): dela, no maximo um "+" por aluno a cada
    /// kEntreMiudas. A barra enche do mesmo jeito; o que se poupa e a tela.
    void Voar(std::size_t quem, Vector2 onde, bool miuda = false);

    /// Um quadro: 'lados' sao as fracoes de cada lado (Ajuda::Medidor::Fracao); 'restoDoEstudo', de 1
    /// a 0, o que falta do estudo em grupo (0 fora dele).
    void Atualizar(float deltaTime, float ladoDo1, float ladoDo2, float restoDoEstudo,
                   const std::vector<Player*>& alunos);

    /// A ponta do lado de 'quem' com a fracao 'fracao': para onde o "+" dele voa.
    [[nodiscard]] Vector2 Ponta(std::size_t quem, float fracao) const;

    /// A barra: a largura, a altura, e quanto acima da faixa da nota ela fica.
    static constexpr float kLargura = 440.0f;
    static constexpr float kAltura = 6.0f;
    static constexpr float kAcimaDaFaixa = 12.0f;
    /// O voo de um "+", em segundos.
    static constexpr float kVoo = 0.6f;
    static constexpr float kEntreMiudas = 0.3f;

private:
    struct Voo {
        std::size_t quem = 0;
        Vector2 de;
        float t = 0.0f;
    };

    Scene& mCena;
    DrawLinhasComponent* mLinhas = nullptr;
    std::vector<Voo> mVoos;
    float mPulso = 0.0f;
    float mEsquerda = 0.0f;
    float mTopo = 0.0f;
    /// Os ultimos lados desenhados: a ponta para onde os "+" voam.
    float mLados[2] = {0.0f, 0.0f};
    /// Desde o ultimo "+" de uma ajuda miuda de cada aluno.
    float mDesdeAMiuda[2] = {kEntreMiudas, kEntreMiudas};

    /// Acima da faixa da nota (200) nao: logo abaixo dela, e acima do campo.
    static constexpr int kOrdem = 190;
};
