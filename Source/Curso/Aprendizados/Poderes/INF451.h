//
// As regras puras dos poderes da INF 451 (o Goulart): o snapshot. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF451.cpp.
//

#pragma once

namespace Aprendizados {

    // ---- O snapshot (INF 451, o Goulart): a VM guarda um ponto; o acerto restaura ----
    namespace Snapshot {
        /// A VM tira um snapshot depois de 5 s sem o aluno levar tiro.
        constexpr float kIntervalo = 5.0f;
        /// Depois de restaurar, a VM leva 8 s para tirar outro.
        constexpr float kEspera = 8.0f;
        /// A volta pelo rastro ate o snapshot (s).
        constexpr float kRestaurar = 0.35f;
        /// Depois de chegar, um pouco sem levar tiro (s): o snapshot era seguro, o campo agora talvez nao.
        constexpr float kGraca = 0.5f;
        /// Ao chegar, o reboot apaga os tiros a esta distancia do snapshot (px).
        constexpr float kRaioDoReboot = 90.0f;
        /// De quanto em quanto tempo o rastro guarda um ponto (s), e quantos no maximo.
        constexpr float kPassoDoRastro = 0.05f;
        constexpr int kPontosDoRastro = 240;
    }
}
