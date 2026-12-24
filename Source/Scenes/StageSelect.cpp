//
// Created by nslop on 21/08/2024.
//

#include "StageSelect.h"

#include <algorithm>

#include "TextoDeCena.h"
#include "../Entrada/Painel.h"
#include "FundoDeCena.h"
#include "NeveDeCena.h"

#include "../Aluno/Matricula.h"
#include "../Curso/MapaDaGrade.h"
#include "../Curso/MateriasArquivo.h"
#include "../Entrada/Navegacao.h"
#include "../Motor/Math.h"
#include "../Actors/Buttons/StageSelectButton.h"
#include "../Motor/Font.h"
#include "../Motor/Game.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawCursorDeMenuComponent.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"

#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "SonsDeMenu.h"
#include "Selecao/CameraDaGrade.h"
#include "Selecao/CartaoDaMateria.h"
#include "Selecao/CartaoDaProvaDaSemana.h"
#include "Selecao/LigacoesDaGrade.h"
#include "Selecao/MateriaAberta.h"
#include "Selecao/PainelDaOptativa.h"
#include "Selecao/PerguntaDeSaida.h"
#include "Selecao/RevelacaoDaSecreta.h"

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
    if (mGame->EmNatal()) mNeve = std::make_unique<NeveDeCena>(*this);
    mCamera = std::make_unique<CameraDaGrade>(*this, mStageSelectFont.get());
    CreateStageButtons();
    // Depois dos botoes: as linhas saem das posicoes deles.
    mLigacoes = std::make_unique<LigacoesDaGrade>(*this, *mCamera, mGrade, mButtonObservers);
    CreateStaticUI();
    mCartao = std::make_unique<CartaoDaMateria>(*this, mStageSelectFont.get());
    mProvaDaSemana = std::make_unique<CartaoDaProvaDaSemana>(*this, mStageSelectFont.get(), *mCamera, mButtonObservers);
    CriarIdentificacaoNaTela();
    mPainelDaOptativa = std::make_unique<PainelDaOptativa>(*this, mStageSelectFont.get());
    mMateriaAberta = std::make_unique<MateriaAberta>(*this, mStageSelectFont.get(), *mCamera);
    mPerguntaDeSaida = std::make_unique<PerguntaDeSaida>(*this, mStageSelectFont.get());
    MostrarAMateria();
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

void StageSelect::MostrarAMateria() {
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
            ? (quemE + "Matricula: " + Matricula::ParaExibir(mGame->MatriculaDe(quem)))
            : (quemE + "Visitante - nao salva");
        // Ajustado ao texto, como o titulo e a maior nota.
        const auto rotuloDc = aluno->AddComponent<DrawTextComponent>(
            rotulo, mStageSelectFont.get(), 400, 44, 30, 255);
        rotuloDc->SetLarguraDeQuebra(400);
        rotuloDc->SetAjustarAoTexto(true);

        AddActor(std::move(aluno));
    }

    auto trocar = std::make_unique<Actor>(this);
    trocar->SetPosition(Vector2(largura / 2.0f, static_cast<float>(mGame->GetWindowHeight()) - 40.f));
    // O rodape sai dos botoes, e nao de texto solto: ver Painel.h.
    const auto rodape = trocar->AddComponent<DrawTextComponent>(
        Painel::Rodape({{Painel::Jogador::Um, Painel::Botao::Um,   "jogar"},
                        {Painel::Jogador::Um, Painel::Botao::Dois, "dificuldade"},
                        {Painel::Jogador::Um, Painel::Botao::Tres, "boletim"},
                        Painel::BotaoQuatro(Painel::Jogador::Um, "trocar aluno(s)"),
                        Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Start, "menu")},
                       mGame->JeitoDoRodape()),
        mStageSelectFont.get(), 1100, 34, 22, 255);
    rodape->SetLarguraDeQuebra(1100);
    rodape->SetAjustarAoTexto(true);
    AddActor(std::move(trocar));
}

