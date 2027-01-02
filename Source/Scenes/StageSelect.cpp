//
// Created by nslop on 21/08/2024.
//

#include "StageSelect.h"
#include "FileiraDeBroches.h"

#include <algorithm>

#include <SDL_log.h>

#include "TextoDeCena.h"
#include "../Entrada/Painel.h"
#include "FundoDeCena.h"
#include "Festas/FestasNaCena.h"

#include "../Aluno/Matricula.h"
#include "../Curso/MapaDaGrade.h"
#include "../Curso/MateriasArquivo.h"
#include "../Entrada/Navegacao.h"
#include "../Motor/Math.h"
#include "../Actors/Buttons/StageSelectButton.h"
#include "../Motor/Font.h"
#include "../Motor/Game.h"
#include "../Components/DrawComponents/DrawTextComponent.h"

#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "SonsDeMenu.h"
#include "../Interface/Carimbo.h"
#include "Selecao/CameraDaGrade.h"
#include "Selecao/CarimboDaMatricula.h"
#include "Selecao/CartaoDaMateria.h"
#include "Selecao/CartaoDaProvaDaSemana.h"
#include "Selecao/CursorDaGrade.h"
#include "Selecao/LigacoesDaGrade.h"
#include "Selecao/LugarDaSecreta.h"
#include "Selecao/MateriaAberta.h"
#include "Selecao/PainelDaOptativa.h"
#include "Selecao/PerguntaDeSaida.h"
#include "Selecao/RevelacaoDaSecreta.h"
#include "Selecao/RotulosDaGrade.h"

StageSelect::StageSelect(Game *game) : Scene(game, SceneType::StageSelect)
                                       , mStageSelectFont(std::make_unique<Font>())
                                       , mInputTimer(INPUT_DELAY)
{

    mStageSelectFont->Load(Caminhos::Asset(Fontes::kJogo));
    mButtonObservers.reserve(RESERVA_DE_BOTOES);

}

StageSelect::~StageSelect() = default;

void StageSelect::Load() {

    CriarFundoDoCorredor(*this);
    mFestas = std::make_unique<FestasNaCena>(*this, mStageSelectFont.get(), Palco::Tela::Selecao);
    mCamera = std::make_unique<CameraDaGrade>(*this, mStageSelectFont.get());
    CreateStageButtons();
    // Depois dos botoes: as linhas e os rotulos saem das posicoes deles.
    mLigacoes = std::make_unique<LigacoesDaGrade>(*this, *mCamera, mGrade, mButtonObservers);
    LugarDaSecreta::Criar(*this, mStageSelectFont.get(), *mCamera);
    mRotulos = std::make_unique<RotulosDaGrade>(*this, mStageSelectFont.get(), *mCamera, mButtonObservers);
    mCursor = std::make_unique<CursorDaGrade>(*this);
    CreateStaticUI();
    mCartao = std::make_unique<CartaoDaMateria>(*this, mStageSelectFont.get());
    mProvaDaSemana = std::make_unique<CartaoDaProvaDaSemana>(*this, mStageSelectFont.get(), *mCamera, mButtonObservers);
    CriarIdentificacaoNaTela();
    mPainelDaOptativa = std::make_unique<PainelDaOptativa>(*this, mStageSelectFont.get());
    mMateriaAberta = std::make_unique<MateriaAberta>(*this, mStageSelectFont.get(), *mCamera);
    mCarimbo = std::make_unique<CarimboDaMatricula>(*this);
    mPerguntaDeSaida = std::make_unique<PerguntaDeSaida>(*this, mStageSelectFont.get());
    MostrarAMateria(-1);
    mProvaDaSemana->Mostrar(mSelectedSubject);
    SeguirOFoco(true);

    // A materia secreta que acabou de aparecer: a revelacao, uma vez so (Curso/Revelacao.h). Senao, a
    // optativa que acabou de abrir: o cursor vai ate ela, com a festa e a faixa.
    if (const int secreta = mGame->SecretaParaRevelar(); secreta >= 0) {
        // O cursor vai para ela: a camera desliza ate a ala das optativas enquanto a tela escurece.
        if (StageSelectButton* botao = LevarOCursorPara(secreta)) {
            mRevelacao = std::make_unique<RevelacaoDaSecreta>(*this, mStageSelectFont.get(), secreta, *botao);
        }
    } else if (const int optativa = mGame->OptativaParaFestejar(); optativa >= 0) {
        mMateriaAberta->Comemorar(optativa, LevarOCursorPara(optativa), "OPTATIVA ABERTA: ", "!");
        mGame->MarcarFestejada(optativa);
    }

}

