//
// Entre as provas do semestre: o que o aluno leva da que passou.
//

#include "EscolhaDoAprendizado.h"
#include "TextoDeCena.h"

#include <algorithm>
#include <string>

#include "FundoDeCena.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Entrada/Painel.h"
#include "../Curso/MateriasArquivo.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Interface/QuadroDoSemestre.h"

namespace {
    constexpr int kOrdemDoTexto = 110;
    /// Em dupla, o titulo e dos dois; daqui para baixo, cada metade e de um (px).
    constexpr float kTopoDasMetades = 66.0f;
    /// O traco entre as duas metades.
    const SDL_Color kDivisoria{96, 118, 170, 120};
    /// A contagem do gabinete, no canto de cima a direita: o meio dela, a partir do canto (px).
    const Vector2 kRelogioEm(84.0f, 24.0f);
    const Vector3 kCorDoRelogio(0.62f, 0.65f, 0.72f);
    const Vector3 kRelogioAcabando(1.0f, 0.84f, 0.0f);
}

EscolhaDoAprendizado::EscolhaDoAprendizado(Game* game)
    : Scene(game, SceneType::Aprendizado),
      mFonte(std::make_unique<Font>()),
      mFonteDosRotulos(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
    mFonteDosRotulos->Load(Caminhos::Asset(Fontes::kPlacar));
}

std::size_t EscolhaDoAprendizado::Alunos() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    return a ? a->Alunos() : 1;
}

void EscolhaDoAprendizado::Load() {
    CriarFundoDoCorredor(*this);
    CriarTitulo();
    CriarMesas();
    CriarRodape();
    CriarRelogio();
}

void EscolhaDoAprendizado::CriarTitulo() {

    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return;
    const bool emDupla = Alunos() > 1;
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    // De que materia sai o poder do Veterano de cada um: em dupla, um dos dois pode nao ter o que escolher.
    std::vector<std::string> doVeterano;
    std::size_t escolhem = 0;
    for (std::size_t quem = 0; quem < Alunos(); ++quem) {
        doVeterano.push_back(a->EscolhaDoVeterano(quem) ? mGame->DaEscolhaDoSemestre(quem).materia : "");
        if (a->EscolhaPendente(quem)) ++escolhem;
    }
    CriarTexto(*this, mFonte.get(), escolhem > 1 ? "CADA PESSOA ESCOLHE UM APRENDIZADO" : "ESCOLHA UM APRENDIZADO",
               Vector2(meio, emDupla ? 20.0f : 28.0f), 30, 700, 38, kOrdemDoTexto);
    CriarTexto(*this, mFonte.get(), QuadroDoSemestre::DaEscolha(*a, Materias::Carregadas(), doVeterano),
               Vector2(meio, emDupla ? 46.0f : 62.0f), 20, 1100, 28, kOrdemDoTexto)
        ->SetColor(Color::LightBlue);
}

void EscolhaDoAprendizado::CriarMesas() {

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    auto textura = std::make_shared<DrawFolhaComponent::Textura>();
    const MesaDeCartas::Letras letras{mFonte.get(), mFonteDosRotulos.get()};
    const std::size_t alunos = Alunos();
    if (alunos == 1) {
        mMesas.push_back(std::make_unique<MesaDeCartas>(*this, letras, 0,
                                                        MesaDeCartas::Lugar{{0.0f, 0.0f, largura, altura}, false}, textura));
        return;
    }

    const float metade = largura / 2.0f;
    for (std::size_t quem = 0; quem < alunos; ++quem) {
        const SDL_FRect tela{metade * static_cast<float>(quem), kTopoDasMetades, metade, altura - kTopoDasMetades};
        mMesas.push_back(std::make_unique<MesaDeCartas>(*this, letras, quem, MesaDeCartas::Lugar{tela, true}, textura));
    }
    auto divisoria = std::make_unique<Actor>(this);
    divisoria->SetPosition(Vector2(metade, (altura + kTopoDasMetades) / 2.0f));
    divisoria->AddComponent<DrawCaixaComponent>(2, static_cast<int>(altura - kTopoDasMetades) - 24, kDivisoria, kDivisoria, 1,
                                                kOrdemDoTexto);
    AddActor(std::move(divisoria));
}