void StageSelect::CreateStageButtons() {
    const auto screenW = static_cast<float>(mGame->GetWindowWidth());
    const auto screenH = static_cast<float>(mGame->GetWindowHeight());
    const float startY = screenH * kTopoDaGrade;
    const float endY = screenH * kFundoDaGrade;

    // A grade vem de materias.json, e nao de listas escritas aqui; o x de cada coluna, e a pagina dela,
    // do mapa: as obrigatorias na primeira pagina, as optativas nas seguintes.
    const Materias::Lista& materias = Materias::Carregadas();
    const int quantasColunas = materias.QuantasColunas();
    mCamera->DefinirColunas(MapaDaGrade::Colunas(materias.QuantasColunasObrigatorias(), quantasColunas, screenW));
    const std::vector<MapaDaGrade::Coluna>& colunas = mCamera->Colunas();

    // O passo vertical de cada pagina: a coluna mais cheia dela divide a altura.
    std::vector<size_t> maxRows(static_cast<size_t>(mCamera->Paginas()), 0);
    for (int c = 0; c < quantasColunas; ++c) {
        size_t& m = maxRows[static_cast<size_t>(colunas[static_cast<size_t>(c)].pagina)];
        m = std::max(m, materias.DaColuna(c).size());
    }

    // Criação dos botões.

    mGrade.assign(static_cast<size_t>(quantasColunas), {});

    for (int coluna = 0; coluna < quantasColunas; ++coluna) {

        const std::vector<int> daColuna = materias.DaColuna(coluna);
        if (daColuna.empty()) continue;

        const MapaDaGrade::Coluna& lugar = colunas[static_cast<size_t>(coluna)];
        const float xPos = lugar.x;
        const size_t linhasDaPagina = maxRows[static_cast<size_t>(lugar.pagina)];
        // Nas paginas das optativas a grade fica acima dos cartoes, que ocupam os dois cantos de baixo.
        const float fundo = lugar.pagina == 0 ? endY : screenH * kFundoDasOptativas;
        const float stepY = linhasDaPagina > 1 ? (fundo - startY) / static_cast<float>(linhasDaPagina - 1) : 0.0f;

        for (size_t i = 0; i < daColuna.size(); ++i) {

            // Coluna de uma materia so fica centrada na vertical.
            const float yPos = (daColuna.size() == 1)
                                   ? (startY + fundo) / 2.0f
                                   : startY + stepY * static_cast<float>(i);

            const Materias::Materia* m = materias.Por(daColuna[i]);
            if (m == nullptr) continue;
            // A materia secreta ainda fechada nao aparece: nem o losango, nem o nome.
            if (mGame->MateriaEscondida(daColuna[i])) continue;

            mGrade[static_cast<size_t>(coluna)].push_back(mButtonObservers.size());

            CreateButton(m->nome, (daColuna[i]),
                         Vector2(xPos, yPos));
        }
    }

    // 5.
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

    if (!unlocked) {
        // O nome da materia fechada, embaixo do losango.
        auto rotulo = std::make_unique<Actor>(this);
        rotulo->SetPosition(position + Vector2(0.0f, kNomeAbaixoDoCadeado));
        const auto dc = rotulo->AddComponent<DrawTextComponent>(
            text, mStageSelectFont.get(), 150, 26, 18, 255);
        dc->SetLarguraDeQuebra(150);
        dc->SetAjustarAoTexto(true);

        // Quem acende o rotulo ao ganhar o foco e o proprio botao, que e quem sabe da selecao.
        button->SetRotuloFechado(rotulo.get());
        mCamera->Levar(AddActor(std::move(rotulo)));
    }

    mButtonObservers.push_back(button.get());
    mCamera->Levar(this->AddActor(std::move(button)));
}

void StageSelect::CreateStaticUI() {

    const auto w = static_cast<float>(mGame->GetWindowWidth());

    // O titulo no meio, e o avanco no curso na direita.
    auto tituloAtor = std::make_unique<Actor>(this);
    tituloAtor->SetPosition(Vector2(w / 2.0f, 52.f));
    const auto titulo = tituloAtor->AddComponent<DrawTextComponent>(
        "ESCOLHA A MATERIA", mStageSelectFont.get(), 360, 44, 30, 255);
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
    if (auto* t = mTituloAtor->GetComponent<DrawTextComponent>()) t->SetText(pagina == 0 ? "ESCOLHA A MATERIA" : "OPTATIVAS");
}

