//
// No Mac o jogo nao se atualiza sozinho: sem a pasta do jogo, o Atualizador nem comeca.
//

#if defined(__APPLE__)

#include "SistemaDoAtualizador.h"

namespace SistemaDoAtualizador {

const char* NomeDoScript() { return ""; }
const char* NomeDoDownload() { return ""; }
fs::path PastaDoJogo() { return {}; }
std::string BuscarAPublicada(const fs::path&, int) { return {}; }
Processo AbrirScript(const fs::path&, const fs::path&, const char*, bool) { return kNenhum; }
std::optional<int> CodigoDeSaida(Processo) { return 1; }
void Parar(Processo) {}
void Soltar(Processo) {}
void PassarAFrente() {}
long long Tamanho(const fs::path&) { return 0; }

}

#endif
