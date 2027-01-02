//
// Onde as festas do ano se desenham numa cena.
//

#include "Palco.h"

#include <cmath>
#include <memory>
#include <utility>

#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawFigurinhasComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Interface/Rodape.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Game.h"

Palco::Palco(Scene& cena, Font* fonte, const Tela tela, const int ordem, const DatasDoAno::Dia& hoje)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mTela(tela), mHoje(hoje),
      mLargura(static_cast<float>(mGame->GetWindowWidth())), mAltura(static_cast<float>(mGame->GetWindowHeight())),
      mOrdem(ordem), mCantoLivre(tela != Tela::Selecao),
      mCanto(tela == Tela::Menu ? kMeiaLarguraDoCanto : 130.0f, mAltura - 4.0f) {
    auto ator = std::make_unique<Actor>(&cena);
    mVeu = ator->AddComponent<DrawLinhasComponent>(ordem);
    mFundo = ator->AddComponent<DrawLinhasComponent>(ordem + 1);
    mFiguras = ator->AddComponent<DrawFigurinhasComponent>(ordem + 2);
    mFrente = ator->AddComponent<DrawLinhasComponent>(ordem + 3);
    cena.AddActor(std::move(ator));
}

void Palco::Limpar() {
    mFundo->Limpar();
    mFiguras->Limpar();
    mFrente->Limpar();
}

Palco::Folha Palco::Abrir(const std::string& nome) const {
    return {mGame->LoadTexture(Caminhos::Asset(nome + ".png")), mGame->QuadrosDaFolha(Caminhos::Asset(nome + ".json"))};
}

Palco::Folha Palco::Abrir(const std::string& nome, std::vector<SDL_Rect> quadros) const {
    return {mGame->LoadTexture(Caminhos::Asset(nome + ".png")), std::move(quadros)};
}

void Palco::Figura(const Folha& folha, const int qual, const Vector2& pe, const int escala, const float luz,
                   const bool espelhada) {
    if (!folha.textura || qual < 0 || static_cast<size_t>(qual) >= folha.quadros.size()) return;
    DrawFigurinhasComponent::Figurinha f;
    f.textura = folha.textura;
    f.quadro = folha.quadros[static_cast<size_t>(qual)];
    f.destino.w = f.quadro.w * escala;
    f.destino.h = f.quadro.h * escala;
    f.destino.x = static_cast<int>(std::lround(pe.x)) - f.destino.w / 2;
    f.destino.y = static_cast<int>(std::lround(pe.y)) - f.destino.h;
    f.luz = luz;
    f.espelhada = espelhada;
    mFiguras->Acrescentar(f);
}

void Palco::Texto(const std::string& texto, const Vector2& onde, const int tamanho, const int largura,
                  const SDL_Color& cor, const int acima) {
    DrawTextComponent* dc = CriarTexto(mCena, mFonte, texto, onde, tamanho, largura, tamanho + 12, mOrdem + acima);
    // Uma linha so: o que nao couber encolhe, em vez de quebrar.
    dc->SetLarguraDeQuebra(static_cast<unsigned>(mLargura));
    dc->SetColor(Vector3(static_cast<float>(cor.r) / 255.0f, static_cast<float>(cor.g) / 255.0f,
                         static_cast<float>(cor.b) / 255.0f));
}

void Palco::Anoitecer(const SDL_Color& cor) {
    if (mTela != Tela::Menu) return;
    const DrawLinhasComponent::Marca marca = mVeu->Marcar();
    if (marca.retangulos == 0) mVeu->Preencher(Vector2(0.0f, 0.0f), Vector2(mLargura, mAltura), cor);
}

bool Palco::PedirOCanto() {
    const bool deu = mCantoLivre;
    mCantoLivre = false;
    return deu;
}

float Palco::Chao() const {
    return mTela == Tela::Selecao ? mAltura - static_cast<float>(Rodape::kAltura) : mAltura - 4.0f;
}
