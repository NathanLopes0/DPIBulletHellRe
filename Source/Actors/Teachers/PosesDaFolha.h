//
// As animacoes que a folha de um professor traz (Assets/Teachers/DPIBH<Nome>Animado.json).
//

#pragma once

#include <string>

class DrawAnimatedComponent;

/// Quem diz quais animacoes a folha tem, e com quantos quadros, e ela mesma, nas frameTags: as quatro de
/// PoseDoProfessor.h e as que um professor tiver a mais (as do Ferreira, uma por comando). A luta
/// (IBossFactory) e a formatura (FormaturaNasPilastras) leem daqui.
namespace PosesDaFolha {

    /// Registra no 'desenho' as animacoes da folha 'json' (o caminho inteiro). Uma das quatro que faltar,
    /// ou uma folha que nao se le, fica com o primeiro quadro, e o log diz.
    void Registrar(DrawAnimatedComponent& desenho, const std::string& json);
}
