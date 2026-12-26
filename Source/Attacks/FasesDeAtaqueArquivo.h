//
// A ponte entre as fases lidas de arquivo e o motor.
//

#pragma once

#include <string>

class Boss;
class FSMComponent;

/// Monta as fases de um chefe a partir de Assets/Attacks/fases.json. E a unica maneira de um chefe
/// ganhar fases. 'fasesExtras': quantas do fases-semestre.json dele entram depois da terceira
/// (FasesExtras.h). Sem o arquivo, ou com um problema nele, o chefe joga as de sempre.
bool ConfigurarFasesDeArquivo(Boss* boss, FSMComponent* fsm, const std::string& nomeDoConjunto, int fasesExtras = 0);

/// Quantos segundos duram as fases do chefe, todas, com a prova final e as 'fasesExtras' que ele ganhou.
double DuracaoDaLutaInteira(const std::string& chefe, int fasesExtras = 0);
