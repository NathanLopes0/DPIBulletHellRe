//
// Created by Nathan on 03/04/2024.
//
#include "Game.h"
#include <csignal>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include "Json.h"
#include <SDL_ttf.h>
#include "SDL_image.h"
#include "Random.h"
#include "../Regras/Destrutivel.h"
#include "Atualizador.h"
#include "AudioSystem.h"
#include "MusicaDasTelas.h"
#include "Font.h"
#include "Daltonizar.h"
#include "../Components/DrawComponents/DrawComponent.h"
#include "../Scenes/MainMenu.h"
#include "../Aluno/FichaArquivo.h"
#include "../Curso/MateriasArquivo.h"
#include "../Personagem/PersonagensArquivo.h"
#include "../Aluno/ExportacaoArquivo.h"
#include "Relogio.h"
#include "../Aluno/Matricula.h"
#include "../Scenes/Identificacao.h"
#include "../Scenes/Opcoes.h"
#include "../Scenes/TelaDeRanking.h"
#include "../Scenes/TelaDoBoletim.h"
#include "../Scenes/TelaComoJogar.h"
#include "../Scenes/Atracao.h"
#include "../Scenes/CriacaoDePersonagem.h"
#include "../Scenes/StageSelect.h"
#include "../Scenes/TrocaDeAlunos.h"
#include "../Scenes/EscolhaDoComeco.h"
#include "../Scenes/EscolhaDoOrientador.h"
#include "../Scenes/EscolhaDaDificuldade.h"
#include "../Scenes/TelaDasMelhorias.h"
#include "../Scenes/TelaDosCosmeticos.h"
#include "../Scenes/TelaDeAtualizacao.h"
#include "../Aluno/CosmeticosArquivo.h"
#include "../Scenes/TelaDoSemestre.h"
#include "../Scenes/TelaDosPoderes.h"
#include "../Scenes/EscolhaDoAprendizado.h"
#include "../Scenes/EscolhaLivre.h"
#include "../Curso/Aprendizados/Cartas.h"
#include "../Curso/SemestreArquivo.h"
#include "../Curso/SemestreGuardadoArquivo.h"
#include "../Pesquisa/DadosDoSemestreArquivo.h"
#include "../Regras/Variacao.h"
#include "../Scenes/Battle/Battle.h"
#include "../Actors/Teachers/BossFactory/Chefes.h"
#include "../Actors/Actor.h"

#include "CaminhosArquivo.h"
#include "ConfiguracaoArquivo.h"
#include "../Interface/Conforto.h"
#include "../Interface/Idioma.h"
#include "../Interface/IdiomaArquivo.h"

// O commit de onde o executavel saiu (CMakeLists.txt).
#ifndef DPI_VERSAO
#define DPI_VERSAO "dev"
#endif

Game::Game(int windowWidth, int windowHeight, const Gabinete::Configuracao& gabinete,
           const Simulacao::Configuracao& simulacao)
    :mWindow(nullptr),
    mRenderer(nullptr),
    mWindowWidth(windowWidth),
    mWindowHeight(windowHeight),
    mIsGameRunning(true),
    mScene(nullptr),
    mSelectedStage(0),
    mPendingSceneChange(false),
    mNextScene(Scene::SceneType::None),
    mGabinete(gabinete),
    mCondicao(Experimento::Ler(gabinete.condicao)),
    mSimulacao(simulacao),
    mOciosidade(gabinete.ociosidade),
    // A saida do operador existe so no gabinete.
    mSaidaDoOperador(gabinete.arcade ? Gabinete::kSegurarParaSair : 0.0f)
{

}

Game::~Game() = default;

void Game::DefinirAtualizador(std::unique_ptr<Atualizador> atualizador) { mAtualizador = std::move(atualizador); }

void Game::SeguirSemAtualizar() {
    const auto semestre = mSimulacao.semestre ? EntrarNoSemestreDoParametro() : std::nullopt;
    RequestSceneChange(semestre.value_or(Scene::SceneType::MainMenu));
}

namespace {
    /// O sistema mandou fechar: a maquina desligando, ou quem abriu o jogo. So no gabinete.
    volatile std::sig_atomic_t gPediramParaSair = 0;

    extern "C" void AoPedidoDeSair(int) { gPediramParaSair = 1; }
}

