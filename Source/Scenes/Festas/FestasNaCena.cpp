//
// As festas de hoje numa tela de menu.
//

#include "FestasNaCena.h"

#include <string>

#include "../NeveDeCena.h"
#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Motor/Font.h"
#include "../../Motor/Game.h"

namespace {
    /// A saudacao do menu, no alto: uma linha numa placa escura como a das opcoes.
    constexpr float kYDaSaudacao = 34.0f;
    constexpr int kLetraDaSaudacao = 28;
    constexpr float kMargemDaSaudacao = 22.0f;
    constexpr float kAlturaDaSaudacao = 44.0f;
    /// Acima do titulo (MainMenu.cpp): no 1o de abril o D passa embaixo dela, de chapeu.
    constexpr int kAcimaDoTitulo = 20;
    constexpr SDL_Color kFundoDaSaudacao{12, 13, 17, 185};
    constexpr SDL_Color kOuro{255, 214, 90, 255};
}

std::unique_ptr<EnfeiteDeFesta> CriarEnfeite(const DatasDoAno::Festa festa, Palco& palco) {
    using DatasDoAno::Festa;
    switch (festa) {
        case Festa::AnoNovo:         return CriarAnoNovo(palco);
        case Festa::Carnaval:        return CriarCarnaval(palco);
        case Festa::Pascoa:          return CriarPascoa(palco);
        case Festa::PrimeiroDeAbril: return CriarPrimeiroDeAbril(palco);
        case Festa::FestaJunina:     return CriarFestaJunina(palco);
        case Festa::Turing:          return CriarTuring(palco);
        case Festa::Ufv:             return CriarAniversarioDaUfv(palco);
        case Festa::Programador:     return CriarDiaDoProgramador(palco);
        case Festa::Professor:       return CriarDiaDoProfessor(palco);
        case Festa::Halloween:       return CriarHalloween(palco);
        case Festa::Natal:           break;
    }
    return nullptr;
}

FestasNaCena::FestasNaCena(Scene& cena, Font* fonte, const Palco::Tela tela, const int ordem) {
    Game* game = cena.GetGame();
    const std::vector<DatasDoAno::Festa>& festas = game->Festas();
    if (festas.empty()) return;

    mPalco = std::make_unique<Palco>(cena, fonte, tela, ordem, game->Hoje());
    for (const DatasDoAno::Festa festa : festas) {
        if (festa == DatasDoAno::Festa::Natal) mNeve = std::make_unique<NeveDeCena>(cena, ordem);
        else if (auto enfeite = CriarEnfeite(festa, *mPalco)) mEnfeites.push_back(std::move(enfeite));
    }

    // O Natal dispensa a saudacao: a neve e o gorro ja dizem.
    if (tela == Palco::Tela::Menu && festas.front() != DatasDoAno::Festa::Natal) {
        const std::string frase = DatasDoAno::Frase(festas.front(), game->Hoje());
        const Vector2 onde(mPalco->Largura() / 2.0f, kYDaSaudacao);
        const float largura = static_cast<float>(fonte->LarguraDe(frase, kLetraDaSaudacao)) + 2.0f * kMargemDaSaudacao;
        CriarCaixa(cena, onde, largura, kAlturaDaSaudacao, SDL_Color{0, 0, 0, 0}, kFundoDaSaudacao, 0, ordem + kAcimaDoTitulo);
        mPalco->Texto(frase, onde, kLetraDaSaudacao, static_cast<int>(largura), kOuro, kAcimaDoTitulo + 1);
    }
    Desenhar();
}

FestasNaCena::~FestasNaCena() = default;

void FestasNaCena::Atualizar(const float deltaTime) {
    if (mNeve) mNeve->Atualizar(deltaTime);
    if (mEnfeites.empty()) return;
    mTempo += deltaTime;
    Desenhar();
}

void FestasNaCena::Desenhar() {
    mPalco->Limpar();
    for (const auto& enfeite : mEnfeites) enfeite->Desenhar(mTempo);
}