void StageSelect::MostrarAMateria(const int anterior) {
    mLigacoes->Focar(anterior, static_cast<int>(mSelectedIndex));
    mRotulos->Focar(mSelectedSubject);
    mCartao->Mostrar(mSelectedSubject);
    mPainelDaOptativa->Mostrar(mSelectedSubject);
}

void StageSelect::CriarIdentificacaoNaTela() {

    const auto largura = static_cast<float>(mGame->GetWindowWidth());

    // Quem esta jogando, no canto de cima.
    const size_t quantos = mGame->QuantosJogadores();

    for (size_t quem = 0; quem < quantos; ++quem) {

        auto aluno = std::make_unique<Actor>(this);
        aluno->SetPosition(Vector2(230.f, 52.f + static_cast<float>(quem) * kEntreOsAlunos));

        const std::string quemE = quantos > 1 ? ("J" + std::to_string(quem + 1) + "  ") : "";
        const std::string rotulo = mGame->ProgressoEGravado(quem)
            ? (quemE + "Matrícula: " + Matricula::ParaExibir(mGame->MatriculaDe(quem)))
            : (quemE + "Visitante - não salva");
        // Ajustado ao texto, como o titulo e a maior nota.
        const auto rotuloDc = aluno->AddComponent<DrawTextComponent>(
            rotulo, mStageSelectFont.get(), 400, 44, 30, 255);
        rotuloDc->SetLarguraDeQuebra(400);
        rotuloDc->SetAjustarAoTexto(true);

        AddActor(std::move(aluno));

        // O broche do semestre que ele escolheu, a esquerda do nome.
        const float larguraDoNome = std::min(400.f, static_cast<float>(mStageSelectFont->LarguraDe(rotulo, 30)));
        const Vector2 nome(230.f, 52.f + static_cast<float>(quem) * kEntreOsAlunos);
        FileiraDeBroches::MostrarODoNome(
            FileiraDeBroches::CriarODoNome(*this, FileiraDeBroches::AoLadoDe(nome, larguraDoNome), 255),
            mGame->Sessoes()[quem].progresso);
    }

    // O rodape sai dos botoes que a cena escuta, e nao de texto solto: ver Painel.h.
    CriarRodape(*this, mStageSelectFont.get(),
                {{Painel::Jogador::Um, Painel::Botao::Um,   "jogar"},
                 {Painel::Jogador::Um, Painel::Botao::Dois, "dificuldade"},
                 {Painel::Jogador::Um, Painel::Botao::Tres, "boletim"},
                 Painel::BotaoQuatro(Painel::Jogador::Um, "trocar quem joga"),
                 Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Start, "menu")});
}