bool Game::Initialize() {

    // A condicao do experimento vai para o log no comeco: quem aplica o estudo confere ali.
    {
        std::vector<std::string> problemas;
        Experimento::Ler(mGabinete.condicao, &problemas);
        for (const auto& p : problemas) SDL_Log("EXPERIMENTO: %s; ignorada.", p.c_str());
        SDL_Log("EXPERIMENTO: condicao %s.", mCondicao.Nome().c_str());
    }
    if (mSimulacao.Ativa()) SDL_Log("SIMULACAO: o jogo esta rodando com parametros de simulacao.");
    else mDiario.Ligar([](const std::vector<DadosDoSemestre::Linha>& linhas) { DadosDoSemestreArquivo::Gravar(linhas, DPI_VERSAO); });
    OlharOCalendario();

    // O joystick e o encoder do painel, quando ele nao se apresenta como teclado (Manches.h). Sem
    // foco ele continua valendo: no gabinete, nao ha quem clique de volta na janela.
    // O GAMECONTROLLER traz o JOYSTICK junto, e o mapa dos botoes dos controles conhecidos.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    // O SDL faz do SIGTERM um SDL_QUIT, igual ao de fechar a janela, que o gabinete ignora: a maquina
    // desligando ficaria esperando o jogo. La o sinal e lido aqui.
    if (mGabinete.arcade) {
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
        std::signal(SIGTERM, AoPedidoDeSair);
        std::signal(SIGINT, AoPedidoDeSair);
    }
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
    {
        SDL_Log("Unable to initialize SDL: %s", SDL_GetError());
        return false;
    }

    // Fora dele nasce do tamanho pedido, que e como se desenvolve.
    const Uint32 bandeirasDaJanela = mGabinete.arcade ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0u;
    // A simulacao pode pedir outra janela (--janela): o jogo continua posicionado em 1200x800, e a
    // escala logica do renderizador reconcilia, como no gabinete.
    const int larguraDaJanela = mSimulacao.larguraDaJanela > 0 ? mSimulacao.larguraDaJanela : mWindowWidth;
    const int alturaDaJanela = mSimulacao.alturaDaJanela > 0 ? mSimulacao.alturaDaJanela : mWindowHeight;
    mWindow = SDL_CreateWindow("DPI Bullet Hell", 0, 0, larguraDaJanela, alturaDaJanela,
                               bandeirasDaJanela);
    if(!mWindow)
    {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }

    // Posicionando no centro da tela.
    SDL_SetWindowPosition(mWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    // Criando render.
    mRenderer = SDL_CreateRenderer(mWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!mRenderer)
    {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderDrawBlendMode(mRenderer, SDL_BLENDMODE_BLEND);

    // Com a escala, o SDL amplia e centraliza, e nenhuma coordenada do jogo muda.
    SDL_RenderSetLogicalSize(mRenderer, mWindowWidth, mWindowHeight);

    if (mGabinete.arcade) {
        // Nao ha mouse no painel.
        SDL_ShowCursor(SDL_DISABLE);
    }

    // Iniciando sistema de fontes.
    if (TTF_Init() != 0)
    {
        SDL_Log("Failed to initialize SDL_ttf");
        return false;
    }

    mAudio = std::make_unique<AudioSystem>();
    mMusicaDasTelas = std::make_unique<MusicaDasTelas>(*mAudio);

    // O sorteio: novo a cada abertura, ou preso pela simulacao (--semente).
    if (mSimulacao.semente) Random::Seed(*mSimulacao.semente);
    else Random::Init();

    AcertarACadencia();
    mInicioDoQuadro = SDL_GetPerformanceCounter();

    LoadInitialScene();

    return true;
}

// Função que seleciona a cena inicial e chama a função Load.
void Game::LoadInitialScene()
{

    // A base precisa estar descoberta antes de qualquer Caminhos::Asset().
    if (!Caminhos::Inicializar()) {
        SDL_Log("ERRO: a pasta Assets nao foi encontrada. O jogo vai abrir sem "
                "sprite, sem fonte e sem som, e nao vai salvar progresso.");
    }

    // O mapa do joystick do painel (MapaDoManche.h); os joysticks em si chegam como eventos.
    mManches.Carregar(Caminhos::Asset("painel.json"), mGabinete.arcade);

    // As opcoes depois da base: o arquivo mora em Saves, que e relativa a ela.
    mConfiguracao = ConfiguracaoArquivo::Carregar();
    // Antes de qualquer textura: a primeira imagem ja nasce corrigida.
    Daltonismo::Definir(mConfiguracao.daltonismo);
    Conforto::Definir(mConfiguracao.menosFlashes);
    // O --idioma da simulacao vale so nela, e diz no log o que ficou sem traducao.
    Idioma::Lingua lingua = mConfiguracao.idioma;
    if (!mSimulacao.idioma.empty()) {
        if (Idioma::DoArquivo(mSimulacao.idioma, lingua)) Idioma::AnotarFaltas(true);
        else SDL_Log("SIMULACAO: --idioma: nao ha o '%s'.", mSimulacao.idioma.c_str());
    }
    IdiomaArquivo::Usar(lingua);
    AplicarVolumes();
    AplicarTelaCheia();

    // Os sons sao carregados aqui, de uma vez, e nao no primeiro PlaySound de cada um.
    mAudio->CacheAllSounds();

    InitializeBossFactory();

    // Uma versao nova vem antes de tudo; a tela dela segue para a primeira do jogo (SeguirSemAtualizar).
    if (mAtualizador && mAtualizador->HaVersaoNova()) {
        ChangeScene(Scene::SceneType::Atualizacao);
        return;
    }

    if (mSimulacao.semestre) {
        if (const auto cena = EntrarNoSemestreDoParametro()) {
            ChangeScene(*cena);
            return;
        }
    }

    // A simulacao pode entrar direto numa batalha (--batalha), pelo mesmo caminho do jogo: as sessoes
    // refeitas por DefinirModoDeJogo, que e o que a batalha pergunta para criar os alunos.
    if (!mSimulacao.batalha.empty()) {
        const std::string& b = mSimulacao.batalha;
        const bool numero = b.find_first_not_of("0123456789") == std::string::npos;
        mSelectedStage = numero ? std::atoi(b.c_str()) : Materias::Carregadas().IndiceDe(b);
        DefinirModoDeJogo(mSimulacao.jogadores >= 2 ? Sessao::Modo::Dois : Sessao::Modo::Um);
        if (!mSimulacao.orientador.empty()) {
            DefinirOrientador(Materias::Carregadas().IndiceDe(mSimulacao.orientador));
        }
        // O modo e sempre escrito: a batalha da simulacao nao passa pela tela de dificuldade.
        DefinirDificuldade(mSimulacao.dificil ? Dificuldade::Nivel::Dificil : Dificuldade::Nivel::Normal);
        // --candidatos: a tela do orientador (ou a de --cena), com quem passou nessas materias - a
        // primeira com 100, e cada uma 8 a menos que a anterior, no nivel da simulacao.
        if (!mSimulacao.candidatos.empty() && !mSessoes.empty()) {
            float nota = 100.0f;
            std::string resto = mSimulacao.candidatos;
            while (!resto.empty()) {
                const size_t virgula = resto.find(',');
                const int materia = Materias::Carregadas().IndiceDe(resto.substr(0, virgula));
                if (materia >= 0) mSessoes.front().progresso.RegistrarNota(materia, nota, NivelDeDificuldade());
                nota -= 8.0f;
                resto = virgula == std::string::npos ? std::string() : resto.substr(virgula + 1);
            }
            DarAsHorasDaSimulacao();
            // --atividades: os desafios que ele ja cumpriu e o que a ficha marca (para fotografar uma optativa).
            for (std::string resto2 = mSimulacao.atividades; !resto2.empty();) {
                const size_t virgula = resto2.find(',');
                mSessoes.front().progresso.RegistrarAtividade(resto2.substr(0, virgula));
                resto2 = virgula == std::string::npos ? std::string() : resto2.substr(virgula + 1);
            }
            // --mencoes: os broches do semestre que ele ja tem, com o primeiro ao lado do nome.
            for (std::string resto2 = mSimulacao.mencoes; !resto2.empty();) {
                const size_t virgula = resto2.find(',');
                Progresso& progresso = mSessoes.front().progresso;
                if (const auto m = RecordeDoSemestre::PelaChave(resto2.substr(0, virgula))) {
                    progresso.RegistrarMencaoDoSemestre(RecordeDoSemestre::Chave(*m));
                    if (progresso.Broche().empty()) progresso.AlternarBroche(*m);
                } else {
                    SDL_Log("BROCHES: --mencoes: nao ha a '%s'.", resto2.substr(0, virgula).c_str());
                }
                resto2 = virgula == std::string::npos ? std::string() : resto2.substr(virgula + 1);
            }
            // Com --orientador a batalha comeca direto, ja com as notas: e como se confere o resultado.
            // Na selecao, o cursor ja comeca na materia de --batalha (para fotografar uma optativa).
            if (mSimulacao.cena == "selecao") {
                FocarMateria(mSelectedStage);
                ChangeScene(Scene::SceneType::StageSelect);
            }
            else if (mSimulacao.cena == "boletim") ChangeScene(Scene::SceneType::Boletim);
            // A atracao do gabinete, com as fichas que estiverem na pasta dos saves.
            else if (mSimulacao.cena == "atracao") ChangeScene(Scene::SceneType::Atracao);
            // A pagina das mencoes que a matricula nova ve antes da selecao (IrParaASelecao).
            else if (mSimulacao.cena == "comojogar") ChangeScene(Scene::SceneType::ComoJogar);
            else if (mSimulacao.cena == "troca") ChangeScene(Scene::SceneType::TrocaDeAlunos);
            else if (mSimulacao.cena == "comeco") ChangeScene(Scene::SceneType::EscolhaDoComeco);
            // A escolha da dificuldade: com o TCC nos --candidatos, ela mostra a entrada do semestre.
            else if (mSimulacao.cena == "dificuldade") ChangeScene(Scene::SceneType::EscolhaDaDificuldade);
            // Onde se gastam as horas complementares: com --horas e --melhorias, para ela ter o que mostrar.
            else if (mSimulacao.cena == "melhorias") ChangeScene(Scene::SceneType::Melhorias);
            else if (mSimulacao.cena == "cosmeticos") ChangeScene(Scene::SceneType::Cosmeticos);
            else if (mSimulacao.cena == "personagem") ChangeScene(Scene::SceneType::CriacaoDePersonagem);
            else if (mSimulacao.cena == "entrada") {
                mManualDaEntrada = true;
                ChangeScene(Scene::SceneType::ComoJogar);
            }
            else if (mSimulacao.orientador.empty()) ChangeScene(Scene::SceneType::EscolhaDoOrientador);
            else ChangeScene(Scene::SceneType::Battle);
            return;
        }
        if (!mSimulacao.cosmeticos.empty()) DarAsHorasDaSimulacao();
        ChangeScene(Scene::SceneType::Battle);
        return;
    }
    ChangeScene(Scene::SceneType::MainMenu);

}

std::optional<Scene::SceneType> Game::EntrarNoSemestreDoParametro() {
    // --semestre: o Modo Semestre, direto na tela dele, sozinho ou em dupla (--jogadores 2). A semente do
    // semestre e a --semente; sem ela, uma nova (e o log diz qual foi).
    DefinirModoDeJogo(mSimulacao.jogadores >= 2 ? Sessao::Modo::Dois : Sessao::Modo::Um);
    DarAsHorasDaSimulacao();
    const std::uint32_t semente = mSimulacao.semente ? *mSimulacao.semente : Variacao::SementeNova();
    if (!ComecarSemestre(semente)) return std::nullopt;
    return CenaDoSemestre();
}

void Game::RunLoop() {
    while (mIsGameRunning)
    {
        // A espera vem antes de ler os botoes: o quadro responde ao que esta apertado agora, e nao ao
        // que estava antes de esperar.
        EsperarOQuadro();
        ProcessInput();
        UpdateGame();
        GenerateOutput();
    }
}

void Game::EsperarOQuadro() {
    const auto frequencia = static_cast<double>(SDL_GetPerformanceFrequency());
    const auto desde = [&] {
        return static_cast<double>(SDL_GetPerformanceCounter() - mInicioDoQuadro) / frequencia;
    };
    // Com passo fixo (--passo), nao ha relogio a esperar: o quadro anda o quanto a maquina der.
    if (mSimulacao.passo > 0.0f) {
        mPasso = mSimulacao.passo;
        return;
    }
    // Dorme o grosso da espera, e so os ultimos 2 ms giram: o sono do sistema passa do pedido.
    const double espera = mCadencia.Espera();
    for (double falta = espera - desde(); falta > 0.0; falta = espera - desde()) {
        if (falta > 0.003) SDL_Delay(static_cast<Uint32>((falta - 0.002) * 1000.0));
    }
    const Uint64 agora = SDL_GetPerformanceCounter();
    mPasso = mCadencia.Passo(static_cast<double>(agora - mInicioDoQuadro) / frequencia);
    mInicioDoQuadro = agora;
}

void Game::AcertarACadencia() {
    SDL_RendererInfo desenho{};
    const bool espera = SDL_GetRendererInfo(mRenderer, &desenho) == 0 && (desenho.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
    SDL_DisplayMode monitor{};
    const int qual = SDL_GetWindowDisplayIndex(mWindow);
    const bool sabe = qual >= 0 && SDL_GetCurrentDisplayMode(qual, &monitor) == 0;
    mCadencia.DefinirMonitor(sabe ? monitor.refresh_rate : 0, espera);
}

void Game::ProcessInput()
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        mManches.AoEvento(event);
        switch (event.type)
        {
            case SDL_QUIT:
                // No gabinete, fechar a janela nao existe.
                if (!mGabinete.arcade) Quit();
                break;
            case SDL_WINDOWEVENT:
                // Quem sai da janela no meio da luta nao quer voltar e achar a nota no chao.
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST && mScene) mScene->AoPerderOFoco();
                // Outro monitor pode ter outra taxa.
                if (event.window.event == SDL_WINDOWEVENT_MOVED || event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    AcertarACadencia();
                }
                break;
            default: ;
        }
    }

    int quantasTeclas = 0;
    // Em duas linhas: a ordem dos argumentos de uma chamada nao e garantida, e quantasTeclas so vale
    // depois do SDL_GetKeyboardState.
    const Uint8* real = SDL_GetKeyboardState(&quantasTeclas);
    const Uint8* state = TecladoDoQuadro(real, quantasTeclas);
    // O joystick aperta as mesmas teclas do painel: as cenas so leem o teclado.
    if (mManches.AlgumLigado() && state && quantasTeclas > 0) {
        mTecladoComManche.assign(state, state + quantasTeclas);
        mManches.Apertar(mTecladoComManche.data(), quantasTeclas);
        state = mTecladoComManche.data();
    }

    mMexidas.Olhar(state, quantasTeclas);
    mSaidaSegurada = state[SDL_SCANCODE_LCTRL] && state[SDL_SCANCODE_ESCAPE];

    // Enquanto a tela cobre para trocar, a cena velha nao le botoes: um segundo aperto nao pede
    // outra troca no meio desta.
    if (mTransicao.Cobrindo()) return;

    // Com as opcoes abertas, os botoes sao delas - o SELECT tambem, que as fecha.
    const bool select = mBordaDoSelect.Bateu(Painel::AlgumApertado(state, Painel::Sistema::Select));
    if (mOpcoes) {
        mOpcoes->ProcessInput(state);
        if (mOpcoes->Fechou()) {
            mPresasDasOpcoes.Prender(state, quantasTeclas);
            FecharOpcoes();
        }
        return;
    }

    // O SELECT de qualquer jogador abre as opcoes, em qualquer tela.
    if (select && mScene && !mPendingSceneChange && !mScene->CuidaDoSelect()) {
        AbrirOpcoes();
        return;
    }

    if (mScene) {
        mScene->ProcessInput(mPresasDasOpcoes.Filtrar(state, quantasTeclas));
    }
}

void Game::UpdateGame()
{
    const float deltaTime = mPasso;

    // A cena velha fica parada enquanto a tela cobre (Transicao.h), e a de baixo das opcoes tambem.
    if (mOpcoes) {
        mOpcoes->Update(deltaTime);
    }
    else if (mScene && !mTransicao.Cobrindo()) {
        mScene->Update(deltaTime);
    }
    // Os canais de som que terminaram voltam a ficar livres.
    if (mAudio) mAudio->Update();
    AtualizarGabinete(deltaTime);

    mTransicao.Atualizar(deltaTime);

    // A troca espera a tela cobrir; na simulacao, e na hora.
    if (mPendingSceneChange && ComTransicao() && !mTransicao.Coberta())
    {
        if (!mTransicao.Cobrindo()) mTransicao.Cobrir();
    }
    else if (mPendingSceneChange)
    {
        // O pedido e consumido antes da troca, e nao depois.
        const Scene::SceneType proxima = mNextScene;
        mPendingSceneChange = false;
        mNextScene = Scene::SceneType::None;

        ChangeScene(proxima);
        if (ComTransicao()) mTransicao.Revelar();
    }

}

namespace {

    /// Para onde a ociosidade leva, conforme a tela em que ela acontece. None quer dizer "fica onde
    /// esta".
    Scene::SceneType ParaOndeAOciosidadeLeva(const Scene::SceneType atual, const bool pausada, const bool arcade) {
        switch (atual) {
            // A luta em andamento nao e interrompida; a pausada que ninguem retomou, sim.
            case Scene::SceneType::Battle:   return pausada ? Scene::SceneType::MainMenu : Scene::SceneType::None;
            case Scene::SceneType::Atracao:  return Scene::SceneType::None;
            // No gabinete a escolha da carta tem o tempo dela, e segue sozinha para a tela do semestre.
            case Scene::SceneType::EscolhaLivre:
            case Scene::SceneType::Aprendizado: return arcade ? Scene::SceneType::None : Scene::SceneType::MainMenu;
            case Scene::SceneType::MainMenu: return Scene::SceneType::Atracao;
            default:                         return Scene::SceneType::MainMenu;
        }
    }
}

void Game::AtualizarGabinete(const float deltaTime)
{
    if (gPediramParaSair != 0) {
        SDL_Log("GABINETE: o sistema pediu para fechar o jogo.");
        Quit();
        return;
    }

    // A saida de quem mantem a maquina.
    if (mSaidaDoOperador.Passou(deltaTime, mSaidaSegurada)) {
        SDL_Log("GABINETE: Ctrl+Esc segurado por %.0fs, fechando o jogo.",
                static_cast<double>(Gabinete::kSegurarParaSair));
        Quit();
        return;
    }

    if (!mOciosidade.Ligada() || !mScene) return;

    // As opcoes esquecidas abertas so fecham: a tela de baixo volta a andar, e a ociosidade passa a ser a dela.
    if (mOpcoes) {
        if (mOciosidade.Passou(deltaTime, !mMexidas.Mexeu())) FecharOpcoes();
        return;
    }

    const Scene::SceneType destino = ParaOndeAOciosidadeLeva(GetCurrSceneType(), mScene->Pausada(), mGabinete.arcade);

    // Um pedido de troca ja feito pela cena nao pode ser atropelado por este.
    if (destino == Scene::SceneType::None || mPendingSceneChange) {
        mOciosidade.Reiniciar();
        return;
    }

    if (mOciosidade.Passou(deltaTime, !mMexidas.Mexeu())) {
        // O perfil de quem jogou nao pode ficar pendurado.
        SDL_Log("GABINETE: %.0fs parado, indo para a cena %d.",
                static_cast<double>(mGabinete.ociosidade), static_cast<int>(destino));
        mScene->AoSairPorOciosidade();
        // O semestre largado no meio acaba aqui, e vai para a ficha como trancado (D13) - antes de soltar o
        // aluno: o proximo comeca do zero. O que parou entre as provas esta guardado, e espera por ele.
        // Fora da luta, largar a prova final e so nao a fazer.
        if (mSemestre && !mSemestre->Acabou() && !mSemestreGuardado) {
            if (mSemestre->NaFinal() && GetCurrSceneType() != Scene::SceneType::Battle) RecusarAFinal();
            else TrancarSemestre();
        }
        SairDoSemestre();
        JogarComoVisitante();
        RequestSceneChange(destino);
    }
}

