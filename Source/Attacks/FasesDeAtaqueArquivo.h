//
// A ponte entre as fases lidas de arquivo e o motor.
//

#pragma once

#include <string>

class Boss;
class FSMComponent;

/// Quais fases o chefe joga, alem das de sempre: o que a prova do semestre pede.
struct FasesDaProva {
    /// Quantas do fases-semestre.json dele entram depois da terceira (FasesExtras.h).
    int extras = 0;
    /// A prova final do semestre (Semestre::Prova::aFinal): as do fases-final.json, no lugar das de sempre.
    bool aFinal = false;
};

/// Monta as fases de um chefe a partir de Assets/Attacks/<chefe>/fases.json. E a unica maneira de um chefe
/// ganhar fases. Sem o arquivo que a 'prova' pede, ou com um problema nele, o chefe joga as de sempre.
bool ConfigurarFasesDeArquivo(Boss* boss, FSMComponent* fsm, const std::string& nomeDoConjunto,
                              const FasesDaProva& prova = {});

/// Quantos segundos duram as fases do chefe, todas, com a ultima e as que a 'prova' pede.
double DuracaoDaLutaInteira(const std::string& chefe, const FasesDaProva& prova = {});