void EscolhaDoAprendizado::CriarRodape() {

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const float base = static_cast<float>(mGame->GetWindowHeight()) - 24.0f;
    for (const auto& mesa : mMesas) mNaTroca.push_back(mesa->NoBotaoDaTroca());
    if (mMesas.size() == 1) {
        mRodapes.push_back(CriarTexto(*this, mFonte.get(), Rodape(0), Vector2(largura / 2.0f, base), 22, 1100, 30, kOrdemDoTexto));
        return;
    }

    // Embaixo de cada metade, os controles de quem escolhe nela, da cor dele.
    const float metade = largura / 2.0f;
    for (std::size_t quem = 0; quem < mMesas.size(); ++quem) {
        DrawTextComponent* linha = CriarTexto(*this, mFonte.get(), Rodape(quem),
                                              Vector2(metade * (static_cast<float>(quem) + 0.5f), base), 18, 570, 26, kOrdemDoTexto);
        linha->SetColor(CorDoTextoDoAluno(quem));
        // Numa linha so: ela encolhe ate caber, em vez de quebrar.
        linha->SetLarguraDeQuebra(2 * 570);
        mRodapes.push_back(linha);
    }
}

std::string EscolhaDoAprendizado::Rodape(const std::size_t quem) const {
    // Em dupla, so um dos dois pode ter o Veterano: o outro espera, e nao tem o que apertar.
    if (mMesas[quem]->Vazia()) return " ";
    const Painel::Jogador eu = quem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    const std::vector<Painel::Acao> acoes{Painel::Manche(eu, "escolher"),
                                          {eu, Painel::Botao::Um, mNaTroca[quem] ? "trocar a carta" : "aprender"},
                                          {eu, Painel::Botao::Dois, "recusar"}};
    const std::string linha = Painel::Rodape(acoes, mGame->JeitoDoRodape());
    return mMesas.size() == 1 ? linha : "J" + std::to_string(quem + 1) + "   " + linha;
}

void EscolhaDoAprendizado::AtualizarRodapes() {
    for (std::size_t quem = 0; quem < mRodapes.size(); ++quem) {
        if (mMesas[quem]->NoBotaoDaTroca() == mNaTroca[quem]) continue;
        mNaTroca[quem] = mMesas[quem]->NoBotaoDaTroca();
        mRodapes[quem]->SetText(Rodape(quem));
    }
}

void EscolhaDoAprendizado::CriarRelogio() {
    if (!mGame->NoGabinete()) return;
    mRelogioEscrito = QuadroDoSemestre::TempoDaEscolha(mTempo);
    mRelogio = CriarTexto(*this, mFonte.get(), mRelogioEscrito,
                          Vector2(static_cast<float>(mGame->GetWindowWidth()) - kRelogioEm.x, kRelogioEm.y), 22, 150, 30, kOrdemDoTexto);
    mRelogio->SetColor(kCorDoRelogio);
}

void EscolhaDoAprendizado::AtualizarRelogio(const float deltaTime) {
    if (!mRelogio) return;
    mTempo += deltaTime;
    if (QuadroDoSemestre::EscolheSozinha(mGame->NoGabinete(), mTempo)) {
        for (const auto& mesa : mMesas) {
            if (mesa->Escolhendo()) mesa->AcabarOTempo();
        }
    }
    // Com todos servidos, nao ha mais o que contar.
    mRelogio->SetIsVisible(std::any_of(mMesas.begin(), mMesas.end(), [](const auto& mesa) { return mesa->Escolhendo(); }));
    const std::string agora = QuadroDoSemestre::TempoDaEscolha(mTempo);
    if (agora == mRelogioEscrito) return;
    mRelogioEscrito = agora;
    mRelogio->SetText(agora);
    if (QuadroDoSemestre::TempoAcabando(mTempo)) mRelogio->SetColor(kRelogioAcabando);
}

void EscolhaDoAprendizado::OnProcessInput(const Uint8* keyState) {
    if (mSaindo) return;
    for (const auto& mesa : mMesas) mesa->ProcessarInput(keyState);
}

void EscolhaDoAprendizado::OnUpdate(const float deltaTime) {

    if (mSaindo) return;

    // Sem carta nao ha o que escolher: o semestre segue (Game::SeguirNoSemestre pula a escolha).
    if (std::all_of(mMesas.begin(), mMesas.end(), [](const auto& mesa) { return mesa->Vazia(); })) {
        mSaindo = true;
        mGame->SeguirNoSemestre();
        return;
    }

    AtualizarRelogio(deltaTime);
    // Cada um ve quando a carta que o parceiro olha se conecta com as dele.
    if (mMesas.size() == 2) {
        for (std::size_t quem = 0; quem < 2; ++quem) mMesas[quem]->VerOParceiro(mMesas[1 - quem]->NoCursor());
    }
    for (const auto& mesa : mMesas) mesa->Atualizar(deltaTime);
    AtualizarRodapes();
    if (!std::all_of(mMesas.begin(), mMesas.end(), [](const auto& mesa) { return mesa->Terminou(); })) return;

    // O Veterano pode ter mais um poder para escolher: a mesma tela, com as cartas dele.
    mSaindo = true;
    mGame->SeguirNoSemestre();
}