void Game::GenerateOutput()
{
    // Set draw color to black.
    SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);

    // Clear back buffer.
    SDL_RenderClear(mRenderer);

    if (mScene) {
        // O tremor desloca a janela do jogo, e com ela tudo o que a cena desenha; o tamanho logico a poe de volta.
        const SDL_Point tremor = mScene->TremorDaTela();
        const bool treme = tremor.x != 0 || tremor.y != 0;
        if (treme) {
            SDL_Rect janela;
            SDL_RenderGetViewport(mRenderer, &janela);
            janela.x += tremor.x;
            janela.y += tremor.y;
            SDL_RenderSetViewport(mRenderer, &janela);
        }
        const auto drawables = mScene->GetDrawables();
        for (const auto drawable : drawables) {
            drawable->Draw(mRenderer);
        }
        if (treme) SDL_RenderSetLogicalSize(mRenderer, mWindowWidth, mWindowHeight);
    }
    if (mOpcoes) {
        for (const auto drawable : mOpcoes->GetDrawables()) drawable->Draw(mRenderer);
    }
    DesenharTransicao();

    ++mQuadro;
    for (const std::string& texto : Idioma::RetirarFaltas()) SDL_Log("IDIOMA: falta: \"%s\"", texto.c_str());
    FotografarSePedido();

    // Swap front buffer and back buffer.
    SDL_RenderPresent(mRenderer);
}

void Game::DesenharTransicao() {
    const float cobertura = mTransicao.Cobertura();
    if (cobertura <= 0.0f) return;
    const int lado = Transicao::kLadoDoBloco;
    const int colunas = (mWindowWidth + lado - 1) / lado;
    const int linhas = (mWindowHeight + lado - 1) / lado;
    std::vector<SDL_Rect> blocos;
    blocos.reserve(static_cast<size_t>(colunas) * static_cast<size_t>(linhas));
    for (int l = 0; l < linhas; ++l) {
        for (int c = 0; c < colunas; ++c) {
            if (Transicao::Coberto(c, l, colunas, linhas, cobertura)) blocos.push_back({c * lado, l * lado, lado, lado});
        }
    }
    if (blocos.empty()) return;
    // O escuro do contorno do titulo, opaco; o modo de mistura de antes volta para quem desenha depois.
    SDL_BlendMode antes = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(mRenderer, &antes);
    SDL_SetRenderDrawBlendMode(mRenderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(mRenderer, 16, 24, 48, 255);
    SDL_RenderFillRects(mRenderer, blocos.data(), static_cast<int>(blocos.size()));
    SDL_SetRenderDrawBlendMode(mRenderer, antes);
}

const Uint8* Game::TecladoDoQuadro(const Uint8* real, const int quantasTeclas) {
    if (mSimulacao.teclas.empty() || !real || quantasTeclas <= 0) return real;
    if (mCodigosDoRoteiro.empty()) {
        for (const Simulacao::Tecla& t : mSimulacao.teclas) {
            const SDL_Scancode codigo = SDL_GetScancodeFromName(t.nome.c_str());
            if (codigo == SDL_SCANCODE_UNKNOWN) SDL_Log("SIMULACAO: tecla desconhecida no roteiro: %s", t.nome.c_str());
            mCodigosDoRoteiro.push_back(codigo);
        }
    }
    mTecladoDoRoteiro.assign(real, real + quantasTeclas);
    for (size_t i = 0; i < mSimulacao.teclas.size(); ++i) {
        const SDL_Scancode codigo = mCodigosDoRoteiro[i];
        if (codigo == SDL_SCANCODE_UNKNOWN || codigo >= quantasTeclas) continue;
        if (Simulacao::Apertada(mSimulacao.teclas[i], mQuadro)) mTecladoDoRoteiro[static_cast<size_t>(codigo)] = 1;
    }
    return mTecladoDoRoteiro.data();
}

void Game::FotografarSePedido() {
    const auto& fotos = mSimulacao.fotos;
    if (fotos.empty() || std::find(fotos.begin(), fotos.end(), mQuadro) == fotos.end()) return;

    // A saida inteira do renderizador, em pixels de verdade: sem a escala logica durante a leitura.
    int largura = 0, altura = 0;
    SDL_GetRendererOutputSize(mRenderer, &largura, &altura);
    if (SDL_Surface* foto = SDL_CreateRGBSurfaceWithFormat(0, largura, altura, 32, SDL_PIXELFORMAT_ARGB8888)) {
        SDL_RenderSetLogicalSize(mRenderer, 0, 0);
        SDL_RenderSetScale(mRenderer, 1.0f, 1.0f);
        SDL_RenderSetViewport(mRenderer, nullptr);
        SDL_RenderReadPixels(mRenderer, nullptr, SDL_PIXELFORMAT_ARGB8888, foto->pixels, foto->pitch);
        char arquivo[1024];
        std::snprintf(arquivo, sizeof(arquivo), "%s/foto_%05d.bmp", mSimulacao.pastaDasFotos.c_str(), mQuadro);
        if (SDL_SaveBMP(foto, arquivo) != 0) SDL_Log("SIMULACAO: nao consegui gravar %s.", arquivo);
        SDL_FreeSurface(foto);
        SDL_RenderSetLogicalSize(mRenderer, mWindowWidth, mWindowHeight);
    }
    // Depois da ultima foto, o trabalho acabou.
    if (mQuadro >= *std::max_element(fotos.begin(), fotos.end())) std::exit(0);
}
SDL_Texture* Game::GetPlaceholderTexture() {

    // Criada uma unica vez e reaproveitada por todos os caminhos que falharem.
    if (mPlaceholderTexture) {
        return mPlaceholderTexture;
    }

    constexpr int kSize = 64;   // lado da textura, em pixels
    constexpr int kCell = 8;    // lado de cada quadrado do xadrez

    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, kSize, kSize, 32,
                                                          SDL_PIXELFORMAT_RGBA32);
    if (!surface) {
        SDL_Log("Nao foi possivel criar a superficie do placeholder: %s", SDL_GetError());
        return nullptr;
    }

    // Magenta puro sobre quase-preto: o xadrez classico de textura ausente.
    const Uint32 magenta = SDL_MapRGBA(surface->format, 255, 0, 220, 255);
    const Uint32 escuro  = SDL_MapRGBA(surface->format, 24, 0, 24, 255);

    SDL_FillRect(surface, nullptr, magenta);

    for (int linha = 0; linha < kSize / kCell; ++linha) {
        for (int coluna = 0; coluna < kSize / kCell; ++coluna) {
            if ((linha + coluna) % 2 == 0) {
                SDL_Rect celula{ coluna * kCell, linha * kCell, kCell, kCell };
                SDL_FillRect(surface, &celula, escuro);
            }
        }
    }

    mPlaceholderTexture = SDL_CreateTextureFromSurface(mRenderer, surface);
    SDL_FreeSurface(surface);

    if (!mPlaceholderTexture) {
        SDL_Log("Nao foi possivel criar a textura do placeholder: %s", SDL_GetError());
    }

    return mPlaceholderTexture;
}

SDL_Texture* Game::TexturaGuardada(const std::string& chave) const {
    const auto it = mTextureCache.find(chave);
    return it == mTextureCache.end() ? nullptr : it->second;
}

void Game::GuardarTextura(const std::string& chave, SDL_Texture* textura) {

    if (textura == nullptr) return;

    // Quem chama confere com TexturaGuardada antes de montar outra.
    if (mTextureCache.find(chave) != mTextureCache.end()) {
        SDL_Log("TEXTURA: a chave \"%s\" ja estava ocupada; a nova foi descartada.",
                chave.c_str());
        SDL_DestroyTexture(textura);
        return;
    }

    mTextureCache.emplace(chave, textura);
}

void Game::EsquecerTextura(const std::string& chave) {

    // A silhueta dela vai junto (LoadSilhueta, GuardarSilhueta).
    static const std::string kSilhueta = "#silhueta";
    const bool ehSilhueta = chave.size() >= kSilhueta.size() &&
                            chave.compare(chave.size() - kSilhueta.size(), kSilhueta.size(), kSilhueta) == 0;
    if (!ehSilhueta) EsquecerTextura(chave + kSilhueta);

    const auto it = mTextureCache.find(chave);
    if (it == mTextureCache.end()) return;

    // O placeholder e compartilhado por todo caminho de textura ausente e tem dono proprio.
    if (it->second != nullptr && it->second != mPlaceholderTexture) {
        SDL_DestroyTexture(it->second);
    }
    mTextureCache.erase(it);
}

const std::vector<SDL_Rect>& Game::QuadrosDaFolha(const std::string& dataPath) {
    if (const auto it = mQuadrosCache.find(dataPath); it != mQuadrosCache.end()) return it->second;

    std::vector<SDL_Rect> quadros;
    try {
        std::ifstream arquivo(dataPath);
        if (!arquivo.is_open()) throw std::runtime_error("arquivo nao encontrado");
        const nlohmann::json folha = nlohmann::json::parse(arquivo);
        for (const auto& frame : folha["frames"]) {
            quadros.push_back({frame["frame"]["x"].get<int>(), frame["frame"]["y"].get<int>(),
                               frame["frame"]["w"].get<int>(), frame["frame"]["h"].get<int>()});
        }
    } catch (const std::exception& e) {
        // Uma vez por caminho, porque o vazio tambem fica guardado.
        SDL_Log("SPRITE SHEET INVALIDA: %s (%s) -- usando frame unico de fallback",
                dataPath.c_str(), e.what());
        quadros.clear();
    }
    return mQuadrosCache.emplace(dataPath, std::move(quadros)).first->second;
}

SDL_Texture* Game::LoadTexture(const std::string& texturePath) {

    if (const auto it = mTextureCache.find(texturePath); it != mTextureCache.end()) {
        return it->second;
    }

    auto loadedIMG = IMG_Load(texturePath.c_str());
    if (loadedIMG == nullptr) {
        SDL_Log("TEXTURA AUSENTE: %s (%s) -- usando placeholder xadrez",
                texturePath.c_str(), IMG_GetError());

        // Guarda o placeholder sob o caminho que falhou.
        SDL_Texture* placeholder = GetPlaceholderTexture();
        if (placeholder) {
            mTextureCache.emplace(texturePath, placeholder);
        }
        return placeholder;
    }

    // O modo daltonismo corrige a imagem antes de ela virar textura (Daltonizar::Superficie).
    Daltonizar::Superficie(loadedIMG);
    auto textureFromSur = SDL_CreateTextureFromSurface(mRenderer, loadedIMG);
    SDL_FreeSurface(loadedIMG);
    if (!textureFromSur)
    {
        SDL_Log("FALHA AO CRIAR TEXTURA de %s: %s -- usando placeholder",
                texturePath.c_str(), SDL_GetError());
        SDL_Texture* placeholder = GetPlaceholderTexture();
        if (placeholder) {
            mTextureCache.emplace(texturePath, placeholder);
        }
        return placeholder;
    }

    mTextureCache.emplace(texturePath, textureFromSur);

    return textureFromSur;
}

SDL_Texture* Game::LoadSilhueta(const std::string& texturePath) {
    if (SDL_Texture* pronta = TexturaGuardada(texturePath + "#silhueta")) return pronta;

    SDL_Surface* lida = IMG_Load(texturePath.c_str());
    if (!lida) return nullptr;
    SDL_Texture* silhueta = GuardarSilhueta(texturePath, lida);
    SDL_FreeSurface(lida);
    return silhueta;
}

