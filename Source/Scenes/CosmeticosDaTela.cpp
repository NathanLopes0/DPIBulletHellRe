//
// Os cosmeticos da tela da prova, prontos para desenhar.
//

#include "CosmeticosDaTela.h"

#include <SDL_log.h>

#include "../Interface/EnfeitesDaTela.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"

namespace CosmeticosDaTela {

DrawMolduraEnfeitadaComponent::Lado Moldura(Game& jogo, const Cosmeticos::Item* item) {
    if (!item) return {};
    return {jogo.LoadTexture(Caminhos::Asset(Cosmeticos::Arte(*item))), jogo.LoadTexture(Caminhos::Asset(Cosmeticos::Rodape(*item))),
            item->quadros, item->porSegundo};
}

DrawBarraDaNotaComponent::Roupa Barra(Game& jogo, const Cosmeticos::Item* item) {
    DrawBarraDaNotaComponent::Roupa roupa;
    if (!item) return roupa;
    SDL_Texture* textura = jogo.LoadTexture(Caminhos::Asset(Cosmeticos::Arte(*item)));
    int largura = 0;
    SDL_QueryTexture(textura, nullptr, nullptr, &largura, nullptr);
    const auto pecas = EnfeitesDaTela::PecasDaBarra(largura, item->barra.ponta, item->quadros);
    if (!pecas) {
        SDL_Log("COSMETICOS: a arte de \"%s\" nao fecha com a ponta dela; fica a barra de sempre.", item->chave.c_str());
        return roupa;
    }
    roupa.textura = textura;
    roupa.pecas = *pecas;
    roupa.porSegundo = item->porSegundo;
    roupa.alem = item->barra.alem;
    roupa.anda = item->barra.anda;
    for (std::size_t i = 0; i < roupa.metal.size(); ++i) {
        const unsigned cor = item->barra.metal[i];
        roupa.metal[i] = {static_cast<Uint8>(cor >> 16), static_cast<Uint8>(cor >> 8), static_cast<Uint8>(cor), 255};
    }
    return roupa;
}

}
