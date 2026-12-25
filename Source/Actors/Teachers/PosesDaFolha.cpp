//
// As animacoes que a folha de um professor traz.
//

#include "PosesDaFolha.h"

#include <exception>
#include <fstream>
#include <sstream>
#include <vector>

#include <SDL_log.h>

#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Motor/JsonDeDados.h"
#include "../../Regras/PoseDoProfessor.h"

namespace PosesDaFolha {

void Registrar(DrawAnimatedComponent& desenho, const std::string& json) {
    std::stringstream texto;
    texto << std::ifstream(json).rdbuf();
    try {
        const auto folha = LerJsonDeDados(texto.str());
        if (folha.contains("meta") && folha["meta"].contains("frameTags")) {
            for (const auto& tag : folha["meta"]["frameTags"]) {
                const std::string nome = tag.value("name", std::string());
                const int de = tag.value("from", 0), ate = tag.value("to", -1);
                if (nome.empty() || de < 0 || ate < de || desenho.TemAnimacao(nome)) continue;
                std::vector<int> quadros;
                for (int i = de; i <= ate; ++i) quadros.push_back(i);
                desenho.AddAnimation(nome, quadros);
            }
        }
    } catch (const std::exception& e) {
        SDL_Log("POSES: as animacoes de \"%s\" nao foram lidas: %s", json.c_str(), e.what());
    }
    using PoseDoProfessor::Animacao;
    for (const auto a : {Animacao::Parado, Animacao::Andando, Animacao::Atacando, Animacao::Perguntado}) {
        if (desenho.TemAnimacao(PoseDoProfessor::Nome(a))) continue;
        SDL_Log("POSES: \"%s\" nao tem a animacao \"%s\".", json.c_str(), PoseDoProfessor::Nome(a));
        desenho.AddAnimation(PoseDoProfessor::Nome(a), {0});
    }
}

}