SDL_Texture* Game::GuardarSilhueta(const std::string& texturePath, SDL_Surface* superficie) {
    const std::string chave = texturePath + "#silhueta";
    if (SDL_Texture* pronta = TexturaGuardada(chave)) return pronta;
    if (!superficie) return nullptr;

    // RGBA32 e R, G, B, A nessa ordem na memoria, em qualquer maquina.
    SDL_Surface* rgba = SDL_ConvertSurfaceFormat(superficie, SDL_PIXELFORMAT_RGBA32, 0);
    if (!rgba) return nullptr;

    if (SDL_LockSurface(rgba) == 0) {
        for (int y = 0; y < rgba->h; ++y) {
            auto* linha = static_cast<Uint8*>(rgba->pixels) + y * rgba->pitch;
            for (int x = 0; x < rgba->w; ++x) {
                Uint8* p = linha + 4 * x;
                p[0] = p[1] = p[2] = 255;
                p[3] = Destrutivel::AlfaDaSilhueta(p[3]);
            }
        }
        SDL_UnlockSurface(rgba);
    }
    SDL_Texture* silhueta = SDL_CreateTextureFromSurface(mRenderer, rgba);
    SDL_FreeSurface(rgba);
    if (!silhueta) return nullptr;
    SDL_SetTextureBlendMode(silhueta, SDL_BLENDMODE_BLEND);
    GuardarTextura(chave, silhueta);
    return silhueta;
}

void Game::Shutdown()
{
    // ---- 1. limpeza dos recursos do jogo ----

    mOpcoes.reset();
    mScene.reset();
    mManches.Fechar();

    // Precisa ser antes de SDL_DestroyRenderer.
    LimparTexturas();

    if (mPlaceholderTexture) {
        SDL_DestroyTexture(mPlaceholderTexture);
        mPlaceholderTexture = nullptr;
    }

    mMusicaDasTelas.reset();
    mAudio.reset();
    mBossFactory.clear();

    // ---- 2. desligamento dos sistemas SDL ----

    TTF_Quit();
    SDL_DestroyRenderer(mRenderer);
    SDL_DestroyWindow(mWindow);
    SDL_Quit();
}
void Game::OlharOCalendario() {
    const std::time_t agora = std::time(nullptr);
    const DatasDoAno::Dia hoje =
        mSimulacao.dia.value_or(DatasDoAno::Dia{Relogio::Ano(agora), Relogio::Mes(agora), Relogio::DiaDoMes(agora)});
    std::vector<DatasDoAno::Festa> festas =
        DatasDoAno::Ativas(hoje, mSimulacao.dia.has_value(), mSimulacao.natal, mSimulacao.Ativa());
    const bool mudou = festas != mFestas;
    mHoje = hoje;
    mFestas = std::move(festas);
    if (!mudou) return;
    for (const DatasDoAno::Festa festa : mFestas) SDL_Log("FESTA: hoje e %s, e o jogo esta enfeitado.", DatasDoAno::Nome(festa));
}

void Game::ChangeScene(const Scene::SceneType sceneType)
{
    // O gabinete passa dias ligado: a data vira no menu ou na atracao, e nunca no meio de um jogo.
    if (sceneType == Scene::SceneType::MainMenu || sceneType == Scene::SceneType::Atracao) OlharOCalendario();
    mMusicaDasTelas->TrocarDeCena(sceneType, mSemestre && mSemestre->NaFinal() && !mAbrirAFinal);

    // O daltonismo mudou: a tela de agora sai primeiro (ninguem mais usa as texturas dela), e a
    // proxima le as imagens de novo, corrigidas.
    if (mRecarregarTexturas) {
        mRecarregarTexturas = false;
        mScene.reset();
        LimparTexturas();
    }

    switch (sceneType) {
        case Scene::SceneType::MainMenu:
            mScene = std::make_unique<MainMenu>(this);
            break;
        case Scene::SceneType::Identificacao:
            mScene = std::make_unique<Identificacao>(this);
            break;
        case Scene::SceneType::CriacaoDePersonagem:
            mScene = std::make_unique<CriacaoDePersonagem>(this);
            break;
        case Scene::SceneType::Ranking:
            mScene = std::make_unique<TelaDeRanking>(this);
            break;
        case Scene::SceneType::Boletim:
            mScene = std::make_unique<TelaDoBoletim>(this);
            break;
        case Scene::SceneType::ComoJogar:
            mScene = std::make_unique<TelaComoJogar>(this);
            break;
        case Scene::SceneType::TrocaDeAlunos:
            mScene = std::make_unique<TrocaDeAlunos>(this);
            break;
        case Scene::SceneType::EscolhaDoComeco:
            mScene = std::make_unique<EscolhaDoComeco>(this);
            break;
        case Scene::SceneType::Atracao:
            // O codigo secreto e de quem o digitou: quem chegar depois da atracao nao o herda.
            mCodigoSecreto = false;
            mScene = std::make_unique<Atracao>(this);
            break;
        case Scene::SceneType::StageSelect:
            mScene = std::make_unique<StageSelect>(this);
            break;
        case Scene::SceneType::EscolhaDoOrientador:
            mScene = std::make_unique<EscolhaDoOrientador>(this);
            break;
        case Scene::SceneType::EscolhaDaDificuldade:
            mScene = std::make_unique<EscolhaDaDificuldade>(this);
            break;
        case Scene::SceneType::Battle:
            mScene = std::make_unique<Battle>(this, mSelectedStage);
            break;
        case Scene::SceneType::Semestre:
            mScene = std::make_unique<TelaDoSemestre>(this);
            break;
        case Scene::SceneType::Aprendizado:
            mScene = std::make_unique<EscolhaDoAprendizado>(this);
            break;
        case Scene::SceneType::EscolhaLivre:
            mScene = std::make_unique<EscolhaLivre>(this);
            break;
        case Scene::SceneType::Poderes:
            mScene = std::make_unique<TelaDosPoderes>(this);
            break;
        case Scene::SceneType::Melhorias:
            mScene = std::make_unique<TelaDasMelhorias>(this);
            break;
        case Scene::SceneType::Cosmeticos:
            mScene = std::make_unique<TelaDosCosmeticos>(this);
            break;
        case Scene::SceneType::Atualizacao:
            mScene = std::make_unique<TelaDeAtualizacao>(this);
            break;
        default:
            mScene = std::make_unique<MainMenu>(this);
            break;
    }

    mScene->Load();

}

void Game::InitializeBossFactory() {

    // As fabricas sao registradas por nome, e nao por materia.
    mBossFactory = Chefes::Fabricas(this);
}

IBossFactory *Game::GetFactory(const size_t n) {

    // O indice deixa de significar nada fora da lista de materias, que e o ponto.
    const Materias::Materia* materia = Materias::Carregadas().Por(static_cast<int>(n));
    if (materia == nullptr) return nullptr;

    if (materia->chefe.empty()) return nullptr;   // materia ainda sem chefe

    const auto it = mBossFactory.find(materia->chefe);
    if (it == mBossFactory.end()) {
        // Nome escrito errado no arquivo.
        SDL_Log("GAME: a materia %s pede o chefe \"%s\", que nao existe. Chefes "
                "registrados: salles, ricardo, andre, julio.",
                materia->codigo.c_str(), materia->chefe.c_str());
        return nullptr;
    }

    return it->second.get();
}

Scene::SceneType Game::GetCurrSceneType() const {
    return mScene->GetType();
}

void Game::RequestSceneChange(const Scene::SceneType nextScene) {
    mPendingSceneChange = true;
    mNextScene = nextScene;
}

void Game::AbrirOpcoes() {
    if (mOpcoes) return;
    mOpcoes = std::make_unique<Opcoes>(this);
    mOpcoes->Load();
}

void Game::FecharOpcoes() {
    mOpcoes.reset();
    // O daltonismo mudou: o menu principal se refaz na hora, ja com as imagens corrigidas. As outras telas esperam
    // a proxima troca, para nao perder o que se fazia nelas.
    if (mRecarregarTexturas && mScene && GetCurrSceneType() == Scene::SceneType::MainMenu) {
        RequestSceneChange(Scene::SceneType::MainMenu);
    }
}

bool Game::IsStageUnlocked(const int subject) {

    // As regras vivem em materias.json, nao mais aqui. Na dupla, a materia abre so se estiver aberta para
    // os dois: quem esta mais atras no curso nao joga o que ainda nao liberou.
    std::vector<const Progresso*> progressos;
    for (const Sessao::Dados& s : mSessoes) progressos.push_back(&s.progresso);
    return Materias::Carregadas().DesbloqueadaParaTodos(subject, progressos);
}

std::vector<size_t> Game::FechadaPara(const int subject) const {
    std::vector<size_t> quem;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        if (!Materias::Carregadas().Desbloqueada(subject, mSessoes[i].progresso)) quem.push_back(i);
    }
    return quem;
}

int Game::OptativaParaFestejar() {
    const Materias::Lista& materias = Materias::Carregadas();
    for (int i = 0; i < materias.Quantas(); ++i) {
        const Materias::Materia* m = materias.Por(i);
        // A secreta tem a revelacao dela (SecretaParaRevelar).
        if (!m || !m->optativa || m->secreta || !IsStageUnlocked(i)) continue;
        for (const Sessao::Dados& s : mSessoes) {
            // Quem a comprou quando ela custava horas ja teve a festa.
            const std::set<std::string>& chaves = s.progresso.Atividades();
            if (chaves.count(Materias::ChaveDaAbertura(m->codigo)) == 0 && chaves.count(Materias::ChaveDaCompra(m->codigo)) == 0) {
                return i;
            }
        }
    }
    return -1;
}

void Game::MarcarFestejada(const int subject) {
    const std::string codigo = Materias::Carregadas().CodigoDe(subject);
    if (codigo.empty()) return;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        if (mSessoes[i].progresso.RegistrarAtividade(Materias::ChaveDaAbertura(codigo)) && ProgressoEGravado(i)) {
            GravarFicha(i);
        }
    }
}

int Game::RefazerAsFestas() {
    const Materias::Lista& materias = Materias::Carregadas();
    int refeitas = 0;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        // O Modo Semestre volta a aparecer, para quem ja o abriu.
        bool mudou = mSessoes[i].progresso.EsquecerAtividade(Semestre::kChaveDaRevelacao);
        for (const Materias::Materia& m : materias.materias) {
            // A secreta aberta a mao (F10) fecha junto - e a revelacao volta a acontecer.
            if (m.secreta && mSessoes[i].progresso.EsquecerAtividade(Materias::ChaveDaLiberacao(m.codigo))) {
                mudou = true;
                ++refeitas;
            }
            if (m.secreta && mSessoes[i].progresso.EsquecerAtividade(Materias::ChaveDaRevelacao(m.codigo))) mudou = true;
            if (m.secreta && mSessoes[i].progresso.EsquecerAtividade(Materias::ChaveDoAtalho(m.codigo))) mudou = true;
            if (mSessoes[i].progresso.EsquecerAtividade(Materias::ChaveDaAbertura(m.codigo))) {
                mudou = true;
                ++refeitas;
            }
        }
        if (mudou && ProgressoEGravado(i)) GravarFicha(i);
    }
    SDL_Log("GAME: (dev) %d festa(s) para ver de novo.", refeitas);
    return refeitas;
}

int Game::LiberarSecretas() {
    const Materias::Lista& materias = Materias::Carregadas();
    int abertas = 0;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        bool mudou = false;
        for (const Materias::Materia& m : materias.materias) {
            if (!m.secreta) continue;
            if (mSessoes[i].progresso.RegistrarAtividade(Materias::ChaveDaLiberacao(m.codigo))) {
                mudou = true;
                ++abertas;
            }
        }
        if (mudou && ProgressoEGravado(i)) GravarFicha(i);
    }
    SDL_Log("GAME: (dev) %d materia(s) secreta(s) aberta(s).", abertas);
    return abertas;
}

