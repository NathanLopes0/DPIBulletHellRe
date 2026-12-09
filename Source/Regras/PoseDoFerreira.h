//
// A animacao do Ferreira: uma para cada comando dele.
//

#pragma once

#include <string>

#include "Plataforma.h"

/// O Lucas Ferreira (INF 216) e o unico professor com uma animacao para cada comando: a folha dele
/// (Assets/Teachers/DPIBHFerreiraAnimado, de Ferramentas/desenhar_ferreira.py) tem, depois das quatro
/// de todo professor (PoseDoProfessor.h), uma animacao por padrao de ataque - o gesto do comando que
/// o placar anuncia, com o objeto na mao e o efeito em volta. Esta regra diz qual toca. E so o
/// enfeite: nada aqui muda uma colisao, um tiro ou um sorteio, e a linha de base nao muda com ela.
/// Nao conhece SDL, ator nem cena.
namespace PoseDoFerreira {

    /// As provas dele, na ordem das fases (StateOne a StateSeven, e StateFinal).
    enum class Prova { Barra, Camera, Fisica, FogoAmigo, Fps, Save, Poderes, Creditos };

    /// O nome da animacao do comando da 'prova'. A barra tem etapas (as de fases.json, na ordem); na
    /// fisica, cada etapa e um lado da gravidade, e a animacao e a do 'lado' dela. Vazio numa etapa que
    /// nao existe, ou numa prova sem animacao propria (os poderes): valem as poses de sempre.
    std::string Comando(Prova prova, int etapa = 0, Plataforma::Lado lado = Plataforma::Lado::Baixo);

    /// Quadros por segundo do comando. O FPS, que rasga o quadro, e o mais rapido.
    float Ritmo(const std::string& comando);

    /// O ritmo de quase todos.
    constexpr float kRitmo = 8.0f;
    constexpr float kRitmoDoFps = 12.0f;
}
