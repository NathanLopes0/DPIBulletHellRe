//
// A escolha livre: antes da prova final do semestre, um aprendizado qualquer.
//

#include "EscolhaLivre.h"

#include <algorithm>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "QuadroGamer.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Curso/MateriasArquivo.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"

namespace {
    constexpr int kOrdemDoTexto = 120;
    /// Da beira da tela, e de um painel ao outro na dupla (px).
    constexpr float kMargem = 40.0f;
    constexpr float kMargemDaDupla = 12.0f;
    constexpr float kTituloEm = 30.0f;
    constexpr float kFraseEm = 64.0f;
    /// O recado de cada um, logo acima do painel dele.
    constexpr float kRecadoEm = 96.0f;
    /// A contagem do gabinete, no canto de cima a direita: o meio dela, a partir do canto (px).
    const Vector2 kRelogioEm(84.0f, 24.0f);
    const Vector3 kCorDoRelogio(0.62f, 0.65f, 0.72f);
    const Vector3 kRelogioAcabando(1.0f, 0.84f, 0.0f);
    const Vector3 kMagenta(1.0f, 0.55f, 0.94f);
    const Vector3 kVermelho(1.0f, 0.45f, 0.42f);
    /// Da escolha do ultimo ate a prova: da para ler o que se leva.
    constexpr float kAteAProva = 1.1f;

    Painel::Jogador Quem(const std::size_t quem) { return quem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um; }
}

EscolhaLivre::EscolhaLivre(Game* game)
    : Scene(game, SceneType::EscolhaLivre),
      mFonte(std::make_unique<Font>()),
      mFonteDosRotulos(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
    mFonteDosRotulos->Load(Caminhos::Asset(Fontes::kPlacar));
}

void EscolhaLivre::Load() {

    CriarFundoDoCorredor(*this);

    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const std::size_t alunos = a ? a->Alunos() : 0;

    mNeon = AddActor(std::make_unique<Actor>(this))->AddComponent<DrawLinhasComponent>(kOrdemDoTexto - 5);
    const std::string titulo = alunos > 1 ? "UM ÚLTIMO APRENDIZADO PARA CADA PESSOA" : "UM ÚLTIMO APRENDIZADO";
    for (const auto& [dx, cor] : {std::pair(-3.0f, QuadroGamer::kSombraVermelha), std::pair(3.0f, QuadroGamer::kSombraCiano)}) {
        CriarTexto(*this, mFonte.get(), titulo, Vector2(meio + dx, kTituloEm), 32, 900, 40, kOrdemDoTexto - 1)->SetColor(cor);
    }
    CriarTexto(*this, mFonte.get(), titulo, Vector2(meio, kTituloEm), 32, 900, 40, kOrdemDoTexto);
    CriarTexto(*this, mFonte.get(), "Qualquer um que ainda falta, de qualquer matéria, para fechar a sua build antes da Prova Gamer.",
               Vector2(meio, kFraseEm), 19, 1000, 27, kOrdemDoTexto)->SetColor(kMagenta);

    for (std::size_t quem = 0; quem < alunos; ++quem) CriarAluno(quem, alunos);
    CriarRelogio();
}

void EscolhaLivre::CriarAluno(const std::size_t quem, const std::size_t alunos) {
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const float metade = largura / 2.0f;
    const bool sozinho = alunos == 1;
    const PainelDosPoderes::Lugar lugar = sozinho ? PainelDosPoderes::Lugar{kMargem, largura - 2.0f * kMargem, false}
                                                  : PainelDosPoderes::Lugar{metade * static_cast<float>(quem) + kMargemDaDupla,
                                                                            metade - 2.0f * kMargemDaDupla, true};
    Aluno aluno;
    aluno.painel = std::make_unique<PainelDosPoderes>(*this, PainelDosPoderes::Letras{mFonte.get(), mFonteDosRotulos.get()}, quem,
                                                      lugar, PainelDosPoderes::Quais::Livres);
    aluno.recado = CriarTexto(*this, mFonte.get(), " ", Vector2(lugar.x + lugar.largura / 2.0f, kRecadoEm), 19,
                              static_cast<int>(lugar.largura), 27, kOrdemDoTexto);
    aluno.recado->SetLarguraDeQuebra(static_cast<unsigned>(lugar.largura) * 3);
    aluno.rodape = sozinho ? CriarRodape(*this, mFonte.get(), {}, kOrdemDoTexto)
                           : CriarRodapeDoAluno(*this, mFonte.get(), quem, {}, kOrdemDoTexto);
    // Quem ja fez a escolha dele, ou ja tem todos, nao tem o que escolher.
    if (!mGame->SemestreEmCurso()->EscolhaPendente(quem) || !aluno.painel->NoCursor()) aluno.estado = Estado::VaiSem;
    mAlunos.push_back(std::move(aluno));
    Escrever(quem);
}