bool Game::DesfazerAsMelhorias() {
    bool havia = false;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        const HorasDoSemestre::Carteira antes = HorasDe(i);
        const Cosmeticos::Armario armario = ArmarioDe(i);
        if (antes.horas == 0 && antes.niveis.Soma() == 0 && armario.Vazio()) continue;
        havia = true;
        mSessoes[i].progresso.RestaurarCarteiraDoSemestre({});
        mSessoes[i].progresso.RestaurarArmario({});
        if (ProgressoEGravado(i)) GravarFicha(i);
        // O que havia fica no log, para quem quiser devolver a mao na ficha.
        std::string cosmeticos;
        for (const std::string& chave : armario.Tudo()) cosmeticos += (cosmeticos.empty() ? "" : ",") + chave;
        SDL_Log("GAME: (dev) aluno %zu sem as %d hora(s), as melhorias \"%s\" e os cosmeticos \"%s\".", i + 1,
                antes.horas, HorasDoSemestre::Chaves(antes.niveis).c_str(), cosmeticos.c_str());
    }
    return havia;
}

int Game::SecretaParaRevelar() const {
    const Materias::Lista& materias = Materias::Carregadas();
    for (int i = 0; i < materias.Quantas(); ++i) {
        const Materias::Materia* m = materias.Por(i);
        if (!m || !m->secreta || MateriaEscondida(i)) continue;
        const std::string chave = Materias::ChaveDaRevelacao(m->codigo);
        for (const Sessao::Dados& s : mSessoes) {
            if (s.progresso.Atividades().count(chave) == 0) return i;
        }
    }
    return -1;
}

void Game::MarcarRevelada(const int subject) {
    const std::string codigo = Materias::Carregadas().CodigoDe(subject);
    if (codigo.empty()) return;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        if (mSessoes[i].progresso.RegistrarAtividade(Materias::ChaveDaRevelacao(codigo)) && ProgressoEGravado(i)) {
            GravarFicha(i);
        }
    }
}

bool Game::MateriaEscondida(const int subject) const {
    for (const Sessao::Dados& s : mSessoes) {
        if (Materias::Carregadas().Escondida(subject, s.progresso)) return true;
    }
    return false;
}

// Quem esta jogando.

Sessao::Dados& Game::SessaoEntrando() {
    // A posicao 0 existe desde o construtor.
    return mPosicaoEntrando < mSessoes.size() ? mSessoes[mPosicaoEntrando] : mSessoes.front();
}

const std::string& Game::MatriculaDe(const size_t posicao) const {
    return posicao < mSessoes.size() ? mSessoes[posicao].matricula : mSessoes.front().matricula;
}

const Personagens::Aparencia& Game::AparenciaDe(const size_t posicao) const {
    return posicao < mSessoes.size() ? mSessoes[posicao].aparencia : mSessoes.front().aparencia;
}

void Game::AplicarVolumes() {
    if (mAudio) mAudio->DefinirVolumes(Configuracao::FatorDoVolume(mConfiguracao.volumeMusica),
                                       Configuracao::FatorDoVolume(mConfiguracao.volumeEfeitos));
}

void Game::AplicarTelaCheia() {
    // No gabinete a janela e sempre cheia.
    if (!mWindow || mGabinete.arcade) return;
    const bool trocou =
        SDL_SetWindowFullscreen(mWindow, mConfiguracao.telaCheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0u) == 0;
    // O jogo nao usa o mouse: em tela cheia o cursor some, e na janela ele volta.
    SDL_ShowCursor(trocou && mConfiguracao.telaCheia ? SDL_DISABLE : SDL_ENABLE);
}

