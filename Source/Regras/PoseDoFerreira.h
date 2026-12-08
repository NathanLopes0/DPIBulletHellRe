//
// A animacao do Ferreira: uma para cada comando dele.
//

#pragma once

#include <string>

#include "Plataforma.h"

/// O Lucas Ferreira (INF 216) e o unico professor com uma animacao para cada comando: a folha dele
/// (Assets/Teachers/DPIBHFerreiraAnimado, de Ferramentas/desenhar_ferreira.py) tem, depois das quatro
/// de todo professor (PoseDoProfessor.h), uma animacao por etapa de cada prova - o gesto do comando
/// que o placar anuncia, com o objeto na mao e o efeito em volta. Esta regra diz qual toca. E so o
/// enfeite: nada aqui muda uma colisao, um tiro ou um sorteio, e a linha de base nao muda com ela.
/// Nao conhece SDL, ator nem cena.
namespace PoseDoFerreira {

    /// As quatro provas dele, na ordem das fases (StateOne, StateTwo, StateThree e StateFinal).
    enum class Prova { Interface, Fisica, Regras, Lancamento };

    /// O nome da animacao do comando da etapa 'etapa' da 'prova' (as etapas de fases.json, na ordem).
    /// Na fisica, cada etapa e um lado da gravidade, e a animacao e a do 'lado' dela. Vazio numa etapa
    /// que nao existe: valem as poses de sempre.
    std::string Comando(Prova prova, int etapa, Plataforma::Lado lado = Plataforma::Lado::Baixo);

    /// Quadros por segundo do comando. A travada (Crash) quase para; o FPS, que rasga o quadro, e o
    /// mais rapido.
    float Ritmo(const std::string& comando);

    /// O ritmo de quase todos.
    constexpr float kRitmo = 8.0f;
    constexpr float kRitmoDaTravada = 3.0f;
    constexpr float kRitmoDoFps = 12.0f;
}
