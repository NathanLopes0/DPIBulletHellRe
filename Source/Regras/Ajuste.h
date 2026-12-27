//
// O ajuste automatico de dificuldade: quem vem reprovando ganha uma prova um pouco mais leve. E o aperto, o
// contrario dele, nas ultimas provas do semestre.
//
#pragma once

#include <cstddef>
#include <vector>

#include "Dificuldade.h"

/// O estado de flow (Csikszentmihalyi) e o canal em que o desafio acompanha a habilidade: desafio
/// demais vira ansiedade, e quem reprova seguidas vezes esta fora do canal, por cima. O ajuste traz
/// a prova de volta, devagar e sem avisar: a cada kReprovacoesPorDegrau reprovacoes seguidas numa
/// materia ainda nao aprovada, um degrau, ate kMaiorDegrau; cada degrau tira um pouco da velocidade
/// dos projeteis e da perda por acerto. Aprovar zera a conta. So no Normal: no Dificil o aluno
/// escolheu o desafio. Puro: quem conta as reprovacoes e o Progresso, e quem aplica e a Battle.
namespace Ajuste {

    constexpr int kReprovacoesPorDegrau = 2;
    constexpr int kMaiorDegrau = 2;

    /// Quanto cada degrau tira da velocidade dos projeteis do professor, e da perda por acerto.
    constexpr float kVelocidadePorDegrau = 0.06f;
    constexpr float kPerdaPorDegrau = 0.15f;

    /// O que a prova muda num degrau.
    struct Degrau {
        int nivel = 0;
        float velocidade = 1.0f;   ///< multiplica a velocidade de cada disparo do professor
        float perda = 1.0f;        ///< multiplica o que um acerto tira da nota
        float ganho = 1.0f;        ///< multiplica tudo o que sobe a nota
    };

    /// O degrau de quem reprovou 'seguidas' vezes seguidas nesta materia. Zero para quem ja passou nela
    /// e no Dificil.
    int NivelPara(int seguidas, bool aprovado, Dificuldade::Nivel nivel);

    /// Na dupla, o menor dos degraus: so alivia quando os dois vem reprovando. Vazio, zero.
    int DaDupla(const std::vector<int>& niveis);

    /// O que o degrau muda (fora de 0 a kMaiorDegrau, o mais perto deles).
    Degrau Do(int nivel);

    // ---- O aperto ----

    /// As provas do semestre com "aperto" (Assets/semestre.json): nas ultimas o aluno chega com o caderno cheio,
    /// e a prova acompanha; nas primeiras, e o que cobra de quem nao desvia. Igual para todo mundo, e sem olhar as reprovacoes.
    constexpr int kMaiorAperto = 3;

    /// Quanto cada grau de aperto poe na velocidade dos projeteis do professor, e na perda por acerto.
    constexpr float kVelocidadePorAperto = 0.05f;
    constexpr float kPerdaPorAperto = 0.15f;

    /// O que a prova muda com este aperto (fora de 0 a kMaiorAperto, o mais perto deles). O 'nivel' fica em
    /// zero: ele e o degrau do ajuste, que o registro das tentativas guarda.
    Degrau Apertada(int aperto);

    // ---- O aperto da dupla ----

    /// Nas provas do semestre com "apertoDaDupla" (Assets/semestre.json), em dupla: dois cadernos no mesmo
    /// campo enchiam a nota (requisitos-semestre.md, 7.12). O que sobe a nota vale kGanhoDaDupla, e um acerto
    /// sofrido tira 4 pontos, e nao os 2,4 da dupla (Nota::PerdaPorJogador), antes do aperto da prova.
    constexpr int kMaiorApertoDaDupla = 1;
    constexpr float kGanhoDaDupla = 0.6f;
    constexpr float kPerdaDaDupla = 5.0f / 3.0f;

    /// O 'degrau' da prova com o aperto da dupla por cima. Com 'aperto' zero, ou sozinho, ele mesmo.
    Degrau ComADupla(Degrau degrau, int aperto, std::size_t jogadores);
}
