//
// A hora do sistema, isolada num lugar so.
//

#pragma once

#include <ctime>
#include <string>

/// O relogio e a unica coisa do mundo externo de que a ficha do aluno precisa, e por isso ele mora
/// aqui em vez de dentro dela.
namespace Relogio {

    /// Um instante como "2026-10-02 14:30:00", em hora local.
    std::string Formatar(std::time_t instante);

    std::string Agora();

    /// O mes do instante, de 1 a 12, em hora local; 0 se o relogio do sistema nao responder.
    int Mes(std::time_t instante);

    /// O ano do instante, em hora local; 0 se o relogio do sistema nao responder.
    int Ano(std::time_t instante);

    /// O dia do mes do instante, de 1 a 31, em hora local; 0 se o relogio do sistema nao responder.
    int DiaDoMes(std::time_t instante);
}
