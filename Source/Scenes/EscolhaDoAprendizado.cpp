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

namespace {
    constexpr int kOrdemDoTexto = 110;
    /// Em dupla, o titulo e dos dois; daqui para baixo, cada metade e de um (px).
    constexpr float kTopoDasMetades = 80.0f;
    /// O traco entre as duas metades.
    const SDL_Color kDivisoria{96, 118, 170, 120};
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
}

void EscolhaDoAprendizado::CriarTitulo() {

    const bool emDupla = Alunos() > 1;
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    CriarTexto(*this, mFonte.get(), emDupla ? "CADA UM ESCOLHE UM APRENDIZADO" : "ESCOLHA UM APRENDIZADO",
               Vector2(meio, emDupla ? 28.0f : 36.0f), 30, 700, 38, kOrdemDoTexto);

    // A materia que acabou de passar: a prova da escolha (Semestre::Andamento::ProvaDaEscolha).
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const Semestre::Prova* prova = a ? a->ProvaDaEscolha() : nullptr;
    const Materias::Materia* m = prova ? Materias::Carregadas().Por(prova->materia) : nullptr;
    std::string subtitulo = emDupla ? "O que cada um leva para as próximas provas?" : "O que você leva para as próximas provas?";
    if (m) {
        const std::string qual = m->nomeCompleto.empty() ? m->nome : m->nome + " (" + m->nomeCompleto + ")";
        subtitulo = emDupla ? "Aprovados em " + qual + ": o que cada um leva para as próximas provas?"
                            : "Aprovado em " + qual + ": o que você leva para as próximas provas?";
    }
    CriarTexto(*this, mFonte.get(), subtitulo, Vector2(meio, emDupla ? 60.0f : 72.0f), 20, 1100, 28, kOrdemDoTexto)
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
    const float base = static_cast<float>(mGame->GetWindowHeight()) - 34.0f;
    for (const auto& mesa : mMesas) mOferecem.push_back(mesa->PodeTrocar());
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
        // Numa linha so: com a troca ela encolhe ate caber, em vez de quebrar.
        linha->SetLarguraDeQuebra(2 * 570);
        mRodapes.push_back(linha);
    }
}

std::string EscolhaDoAprendizado::Rodape(const std::size_t quem) const {
    const Painel::Jogador eu = quem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    std::vector<Painel::Acao> acoes{Painel::Manche(eu, "escolher"), {eu, Painel::Botao::Um, "aprender"}};
    if (mOferecem[quem]) acoes.emplace_back(eu, Painel::Botao::Dois, Semestre::kTrocas == 1 ? "trocar a carta (1 vez)" : "trocar a carta");
    const std::string linha = Painel::Rodape(acoes, mGame->JeitoDoRodape());
    return mMesas.size() == 1 ? linha : "J" + std::to_string(quem + 1) + "   " + linha;
}

void EscolhaDoAprendizado::AtualizarRodapes() {
    for (std::size_t quem = 0; quem < mRodapes.size(); ++quem) {
        if (mMesas[quem]->PodeTrocar() == mOferecem[quem]) continue;
        mOferecem[quem] = mMesas[quem]->PodeTrocar();
        mRodapes[quem]->SetText(Rodape(quem));
    }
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

    for (const auto& mesa : mMesas) mesa->Atualizar(deltaTime);
    AtualizarRodapes();
    if (!std::all_of(mMesas.begin(), mMesas.end(), [](const auto& mesa) { return mesa->Terminou(); })) return;

    mSaindo = true;
    mGame->RequestSceneChange(SceneType::Semestre);
}