void EscolhaLivre::CriarRelogio() {
    if (!mGame->NoGabinete()) return;
    mRelogioEscrito = QuadroDoSemestre::TempoDaEscolha(mTempo);
    mRelogio = CriarTexto(*this, mFonte.get(), mRelogioEscrito,
                          Vector2(static_cast<float>(mGame->GetWindowWidth()) - kRelogioEm.x, kRelogioEm.y), 22, 150, 30, kOrdemDoTexto);
    mRelogio->SetColor(kCorDoRelogio);
}

void EscolhaLivre::AtualizarRelogio() {
    if (QuadroDoSemestre::EscolheSozinha(mGame->NoGabinete(), mTempo)) {
        for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) {
            if (mAlunos[quem].estado == Estado::Olhando) Mudar(quem, Estado::Escolheu);
        }
    }
    if (!mRelogio) return;
    const std::string agora = QuadroDoSemestre::TempoDaEscolha(mTempo);
    if (agora == mRelogioEscrito) return;
    mRelogioEscrito = agora;
    mRelogio->SetText(agora);
    if (QuadroDoSemestre::TempoAcabando(mTempo)) mRelogio->SetColor(kRelogioAcabando);
}

bool EscolhaLivre::TodosEscolheram() const {
    return std::all_of(mAlunos.begin(), mAlunos.end(), [](const Aluno& a) { return a.estado != Estado::Olhando; });
}

std::string EscolhaLivre::OQueLeva(const std::size_t quem) const {
    const Aluno& aluno = mAlunos[quem];
    const QuadroDosPoderes::Item* item = aluno.painel->NoCursor();
    if (aluno.estado != Estado::Escolheu || !item) return "Sem mais nenhum.";
    const QuadroDosPoderes::Detalhe d =
        QuadroDosPoderes::DetalharLivre(*mGame->SemestreEmCurso(), quem, *item, Materias::Carregadas(), true);
    return "Você leva " + item->nome + "." + (d.notas.empty() ? "" : " " + d.notas.front());
}

void EscolhaLivre::Escrever(const std::size_t quem) {
    Aluno& aluno = mAlunos[quem];
    const Painel::Jogador eu = Quem(quem);
    const bool emDupla = mAlunos.size() > 1;
    std::string recado = " ";
    Vector3 cor = Color::Gold;
    std::vector<Painel::Acao> acoes;
    if (aluno.estado == Estado::Olhando) {
        if (aluno.indoSem > 0.0f) {
            recado = "Aperte o " + Painel::NoTexto(eu, Painel::Botao::Tres, mGame->JeitoDosBotoes(eu)) + " de novo para ir sem mais nenhum.";
            cor = kVermelho;
        }
        acoes = {Painel::Manche(eu, "escolher"), {eu, Painel::Botao::Um, "levar este"}, {eu, Painel::Botao::Dois, "voltar"},
                 {eu, Painel::Botao::Tres, "não levar nenhum"}};
    } else {
        recado = OQueLeva(quem);
        if (emDupla && !TodosEscolheram()) {
            recado += " Falta " + QuadroDoSemestre::NomeDoAluno(1 - quem) + ".";
            if (mGame->SemestreEmCurso()->EscolhaPendente(quem)) acoes = {{eu, Painel::Botao::Dois, "mudar de ideia"}};
        }
    }
    aluno.recado->SetText(recado);
    aluno.recado->SetColor(cor);
    aluno.rodape->SetAcoes(acoes);
}

