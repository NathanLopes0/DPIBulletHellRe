//
// Os chefes do jogo: o nome de cada um e a fabrica que o monta.
//

#include "Chefes.h"

#include "FabricaDeChefe.h"
#include "../Bosses/Andre.h"
#include "../Bosses/Arroyo.h"
#include "../Bosses/Daniel.h"
#include "../Bosses/Mauro.h"
#include "../Bosses/Goulart.h"
#include "../Bosses/Hugo.h"
#include "../Bosses/Michel.h"
#include "../Bosses/Sabrina.h"
#include "../Bosses/Ferreira.h"
#include "../Bosses/Generico.h"
#include "../Bosses/Julio.h"
#include "../Bosses/Lucas.h"
#include "../Bosses/Luizinho.h"
#include "../Bosses/MariaLucia.h"
#include "../Bosses/Ricardo.h"
#include "../Bosses/Salles.h"
#include "../Bosses/Thiago.h"
#include "../Bosses/Vitor.h"
#include "../Bosses/Vladimir.h"

namespace Chefes {

namespace {
    /// Uma linha por chefe: a classe, a pasta (que e tambem o nome) e o nome do arquivo do retrato
    /// em Assets/Teachers/dpibh<arquivo>.png.
    template <typename Chefe>
    void Registrar(std::map<std::string, std::unique_ptr<IBossFactory>>& fabricas, Game* game,
                   const std::string& pasta, const std::string& arquivo) {
        fabricas[pasta] = std::make_unique<FabricaDeChefe<Chefe>>(game, pasta, "Teachers/DPIBH" + arquivo);
    }
}

std::map<std::string, std::unique_ptr<IBossFactory>> Fabricas(Game* game) {
    std::map<std::string, std::unique_ptr<IBossFactory>> f;
    Registrar<Salles>    (f, game, "salles",     "Salles");
    Registrar<Ricardo>   (f, game, "ricardo",    "Ricardo");
    Registrar<Andre>     (f, game, "andre",      "Andre");
    Registrar<Julio>     (f, game, "julio",      "Julio");
    Registrar<Thiago>    (f, game, "thiago",     "Thiago");
    Registrar<Vladimir>  (f, game, "vladimir",   "Vladimir");
    Registrar<Vitor>     (f, game, "vitor",      "Vitor");
    Registrar<MariaLucia>(f, game, "marialucia", "MariaLucia");
    Registrar<Lucas>     (f, game, "lucas",      "Lucas");
    Registrar<Luizinho>  (f, game, "luizinho",   "Luizinho");
    Registrar<Hugo>      (f, game, "hugo",       "Hugo");
    Registrar<Arroyo>    (f, game, "arroyo",     "Arroyo");
    Registrar<Goulart>   (f, game, "goulart",    "Goulart");
    Registrar<Daniel>    (f, game, "daniel",     "Daniel");
    Registrar<Michel>    (f, game, "michel",     "Michel");
    Registrar<Sabrina>   (f, game, "sabrina",    "Sabrina");
    Registrar<Ferreira>  (f, game, "ferreira",   "Ferreira");
    Registrar<Mauro>     (f, game, "mauro",      "Mauro");
    Registrar<Generico>  (f, game, "generico",   "Generico");
    return f;
}

}