void StageSelect::CreateStageButtons() {
    const Materias::Lista& materias = Materias::Carregadas();
    const int quantasColunas = materias.QuantasColunas();

    // As materias que aparecem, por coluna: a secreta ainda fechada nao tem nem losango, nem nome.
    std::vector<std::vector<int>> porColuna;
    std::vector<MapaDaGrade::Pedido> pedidos;
    for (int coluna = 0; coluna < quantasColunas; ++coluna) {
        std::vector<int> visiveis = materias.DaColuna(coluna);
        visiveis.erase(std::remove_if(visiveis.begin(), visiveis.end(),
                                      [this](const int m) { return mGame->MateriaEscondida(m); }),
                       visiveis.end());
        const bool secreta = std::any_of(visiveis.begin(), visiveis.end(), [&](const int m) { return materias.Por(m)->secreta; });
        pedidos.push_back({static_cast<int>(visiveis.size()), coluna >= materias.QuantasColunasObrigatorias(), secreta});
        porColuna.push_back(std::move(visiveis));
    }

    const MapaDaGrade::Tela tela{static_cast<float>(mGame->GetWindowWidth()),
                                 static_cast<float>(mGame->GetWindowHeight()),
                                 {CartaoDaMateria::Canto(), CartaoDaProvaDaSemana::Canto()}};
    mCamera->DefinirColunas(MapaDaGrade::Montar(pedidos, tela));

    mGrade.assign(porColuna.size(), {});
    for (size_t c = 0; c < porColuna.size(); ++c) {
        const MapaDaGrade::Coluna& coluna = mCamera->Colunas()[c];
        if (coluna.apertada) SDL_Log("SELECAO: a coluna %d tem materias demais (%d) e os losangos se encostam", static_cast<int>(c), pedidos[c].materias);
        for (size_t i = 0; i < porColuna[c].size(); ++i) {
            const MapaDaGrade::Ponto& lugar = coluna.lugares[i];
            mGrade[c].push_back(mButtonObservers.size());
            mAlturas.push_back(lugar.y);
            mLados.push_back(lugar.x);
            if (coluna.secreta) mSeparados.botoes.push_back(mGrade[c].back());
            CreateButton(materias.Por(porColuna[c][i])->nome, porColuna[c][i], Vector2(lugar.x, lugar.y));
        }
    }

    for (const MapaDaGrade::Coluna& secreta : mCamera->Colunas()) {
        if (!secreta.secreta || secreta.lugares.empty()) continue;
        for (size_t c = 0; c < mGrade.size(); ++c) {
            const MapaDaGrade::Coluna& coluna = mCamera->Colunas()[c];
            if (coluna.optativa && !coluna.secreta && coluna.pagina == secreta.pagina) mSeparados.acima.push_back(c);
        }
        break;
    }

    // O foco: a materia em que o aluno estava, ou a primeira.
    if (!mButtonObservers.empty()) {
        mSelectedIndex = 0;
        for (size_t i = 0; i < mButtonObservers.size(); ++i) {
            if (mButtonObservers[i] && mButtonObservers[i]->GetSubject() == mGame->MateriaEmFoco()) {
                mSelectedIndex = i;
                break;
            }
        }
        // Validação de segurança: sempre cheque ponteiros brutos em vetores.
        if (mButtonObservers[mSelectedIndex]) {
            mButtonObservers[mSelectedIndex]->ChangeSelected();
            mSelectedSubject = mButtonObservers[mSelectedIndex]->GetSubject();
            mGame->FocarMateria(mSelectedSubject);
        }
    }
}

void StageSelect::CreateButton(const std::string& text, int subject, const Vector2& position) {

    bool unlocked = mGame->IsStageUnlocked(subject);
    auto button = std::make_unique<StageSelectButton>(this, text, subject, Caminhos::Asset(Fontes::kJogo), !unlocked);
    button->SetPosition(position);
    button->SetAprovado(mGame->Aprovado(subject));

    mButtonObservers.push_back(button.get());
    mCamera->Levar(this->AddActor(std::move(button)));
}

