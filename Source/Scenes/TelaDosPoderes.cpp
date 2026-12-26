//
// Os poderes, os combos e as conexoes que o aluno tem no semestre, em detalhe.
//

#include "TelaDosPoderes.h"

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Entrada/Painel.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    constexpr int kOrdemDoTexto = 120;
    /// Da beira da tela, e de um painel ao outro na dupla (px).
    constexpr float kMargem = 40.0f;
    constexpr float kMargemDaDupla = 12.0f;
}

TelaDosPoderes::TelaDosPoderes(Game* game)
    : Scene(game, SceneType::Poderes),
      mFonte(std::make_unique<Font>()),
      mFonteDosRotulos(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
    mFonteDosRotulos->Load(Caminhos::Asset(Fontes::kPlacar));
}

void TelaDosPoderes::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const float meio = largura / 2.0f;
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const std::size_t alunos = a ? a->Alunos() : 1;

    CriarTexto(*this, mFonte.get(), "APRENDIZADOS DO SEMESTRE", Vector2(meio, 40.0f), 38, 900, 48, kOrdemDoTexto);
    CriarTexto(*this, mFonte.get(), "Três da mesma classe fecham um combo. Dois que combinam ativam uma conexão.", Vector2(meio, 82.0f), 19,
               1100, 27, kOrdemDoTexto)->SetColor(Color::LightBlue);

    const PainelDosPoderes::Letras letras{mFonte.get(), mFonteDosRotulos.get()};
    std::vector<Painel::Acao> acoes = {Painel::Manche(Painel::Jogador::Um, "escolher", Painel::kCimaEBaixo),
                                       {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"}};
    if (alunos == 1) {
        mPaineis.push_back(std::make_unique<PainelDosPoderes>(*this, letras, 0,
                                                              PainelDosPoderes::Lugar{kMargem, largura - 2.0f * kMargem, false}));
        CriarRodape(*this, mFonte.get(), acoes, kOrdemDoTexto);
        return;
    }
    for (std::size_t quem = 0; quem < alunos; ++quem) {
        const PainelDosPoderes::Lugar lugar{meio * static_cast<float>(quem) + kMargemDaDupla, meio - 2.0f * kMargemDaDupla, true};
        mPaineis.push_back(std::make_unique<PainelDosPoderes>(*this, letras, quem, lugar));
        const Painel::Jogador eu = quem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
        CriarRodapeDoAluno(*this, mFonte.get(), quem,
                           {Painel::Manche(eu, "escolher", Painel::kCimaEBaixo), {eu, Painel::Botao::Dois, "voltar"}}, kOrdemDoTexto);
    }
}

void TelaDosPoderes::OnUpdate(const float deltaTime) {
    for (const auto& painel : mPaineis) painel->Atualizar(deltaTime);
}

void TelaDosPoderes::OnProcessInput(const Uint8* keyState) {
    const auto apertou = [&](const Painel::Botao botao) {
        return Painel::Apertado(keyState, Painel::Jogador::Um, botao) ||
               (mPaineis.size() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, botao));
    };
    // O Botao 3, que abre a tela, tambem a fecha.
    if (mBordaVoltar.Bateu(apertou(Painel::Botao::Dois) || apertou(Painel::Botao::Tres) || keyState[SDL_SCANCODE_ESCAPE])) {
        SonsDeMenu::Mudar(mGame);
        mGame->RequestSceneChange(SceneType::Semestre);
        return;
    }
    for (const auto& painel : mPaineis) painel->ProcessarInput(keyState);
}