void StageSelect::OnProcessInput(const Uint8 *keyState) {

    // A materia escolhida pisca: so o botao de entrar ainda faz algo, que e pular o pisca.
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
                // O Botao 2 que fechou o painel nao volta, no quadro seguinte, para a dificuldade.
                mBordaTrocar.Segurar();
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
        mLigacoes->Acender(static_cast<int>(mSelectedIndex), static_cast<int>(currSelected));
        mButtonObservers[mSelectedIndex]->ChangeSelected();
        mButtonObservers[currSelected]->ChangeSelected(); // Seleciona o novo

        mSelectedIndex = currSelected; // Atualiza o estado real.
        mSelectedSubject = mButtonObservers[mSelectedIndex]->GetSubject();
        mGame->FocarMateria(mSelectedSubject);
        mInputTimer = 0.0f;
        mNoCursor = 0.0f;
        SonsDeMenu::Mudar(mGame);
        MostrarAMateria();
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
        mConfirmacao.Comecar([this] { EntrarNaMateria(); });
    }
}

bool StageSelect::EntrarApertado(const Uint8* keyState) {
    return Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um) || keyState[SDL_SCANCODE_RETURN] != 0 ||
           keyState[SDL_SCANCODE_KP_ENTER] != 0;
}

void StageSelect::EntrarNaMateria() {
    mGame->SetSelectedStage(mSelectedSubject);

    // A materia que pede orientacao passa pela escolha antes da batalha.
    mGame->DefinirOrientador(-1);
    const Materias::Materia* m = Materias::Carregadas().Por(mSelectedSubject);
    mGame->RequestSceneChange((m && m->orientacao) ? SceneType::EscolhaDoOrientador : SceneType::Battle);
}

void StageSelect::AtualizarOCursor(const float deltaTime) {
    mNoCursor += deltaTime;
    mConfirmacao.Atualizar(deltaTime);
    if (mButtonObservers.empty()) return;
    if (!mCursor) {
        auto ator = std::make_unique<Actor>(this);
        mCursor = ator->AddComponent<DrawCursorDeMenuComponent>(DrawCursorDeMenuComponent::Forma::Garras,
                                                                static_cast<int>(2.0f * StageSelectButton::kMetade),
                                                                static_cast<int>(StageSelectButton::kMetade), kCorDoCursor,
                                                                kOrdemDoCursor);
        AddActor(std::move(ator));
    }
    // Segue o losango, que anda com a camera e pula na festa.
    const StageSelectButton* botao = mButtonObservers[mSelectedIndex];
    mCursor->GetOwner()->SetPosition(botao->GetPosition());
    mCursor->SetCor(!mGame->IsStageUnlocked(mSelectedSubject) ? kCorDoCursorFechado : kCorDoCursor);
    mCursor->SetTempo(mNoCursor);
    mCursor->SetIsVisible(!mRevelacao);
    mCursor->SetEscolha(mConfirmacao.Tempo());
    // O losango da materia escolhida pisca junto.
    if (auto* losango = botao->GetComponent<DrawAnimatedComponent>()) {
        losango->SetIsVisible(!mConfirmacao.Andando() || !mConfirmacao.Clarao());
    }
}

// Navegacao. A regra mora em Navegacao, E a forma da grade vem de quem desenhou os botoes.

size_t StageSelect::HandleSelectedChange(const Uint8 *keyState, const size_t currSelected) const {

    // A selecao e sempre do jogador 1, tambem no co-op: a materia que ele abriu e a que a dupla joga.
    constexpr Painel::Jogador kQuem = Painel::Jogador::Um;

    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Cima))     return Navegacao::Cima(mGrade, currSelected);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Baixo))    return Navegacao::Baixo(mGrade, currSelected);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Esquerda)) return Navegacao::Esquerda(mGrade, currSelected);
    if (Painel::Apertado(keyState, kQuem, Painel::Direcao::Direita))  return Navegacao::Direita(mGrade, currSelected);

    return currSelected;
}

void StageSelect::OnUpdate(float deltaTime) {

    if(mInputTimer < INPUT_DELAY) mInputTimer += deltaTime;
    if (mNeve) mNeve->Atualizar(deltaTime);
    mLigacoes->Atualizar(deltaTime);
    mCamera->Atualizar(deltaTime);
    mMateriaAberta->Atualizar(deltaTime);
    if (mRevelacao) {
        mRevelacao->Atualizar(deltaTime);
        if (mRevelacao->Acabou()) TerminarARevelacao();
    }
    mCartao->Atualizar(deltaTime, mRevelacao != nullptr);
    AtualizarOCursor(deltaTime);

}

void StageSelect::TerminarARevelacao() {
    const int materia = mRevelacao->Materia();
    mRevelacao.reset();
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
        MostrarAMateria();
        SeguirOFoco(false);
        mProvaDaSemana->Esconder();
        return mButtonObservers[i];
    }
    return nullptr;
}