void EscolhaLivre::Mudar(const std::size_t quem, const Estado estado) {
    mAlunos[quem].estado = estado;
    mAlunos[quem].indoSem = 0.0f;
    for (std::size_t k = 0; k < mAlunos.size(); ++k) Escrever(k);
    if (estado == Estado::Escolheu) {
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    } else {
        SonsDeMenu::Confirmar(mGame);
    }
    if (TodosEscolheram()) mSaindo.Comecar([this] { IrParaAProva(); }, kAteAProva);
}

void EscolhaLivre::IrParaAProva() {
    for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) {
        const QuadroDosPoderes::Item* item = mAlunos[quem].painel->NoCursor();
        // A lista inteira estava na mesa, e nao tres cartas: ela nao conta como oferecida.
        if (mAlunos[quem].estado == Estado::Escolheu && item) mGame->AprenderNoSemestre(item->id, {}, quem);
        else mGame->RecusarNoSemestre({}, quem);
    }
    mGame->IrParaAProvaDoSemestre();
}

void EscolhaLivre::LerAluno(const std::size_t quem, const Uint8* keyState, const bool enter, const bool esc) {
    Aluno& aluno = mAlunos[quem];
    const Painel::Jogador eu = Quem(quem);
    const bool um = aluno.um.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Um) || enter);
    const bool dois = aluno.dois.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Dois) || esc);
    const bool tres = aluno.tres.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Tres));
    if (mSaindo.Andando()) {
        if (um) mSaindo.Pular();
        return;
    }
    if (aluno.estado != Estado::Olhando) {
        if (dois && mGame->SemestreEmCurso()->EscolhaPendente(quem)) Mudar(quem, Estado::Olhando);
        return;
    }
    if (dois) {
        // Nada foi para o caderno ainda: a escolha espera quem joga voltar.
        SonsDeMenu::Mudar(mGame);
        mGame->RequestSceneChange(SceneType::Semestre);
        return;
    }
    if (um) {
        Mudar(quem, Estado::Escolheu);
        return;
    }
    if (tres) {
        if (aluno.indoSem > 0.0f) {
            Mudar(quem, Estado::VaiSem);
            return;
        }
        aluno.indoSem = kJanelaDeIrSem;
        SonsDeMenu::Mudar(mGame);
        Escrever(quem);
    }
    aluno.painel->ProcessarInput(keyState);
}

void EscolhaLivre::OnProcessInput(const Uint8* keyState) {
    const bool enter = keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool esc = keyState[SDL_SCANCODE_ESCAPE] != 0;
    // O Enter e o Esc sao de quem joga sozinho, ou do J1.
    for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) LerAluno(quem, keyState, quem == 0 && enter, quem == 0 && esc);
}

void EscolhaLivre::OnUpdate(const float deltaTime) {
    mTempo += deltaTime;
    mNeon->Limpar();
    const float largura = static_cast<float>(mGame->GetWindowWidth());
    QuadroGamer::Fatias(*mNeon, Vector2(largura * 0.2f, 8.0f), Vector2(largura * 0.8f, 78.0f), mTempo);

    for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) {
        Aluno& aluno = mAlunos[quem];
        aluno.painel->Atualizar(deltaTime);
        aluno.painel->PiscarNoCursor(mSaindo.Clarao() && aluno.estado == Estado::Escolheu);
        if (aluno.indoSem <= 0.0f) continue;
        aluno.indoSem = std::max(0.0f, aluno.indoSem - deltaTime);
        if (aluno.indoSem <= 0.0f) Escrever(quem);
    }
    if (mSaindo.Andando()) {
        mSaindo.Atualizar(deltaTime);
        return;
    }
    // Ninguem tem o que escolher: direto para a prova.
    if (TodosEscolheram()) {
        mSaindo.Comecar([this] { IrParaAProva(); }, 0.0f);
        return;
    }
    AtualizarRelogio();
    if (mGame->ConfiguracaoDaSimulacao().piloto != Simulacao::Piloto::Nenhum && mTempo >= kEsperaNaSimulacao) {
        for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) {
            if (mAlunos[quem].estado == Estado::Olhando) Mudar(quem, Estado::Escolheu);
        }
    }
}
