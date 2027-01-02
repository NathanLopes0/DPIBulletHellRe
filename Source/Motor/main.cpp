#include "Atualizador.h"
#include "Game.h"
#include "Gabinete.h"
#include "../Simulacao/Simulacao.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Screen dimension constants.
const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;

int main(int argc, char** argv)
{
    // O jogo todo e posicionado neste tamanho, inclusive as telas que usam fracoes da altura.
    std::vector<std::string> argumentos;
    for (int i = 1; i < argc; ++i) {
        if (argv[i]) argumentos.emplace_back(argv[i]);
    }

    // A versao nova, procurada enquanto o jogo carrega. Uma troca que a luz interrompeu e desfeita antes
    // de abrir qualquer arquivo do jogo.
    if (Atualizador::ConsertarTrocaInterrompida(argumentos)) return 0;
    std::unique_ptr<Atualizador> atualizador = Atualizador::Comecar(argumentos);
    argumentos.erase(std::remove(argumentos.begin(), argumentos.end(), Atualizacao::kSemAtualizar), argumentos.end());

#ifdef DPI_GABINETE
    // O executavel do gabinete (Ferramentas/executavel-gabinete.sh): sempre no modo gabinete, e
    // nada do modo de simulacao - nem a batalha direta, nem o piloto, nem as fotos.
    argumentos.insert(argumentos.begin(), "--arcade");
    const Simulacao::Configuracao simulacao{};
#else
    // Um parametro de simulacao que nao se le e dito e ignorado: a medida roda com o resto.
    std::vector<std::string> problemas;
    const Simulacao::Configuracao simulacao = Simulacao::Ler(argumentos, &problemas);
    for (const auto& p : problemas) SDL_Log("SIMULACAO: %s; ignorado.", p.c_str());
#endif

    Game game = Game(SCREEN_WIDTH, SCREEN_HEIGHT, Gabinete::Ler(argumentos), simulacao);
    game.DefinirAtualizador(std::move(atualizador));
    bool success = game.Initialize();
    if (success)
    {
        game.RunLoop();
    }
    game.Shutdown();
    // Diferente de zero: quem abriu (o jogar.sh do gabinete) sabe que o jogo nem chegou a abrir.
    return success ? 0 : 3;
}