void Game::DefinirVolumeDaMusica(const int volume) {
    const int v = Configuracao::MoverVolume(volume, 0);
    if (mConfiguracao.volumeMusica == v) return;
    mConfiguracao.volumeMusica = v;
    AplicarVolumes();
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::DefinirVolumeDosEfeitos(const int volume) {
    const int v = Configuracao::MoverVolume(volume, 0);
    if (mConfiguracao.volumeEfeitos == v) return;
    mConfiguracao.volumeEfeitos = v;
    AplicarVolumes();
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::DefinirTelaCheia(const bool cheia) {
    if (mConfiguracao.telaCheia == cheia) return;
    mConfiguracao.telaCheia = cheia;
    AplicarTelaCheia();
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::DefinirDaltonismo(const Daltonismo::Modo modo) {
    if (mConfiguracao.daltonismo == modo) return;
    mConfiguracao.daltonismo = modo;
    Daltonismo::Definir(modo);
    mRecarregarTexturas = true;
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::DefinirMenosFlashes(const bool menos) {
    if (mConfiguracao.menosFlashes == menos) return;
    mConfiguracao.menosFlashes = menos;
    Conforto::Definir(menos);
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::DefinirIdioma(const Idioma::Lingua lingua) {
    if (Idioma::Atual() == lingua) return;
    mConfiguracao.idioma = lingua;
    IdiomaArquivo::Usar(lingua);
    ConfiguracaoArquivo::Gravar(mConfiguracao);
}

void Game::LimparTexturas() {
    // O placeholder e compartilhado por todo caminho que falhou e tem dono proprio.
    for (auto& [path, texture] : mTextureCache) {
        if (texture && texture != mPlaceholderTexture) SDL_DestroyTexture(texture);
    }
    mTextureCache.clear();
}

void Game::DefinirModoDeJogo(const Sessao::Modo modo) {

    mModoDeJogo = modo;
    mPosicaoEntrando = 0;
    mDificuldade = Dificuldade::Nivel::Normal;
    mMateriaEmFoco = -1;

    // As sessoes sao refeitas, e nao ajustadas.
    mSessoes.assign(Sessao::Quantos(modo), Sessao::Dados{});
}

void Game::AvancarEntrada() {

    if (Sessao::Proximo(mModoDeJogo, mPosicaoEntrando) == Sessao::Passo::OutroJogador) {
        ++mPosicaoEntrando;
        RequestSceneChange(Scene::SceneType::Identificacao);
        return;
    }

    // Depois de todos entrarem, a dificuldade - e so entao as fases.
    LevarOCodigoSecreto();
    RequestSceneChange(Scene::SceneType::EscolhaDaDificuldade);
}

void Game::IrParaASelecao() {
    // Quem e novo faz o tutorial de sempre; a dupla em que nenhum dos dois fez o dela, o da dupla -
    // os dois, um depois do outro, na mesma prova (requisitos-coop-2.md, D25).
    const bool novo = mMencoesAntesDaSelecao;
    const bool dupla = PrecisaDoTutorialDaDupla();
    if (novo || dupla) {
        mMencoesAntesDaSelecao = false;
        // A fase tutorial, com o professor generico (Generico.h); dela, o manual.
        const int tutorial = Materias::Carregadas().Tutorial();
        if (tutorial >= 0) {
            mPartesDoTutorial = PartesDoTutorial{novo, dupla};
            mSelectedStage = tutorial;
            RequestSceneChange(Scene::SceneType::Battle);
            return;
        }
        if (novo) {
            mManualDaEntrada = true;
            RequestSceneChange(Scene::SceneType::ComoJogar);
            return;
        }
    }
    RequestSceneChange(Scene::SceneType::StageSelect);
}

bool Game::PrecisaDoTutorialDaDupla() const {
    // So a dupla em que nenhum dos dois ja o fez (Sessao.h). O visitante nao o pede (no gabinete,
    // cada partida de dois visitantes seria um tutorial inteiro), mas o faz junto com o colega.
    return Sessao::PrecisaDoTutorialDaDupla(mSessoes, kTutorialDaDupla);
}

bool Game::TirarManualDaDupla() {
    const bool era = mManualDaDupla;
    mManualDaDupla = false;
    return era;
}

bool Game::PrecisaEscolherOComeco() const {
    if (mPosicaoEntrando >= mSessoes.size()) return false;
    const int primeira = Materias::Carregadas().Primeira();
    return primeira >= 0 && !mSessoes[mPosicaoEntrando].progresso.Aprovado(primeira);
}

void Game::DepoisDoTutorial() {
    // O tutorial da dupla vai para a ficha dos dois, uma vez por matricula (o visitante nao grava) -
    // mesmo abandonado pela pausa, como o de sempre. E o manual abre na pagina da dupla.
    if (mPartesDoTutorial.dupla) {
        for (size_t i = 0; i < mSessoes.size(); ++i) {
            if (mSessoes[i].progresso.RegistrarAtividade(kTutorialDaDupla) && ProgressoEGravado(i)) GravarFicha(i);
        }
        mManualDaDupla = true;
    }
    mPartesDoTutorial = PartesDoTutorial{};
    // A selecao nao abre na materia escondida: o foco volta ao comeco da grade.
    mSelectedStage = 0;
    mMateriaEmFoco = -1;
    mManualDaEntrada = true;
    RequestSceneChange(Scene::SceneType::ComoJogar);
}

bool Game::TirarManualDaEntrada() {
    const bool era = mManualDaEntrada;
    mManualDaEntrada = false;
    return era;
}

void Game::LevarOCodigoSecreto() {
    if (!mCodigoSecreto) return;
    mCodigoSecreto = false;
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        bool mudou = false;
        for (const Materias::Materia& m : Materias::Carregadas().materias) {
            if (m.secreta && !m.atalho.empty() && mSessoes[i].progresso.RegistrarAtividade(Materias::ChaveDoAtalho(m.codigo))) {
                mudou = true;
            }
        }
        if (mudou && ProgressoEGravado(i)) GravarFicha(i);
    }
    SDL_Log("GAME: o codigo secreto foi para a ficha de %zu aluno(s).", mSessoes.size());
}

void Game::CancelarEntrada() {
    mEditandoPersonagem = false;
    mMencoesAntesDaSelecao = false;
    DefinirModoDeJogo(Sessao::Modo::Um);
}

void Game::VoltarDaMatricula() {
    if (Sessao::VoltarDaMatricula(mPosicaoEntrando) == Sessao::Volta::Menu || mPosicaoEntrando >= mSessoes.size()) {
        CancelarEntrada();
        RequestSceneChange(Scene::SceneType::MainMenu);
        return;
    }
    // A matricula que este jogador ja tivesse posto (e voltado dela) nao fica presa na sessao: ela
    // recusaria o jogador 1, se ele a digitasse (Sessao::JaEstaEmUso).
    mSessoes[mPosicaoEntrando] = Sessao::Dados{};
    --mPosicaoEntrando;
    SDL_Log("GAME: o jogador %zu voltou; a vez e do jogador %zu de novo.", mPosicaoEntrando + 2, mPosicaoEntrando + 1);
    RequestSceneChange(PrecisaEscolherOComeco() ? Scene::SceneType::EscolhaDoComeco : Scene::SceneType::Identificacao);
}

bool Game::Formado(const size_t posicao) const {
    if (posicao >= mSessoes.size()) return false;
    const Personagens::Formatura& f = Personagens::Carregado().formatura;
    if (!f.Existe()) return false;
    const int materia = Materias::Carregadas().IndiceDe(f.materia);
    return materia >= 0 && mSessoes[posicao].progresso.Aprovado(materia);
}

void Game::EditarPersonagem(const size_t posicao, const Scene::SceneType voltarPara) {
    if (posicao >= mSessoes.size()) return;
    mVoltarDaEdicao = voltarPara;
    mPosicaoAntesDaEdicao = mPosicaoEntrando;
    mPosicaoEntrando = posicao;
    mEditandoPersonagem = true;
    RequestSceneChange(Scene::SceneType::CriacaoDePersonagem);
}

void Game::TerminarEdicaoDePersonagem() {
    mPosicaoEntrando = mPosicaoAntesDaEdicao;
    mEditandoPersonagem = false;
    RequestSceneChange(mVoltarDaEdicao);
}

float Game::RecordeDaPartida(const int materia) const {
    return ProgressoDoMapa().Recorde(materia, ModoDoRecorde(), NivelDeDificuldade()).nota;
}

float Game::ExtraDoRecordeDaPartida(const int materia) const {
    return ProgressoDoMapa().Recorde(materia, ModoDoRecorde(), NivelDeDificuldade()).extra;
}

std::vector<std::string> Game::RegistrarAtividades(const size_t posicao, const std::vector<std::string>& chaves) {
    std::vector<std::string> novas;
    if (posicao >= mSessoes.size()) return novas;
    for (const std::string& chave : chaves) {
        if (mSessoes[posicao].progresso.RegistrarAtividade(chave)) novas.push_back(chave);
    }
    return novas;
}

void Game::RegistrarNota(const int subject, const float nota, const float extra) {

    // A mesma nota na ficha de cada um.
    const std::string quando = Relogio::Agora();
    bool gravouAlguma = false;

    // Quem decide o registro e o modo, e nao a nota.
    const bool emDupla = QuantosJogadores() > 1;

    for (size_t quem = 0; quem < mSessoes.size(); ++quem) {

        if (emDupla) {
            mSessoes[quem].progresso.RegistrarNotaDeDupla(
                subject, nota, NivelDeDificuldade(), Sessao::ParceiroDe(mSessoes, quem), quando, extra);
        }
        else {
            mSessoes[quem].progresso.RegistrarNota(subject, nota, NivelDeDificuldade(), quando, extra);
        }

        // Aprovado na materia que pede orientador: o professor que orientou entra no curriculo.
        const Materias::Materia* m = Materias::Carregadas().Por(subject);
        if (m && m->orientacao && mOrientador >= 0 && nota >= Progresso::kNotaDeAprovacao) {
            mSessoes[quem].progresso.RegistrarOrientacao(mOrientador);
        }

        // A ficha vai para o disco aqui, e nao em quem chama.
        if (!ProgressoEGravado(quem)) continue;

        if (GravarFicha(quem)) {
            gravouAlguma = true;
        }
        else {
            // Nao derruba a batalha nem avisa em tela: o aluno acabou de jogar e o que ele quer e ver a nota.
            SDL_Log("GAME: nao consegui gravar a ficha da matricula %s. A nota desta "
                    "batalha vale para esta sessao, mas nao foi para o disco.",
                    mSessoes[quem].matricula.c_str());
        }
    }

    // A planilha do professor e regravada uma vez, e nao uma por aluno.
    if (gravouAlguma) Exportacao::Regravar(Materias::Carregadas());
}

// ---- O Modo Semestre ----

namespace {
    /// Um codigo sorteado para o semestre nos dados gerais. A semente dele nao serve: ela esta no tentativas.csv,
    /// ao lado da matricula.
    std::string NovoCodigoDoDiario() {
        char codigo[20];
        std::snprintf(codigo, sizeof(codigo), "%08x%08x", static_cast<unsigned>(Variacao::SementeNova()),
                      static_cast<unsigned>(Variacao::SementeNova()));
        return codigo;
    }
}

bool Game::SemestreLiberado() const {
    std::vector<const Progresso*> alunos;
    for (const auto& sessao : mSessoes) alunos.push_back(&sessao.progresso);
    return Semestre::Liberado(Materias::Carregadas(), alunos);
}

bool Game::SemestreENovidade() const {
    return std::none_of(mSessoes.begin(), mSessoes.end(), [this](const Sessao::Dados& sessao) {
        return sessao.progresso.MelhorSemestre(ModoDoRecorde()).has_value();
    });
}

bool Game::SemestreParaRevelar() const {
    return std::any_of(mSessoes.begin(), mSessoes.end(), [](const Sessao::Dados& sessao) {
        return Semestre::FaltaRevelar(Materias::Carregadas(), sessao.progresso);
    });
}

void Game::MarcarSemestreRevelado() {
    for (size_t i = 0; i < mSessoes.size(); ++i) {
        if (!Semestre::FaltaRevelar(Materias::Carregadas(), mSessoes[i].progresso)) continue;
        mSessoes[i].progresso.RegistrarAtividade(Semestre::kChaveDaRevelacao);
        if (ProgressoEGravado(i)) GravarFicha(i);
    }
}

bool Game::ComecarSemestre(const std::uint32_t semente) {
    std::vector<Semestre::Prova> provas = Semestre::Plano(Semestre::Carregadas(), semente);
    if (provas.empty()) {
        SDL_Log("SEMESTRE: as regras tem problema (Assets/semestre.json); o modo nao comeca.");
        return false;
    }
    std::vector<std::string> codigos;
    for (const Semestre::Prova& p : provas) codigos.push_back(Materias::Carregadas().CodigoDe(p.materia));

    // Na simulacao, cada aluno pode ja comecar sabendo alguma coisa (--aprendizados): para fotografar e
    // medir um poder sem jogar as provas antes dele. "piloto": o que o piloto do rodizio teria juntado
    // ate a --etapa, passando em todas as de antes (requisitos-semestre.md, S10); "montador": o mesmo,
    // com o piloto que monta build (S12).
    const Semestre::Regras& regras = Semestre::Carregadas();
    // A etapa depois da ultima e a prova final, para quem quer que seja.
    const int regulares = static_cast<int>(provas.size());
    const int etapa = std::clamp(mSimulacao.etapa, 0, regulares + (regras.aFinal.Existe() ? 1 : 0));
    std::vector<Aprendizados::Caderno> cadernos;
    for (size_t quem = 0; quem < QuantosJogadores(); ++quem) {
        const std::string pedido = mSimulacao.CadernoDe(quem);
        if (pedido == "piloto" || pedido == "montador") {
            // O piloto que monta build (S12) fica com a carta da classe que ele mais tem.
            const auto escolha = pedido == "montador" ? Semestre::Escolha::Montador : Semestre::Escolha::Rodizio;
            cadernos.push_back(Semestre::CadernoDoPiloto(codigos, std::max(0, etapa - 1), semente, escolha, quem));
            continue;
        }
        std::vector<std::string> desconhecidas;
        cadernos.push_back(Aprendizados::LerChaves(pedido, &desconhecidas));
        for (const std::string& chave : desconhecidas) {
            SDL_Log("SEMESTRE: --aprendizados: nao ha aprendizado '%s'.", chave.c_str());
        }
    }
    for (const Sessao::Dados& sessao : mSessoes) {
        const HorasDoSemestre::Niveis& niveis = sessao.progresso.CarteiraDoSemestre().niveis;
        if (niveis.Soma() > 0) SDL_Log("SEMESTRE: com as melhorias %s", HorasDoSemestre::Chaves(niveis).c_str());
    }
    PorEmJogo(Semestre::Andamento(std::move(provas), std::move(cadernos), MelhoriasEmJogo()), semente,
              ModoDoRecorde() == Progresso::Modo::Dupla ? regras.sequenciaDaDupla : regras.sequencia);
    if (mDiario.Ligado()) mDiario.Comecou(NovoCodigoDoDiario(), *mSemestre, mSequenciaDoSemestre);
    // --etapa: as provas de antes ficam aprovadas, raspando, e o que se escolheu nelas ja esta no caderno.
    for (int k = 1; k < etapa; ++k) {
        mSemestre->Registrar(Progresso::kNotaDeAprovacao);
        for (size_t quem = 0; quem < mSemestre->Alunos(); ++quem) mSemestre->PularEscolha(quem);
    }
    if (etapa > regulares && mSemestre->AbrirAFinal(Semestre::DaFinal(regras))) {
        mAbrirAFinal = true;
        // O piloto luta com o caderno pedido, que a linha ETAPA escreve; quem joga escolhe.
        for (size_t quem = 0; quem < mSemestre->Alunos() && mSimulacao.piloto != Simulacao::Piloto::Nenhum; ++quem) mSemestre->PularEscolha(quem);
    }

    std::string plano;
    for (const Semestre::Prova& p : mSemestre->Provas()) {
        if (!plano.empty()) plano += ", ";
        plano += Materias::Carregadas().CodigoDe(p.materia) + " " + Dificuldade::Chave(p.nivel);
        if (p.agravante > 0) plano += " +" + std::to_string(p.agravante);
        if (p.fasesExtras > 0) plano += " (" + std::to_string(p.fasesExtras) + " a mais)";
        if (p.aperto > 0) plano += " aperto " + std::to_string(p.aperto);
    }
    SDL_Log("SEMESTRE: semente %u: %s", semente, plano.c_str());

    // A medida de uma etapa (Ferramentas/linha-de-base-semestre.sh) diz o que mediu: a prova e o caderno,
    // escrito como o --aprendizados que o refaz.
    if (const Semestre::Prova* p = etapa > 0 ? mSemestre->Atual() : nullptr) {
        std::string chaves;
        for (size_t quem = 0; quem < mSemestre->Alunos(); ++quem) {
            const std::string dele = Aprendizados::Chaves(mSemestre->Caderno(quem));
            chaves += (quem > 0 ? ";" : "") + (dele.empty() ? "-" : dele);
        }
        std::string aMais = p->fasesExtras > 0 ? " fasesExtras=" + std::to_string(p->fasesExtras) : "";
        if (p->aperto > 0) aMais += " aperto=" + std::to_string(p->aperto);
        std::printf("ETAPA %d materia=%s nivel=%s agravante=%d%s aprendizados=%s\n", etapa,
                    Materias::Carregadas().CodigoDe(p->materia).c_str(), Dificuldade::Chave(p->nivel), p->agravante,
                    aMais.c_str(), chaves.c_str());
        std::fflush(stdout);
    }
    return true;
}

void Game::PorEmJogo(Semestre::Andamento a, const std::uint32_t semente, const int sequencia) {
    if (!mSemestre) mNivelAntesDoSemestre = mDificuldade;
    mSemestre.emplace(std::move(a));
    mSementeDoSemestre = semente;
    mSequenciaDoSemestre = sequencia;
    mSemestreGuardado = false;
    mNotaSubstituida.reset();
    mFimDoSemestreRegistrado = false;
    mFrasesDoFimDoSemestre.clear();
    mHorasDoFimDoSemestre = 0;
    mHorasPerdidas = 0;
    // O guardado com ela por fazer: quem volta a ve chegar de novo. A substitutiva dela tem a sua chegada.
    mAbrirAFinal = mSemestre->NaFinal() && !mSemestre->NaSubstitutiva();
}

std::vector<std::string> Game::MatriculasEmJogo() const {
    std::vector<std::string> matriculas;
    for (size_t quem = 0; quem < QuantosJogadores(); ++quem) matriculas.push_back(MatriculaDe(quem));
    return matriculas;
}

bool Game::GuardarSemestre() {
    if (!mSemestre || mSemestre->Acabou()) return false;
    mSemestreGuardado = GravarSemestre(false);
    return mSemestreGuardado;
}

bool Game::GravarSemestre(const bool naLuta) const {
    return SemestreGuardadoArquivo::Gravar(
        {mSementeDoSemestre, mSequenciaDoSemestre, MatriculasEmJogo(), mSemestre->Tirar(), mDiario.Codigo(), naLuta});
}

void Game::EsquecerSemestreGuardado() {
    mSemestreGuardado = false;
    SemestreGuardadoArquivo::Apagar(MatriculasEmJogo());
}

std::optional<Game::ProvaGuardada> Game::SemestreParaContinuar() const {
    const auto guardado = SemestreGuardadoArquivo::Carregar(MatriculasEmJogo());
    if (!guardado) return std::nullopt;
    return ProvaGuardada{static_cast<int>(guardado->retrato.notas.size()) + 1,
                         static_cast<int>(guardado->retrato.provas.size()), guardado->retrato.provas.back().aFinal, guardado->naLuta};
}

bool Game::ContinuarSemestre() {
    const auto guardado = SemestreGuardadoArquivo::Carregar(MatriculasEmJogo());
    if (!guardado) return false;
    PorEmJogo(Semestre::Andamento::De(guardado->retrato), guardado->semente, guardado->sequencia);
    mSemestreGuardado = true;
    if (!guardado->registro.empty()) mDiario.Continuou(guardado->registro, *mSemestre, mSequenciaDoSemestre);
    else if (mDiario.Ligado()) mDiario.Comecou(NovoCodigoDoDiario(), *mSemestre, mSequenciaDoSemestre);
    SDL_Log("SEMESTRE: semente %u, de volta a prova %d", mSementeDoSemestre, mSemestre->Feitas() + 1);
    // O jogo fechou no meio da prova final: foi uma desistencia, e a tela mostra o fim.
    if (guardado->naLuta) TrancarSemestre();
    return true;
}

bool Game::FocoDoPiloto() const {
    return mSimulacao.FocoDoPiloto(mQuadro);
}

bool Game::PilotoNoFoco() const {
    return Simulacao::NoCicloDoFoco(mQuadro, mSimulacao.passo, Simulacao::kSeguraOFoco, Simulacao::kSoltaOFoco);
}

std::uint32_t Game::SementeDaProvaDoSemestre() const {
    if (!mSemestre) return Semestre::SementeDaProva(mSementeDoSemestre, 0);
    return Semestre::SementeDaProva(mSementeDoSemestre, mSemestre->Feitas(), mSemestre->NaSubstitutiva());
}

void Game::IrParaAProvaDoSemestre() {
    const Semestre::Prova* prova = mSemestre ? mSemestre->Atual() : nullptr;
    if (!prova) {
        RequestSceneChange(Scene::SceneType::Semestre);
        return;
    }
    // Da prova em diante nao ha volta: quem sai no meio dela nao a refaz.
    EsquecerSemestreGuardado();
    if (prova->aFinal) GravarSemestre(true);
    mSelectedStage = prova->materia;
    mOrientador = -1;
    mDificuldade = prova->nivel;
    mDiario.EntrouNaProva(*mSemestre, Materias::Carregadas());
    RequestSceneChange(Scene::SceneType::Battle);
}

int Game::RegistrarNotaDoSemestre(const float nota, const std::vector<int>& estrelas) {
    if (!mSemestre) return 0;
    const int prova = mSemestre->Feitas() + 1;
    const std::optional<Semestre::Prova> feita = mSemestre->Atual() ? std::optional(*mSemestre->Atual()) : std::nullopt;
    if (!mSemestre->Registrar(nota)) {
        mNotaSubstituida = nota;
        // A final ficou no disco durante a luta, e agora a que se deve e a substitutiva dela.
        if (feita && feita->aFinal) GravarSemestre(false);
        if (feita) mDiario.TirouNota(*feita, prova, nota, false, 0, Materias::Carregadas());
        SDL_Log("SEMESTRE: prova %d, nota %.2f; a Prova Substitutiva a refaz", prova, static_cast<double>(nota));
        return 0;
    }
    if (feita && feita->aFinal) EsquecerSemestreGuardado();
    for (size_t quem = 0; quem < estrelas.size(); ++quem) mSemestre->GuardarEstrelas(estrelas[quem], quem);
    SDL_Log("SEMESTRE: prova %d, nota %.2f; %d aprovada(s), CR %.2f%s", prova, static_cast<double>(nota),
            mSemestre->Aprovadas(), static_cast<double>(mSemestre->CR()), mSemestre->Acabou() ? ", acabou" : "");

    // As horas entram a cada prova, e nao so no fim: quem larga o semestre no meio fica com as das que fez.
    const int horas = HorasDoSemestre::DaProva(Semestre::Carregadas().horas, prova - 1, nota);
    CreditarHoras(horas);
    if (feita) mDiario.TirouNota(*feita, prova, nota, true, horas, Materias::Carregadas());
    if (mSemestre->PassouNaFinal()) RegistrarAFinal();
    // Antes do fim: com a prova final aberta, o semestre ainda nao acabou.
    OferecerAFinal();
    RegistrarFimDoSemestre();
    SairSeOSemestreAcabou();
    return horas - mHorasPerdidas;
}

void Game::OferecerAFinal() {
    const Semestre::Regras& regras = Semestre::Carregadas();
    bool abre = false;
    for (size_t quem = 0; quem < std::min(mSessoes.size(), mSemestre->Alunos()); ++quem) {
        abre = abre || Semestre::AbreAFinal(regras, mSessoes[quem].progresso, mSemestre->Melhorias(quem));
    }
    if (!abre || !mSemestre->AbrirAFinal(Semestre::DaFinal(regras))) return;
    mAbrirAFinal = true;
    SDL_Log("SEMESTRE: a prova final abriu: %s", Materias::Carregadas().CodigoDe(regras.aFinal.materia).c_str());
}

void Game::AceitarAFinal() {
    if (mSemestre && mSemestre->EscolhaPendente()) RequestSceneChange(Scene::SceneType::EscolhaLivre);
    else IrParaAProvaDoSemestre();
}

void Game::CalarAMusicaDasTelas() { mMusicaDasTelas->Calar(); }

void Game::TocarAProvaGamer() { mMusicaDasTelas->TocarAProvaGamer(); }

void Game::RecusarAFinal() {
    if (!mSemestre || !mSemestre->NaFinal()) return;
    EsquecerSemestreGuardado();
    mSemestre->RecusarAFinal();
    SDL_Log("SEMESTRE: a prova final ficou para outro semestre.");
    RegistrarFimDoSemestre();
    SairSeOSemestreAcabou();
}

void Game::RegistrarAFinal() {
    if (mSimulacao.Ativa()) return;
    for (size_t quem = 0; quem < mSessoes.size(); ++quem) {
        if (!mSessoes[quem].progresso.RegistrarAtividade(Semestre::kChaveDaFinal) || !ProgressoEGravado(quem)) continue;
        if (!GravarFicha(quem)) {
            SDL_Log("SEMESTRE: nao consegui gravar a prova final na ficha de %s.", mSessoes[quem].matricula.c_str());
        }
    }
}

void Game::CreditarHoras(const int horas) {
    if (horas == 0) return;
    for (size_t quem = 0; quem < mSessoes.size(); ++quem) {
        HorasDoSemestre::Carteira carteira = HorasDe(quem);
        carteira.horas = std::max(0, carteira.horas + horas);
        mSessoes[quem].progresso.RestaurarCarteiraDoSemestre(carteira);
        if (mSimulacao.Ativa() || !ProgressoEGravado(quem)) continue;
        if (!GravarFicha(quem)) {
            SDL_Log("SEMESTRE: nao consegui gravar as horas na ficha de %s.", mSessoes[quem].matricula.c_str());
        }
    }
}

Game::SorteioDaEscolha Game::DaEscolhaDoSemestre(const size_t quem) const {
    // O sorteio da escolha e preso na semente do semestre, na prova que a deu (a ultima feita) e no aluno.
    const int etapa = mSemestre->Feitas() - 1;
    std::vector<std::string> codigos;
    for (const Semestre::Prova& p : mSemestre->Provas()) codigos.push_back(Materias::Carregadas().CodigoDe(p.materia));
    const std::vector<std::string> aFrente = Semestre::MateriasAFrente(codigos, etapa);
    if (mSemestre->EscolhaDoVeterano(quem)) {
        // A de antes da primeira prova: cada poder de uma materia que nao cai no semestre.
        const std::vector<std::string> cursadas = Semestre::MateriasDoVeterano(codigos, mSementeDoSemestre, quem);
        const int poder = mSemestre->PoderesDoVeterano(quem);
        const bool ha = poder < static_cast<int>(cursadas.size());
        return {ha ? cursadas[static_cast<size_t>(poder)] : "", Semestre::SementeDoVeterano(mSementeDoSemestre, poder, quem),
                aFrente, mSemestre->Melhorias(quem).cartas};
    }
    const Semestre::Prova* prova = mSemestre->ProvaDaEscolha();
    const std::string codigo = prova ? Materias::Carregadas().CodigoDe(prova->materia) : std::string();
    return {codigo, Semestre::SementeDaEscolha(mSementeDoSemestre, etapa, quem), aFrente};
}

std::vector<Aprendizados::Id> Game::CartasDoSemestre(const size_t quem) const {
    if (!mSemestre || !mSemestre->EscolhaPendente(quem)) return {};
    const SorteioDaEscolha s = DaEscolhaDoSemestre(quem);
    return Aprendizados::Cartas(mSemestre->Caderno(quem), s.materia, s.semente, s.aFrente, s.quantas,
                                mSemestre->DoParceiro(quem));
}

std::optional<Aprendizados::Id> Game::CartaDaTrocaDoSemestre(const std::vector<Aprendizados::Id>& naMesa,
                                                             const size_t quem) const {
    if (!mSemestre || mSemestre->Trocas(quem) <= 0) return std::nullopt;
    const SorteioDaEscolha s = DaEscolhaDoSemestre(quem);
    return Aprendizados::CartaDaTroca(mSemestre->Caderno(quem), s.materia,
                                      Semestre::SementeDaTroca(s.semente, mSemestre->Trocas(quem)), naMesa, s.aFrente,
                                      mSemestre->DoParceiro(quem));
}

std::optional<Aprendizados::Id> Game::TrocarCartaDoSemestre(const std::vector<Aprendizados::Id>& naMesa, const size_t quem) {
    const std::optional<Aprendizados::Id> nova = CartaDaTrocaDoSemestre(naMesa, quem);
    if (!nova) return std::nullopt;
    mSemestre->Trocar(quem);
    mDiario.Trocou(*mSemestre, quem, naMesa, *nova);
    SDL_Log("SEMESTRE: trocou uma carta por %s%s", Aprendizados::Da(*nova).chave.c_str(), quem > 0 ? " (aluno 2)" : "");
    return nova;
}

void Game::AprenderNoSemestre(const Aprendizados::Id id, const std::vector<Aprendizados::Id>& naMesa, const size_t quem) {
    if (!mSemestre || !mSemestre->EscolhaPendente(quem)) return;
    mDiario.VaiAprender(*mSemestre, quem, naMesa, id);
    mSemestre->Escolher(id, quem);
    SDL_Log("SEMESTRE: aprendeu %s%s", Aprendizados::Da(id).chave.c_str(), quem > 0 ? " (aluno 2)" : "");
}

void Game::RecusarNoSemestre(const std::vector<Aprendizados::Id>& naMesa, const size_t quem) {
    if (!mSemestre || !mSemestre->EscolhaPendente(quem)) return;
    mDiario.VaiRecusar(*mSemestre, quem, naMesa);
    mSemestre->PularEscolha(quem);
    SDL_Log("SEMESTRE: recusou as cartas%s", quem > 0 ? " (aluno 2)" : "");
}

Scene::SceneType Game::CenaDoSemestre() {
    // A escolha de antes da prova final e outra, e so vem depois de aceita (AceitarAFinal).
    if (mSemestre && mSemestre->NaFinal()) return Scene::SceneType::Semestre;
    bool escolhe = false;
    for (size_t quem = 0; mSemestre && quem < mSemestre->Alunos(); ++quem) {
        if (!mSemestre->EscolhaPendente(quem)) continue;
        // A materia ainda nao tem aprendizado: nao ha o que escolher, e o semestre segue.
        if (CartasDoSemestre(quem).empty()) mSemestre->PularEscolha(quem);
        else escolhe = true;
    }
    return escolhe ? Scene::SceneType::Aprendizado : Scene::SceneType::Semestre;
}

void Game::SeguirNoSemestre() {
    if (mSemestre) mSemestre->PorMelhorias(MelhoriasEmJogo());
    RequestSceneChange(CenaDoSemestre());
}

void Game::TrancarSemestre() {
    if (!mSemestre) return;
    EsquecerSemestreGuardado();
    mSemestre->Trancar();
    SDL_Log("SEMESTRE: trancado depois de %d prova(s).", mSemestre->Feitas());
    RegistrarFimDoSemestre();
    SairSeOSemestreAcabou();
}

void Game::RegistrarFimDoSemestre() {
    if (!mSemestre || !mSemestre->Acabou() || mFimDoSemestreRegistrado) return;
    mFimDoSemestreRegistrado = true;
    mDiario.Acabou(*mSemestre);
    // O semestre trancado antes da primeira prova nao e um semestre.
    if (mSemestre->Feitas() == 0) return;

    // As horas ja entraram, uma prova de cada vez (RegistrarNotaDoSemestre): aqui, so a soma, para a tela do fim - e as
    // que a derrota na prova final leva.
    const HorasDoSemestre::Tabela& horas = Semestre::Carregadas().horas;
    const int perdidas = mSemestre->PerdeuNaFinal() ? HorasDoSemestre::Perdidas(horas, mSemestre->Notas()) : 0;
    // Quem ja gastou o que tinha nao fica devendo, e a tela diz o que saiu de verdade.
    mHorasPerdidas = 0;
    for (size_t quem = 0; quem < mSessoes.size(); ++quem) mHorasPerdidas = std::max(mHorasPerdidas, std::min(perdidas, HorasDe(quem).horas));
    mHorasDoFimDoSemestre = HorasDoSemestre::DoSemestre(horas, mSemestre->Notas()) - mHorasPerdidas;
    CreditarHoras(-perdidas);
    // So vai para a ficha de quem tem uma, e nunca da simulacao: o placar e de gente jogando.
    if (mSimulacao.Ativa()) return;

    RecordeDoSemestre::Marca marca;
    marca.provas = std::min(mSemestre->Feitas(), mSemestre->Regulares());
    marca.aprovadas = mSemestre->Aprovadas();
    marca.cr = mSemestre->CR();
    marca.concluido = mSemestre->Concluido();
    marca.quando = Relogio::Agora();
    marca.sequencia = mSequenciaDoSemestre;

    // Em dupla as provas e o CR sao dos dois; o caderno, o recorde e as mencoes, de cada um.
    mFrasesDoFimDoSemestre.assign(mSessoes.size(), "");
    for (size_t quem = 0; quem < mSessoes.size(); ++quem) {
        if (!ProgressoEGravado(quem)) continue;
        marca.aprendizados = Aprendizados::Chaves(mSemestre->Caderno(quem));
        marca.parceiro = Sessao::ParceiroDe(mSessoes, quem);

        Progresso& progresso = mSessoes[quem].progresso;
        const bool recorde = progresso.RegistrarSemestre(marca, ModoDoRecorde());
        int cosmeticos = 0, naPersonagem = 0;
        for (const Cosmeticos::Lugar lugar : Cosmeticos::kLugares) {
            if (!CosmeticoDe(quem, lugar)) continue;
            ++cosmeticos;
            if (Cosmeticos::NaPersonagem(lugar)) ++naPersonagem;
        }
        const std::vector<RecordeDoSemestre::Mencao> novas =
            progresso.RegistrarMencoes(marca, Semestre::JeitoDe(*mSemestre, quem, cosmeticos, naPersonagem));
        mFrasesDoFimDoSemestre[quem] = RecordeDoSemestre::FraseDoFim(recorde, novas);
        SDL_Log("SEMESTRE: %d de %d, CR %.2f%s; %zu mencao(oes) nova(s); %d hora(s) complementar(es).", marca.aprovadas,
                marca.provas, static_cast<double>(marca.cr), recorde ? ", recorde novo" : "", novas.size(), mHorasDoFimDoSemestre);
        if (!GravarFicha(quem)) {
            SDL_Log("SEMESTRE: nao consegui gravar o semestre na ficha de %s.", mSessoes[quem].matricula.c_str());
        }
    }
}

std::vector<HorasDoSemestre::Efeitos> Game::MelhoriasEmJogo() const {
    std::vector<HorasDoSemestre::Efeitos> melhorias;
    for (const Sessao::Dados& sessao : mSessoes) {
        melhorias.push_back(HorasDoSemestre::EfeitosDe(Semestre::Carregadas().horas, sessao.progresso.CarteiraDoSemestre().niveis));
    }
    return melhorias;
}

const HorasDoSemestre::Carteira& Game::HorasDe(const std::size_t quem) const {
    static const HorasDoSemestre::Carteira kNenhuma;
    return quem < mSessoes.size() ? mSessoes[quem].progresso.CarteiraDoSemestre() : kNenhuma;
}

int Game::ComprarMelhoria(const HorasDoSemestre::Melhoria m, const std::size_t quem) {
    if (quem >= mSessoes.size()) return 0;
    HorasDoSemestre::Carteira carteira = HorasDe(quem);
    const int preco = HorasDoSemestre::Comprar(Semestre::Carregadas().horas, carteira, m);
    if (preco == 0) return 0;
    mSessoes[quem].progresso.RestaurarCarteiraDoSemestre(carteira);
    mDiario.ComprouMelhoria(quem, mSessoes.size() > 1, m, carteira.niveis.De(m), preco);
    SDL_Log("SEMESTRE: %s no nivel %d, por %d hora(s); sobraram %d.", HorasDoSemestre::Chave(m), carteira.niveis.De(m), preco,
            carteira.horas);
    if (ProgressoEGravado(quem) && !GravarFicha(quem)) {
        SDL_Log("SEMESTRE: nao consegui gravar a compra na ficha de %s.", mSessoes[quem].matricula.c_str());
    }
    return preco;
}

const Cosmeticos::Armario& Game::ArmarioDe(const std::size_t quem) const {
    static const Cosmeticos::Armario kNenhum;
    return quem < mSessoes.size() ? mSessoes[quem].progresso.ArmarioDeCosmeticos() : kNenhum;
}

const Cosmeticos::Item* Game::CosmeticoDe(const std::size_t quem, const Cosmeticos::Lugar lugar) const {
    const std::string& chave = ArmarioDe(quem).Usando(lugar);
    if (chave.empty()) return nullptr;
    const Cosmeticos::Item* item = Cosmeticos::Carregados().Por(chave);
    return item && item->lugar == lugar ? item : nullptr;
}

bool Game::AlternarBroche(const RecordeDoSemestre::Mencao m, const std::size_t quem) {
    if (quem >= mSessoes.size() || !mSessoes[quem].progresso.AlternarBroche(m)) return false;
    if (ProgressoEGravado(quem) && !GravarFicha(quem)) {
        SDL_Log("BROCHES: nao consegui gravar o broche na ficha de %s.", mSessoes[quem].matricula.c_str());
    }
    return true;
}

int Game::ComprarCosmetico(const Cosmeticos::Item& item, const std::size_t quem) {
    if (quem >= mSessoes.size()) return 0;
    HorasDoSemestre::Carteira carteira = HorasDe(quem);
    Cosmeticos::Armario armario = ArmarioDe(quem);
    const int preco = Cosmeticos::Comprar(item, carteira.horas, armario);
    if (preco == 0) return 0;
    mSessoes[quem].progresso.RestaurarCarteiraDoSemestre(carteira);
    mSessoes[quem].progresso.RestaurarArmario(std::move(armario));
    mDiario.ComprouCosmetico(quem, mSessoes.size() > 1, item, preco);
    SDL_Log("COSMETICOS: %s, por %d hora(s); sobraram %d.", item.chave.c_str(), preco, carteira.horas);
    if (ProgressoEGravado(quem) && !GravarFicha(quem)) {
        SDL_Log("COSMETICOS: nao consegui gravar a compra na ficha de %s.", mSessoes[quem].matricula.c_str());
    }
    return preco;
}

bool Game::AlternarCosmetico(const Cosmeticos::Item& item, const std::size_t quem) {
    if (quem >= mSessoes.size()) return false;
    Cosmeticos::Armario armario = ArmarioDe(quem);
    if (!Cosmeticos::Alternar(item, armario)) return false;
    mSessoes[quem].progresso.RestaurarArmario(std::move(armario));
    if (ProgressoEGravado(quem) && !GravarFicha(quem)) {
        SDL_Log("COSMETICOS: nao consegui gravar a troca na ficha de %s.", mSessoes[quem].matricula.c_str());
    }
    return true;
}

void Game::DarAsHorasDaSimulacao() {
    for (size_t quem = 0; quem < mSessoes.size(); ++quem) {
        std::vector<std::string> desconhecidas;
        HorasDoSemestre::Carteira carteira;
        carteira.horas = mSimulacao.horas;
        carteira.niveis = HorasDoSemestre::LerChaves(mSimulacao.MelhoriasDe(quem), &desconhecidas);
        for (const std::string& d : desconhecidas) SDL_Log("SEMESTRE: --melhorias: nao ha a melhoria '%s'.", d.c_str());
        desconhecidas.clear();
        mSessoes[quem].progresso.RestaurarArmario(
            Cosmeticos::LerChaves(Cosmeticos::Carregados(), mSimulacao.CosmeticosDe(quem), &desconhecidas));
        for (const std::string& d : desconhecidas) SDL_Log("COSMETICOS: --cosmeticos: nao ha o '%s'.", d.c_str());
        mSessoes[quem].progresso.RestaurarCarteiraDoSemestre(carteira);
    }
}

void Game::SairSeOSemestreAcabou() const {
    // A simulacao com --sair-no-fim mede o semestre inteiro: a linha do fim, e sai (como a
    // RelatorioDaSimulacao faz com a luta).
    if (!mSemestre || !mSemestre->Acabou() || !mSimulacao.sairNoFim) return;
    std::printf("SEMESTRE provas=%d aprovadas=%d cr=%.4f concluido=%d trancado=%d", mSemestre->Feitas(),
                mSemestre->Aprovadas(), static_cast<double>(mSemestre->CR()), mSemestre->Concluido() ? 1 : 0,
                mSemestre->Trancado() ? 1 : 0);
    if (mSemestre->TemAFinal()) std::printf(" final=%d", mSemestre->PassouNaFinal() ? 1 : 0);
    std::printf("\n");
    std::fflush(stdout);
    std::exit(0);
}

void Game::SairDoSemestre() {
    if (!mSemestre) return;
    mSemestre.reset();
    mDiario.Saiu();
    mSemestreGuardado = false;   // o do disco fica, para continuar
    mDificuldade = mNivelAntesDoSemestre;
}

void Game::VoltarAoModoSemestre() {
    mVoltandoAoModoSemestre = true;
    RequestSceneChange(Scene::SceneType::EscolhaDaDificuldade);
}

void Game::SairDaLojaDasHoras() {
    if (mSemestre) SeguirNoSemestre();
    else VoltarAoModoSemestre();
}

bool Game::TirarVoltaAoModoSemestre() {
    const bool era = mVoltandoAoModoSemestre;
    mVoltandoAoModoSemestre = false;
    return era;
}

bool Game::GravarFicha(const size_t posicao) {

    if (posicao >= mSessoes.size()) return false;

    // Um so lugar monta a ficha a partir do estado da sessao.
    const Sessao::Dados& sessao = mSessoes[posicao];

    Ficha::Dados dados;
    dados.matricula = sessao.matricula;
    dados.progresso = sessao.progresso;
    dados.aparencia = sessao.aparencia;

    return FichaArquivo::Gravar(dados, Materias::Carregadas());
}

void Game::IdentificarAluno(const std::string& matriculaCanonica) {

    Sessao::Dados& sessao = SessaoEntrando();
    sessao.matricula = matriculaCanonica;

    // Substitui progresso E aparencia.
    const Ficha::Dados ficha = FichaArquivo::Carregar(sessao.matricula, Materias::Carregadas());
    sessao.progresso = ficha.progresso;
    sessao.aparencia = ficha.aparencia;

    SDL_Log("GAME: jogador %zu e a matricula %s (%zu materia(s) com registro, aparencia %s).",
            mPosicaoEntrando + 1, sessao.matricula.c_str(), sessao.progresso.QuantasRegistradas(),
            sessao.aparencia.Vazia() ? "padrao" : "do save");
}

void Game::DefinirAparencia(const Personagens::Aparencia& aparencia) {

    SessaoEntrando().aparencia = aparencia;

    if (!ProgressoEGravado(mPosicaoEntrando)) return;   // visitante nao grava

    if (!GravarFicha(mPosicaoEntrando)) {
        SDL_Log("GAME: nao consegui gravar a aparencia da matricula %s. Ela vale para esta "
                "sessao, mas nao foi para o disco.", SessaoEntrando().matricula.c_str());
    }
}

void Game::JogarComoVisitante() {

    Sessao::Dados& sessao = SessaoEntrando();
    sessao.matricula = Matricula::kVisitante;
    sessao.progresso = Progresso();
    sessao.aparencia = Personagens::Aparencia();

    SDL_Log("GAME: jogador %zu sem identificacao. O progresso NAO sera gravado.",
            mPosicaoEntrando + 1);
}

bool Game::ProgressoEGravado(const size_t posicao) const {
    // Visitante nao grava.
    return Matricula::Validar(MatriculaDe(posicao)).valida;
}