void StageSelect::CreateStaticUI() {

    const auto w = static_cast<float>(mGame->GetWindowWidth());

    // O titulo no meio, e o avanco no curso na direita.
    auto tituloAtor = std::make_unique<Actor>(this);
    tituloAtor->SetPosition(Vector2(w / 2.0f, 52.f));
    const auto titulo = tituloAtor->AddComponent<DrawTextComponent>(
        "ESCOLHA A MATÉRIA", mStageSelectFont.get(), 360, 44, 30, 255);
    titulo->SetLarguraDeQuebra(360);
    titulo->SetAjustarAoTexto(true);
    mTituloAtor = AddActor(std::move(tituloAtor));

    const Materias::Lista& materias = Materias::Carregadas();
    int aprovadas = 0;
    for (int i = 0; i < materias.Quantas(); ++i) {
        const Materias::Materia* m = materias.Por(i);
        if (m && mGame->Aprovado(i)) ++aprovadas;
    }
    // O curso inteiro, a secreta inclusive: quem conta os losangos acha um a menos.
    const int doCurso = materias.QuantasDoCurso();

    auto avanco = std::make_unique<Actor>(this);
    avanco->SetPosition(Vector2(w - 190.f, 52.f));
    const auto avancoDc = avanco->AddComponent<DrawTextComponent>(
        "Aprovadas: " + std::to_string(aprovadas) + " de " + std::to_string(doCurso),
        mStageSelectFont.get(), 320, 38, 26, 255);
    avancoDc->SetLarguraDeQuebra(320);
    avancoDc->SetAjustarAoTexto(true);
    avancoDc->SetColor(Color::LightBlue);
    AddActor(std::move(avanco));

    // E as mencoes do curso, embaixo: passar abre a materia seguinte, e elas sao o que sobra em cada uma.
    const Mencoes::Total mencoes = Mencoes::DoCurso(mGame->Sessoes().front().progresso, materias);
    auto* mencoesDc = CriarTexto(*this, mStageSelectFont.get(),
                                 "Menções: " + std::to_string(mencoes.ganhas) + " de " +
                                     std::to_string(mencoes.possiveis),
                                 Vector2(w - 190.f, 86.f), 20, 320, 28);
    mencoesDc->SetColor(Color::LightYellow);
}

void StageSelect::SeguirOFoco(const bool deUmaVez) {
    if (mButtonObservers.empty()) return;
    const std::vector<MapaDaGrade::Coluna>& colunas = mCamera->Colunas();
    int pagina = mCamera->Pagina();
    size_t coluna = 0, linha = 0;
    if (Navegacao::Onde(mGrade, mSelectedIndex, coluna, linha) && coluna < colunas.size()) {
        pagina = colunas[coluna].pagina;
    }
    mCamera->IrPara(pagina, deUmaVez);
    if (auto* t = mTituloAtor->GetComponent<DrawTextComponent>()) t->SetText(mCamera->NasOptativas() ? "OPTATIVAS" : "ESCOLHA A MATÉRIA");
}

void StageSelect::OnProcessInput(const Uint8 *keyState) {

    // A materia escolhida pisca, e o carimbo bate: so o botao de entrar ainda faz algo, que e pular os dois.
    if (mConfirmacao.Andando()) {
        if (mBordaEntrar.Bateu(EntrarApertado(keyState))) mConfirmacao.Pular();
        return;
    }

    // Na revelacao, a tela inteira espera o botao.
    if (mRevelacao) {
        mRevelacao->Ler(keyState);
        return;
    }

    // O START (no computador, tambem o ESC): "voltar ao menu principal?".
    const bool start = Painel::AlgumApertado(keyState, Painel::Sistema::Start) || keyState[SDL_SCANCODE_ESCAPE];
    const bool startNovo = mBordaDoStart.Bateu(start);
    if (mPerguntaDeSaida->Aberta()) {
        switch (mPerguntaDeSaida->Ler(keyState, startNovo)) {
            case PerguntaDeSaida::Resposta::Ficar:
                SegurarOsBotoes();
                break;
            case PerguntaDeSaida::Resposta::Sair:
                mGame->RequestSceneChange(SceneType::MainMenu);
                break;
            case PerguntaDeSaida::Resposta::Nenhuma:
                break;
        }
        return;
    }
    if (startNovo) {
        mPerguntaDeSaida->Abrir();
        return;
    }

    // Voltar e voltar um passo: a escolha da dificuldade, e de la a troca de aluno (a identificacao).
    const bool trocar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois);
    if (mBordaTrocar.Bateu(trocar)) {
        mGame->RequestSceneChange(SceneType::EscolhaDaDificuldade);
        return;
    }

    // O Botao 4 passa a vez: outro aluno (ou outra dupla) entra sem voltar ao menu principal.
    if (mBordaTrocarAlunos.Bateu(Painel::FocoApertado(keyState, Painel::Jogador::Um))) {
        mGame->RequestSceneChange(SceneType::TrocaDeAlunos);
        return;
    }

    HandleSelectionInput(keyState);
}

