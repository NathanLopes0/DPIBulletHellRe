//
// "Voltar ao menu principal?", na selecao de fases.
//

#include "PerguntaDeSaida.h"

#include <string>
#include <vector>

#include "../../Entrada/Painel.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../SonsDeMenu.h"

PerguntaDeSaida::PerguntaDeSaida(Scene& cena, Font* fonte) : mCena(cena), mGame(cena.GetGame()), mFonte(fonte) {}

void PerguntaDeSaida::Abrir() {
    if (!mPainel) {
        const std::string rodape = Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                                                   {Painel::Jogador::Um, Painel::Botao::Um, "confirmar"},
                                                   {Painel::Jogador::Um, Painel::Botao::Dois, "ficar"}},
                                                  mGame->JeitoDoRodape());
        PainelDeMenu::Medidas medidas;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaPara(1);
        mPainel = std::make_unique<PainelDeMenu>(
            mCena, mFonte, "MENU PRINCIPAL",
            std::vector<std::string>{"Não, continuar aqui", "Sim, voltar ao menu"}, rodape, 1, medidas);
        mPainel->SetLinhas({"Tem certeza que quer voltar ao menu principal?"});
        mLeitor = std::make_unique<LeitorDoMenu>();
    }
    mAberta = true;
    mOpcao = 0;
    // Quem vinha segurando o manche ou o botao nao anda no painel por isso.
    mLeitor->Segurar();
    mBordaDoNao.Segurar();
    mPainel->Selecionar(mOpcao);
    mPainel->Mostrar(true);
}

void PerguntaDeSaida::Fechar() {
    mAberta = false;
    if (mPainel) mPainel->Mostrar(false);
}

PerguntaDeSaida::Resposta PerguntaDeSaida::Ler(const Uint8* keyState, const bool startNovo) {
    const bool nao = mBordaDoNao.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois));
    if (startNovo || nao) {
        Fechar();
        return Resposta::Ficar;
    }
    const LeitorDoMenu::Batidas b = mLeitor->Ler(keyState);
    if (b.cima || b.baixo) {
        mOpcao = 1 - mOpcao;
        SonsDeMenu::Mudar(mGame);
    }
    mPainel->Selecionar(mOpcao);
    if (!b.confirmar) return Resposta::Nenhuma;
    SonsDeMenu::Confirmar(mGame);
    if (mOpcao == 1) {
        mAberta = false;
        return Resposta::Sair;
    }
    Fechar();
    return Resposta::Ficar;
}
