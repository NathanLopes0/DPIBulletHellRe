//
// A nuvem do Vitor: o fork da fase 3 passa por ela.
//

#pragma once

/// O Vitor da Programacao Concorrente e Distribuida divide o processo pela nuvem: no comeco da fase 3
/// duas nuvens saem dele, voltam e se juntam em cima dele, ele some nela, e quando ela abre saem dois
/// - o cliente e o servidor da troca de mensagens (Mensagens.h).
namespace Nuvem {

    /// O gatilho (FasesDeAtaque.h, GatilhoExiste) que forma as nuvens, no comeco da fase do fork.
    constexpr const char* kGatilhoDasNuvens = "nuvens";

    /// O posto das nuvens (BossProjectile::DefinirPosto): e por ele que o
    /// Vitor as acha em campo. Tem de ser um dos nomes de PostoExiste.
    constexpr const char* kPostoDasNuvens = "nuvens";

    /// As duas caras da nuvem: processando o fork, e aberta. Tem de existir no tipo "Nuvem" de
    /// vitor/projeteis.json - um teste confere.
    constexpr const char* kCaraOciosa = "Ociosa";
    constexpr const char* kCaraProcessando = "Processando";

    /// A fase do fork: a 3, a das mensagens.
    constexpr const char* kFaseDoFork = "StateThree";

    /// O fork pela nuvem, contado do comeco da fase 3: as nuvens saem dele e vao para os lados; em
    /// 'junta' elas voltam para cima dele e crescem; em 'entra' cobrem o professor e ele some nela; em
    /// 'abre' ela abre e os dois corpos aparecem; em 'sai' cada um chegou no seu lugar e ela se
    /// desfaz.
    struct Fork {
        float junta = 0.5f;
        float entra = 0.9f;
        float abre = 1.4f;
        float sai = 1.9f;
    };

    /// O corpo aparece no instante t? O original esta a vista ate entrar na
    /// nuvem; o outro nasce dentro dela, e so aparece quando ela abre.
    bool Visivel(const Fork& f, float t, bool nasceuDentro);

    /// Quanto do caminho da nuvem ate o lugar dele o corpo ja andou: 0 ate a nuvem abrir, 1 quando
    /// ela se desfaz, e sem solavanco nas duas pontas.
    float Saida(const Fork& f, float t);

    /// Quanto a nuvem ja cresceu: 0 ate 'junta', 1 em 'entra' - quando ela cobre o professor -, sem
    /// solavanco.
    float Crescimento(const Fork& f, float t);
}