void StageSelect::HandleSelectionInput(const Uint8 *keyState) {

    size_t currSelected = mSelectedIndex;
    if (mInputTimer >= INPUT_DELAY) {
        currSelected = HandleSelectedChange(keyState, currSelected);
    }

    if (currSelected != mSelectedIndex) {
        // Se houve mudança, atualiza a UI e o estado.
        const auto anterior = static_cast<int>(mSelectedIndex);
        mButtonObservers[mSelectedIndex]->ChangeSelected();
        mButtonObservers[currSelected]->ChangeSelected(); // Seleciona o novo

        mSelectedIndex = currSelected; // Atualiza o estado real.
        mSelectedSubject = mButtonObservers[mSelectedIndex]->GetSubject();
        mGame->FocarMateria(mSelectedSubject);
        mInputTimer = 0.0f;
        mCursor->Chegar();
        SonsDeMenu::Mudar(mGame);
        MostrarAMateria(anterior);
        SeguirOFoco(false);
        mProvaDaSemana->Mostrar(mSelectedSubject);
    }

    // O boletim; dele, o Botao 3 de novo leva ao ranking da materia em foco.
#ifndef DPI_GABINETE
    // F9 (desenvolvimento): as festas das optativas e as revelacoes acontecem de novo. O executavel do
    // gabinete nao tem as tres teclas.
    if (mBordaRefazer.Bateu(keyState[SDL_SCANCODE_F9] != 0)) {
        if (mGame->RefazerAsFestas() > 0) mGame->RequestSceneChange(SceneType::StageSelect);
        return;
    }
    // F10 (desenvolvimento): as materias secretas abrem sem a regra; o F9 as fecha de novo.
    if (mBordaLiberar.Bateu(keyState[SDL_SCANCODE_F10] != 0)) {
        if (mGame->LiberarSecretas() > 0) mGame->RequestSceneChange(SceneType::StageSelect);
        return;
    }
    // F8 (desenvolvimento): as horas e as melhorias do Modo Semestre voltam ao zero.
    if (mBordaDesfazer.Bateu(keyState[SDL_SCANCODE_F8] != 0)) {
        if (mGame->DesfazerAsMelhorias()) mGame->RequestSceneChange(SceneType::StageSelect);
        return;
    }
#endif

    const bool verBoletim = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres);
    if (mBordaRanking.Bateu(verBoletim)) {
        mGame->RequestSceneChange(SceneType::Boletim);
        return;
    }

    // Precisa ser uma batida nova, e nao o estado.
    const bool apertouEntrar = mBordaEntrar.Bateu(EntrarApertado(keyState));
    if (apertouEntrar && mGame->IsStageUnlocked(mSelectedSubject)) {
        SonsDeMenu::Confirmar(mGame);
        mConfirmacao.Comecar([this] { EntrarNaMateria(); }, Carimbo::kDuracao);
    }
}

void StageSelect::SegurarOsBotoes() {
    for (Borda* b : {&mBordaEntrar, &mBordaTrocar, &mBordaTrocarAlunos, &mBordaRanking, &mBordaDoStart}) b->Segurar();
    mInputTimer = 0.0f;
}

bool StageSelect::EntrarApertado(const Uint8* keyState) {
    return Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um) || keyState[SDL_SCANCODE_RETURN] != 0 ||
           keyState[SDL_SCANCODE_KP_ENTER] != 0;
}

void StageSelect::EntrarNaMateria() {
    mMatriculado = true;
    mGame->SetSelectedStage(mSelectedSubject);

    // A materia que pede orientacao passa pela escolha antes da batalha.
    mGame->DefinirOrientador(-1);
    const Materias::Materia* m = Materias::Carregadas().Por(mSelectedSubject);
    mGame->RequestSceneChange((m && m->orientacao) ? SceneType::EscolhaDoOrientador : SceneType::Battle);
}

// Navegacao. A regra mora em Navegacao, E a forma da grade vem de quem desenhou os botoes.

size_t StageSelect::HandleSelectedChange(const Uint8 *keyState, const size_t currSelected) const {

    // A selecao e sempre do jogador 1, tambem no co-op: a materia que ele abriu e a que a dupla joga.
    constexpr Painel::Jogador kQuem = Painel::Jogador::Um;

    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Cima))     return Navegacao::SubirComSeparados(mGrade, currSelected, mSeparados, mLados);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Baixo))    return Navegacao::DescerComSeparados(mGrade, currSelected, mSeparados, mLados);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Esquerda)) return Navegacao::Esquerda(mGrade, currSelected, mAlturas);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Direita))  return Navegacao::Direita(mGrade, currSelected, mAlturas);

    return currSelected;
}

void StageSelect::OnUpdate(float deltaTime) {

    if(mInputTimer < INPUT_DELAY) mInputTimer += deltaTime;
    mFestas->Atualizar(deltaTime);
    mCamera->Atualizar(deltaTime);
    mLigacoes->Atualizar(deltaTime);
    mMateriaAberta->Atualizar(deltaTime);
    if (mRevelacao) {
        mRevelacao->Atualizar(deltaTime);
        if (mRevelacao->Acabou()) TerminarARevelacao();
    }
    mCartao->Atualizar(deltaTime, mRevelacao != nullptr);
    mConfirmacao.Atualizar(deltaTime);
    mCarimbo->Atualizar(mMatriculado ? Carimbo::kDuracao : mConfirmacao.Tempo());
    if (mRevelacao) mCursor->Esconder();
    else if (!mButtonObservers.empty()) {
        mCursor->Atualizar(deltaTime, *mButtonObservers[mSelectedIndex], !mGame->IsStageUnlocked(mSelectedSubject),
                           mConfirmacao.Tempo());
    }

}

void StageSelect::TerminarARevelacao() {
    const int materia = mRevelacao->Materia();
    mRevelacao.reset();
    SegurarOsBotoes();
    // O carimbo da festa, e a faixa diz que ela esta aberta.
    mMateriaAberta->Comemorar(materia, mButtonObservers[mSelectedIndex], "", " ESTÁ ABERTA!  Boa sorte.");
    // Gravada: nao se repete.
    mGame->MarcarRevelada(materia);
}

StageSelectButton* StageSelect::LevarOCursorPara(const int materia) {
    for (size_t i = 0; i < mButtonObservers.size(); ++i) {
        if (!mButtonObservers[i] || mButtonObservers[i]->GetSubject() != materia) continue;
        if (i != mSelectedIndex) {
            mButtonObservers[mSelectedIndex]->ChangeSelected();
            mButtonObservers[i]->ChangeSelected();
            mSelectedIndex = i;
        }
        mSelectedSubject = materia;
        mGame->FocarMateria(materia);
        MostrarAMateria(-1);
        SeguirOFoco(false);
        mProvaDaSemana->Esconder();
        return mButtonObservers[i];
    }
    return nullptr;
}
