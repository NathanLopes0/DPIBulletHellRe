//
// Created by nslop on 21/08/2024.
//

#include "StageSelect.h"
#include "../Aluno/Horas.h"

#include <algorithm>
#include <cmath>

#include "TextoDeCena.h"
#include "../Entrada/Painel.h"
#include "FundoDeCena.h"

#include "../Aluno/Matricula.h"
#include "../Aluno/FichaArquivo.h"
#include "../Aluno/Rival.h"
#include "../Curso/MapaDaGrade.h"
#include "../Aluno/ProvaDaSemanaArquivo.h"
#include "../Motor/Relogio.h"
#include "../Curso/MateriasArquivo.h"
#include "../Regras/Nota.h"
#include "../Entrada/Navegacao.h"
#include <sstream>
#include <iomanip>
#include "../Motor/Math.h"
#include "../Actors/Buttons/StageSelectButton.h"
#include "../Motor/Font.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCursorDeMenuComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Curso/FestaDaMatricula.h"
#include "../Curso/Revelacao.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Motor/AudioSystem.h"

#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "PainelDeMenu.h"
#include "SonsDeMenu.h"
#include "Battle/LeitorDoMenu.h"

namespace {
    /// A optativa que acabou de ser comprada: a tela volta com a faixa de "matriculado" nela.
    int sRecemComprada = -1;
    constexpr float kDuracaoDaFaixa = 2.6f;
}

StageSelect::StageSelect(Game *game) : Scene(game, SceneType::StageSelect)
                                       , mStageSelectFont(std::make_unique<Font>())
                                       , mInputTimer(INPUT_DELAY)
{

    mStageSelectFont->Load(Caminhos::Asset(Fontes::kJogo));
    mButtonObservers.reserve(RESERVA_DE_BOTOES);

}

void StageSelect::Load() {

    CriarFundoDoCorredor(*this);
    if (mGame->EmNatal()) mNeve = std::make_unique<NeveDeCena>(*this);
    mFichas = FichaArquivo::TodasAsFichas(Materias::Carregadas());
    CreateStageButtons();
    CriarLigacoes();          // depois dos botoes: as linhas saem das posicoes deles
    CreateStaticUI();
    CriarIdentificacaoNaTela();
    CriarMatricula();
    UpdateStageInfo();
    SeguirOFoco(true);

    // Voltou da compra: a faixa diz que a matricula saiu.
    if (sRecemComprada >= 0) {
        const Materias::Materia* m = Materias::Carregadas().Por(sRecemComprada);
        auto* faixa = CriarTexto(*this, mStageSelectFont.get(),
                                 "MATRICULADO EM " + (m ? m->nome : std::string("OPTATIVA")) + "!  A optativa está aberta",
                                 Vector2(static_cast<float>(mGame->GetWindowWidth()) / 2.0f, 104.0f), 26, 760, 40, 250);
        faixa->SetColor(Color::Gold);
        mFaixaDaCompra = faixa->GetOwner();
        mFaixaAte = kDuracaoDaFaixa;
        ComecarAFesta(sRecemComprada);
        sRecemComprada = -1;
    }

    // A materia secreta que acabou de aparecer: a revelacao, uma vez so (Curso/Revelacao.h).
    if (const int secreta = mGame->SecretaParaRevelar(); secreta >= 0) ComecarARevelacao(secreta);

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

        // O observador guarda a primeira linha, que e a unica que alguem reescreve.
        if (quem == 0) mAlunoAtor = aluno.get();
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
    mTrocarAtor = trocar.get();
    AddActor(std::move(trocar));
}

void StageSelect::Linha(const float x, const float y,
                        const float largura, const float altura, const MapaDaGrade::Trecho trecho) {

    // Uma caixa preenchida sem moldura, e por baixo dela o brilho, mais grosso e apagado ate acender.
    auto ator = std::make_unique<Actor>(this);
    ator->SetPosition(Vector2(x, y));
    const bool deitada = largura > altura;
    auto camada = [&](const float grossura, const int ordem) {
        // A camada passa um pouco das pontas, para a luz cobrir a quina onde o ramo encontra o tronco.
        const float w = deitada ? largura + grossura / 2.0f : grossura;
        const float h = deitada ? grossura : altura + grossura / 2.0f;
        return ator->AddComponent<DrawCaixaComponent>(static_cast<int>(w), static_cast<int>(h),
                                                      SDL_Color{0, 0, 0, 0}, SDL_Color{0, 0, 0, 0}, 0, ordem);
    };
    Ligacao l;
    l.halo = camada(kGrossuraDoHalo, kOrdemDasLigacoes - 2);
    l.brilho = camada(kGrossuraDoBrilho, kOrdemDasLigacoes - 1);
    l.linha = ator->AddComponent<DrawCaixaComponent>(
        static_cast<int>(largura), static_cast<int>(altura),
        SDL_Color{0, 0, 0, 0}, kCorDaLigacao, 0, kOrdemDasLigacoes);
    mLigacoes.push_back(l);
    mTrechos.push_back(trecho);
    NoMapa(AddActor(std::move(ator)));
}

void StageSelect::AcenderOCaminho(const int anterior, const int novo) {
    // So o caminho novo; o que ainda brilhava da troca anterior termina de sumir sozinho.
    for (const MapaDaGrade::Aceso& a : MapaDaGrade::Caminho(mTrechos, anterior, novo, MapaDaGrade::kPassoDaLuz)) {
        mLigacoes[a.trecho].relogio = -a.atraso;
    }
}

void StageSelect::AtualizarAsLigacoes(const float deltaTime) {
    for (Ligacao& l : mLigacoes) {
        if (l.relogio >= kApagada) continue;
        l.relogio += deltaTime;
        const float luz = MapaDaGrade::Luz(l.relogio);
        if (luz <= 0.0f && l.relogio > 0.0f) l.relogio = kApagada;   // acabou: volta a ser cenario
        auto mistura = [luz](const Uint8 a, const Uint8 b) {
            return static_cast<Uint8>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * luz);
        };
        l.linha->SetFundo(SDL_Color{mistura(kCorDaLigacao.r, kNucleoAceso.r), mistura(kCorDaLigacao.g, kNucleoAceso.g),
                                    mistura(kCorDaLigacao.b, kNucleoAceso.b), mistura(kCorDaLigacao.a, kNucleoAceso.a)});
        l.brilho->SetFundo(SDL_Color{kCorAcesa.r, kCorAcesa.g, kCorAcesa.b,
                                     static_cast<Uint8>(static_cast<float>(kAlfaDoBrilho) * luz)});
        l.halo->SetFundo(SDL_Color{kCorAcesa.r, kCorAcesa.g, kCorAcesa.b,
                                   static_cast<Uint8>(static_cast<float>(kAlfaDoHalo) * luz)});
    }
}

void StageSelect::CriarLigacoes() {

    // O curso como mapa, e nao como losangos soltos.
    const Materias::Lista& materias = Materias::Carregadas();

    for (size_t c = 0; c + 1 < mGrade.size(); ++c) {

        if (mGrade[c].empty() || mGrade[c + 1].empty()) continue;
        if (!materias.ColunaDependeDaAnterior(static_cast<int>(c) + 1)) continue;
        // De uma pagina para a outra nao ha linha: o corredor muda de ala.
        if (mColunas[c].pagina != mColunas[c + 1].pagina) continue;

        const float xEsquerda = mButtonObservers[mGrade[c].front()]->GetPosition().x
                              + kMetadeDoLosango;
        const float xDireita = mButtonObservers[mGrade[c + 1].front()]->GetPosition().x
                             - kMetadeDoLosango;
        const float xTronco = (xEsquerda + xDireita) / 2.0f;

        // O tronco, em pedacos de uma altura de botao a outra: a luz acende so os do caminho.
        std::vector<float> alturas;
        for (const size_t lado : {c, c + 1}) {
            for (const size_t i : mGrade[lado]) alturas.push_back(mButtonObservers[i]->GetPosition().y);
        }
        std::sort(alturas.begin(), alturas.end());
        alturas.erase(std::unique(alturas.begin(), alturas.end()), alturas.end());
        for (size_t k = 0; k + 1 < alturas.size(); ++k) {
            Linha(xTronco, (alturas[k] + alturas[k + 1]) / 2.0f, kGrossuraDaLigacao, alturas[k + 1] - alturas[k],
                  {static_cast<int>(c), -1, alturas[k], alturas[k + 1]});
        }

        for (const size_t i : mGrade[c]) {
            const float y = mButtonObservers[i]->GetPosition().y;
            Linha((xEsquerda + xTronco) / 2.0f, y, xTronco - xEsquerda, kGrossuraDaLigacao,
                  {static_cast<int>(c), static_cast<int>(i), y, y});
        }
        for (const size_t i : mGrade[c + 1]) {
            const float y = mButtonObservers[i]->GetPosition().y;
            Linha((xTronco + xDireita) / 2.0f, y, xDireita - xTronco, kGrossuraDaLigacao,
                  {static_cast<int>(c), static_cast<int>(i), y, y});
        }
    }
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
    mColunas = MapaDaGrade::Colunas(materias.QuantasColunasObrigatorias(), quantasColunas, screenW);
    mPaginas = MapaDaGrade::Paginas(mColunas);

    // O passo vertical de cada pagina: a coluna mais cheia dela divide a altura.
    std::vector<size_t> maxRows(static_cast<size_t>(mPaginas), 0);
    for (int c = 0; c < quantasColunas; ++c) {
        size_t& m = maxRows[static_cast<size_t>(mColunas[static_cast<size_t>(c)].pagina)];
        m = std::max(m, materias.DaColuna(c).size());
    }

    // Criação dos botões.

    mGrade.assign(static_cast<size_t>(quantasColunas), {});

    for (int coluna = 0; coluna < quantasColunas; ++coluna) {

        const std::vector<int> daColuna = materias.DaColuna(coluna);
        if (daColuna.empty()) continue;

        const MapaDaGrade::Coluna& lugar = mColunas[static_cast<size_t>(coluna)];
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
        // O nome da materia fechada, embaixo do losango; a optativa com preco diz quanto custa.
        const int preco = Materias::Carregadas().PrecoDe(subject);
        const std::string rotuloTexto = preco > 0 ? text + "  ·  " + std::to_string(preco) + " h" : text;
        auto rotulo = std::make_unique<Actor>(this);
        rotulo->SetPosition(position + Vector2(0.0f, kNomeAbaixoDoCadeado));
        const auto dc = rotulo->AddComponent<DrawTextComponent>(
            rotuloTexto, mStageSelectFont.get(), 150, 26, 18, 255);
        dc->SetLarguraDeQuebra(150);
        dc->SetAjustarAoTexto(true);

        // Quem acende o rotulo ao ganhar o foco e o proprio botao, que e quem sabe da selecao.
        button->SetRotuloFechado(rotulo.get());
        NoMapa(AddActor(std::move(rotulo)));

        // A optativa que ja da para comprar avisa no proprio losango: "MATRICULAS ABERTAS", piscando.
        if (preco > 0 && DaParaComprar(subject)) {
            auto* selo = CriarTexto(*this, mStageSelectFont.get(), "MATRÍCULAS ABERTAS", position + Vector2(0.0f, -46.0f),
                                    16, 240, 24);
            selo->SetColor(Color::Gold);
            NoMapa(selo->GetOwner());
            mAVenda.push_back(selo->GetOwner());
        }
    }

    mButtonObservers.push_back(button.get());
    NoMapa(this->AddActor(std::move(button)));
}

Actor* StageSelect::TextoDoCartao(const float y, const int tamanho, const Vector3& cor) {
    const int largura = static_cast<int>(kCartaoLargura) - 40;
    auto* dc = CriarTexto(*this, mStageSelectFont.get(), " ", Vector2(kCartaoX, y), tamanho, largura, tamanho + 8);
    dc->SetColor(cor);
    return dc->GetOwner();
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

    // O cartao da materia em foco, no canto que a grade deixa vazio.
    auto moldura = std::make_unique<Actor>(this);
    moldura->SetPosition(Vector2(kCartaoX, kCartaoY));
    mMolduraDoCartao = moldura->AddComponent<DrawCaixaComponent>(
        static_cast<int>(kCartaoLargura), static_cast<int>(kCartaoAltura),
        kCorDaMolduraDoCartao, kCorDoFundoDoCartao, 2, kOrdemDoCartao);
    AddActor(std::move(moldura));

    // A cara de fliperama do cartao da secreta: o neon, a varredura e as faiscas (por cima do fundo e
    // por baixo das letras), as sombras do titulo e o selo. Tudo escondido ate o cursor chegar nela.
    auto neon = std::make_unique<Actor>(this);
    mNeonDoCartao = neon->AddComponent<DrawLinhasComponent>(kOrdemDoNeon);
    AddActor(std::move(neon));
    const auto sombra = [&](const float dx, const Vector3& cor) {
        auto* dc = CriarTexto(*this, mStageSelectFont.get(), " ", Vector2(kCartaoX + dx, kCartaoY - 86.f), 30,
                              static_cast<int>(kCartaoLargura) - 40, 38, 250);
        dc->SetColor(cor);
        dc->SetIsVisible(false);
        return dc->GetOwner();
    };
    mSombraVermelha = sombra(-3.0f, Vector3(1.0f, 0.15f, 0.35f));
    mSombraCiano = sombra(3.0f, Vector3(0.2f, 0.95f, 1.0f));
    auto* selo = CriarTexto(*this, mStageSelectFont.get(), "FASE SECRETA", Vector2(kCartaoX + 128.f, kCartaoY - 104.f), 15, 140, 22);
    selo->SetColor(Vector3(1.0f, 0.3f, 0.9f));
    selo->SetIsVisible(false);
    mSeloSecreto = selo->GetOwner();

    // A medalha do 100 no Dificil, presa no canto de cima a esquerda do cartao.
    auto medalha = std::make_unique<Actor>(this);
    medalha->SetPosition(Vector2(kCartaoX - kCartaoLargura / 2.0f + 26.0f, kCartaoY - kCartaoAltura / 2.0f + 28.0f));
    mMedalha = medalha->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Icons/DPIBHMedalha.png"),
                                                            Caminhos::Asset("Icons/DPIBHMedalha.json"), kOrdemDaMedalha);
    // Parada quase o tempo todo; a cada uns 3 s, o reflexo atravessa a moeda (quadros 1 a 6).
    std::vector<int> quadros(24, 0);
    for (int q = 1; q <= 6; ++q) quadros.push_back(q);
    mMedalha->AddAnimation("brilho", quadros);
    mMedalha->SetAnimation("brilho");
    mMedalha->SetEscalaPropria(2.0f);
    mMedalha->SetIsVisible(false);
    AddActor(std::move(medalha));

    mCodigoAtor    = TextoDoCartao(kCartaoY - 86.f, 30, Color::White);
    mNomeAtor      = TextoDoCartao(kCartaoY - 46.f, 22, Color::LightYellow);
    // O nome comprido (o da INF 216, o da INF 310) nao quebra em duas linhas, que a caixa espremeria:
    // fica numa linha so, um pouco menor.
    if (auto* dc = mNomeAtor->GetComponent<DrawTextComponent>()) dc->SetLarguraDeQuebra(4000);
    mProfessorAtor = TextoDoCartao(kCartaoY - 12.f, 20, Color::LightBlue);
    mEstadoAtor    = TextoDoCartao(kCartaoY + 24.f, 22, Color::White);
    mRivalAtor     = TextoDoCartao(kCartaoY + 56.f, 17, Color::LightBlue);
    mMencoes = std::make_unique<SelosDeMencao>(
        *this, Vector2(kCartaoX - SelosDeMencao::kLarguraDaFileira / 2.0f, kCartaoY + 88.f));

    UpdateStageInfo();
    CriarProvaDaSemana();
}

void StageSelect::CriarProvaDaSemana() {

    const Materias::Lista& materias = Materias::Carregadas();
    const ProvaDaSemana::Semana semana = ProvaDaSemana::Da(Relogio::Agora());
    const int materia = ProvaDaSemana::MateriaDa(semana, materias);
    const Materias::Materia* m = materias.Por(materia);
    if (!m) return;
    mMateriaDaSemana = materia;

    // Um cartao pequeno, no canto: uma aba dourada com o titulo, a materia e o prazo, o podio com as
    // medalhas e o lugar de quem joga. So aparece com o cursor na materia da semana.
    const float topo = kProvaY - kProvaAltura / 2.0f;
    const auto caixa = [&](const Vector2& onde, const float w, const float h, const SDL_Color& moldura,
                           const SDL_Color& fundo, const int espessura, const int ordem) {
        auto ator = std::make_unique<Actor>(this);
        ator->SetPosition(onde);
        ator->AddComponent<DrawCaixaComponent>(static_cast<int>(w), static_cast<int>(h), moldura, fundo, espessura, ordem);
        mCartaoDaProva.push_back(AddActor(std::move(ator)));
    };
    const auto texto = [&](const std::string& t, const Vector2& onde, const int tamanho, const int largura,
                           const Vector3& cor, const bool aEsquerda = false) {
        auto* dc = CriarTexto(*this, mStageSelectFont.get(), t.empty() ? " " : t, onde, tamanho, largura, tamanho + 8,
                              kOrdemDoCartao + 2);
        dc->SetColor(cor);
        dc->SetAEsquerda(aEsquerda);
        mCartaoDaProva.push_back(dc->GetOwner());
    };

    const SDL_Color ouro{255, 214, 72, 235};
    caixa(Vector2(kProvaX, kProvaY), kProvaLargura, kProvaAltura, ouro, SDL_Color{24, 20, 10, 235}, 2, kOrdemDoCartao);
    caixa(Vector2(kProvaX, topo + 13.0f), kProvaLargura, 26.0f, ouro, ouro, 0, kOrdemDoCartao + 1);
    texto("PROVA DA SEMANA", Vector2(kProvaX, topo + 13.0f), 15, static_cast<int>(kProvaLargura) - 20,
          Vector3(0.12f, 0.09f, 0.02f));
    const std::string prazo = semana.faltam <= 1 ? std::string("último dia")
                                                 : "faltam " + std::to_string(semana.faltam) + " dias";
    texto(m->nome + "  ·  " + prazo, Vector2(kProvaX, topo + 42.0f), 15, static_cast<int>(kProvaLargura) - 20,
          Color::LightYellow);

    // O podio do modo e da dificuldade desta partida: medalha, quem e a nota.
    const bool dupla = mGame->QuantosJogadores() > 1;
    const bool dificil = mGame->NivelDeDificuldade() == Dificuldade::Nivel::Dificil;
    const auto ranking = ProvaDaSemana::Ranking(ProvaDaSemana::Carregar(), semana, dupla, dificil);
    const SDL_Color medalhas[] = {{255, 206, 60, 255}, {200, 208, 222, 255}, {205, 127, 70, 255}};
    for (int i = 0; i < ProvaDaSemana::kPodio; ++i) {
        const float y = topo + 68.0f + 22.0f * static_cast<float>(i);
        caixa(Vector2(kProvaX - 112.0f, y), 12.0f, 12.0f, medalhas[i], medalhas[i], 0, kOrdemDoCartao + 1);
        if (static_cast<size_t>(i) < ranking.size()) {
            const ProvaDaSemana::Colocado& c = ranking[static_cast<size_t>(i)];
            std::stringstream nota;
            nota << std::fixed << std::setprecision(2) << c.nota;
            texto(c.quem, Vector2(kProvaX - 6.0f, y), 15, 172, i == 0 ? Color::White : Color::LightBlue, true);
            texto(nota.str(), Vector2(kProvaX + 100.0f, y), 15, 60, i == 0 ? Color::White : Color::LightBlue);
        } else {
            texto("ninguém ainda", Vector2(kProvaX - 6.0f, y), 14, 172, Vector3(0.5f, 0.52f, 0.62f), true);
        }
    }

    // O lugar de quem esta jogando, e as regras numa linha.
    ProvaDaSemana::Entrada eu;
    eu.dupla = dupla;
    eu.matricula = mGame->MatriculaDe(0);
    if (dupla) eu.parceiro = Sessao::ParceiroDe(mGame->Sessoes(), 0);
    const bool visitante = !mGame->ProgressoEGravado(0);
    const int lugar = visitante ? 0 : ProvaDaSemana::PosicaoDe(ranking, ProvaDaSemana::Quem(eu));
    std::string meu;
    if (visitante) meu = "visitante não entra no ranking";
    else if (lugar > 0) meu = (dupla ? "a dupla: " : "você: ") + std::to_string(lugar) + "º de " + std::to_string(ranking.size());
    else meu = dupla ? "a dupla ainda não fez" : "você ainda não fez";
    texto(meu, Vector2(kProvaX, topo + 138.0f), 14, static_cast<int>(kProvaLargura) - 20,
          lugar > 0 ? Color::LightGreen : Color::LightYellow);
    texto(std::string(dificil ? "Difícil" : "Normal") + (dupla ? " · dupla" : " · sozinho") +
              " · a mesma prova para todos",
          Vector2(kProvaX, topo + 159.0f), 12, static_cast<int>(kProvaLargura) - 16, Color::LightBlue);

    // A marca em cima do botao da materia da semana: e ela que chama o cursor.
    for (const StageSelectButton* botao : mButtonObservers) {
        if (!botao || botao->GetSubject() != materia) continue;
        NoMapa(CriarTexto(*this, mStageSelectFont.get(), "PROVA DA SEMANA", botao->GetPosition() + Vector2(0.0f, -44.0f),
                          13, 160, 20)->GetOwner());
        mNosDoMapa.back().ator->GetComponent<DrawTextComponent>()->SetColor(Color::Gold);
    }

    MostrarCartaoDaProva(mSelectedSubject == mMateriaDaSemana);
}

void StageSelect::MostrarCartaoDaProva(const bool mostrar) {
    for (Actor* a : mCartaoDaProva) {
        if (auto* dc = a ? a->GetComponent<DrawComponent>() : nullptr) dc->SetIsVisible(mostrar);
    }
}

void StageSelect::ComecarAFesta(const int materia, const bool soOCarimbo) {
    for (StageSelectButton* b : mButtonObservers) {
        if (b && b->GetSubject() == materia) mBotaoDaFesta = b;
    }
    if (!mBotaoDaFesta) return;
    for (size_t i = 0; i < mNosDoMapa.size(); ++i) {
        if (mNosDoMapa[i].ator == mBotaoDaFesta) mNoDaFesta = i;
    }
    auto ator = std::make_unique<Actor>(this);
    mFesta = ator->AddComponent<DrawLinhasComponent>(kOrdemDaFesta);
    AddActor(std::move(ator));
    mFichasDaFesta = soOCarimbo ? 0 : FestaDaMatricula::Fichas(Materias::Carregadas().PrecoDe(materia));
    mTempoDaFesta = 0.0f;
    mCarimbou = false;
}

void StageSelect::AtualizarAFesta(const float deltaTime) {
    using namespace FestaDaMatricula;
    if (!mFesta || !mBotaoDaFesta || mTempoDaFesta < 0.0f) return;
    mTempoDaFesta += deltaTime;
    mFesta->Limpar();
    const Vector2 base = mNoDaFesta < mNosDoMapa.size() ? mNosDoMapa[mNoDaFesta].base + Vector2(mCamera, 0.0f)
                                                         : mBotaoDaFesta->GetPosition();
    if (mTempoDaFesta >= Duracao(mFichasDaFesta)) {
        mBotaoDaFesta->SetPosition(base);
        mTempoDaFesta = -1.0f;
        return;
    }
    const float t = mTempoDaFesta;
    const SDL_Color ouro{255, 205, 90, 255}, claro{255, 246, 196, 255}, escuro{150, 96, 20, 255};

    // As horas pagam: as fichas saem da fileira de blocos do painel de matricula, onde o aluno as viu.
    const Vector2 de(kMatriculaX, kMatriculaY - kMatriculaAltura / 2.0f + 170.0f);
    for (int k = 0; k < mFichasDaFesta; ++k) {
        const FestaDaMatricula::Ficha f = FichaEm(k, mFichasDaFesta, t, de, base);
        const float chega = static_cast<float>(k) * kEntreFichas + kVooDaFicha;
        if (t >= chega) {
            // O brilho de quando ela entra no losango.
            if (t < chega + 0.15f) {
                const float r = 6.0f + 60.0f * (t - chega);
                mFesta->Acrescentar(base + Vector2(-r, 0.0f), base + Vector2(r, 0.0f), claro);
                mFesta->Acrescentar(base + Vector2(0.0f, -r * 0.5f), base + Vector2(0.0f, r * 0.5f), claro);
            }
            continue;
        }
        // O rastro: tres brilhos pelo caminho que ela acabou de fazer, cada um menor e mais apagado.
        if (f.voando) {
            for (int r = 1; r <= 3; ++r) {
                const FestaDaMatricula::Ficha antes = FichaEm(k, mFichasDaFesta, t - 0.035f * static_cast<float>(r), de, base);
                if (!antes.voando) continue;
                const float lado = 5.0f - static_cast<float>(r);
                mFesta->Preencher(antes.onde - Vector2(lado, lado), antes.onde + Vector2(lado, lado),
                                  SDL_Color{claro.r, claro.g, claro.b, static_cast<Uint8>(200 - 55 * r)});
            }
        }
        // A moeda girando: a largura vai e volta, e o brilho fica do lado de cima.
        const float meiaLargura = 10.0f * std::max(0.18f, f.largura), meiaAltura = 10.0f;
        mFesta->Preencher(f.onde - Vector2(meiaLargura, meiaAltura), f.onde + Vector2(meiaLargura, meiaAltura), ouro);
        mFesta->Preencher(f.onde - Vector2(meiaLargura * 0.5f, meiaAltura * 0.6f),
                          f.onde + Vector2(meiaLargura * 0.2f, -meiaAltura * 0.1f), claro);
        mFesta->Acrescentar(f.onde + Vector2(-meiaLargura, meiaAltura), f.onde + Vector2(meiaLargura, meiaAltura), escuro);
    }

    // O carimbo: o losango pula, o anel abre e as faiscas espirram.
    const float d = t - Carimbo(mFichasDaFesta);
    if (d < 0.0f) {
        mBotaoDaFesta->SetPosition(base);
        return;
    }
    if (!mCarimbou) {
        mCarimbou = true;
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    }
    mBotaoDaFesta->SetPosition(base - Vector2(0.0f, Pulo(d)));
    const FestaDaMatricula::Anel a = AnelEm(d, kMetadeDoLosango);
    if (a.opacidade > 0.0f) {
        const SDL_Color cor{ouro.r, ouro.g, ouro.b, static_cast<Uint8>(255.0f * a.opacidade)};
        // O anel tem a forma do losango: duas vezes mais largo que alto.
        const Vector2 pontas[4] = {base + Vector2(a.raio, 0.0f), base + Vector2(0.0f, a.raio * 0.5f),
                                   base + Vector2(-a.raio, 0.0f), base + Vector2(0.0f, -a.raio * 0.5f)};
        for (int k = 0; k < 4; ++k) {
            mFesta->Acrescentar(pontas[k], pontas[(k + 1) % 4], cor);
            mFesta->Acrescentar(pontas[k] + Vector2(0.0f, 2.0f), pontas[(k + 1) % 4] + Vector2(0.0f, 2.0f), cor);
        }
    }
    int k = 0;
    for (const FestaDaMatricula::Faisca& f : Faiscas(base, d, kFaiscas)) {
        const SDL_Color c = (k++ % 3 == 0) ? claro : ouro;
        const float lado = k % 2 == 0 ? 3.0f : 2.0f;
        mFesta->Preencher(f.onde - Vector2(lado, lado), f.onde + Vector2(lado, lado),
                          SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(255.0f * f.opacidade)});
    }
}

void StageSelect::NoMapa(Actor* ator) {
    if (ator) mNosDoMapa.push_back({ator, ator->GetPosition()});
}

void StageSelect::SeguirOFoco(const bool deUmaVez) {
    if (mButtonObservers.empty()) return;
    size_t coluna = 0, linha = 0;
    if (Navegacao::Onde(mGrade, mSelectedIndex, coluna, linha) && coluna < mColunas.size()) {
        mPagina = mColunas[coluna].pagina;
    }
    if (deUmaVez) {
        mCamera = MapaDaGrade::DeslocamentoDa(mPagina, static_cast<float>(mGame->GetWindowWidth()));
        for (const NoDoMapa& n : mNosDoMapa) n.ator->SetPosition(n.base + Vector2(mCamera, 0.0f));
    }
    AtualizarDicas();
}

void StageSelect::AtualizarDicas() {
    const auto w = static_cast<float>(mGame->GetWindowWidth());
    const auto h = static_cast<float>(mGame->GetWindowHeight());
    if (mPaginas > 1 && !mDicaDireita) {
        auto* d = CriarTexto(*this, mStageSelectFont.get(), " ", Vector2(w - 70.0f, h * 0.6f), 16, 140, 26);
        d->SetColor(Color::Gold);
        mDicaDireita = d->GetOwner();
        auto* e = CriarTexto(*this, mStageSelectFont.get(), "« OBRIGATÓRIAS", Vector2(96.0f, h * 0.48f), 16,
                             170, 26);
        e->SetColor(Color::Gold);
        mDicaEsquerda = e->GetOwner();
    }
    if (mDicaDireita) {
        auto* d = mDicaDireita->GetComponent<DrawTextComponent>();
        d->SetText(mPagina == 0 ? "OPTATIVAS »" : "MAIS »");
        d->SetIsVisible(mPagina + 1 < mPaginas);
    }
    if (mDicaEsquerda) mDicaEsquerda->GetComponent<DrawTextComponent>()->SetIsVisible(mPagina > 0);
    if (mTituloAtor) {
        if (auto* t = mTituloAtor->GetComponent<DrawTextComponent>()) t->SetText(mPagina == 0 ? "ESCOLHA A MATERIA" : "OPTATIVAS");
    }
}

void StageSelect::OnProcessInput(const Uint8 *keyState) {

    // A materia escolhida pisca: so o botao de entrar ainda faz algo, que e pular o pisca.
    if (mConfirmacao.Andando()) {
        if (mBordaEntrar.Bateu(EntrarApertado(keyState))) mConfirmacao.Pular();
        return;
    }

    // Na revelacao, a tela inteira espera o botao.
    if (Revelando()) {
        LerARevelacao(keyState);
        return;
    }

    // O START (no computador, tambem o ESC): "voltar ao menu principal?".
    const bool start = Painel::AlgumApertado(keyState, Painel::Sistema::Start) || keyState[SDL_SCANCODE_ESCAPE];
    const bool startNovo = mBordaDoStart.Bateu(start);
    if (mPerguntandoSaida) {
        LerASaida(keyState, startNovo);
        return;
    }
    if (startNovo) {
        AbrirASaida();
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
void StageSelect::AbrirASaida() {
    if (!mPainelDeSaida) {
        const std::string rodape = Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                                                   {Painel::Jogador::Um, Painel::Botao::Um, "confirmar"},
                                                   {Painel::Jogador::Um, Painel::Botao::Dois, "ficar"}},
                                                  mGame->JeitoDoRodape());
        PainelDeMenu::Medidas medidas;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaPara(1);
        mPainelDeSaida = std::make_unique<PainelDeMenu>(
            *this, mStageSelectFont.get(), "MENU PRINCIPAL",
            std::vector<std::string>{"Não, continuar aqui", "Sim, voltar ao menu"}, rodape, 1, medidas);
        mPainelDeSaida->SetLinhas({"Tem certeza que quer voltar ao menu principal?"});
        mLeitorDaSaida = std::make_unique<LeitorDoMenu>();
    }
    mPerguntandoSaida = true;
    mOpcaoDeSaida = 0;
    // Quem vinha segurando o manche ou o botao nao anda no painel por isso.
    mLeitorDaSaida->Segurar();
    mBordaDoNao.Segurar();
    mPainelDeSaida->Selecionar(mOpcaoDeSaida);
    mPainelDeSaida->Mostrar(true);
}

void StageSelect::FecharASaida() {
    mPerguntandoSaida = false;
    if (mPainelDeSaida) mPainelDeSaida->Mostrar(false);
    // O Botao 2 que fechou o painel nao volta, no quadro seguinte, para a dificuldade.
    mBordaTrocar.Segurar();
}

void StageSelect::LerASaida(const Uint8* keyState, const bool startNovo) {
    const bool nao = mBordaDoNao.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois));
    if (startNovo || nao) {
        FecharASaida();
        return;
    }
    const LeitorDoMenu::Batidas b = mLeitorDaSaida->Ler(keyState);
    if (b.cima || b.baixo) {
        mOpcaoDeSaida = 1 - mOpcaoDeSaida;
        SonsDeMenu::Mudar(mGame);
    }
    mPainelDeSaida->Selecionar(mOpcaoDeSaida);
    if (!b.confirmar) return;
    SonsDeMenu::Confirmar(mGame);
    if (mOpcaoDeSaida == 1) {
        mPerguntandoSaida = false;
        mGame->RequestSceneChange(SceneType::MainMenu);
        return;
    }
    FecharASaida();
}

void StageSelect::HandleSelectionInput(const Uint8 *keyState) {

    size_t currSelected = mSelectedIndex;
    if (mInputTimer >= INPUT_DELAY) {
        currSelected = HandleSelectedChange(keyState, currSelected);
    }

    if (currSelected != mSelectedIndex) {
        // Se houve mudança, atualiza a UI e o estado.
        AcenderOCaminho(static_cast<int>(mSelectedIndex), static_cast<int>(currSelected));
        mButtonObservers[mSelectedIndex]->ChangeSelected();
        mButtonObservers[currSelected]->ChangeSelected(); // Seleciona o novo

        mSelectedIndex = currSelected; // Atualiza o estado real.
        mSelectedSubject = mButtonObservers[mSelectedIndex]->GetSubject();
        mConfirmandoCompra = -1;
        mGame->FocarMateria(mSelectedSubject);
        mInputTimer = 0.0f;
        mNoCursor = 0.0f;
        SonsDeMenu::Mudar(mGame);
        UpdateStageInfo();
        SeguirOFoco(false);
        MostrarCartaoDaProva(mSelectedSubject == mMateriaDaSemana);
    }

    // O boletim; dele, o Botao 3 de novo leva ao ranking da materia em foco.
#ifndef DPI_GABINETE
    // F9 (desenvolvimento): as optativas fecham de novo, com as horas de volta. O executavel do
    // gabinete nao tem as duas teclas.
    if (mBordaDesfazer.Bateu(keyState[SDL_SCANCODE_F9] != 0)) {
        if (mGame->DesfazerMatriculas() > 0) mGame->RequestSceneChange(SceneType::StageSelect);
        return;
    }
    // F10 (desenvolvimento): as materias secretas abrem sem a regra; o F9 as fecha de novo.
    if (mBordaLiberar.Bateu(keyState[SDL_SCANCODE_F10] != 0)) {
        if (mGame->LiberarSecretas() > 0) mGame->RequestSceneChange(SceneType::StageSelect);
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
    if (apertouEntrar && !mGame->IsStageUnlocked(mSelectedSubject) && DaParaComprar()) {
        SonsDeMenu::Confirmar(mGame);
        if (mConfirmandoCompra != mSelectedSubject) {
            mConfirmandoCompra = mSelectedSubject;
            UpdateStageInfo();
        } else if (mGame->ComprarMateria(mSelectedSubject)) {
            // A tela volta aberta: o losango, a ligacao e o cartao da optativa ja comprada - e a
            // faixa de "matriculado".
            sRecemComprada = mSelectedSubject;
            mGame->RequestSceneChange(SceneType::StageSelect);
        }
        return;
    }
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
                                                                static_cast<int>(2.0f * kMetadeDoLosango),
                                                                static_cast<int>(kMetadeDoLosango), kCorDoCursor,
                                                                kOrdemDoCursor);
        AddActor(std::move(ator));
    }
    // Segue o losango, que anda com a camera e pula na festa da matricula.
    const StageSelectButton* botao = mButtonObservers[mSelectedIndex];
    mCursor->GetOwner()->SetPosition(botao->GetPosition());
    mCursor->SetCor(!mGame->IsStageUnlocked(mSelectedSubject) ? kCorDoCursorFechado : kCorDoCursor);
    mCursor->SetTempo(mNoCursor);
    mCursor->SetIsVisible(!Revelando());
    mCursor->SetEscolha(mConfirmacao.Tempo());
    // O losango da materia escolhida pisca junto.
    if (auto* losango = botao->GetComponent<DrawAnimatedComponent>()) {
        losango->SetIsVisible(!mConfirmacao.Andando() || !mConfirmacao.Clarao());
    }
}

bool StageSelect::DaParaComprar() const {
    return DaParaComprar(mSelectedSubject);
}

bool StageSelect::DaParaComprar(const int materia) const {
    const std::vector<size_t> quem = mGame->FechadaPara(materia);
    if (quem.empty()) return false;
    for (const size_t i : quem) {
        if (Horas::PodeComprar(Materias::Carregadas(), materia, mGame->Sessoes()[i].progresso)
            != Horas::Compra::Pode) return false;
    }
    return true;
}

std::string StageSelect::FraseDaCompra() const {
    const Materias::Lista& materias = Materias::Carregadas();
    const int preco = materias.PrecoDe(mSelectedSubject);
    const std::string custa = std::to_string(preco) + " h";
    if (DaParaComprar()) {
        if (mConfirmandoCompra == mSelectedSubject) return "Botão 1 de novo: matricular-se por " + custa;
        const auto& p = mGame->Sessoes().front().progresso;
        return "Optativa: " + custa + " de horas (você tem " +
               std::to_string(Horas::Saldo(p.Atividades(), materias)) + " h)";
    }
    // O que falta, de quem falta: na dupla, o cartao diz quem.
    const bool dupla = mGame->QuantosJogadores() > 1;
    for (const size_t i : mGame->FechadaPara(mSelectedSubject)) {
        const Progresso& p = mGame->Sessoes()[i].progresso;
        const std::string quem = dupla ? "J" + std::to_string(i + 1) + ": " : std::string();
        switch (Horas::PodeComprar(materias, mSelectedSubject, p)) {
            case Horas::Compra::FaltaARegra:
                return quem + materias.ExigenciaDe(mSelectedSubject) + " e " + custa;
            case Horas::Compra::FaltaHora:
                return quem + (dupla ? "custa " : "Custa ") + custa + ", faltam " +
                       std::to_string(preco - Horas::Saldo(p.Atividades(), materias)) + " h";
            default:
                break;
        }
    }
    return "Optativa: " + custa;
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
    AtualizarAsLigacoes(deltaTime);

    // O que pede atencao pisca: o selo "MATRICULAS ABERTAS" e o botao de comprar aceso.
    mPulso += deltaTime;
    const bool aceso = std::fmod(mPulso, 0.9f) < 0.6f;
    for (Actor* a : mAVenda) {
        if (auto* dc = a ? a->GetComponent<DrawTextComponent>() : nullptr) dc->SetIsVisible(aceso);
    }
    if (mBotaoDaMatricula && DaParaComprar() && mConfirmandoCompra != mSelectedSubject) {
        const auto brilho = static_cast<Uint8>(170 + 60 * (0.5f + 0.5f * std::sin(mPulso * 5.0f)));
        mBotaoDaMatricula->SetFundo(SDL_Color{255, brilho, 60, 240});
    }
    if (mFaixaDaCompra && mFaixaAte >= 0.0f) {
        mFaixaAte -= deltaTime;
        if (mFaixaAte < 0.0f) {
            if (auto* dc = mFaixaDaCompra->GetComponent<DrawTextComponent>()) dc->SetIsVisible(false);
        }
    }

    // A camera desliza ate a pagina do foco: as obrigatorias, ou a ala das optativas.
    const float alvo = MapaDaGrade::DeslocamentoDa(mPagina, static_cast<float>(mGame->GetWindowWidth()));
    if (mCamera != alvo) {
        mCamera = MapaDaGrade::Aproximar(mCamera, alvo, deltaTime);
        for (const NoDoMapa& n : mNosDoMapa) n.ator->SetPosition(n.base + Vector2(mCamera, 0.0f));
    }

    AtualizarAFesta(deltaTime);
    AtualizarARevelacao(deltaTime);
    AtualizarCartaoGamer(deltaTime);
    AtualizarOCursor(deltaTime);

}

// ---- A revelacao da materia secreta ----

namespace {
    const SDL_Color kOuroDaRevelacao{255, 214, 90, 255};
    const SDL_Color kCianoDaRevelacao{120, 230, 255, 255};
    const SDL_Color kBrancoDaRevelacao{255, 255, 255, 255};

    SDL_Color ComAlfa(const SDL_Color c, const float opacidade) {
        return SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(std::clamp(opacidade, 0.0f, 1.0f) * static_cast<float>(c.a))};
    }

    SDL_Color CorDe(const int k) {
        return k == 0 ? kOuroDaRevelacao : (k == 1 ? kCianoDaRevelacao : kBrancoDaRevelacao);
    }

    /// Um losango de contorno, no formato da arte (o dobro da largura na altura), com 'grossura'
    /// linhas de um pixel.
    void Losango(DrawLinhasComponent* l, const Vector2 c, const float raio, const SDL_Color cor, const int grossura) {
        for (int g = 0; g < grossura; ++g) {
            const float r = raio - static_cast<float>(g);
            const Vector2 pontas[4] = {c + Vector2(r, 0.0f), c + Vector2(0.0f, r * 0.5f), c + Vector2(-r, 0.0f),
                                       c + Vector2(0.0f, -r * 0.5f)};
            for (int k = 0; k < 4; ++k) l->Acrescentar(pontas[k], pontas[(k + 1) % 4], cor);
        }
    }

    /// Um quadradinho de 'lado' em volta de 'onde': o pixel das particulas.
    void Quadrado(DrawLinhasComponent* l, const Vector2 onde, const float lado, const SDL_Color cor) {
        const float m = std::max(1.0f, std::round(lado)) / 2.0f;
        const Vector2 o(std::round(onde.x), std::round(onde.y));
        l->Preencher(o - Vector2(m, m), o + Vector2(m, m), cor);
    }
}

void StageSelect::ComecarARevelacao(const int materia) {
    StageSelectButton* botao = nullptr;
    size_t indice = 0;
    for (size_t i = 0; i < mButtonObservers.size(); ++i) {
        if (mButtonObservers[i] && mButtonObservers[i]->GetSubject() == materia) {
            botao = mButtonObservers[i];
            indice = i;
        }
    }
    if (!botao) return;
    mMateriaRevelada = materia;
    mBotaoRevelado = botao;
    mTempoDaRevelacao = 0.0f;
    mDesdeOBotao = -1.0f;
    mSoouACarga = false;
    mSoouOEstouro = false;

    // O cursor vai para ela: a camera desliza ate a ala das optativas enquanto a tela escurece.
    if (indice != mSelectedIndex) {
        mButtonObservers[mSelectedIndex]->ChangeSelected();
        mButtonObservers[indice]->ChangeSelected();
        mSelectedIndex = indice;
    }
    mSelectedSubject = materia;
    mConfirmandoCompra = -1;
    mGame->FocarMateria(materia);
    UpdateStageInfo();
    SeguirOFoco(false);
    MostrarCartaoDaProva(false);

    // O losango de verdade so aparece no fim: ate la, quem esta em cena e o grande.
    if (auto* a = botao->GetComponent<DrawAnimatedComponent>()) a->SetIsVisible(false);
    if (auto* t = botao->GetComponent<DrawTextComponent>()) t->SetIsVisible(false);

    auto fundo = std::make_unique<Actor>(this);
    mFundoDaRevelacao = fundo->AddComponent<DrawLinhasComponent>(kOrdemDaRevelacao);
    AddActor(std::move(fundo));

    auto grande = std::make_unique<Actor>(this);
    grande->SetScale(0.0f);
    auto* desenho = grande->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Icons/DPIBHLosango.png"),
                                                                Caminhos::Asset("Icons/DPIBHLosango.json"),
                                                                kOrdemDaRevelacao + 20);
    // O mesmo reflexo do foco, e na escala da arte: os pixels crescem inteiros.
    desenho->AddAnimation("Foco", {1, 2, 3, 4, 5, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7});
    desenho->SetAnimation("Foco");
    desenho->SetAnimFPS(14.0f);
    desenho->SetEscalaPropria(2.0f);
    mLosangoGrande = AddActor(std::move(grande));

    auto frente = std::make_unique<Actor>(this);
    mFrenteDaRevelacao = frente->AddComponent<DrawLinhasComponent>(kOrdemDaRevelacao + 30);
    AddActor(std::move(frente));

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(materia);
    const int ordem = kOrdemDaRevelacao + 40;
    auto texto = [&](const std::string& conteudo, const float y, const int tamanho, const Vector3& cor) {
        auto* dc = CriarTexto(*this, mStageSelectFont.get(), conteudo, Vector2(largura / 2.0f, y), tamanho, 1100,
                              tamanho + 10, ordem);
        dc->SetColor(cor);
        dc->SetIsVisible(false);
        return dc->GetOwner();
    };
    mTituloDaRevelacao = texto("MATÉRIA SECRETA DESBLOQUEADA!", -60.0f, 50, Color::Gold);
    mNomeDaRevelacao.clear();
    if (m) {
        mNomeDaRevelacao.push_back(texto(m->nome + "  ·  " + m->nomeCompleto, altura * 0.70f, 30, Color::White));
        mNomeDaRevelacao.push_back(texto("Prof. " + m->professor, altura * 0.755f, 24, Color::LightBlue));
    }
    mNomeDaRevelacao.push_back(texto(Revelacao::Parabens(materias.QuantasDoCurso()), altura * 0.815f, 26, Color::Gold));
    mAvisoDaRevelacao = texto(Painel::Rodape({{Painel::Jogador::Um, Painel::Botao::Um, "continuar"}}, mGame->JeitoDoRodape()),
                              altura * 0.92f, 26, Color::LightYellow);
    SDL_Log("SELECAO: a revelacao de %s.", m ? m->codigo.c_str() : "?");
}

void StageSelect::LerARevelacao(const Uint8* keyState) {
    bool apertou = keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    for (const Painel::Jogador quem : Painel::kJogadores) apertou = apertou || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    // A borda anda sempre: o botao ja apertado quando a tela abriu nao conta.
    const bool bateu = mBordaDaRevelacao.Bateu(apertou);
    if (mDesdeOBotao >= 0.0f || mTempoDaRevelacao < Revelacao::kPodeSeguir || !bateu) return;
    mDesdeOBotao = 0.0f;
    if (auto* audio = mGame->GetAudio()) audio->PlaySound("toque.wav", false);
    for (Actor* a : mNomeDaRevelacao) a->GetComponent<DrawTextComponent>()->SetIsVisible(false);
    mTituloDaRevelacao->GetComponent<DrawTextComponent>()->SetIsVisible(false);
    mAvisoDaRevelacao->GetComponent<DrawTextComponent>()->SetIsVisible(false);
}

void StageSelect::AtualizarARevelacao(const float deltaTime) {
    using namespace Revelacao;
    if (!Revelando() || !mFundoDaRevelacao || !mFrenteDaRevelacao || !mLosangoGrande) return;
    mTempoDaRevelacao += deltaTime;
    if (mDesdeOBotao >= 0.0f) mDesdeOBotao += deltaTime;
    const float t = mTempoDaRevelacao;

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const Vector2 meio(largura / 2.0f, altura * 0.45f);
    const Vector2 sacudida = Sacudida(t);
    mFundoDaRevelacao->Limpar();
    mFrenteDaRevelacao->Limpar();

    // Os sons: a carga comeca, e o estouro.
    if (!mSoouACarga && t >= kComecaACarga) {
        mSoouACarga = true;
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("sinal.wav", false);
    }
    if (!mSoouOEstouro && t >= kEstouro) {
        mSoouOEstouro = true;
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    }

    // O veu, e o que gira por baixo do losango.
    mFundoDaRevelacao->Preencher(Vector2(0.0f, 0.0f), Vector2(largura, altura),
                                 ComAlfa(SDL_Color{6, 8, 18, 255}, Veu(t, mDesdeOBotao)));
    if (mDesdeOBotao < 0.0f) {
        for (const Pixel& p : Carga(meio, t, kPixelsDaCarga)) {
            Quadrado(mFundoDaRevelacao, p.onde + sacudida, p.lado,
                     ComAlfa(p.dourado ? kOuroDaRevelacao : kCianoDaRevelacao, p.opacidade));
        }
        const Contorno c = ContornoDaCarga(t);
        if (c.opacidade > 0.0f) Losango(mFundoDaRevelacao, meio + sacudida, c.raio, ComAlfa(kOuroDaRevelacao, c.opacidade), 2);
        for (const Onda& o : Ondas(t)) Losango(mFundoDaRevelacao, meio, o.raio, ComAlfa(CorDe(o.cor), o.opacidade), 3);
    }

    // O losango grande: nasce no meio e, depois do botao, voa ate o lugar dele.
    Vector2 onde = meio + sacudida;
    float escala = Escala(t);
    if (mDesdeOBotao >= 0.0f && mBotaoRevelado) {
        const Ida ida = IdaEm(meio, mBotaoRevelado->GetPosition(), mDesdeOBotao);
        onde = ida.onde;
        escala = ida.escala;
        if (ida.chegou) {
            TerminarARevelacao();
            return;
        }
    }
    mLosangoGrande->SetPosition(onde);
    mLosangoGrande->SetScale(escala);

    // Atras dele, o halo que pulsa; na frente, as faiscas e o clarao.
    if (mDesdeOBotao < 0.0f) {
        const Contorno h = Halo(t);
        if (h.opacidade > 0.0f) Losango(mFundoDaRevelacao, onde, h.raio, ComAlfa(kOuroDaRevelacao, h.opacidade), 2);
    }
    for (const Faisca& f : Faiscas(meio, t, kFaiscas)) Quadrado(mFrenteDaRevelacao, f.onde, f.lado, ComAlfa(CorDe(f.cor), f.opacidade));
    if (const float clarao = Clarao(t); clarao > 0.0f) {
        mFrenteDaRevelacao->Preencher(Vector2(0.0f, 0.0f), Vector2(largura, altura), ComAlfa(kBrancoDaRevelacao, 0.9f * clarao));
    }

    // Os parabens.
    if (mDesdeOBotao < 0.0f) {
        if (auto* dc = mTituloDaRevelacao->GetComponent<DrawTextComponent>()) {
            const float u = DescidaDoTitulo(t);
            dc->SetIsVisible(t >= kTitulo);
            mTituloDaRevelacao->SetPosition(Vector2(largura / 2.0f, -60.0f + (altura * 0.14f + 60.0f) * u) + sacudida);
        }
        for (Actor* a : mNomeDaRevelacao) a->GetComponent<DrawTextComponent>()->SetIsVisible(Nome(t) > 0.5f);
        mAvisoDaRevelacao->GetComponent<DrawTextComponent>()->SetIsVisible(Aviso(t));
    }
}

void StageSelect::TerminarARevelacao() {
    const int materia = mMateriaRevelada;
    mMateriaRevelada = -1;
    for (Actor* a : {mLosangoGrande, mFundoDaRevelacao ? mFundoDaRevelacao->GetOwner() : nullptr,
                     mFrenteDaRevelacao ? mFrenteDaRevelacao->GetOwner() : nullptr, mTituloDaRevelacao, mAvisoDaRevelacao}) {
        if (a) a->SetState(ActorState::Destroy);
    }
    for (Actor* a : mNomeDaRevelacao) a->SetState(ActorState::Destroy);
    mNomeDaRevelacao.clear();
    mLosangoGrande = nullptr;
    mFundoDaRevelacao = nullptr;
    mFrenteDaRevelacao = nullptr;
    mTituloDaRevelacao = nullptr;
    mAvisoDaRevelacao = nullptr;

    // O de verdade aparece no lugar dele, com o carimbo da festa, e a faixa diz que ela esta aberta.
    if (mBotaoRevelado) {
        if (auto* a = mBotaoRevelado->GetComponent<DrawAnimatedComponent>()) a->SetIsVisible(true);
        if (auto* t = mBotaoRevelado->GetComponent<DrawTextComponent>()) t->SetIsVisible(true);
    }
    ComecarAFesta(materia, true);
    const Materias::Materia* m = Materias::Carregadas().Por(materia);
    auto* faixa = CriarTexto(*this, mStageSelectFont.get(),
                             (m ? m->nome : std::string("A SECRETA")) + " ESTÁ ABERTA!  Boa sorte.",
                             Vector2(static_cast<float>(mGame->GetWindowWidth()) / 2.0f, 104.0f), 26, 760, 40, 250);
    faixa->SetColor(Color::Gold);
    if (mFaixaDaCompra) mFaixaDaCompra->SetState(ActorState::Destroy);
    mFaixaDaCompra = faixa->GetOwner();
    mFaixaAte = kDuracaoDaFaixa;

    // Gravada: nao se repete.
    mGame->MarcarRevelada(materia);
}

void StageSelect::EscreverNoCartao(Actor* ator, const std::string& texto, const Vector3& cor) {

    if (!ator) return;
    if (const auto dc = ator->GetComponent<DrawTextComponent>()) {
        dc->SetText(texto.empty() ? std::string(" ") : texto);
        dc->SetColor(cor);
    }
}

void StageSelect::UpdateStageInfo() const {

    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(mSelectedSubject);

    EscreverNoCartao(mCodigoAtor, m ? m->nome : std::string(), Color::White);
    EscreverNoCartao(mNomeAtor, m ? m->nomeCompleto : std::string(), Color::LightYellow);
    EscreverNoCartao(mProfessorAtor, (m && !m->professor.empty()) ? ((CartaoGamer() ? "CHEFE SECRETO: " : "Prof. ") + m->professor)
                                                                 : std::string(),
                     Color::LightBlue);
    for (Actor* sombra : {mSombraVermelha, mSombraCiano}) {
        if (auto* dc = sombra ? sombra->GetComponent<DrawTextComponent>() : nullptr) dc->SetText(m ? m->nome : std::string(" "));
    }

    std::string frase;
    Vector3 cor = Color::White;

    if (!mGame->IsStageUnlocked(mSelectedSubject) && materias.PrecoDe(mSelectedSubject) > 0) {
        // O detalhe esta na matricula, ao lado: aqui so o estado, numa linha.
        if (mConfirmandoCompra == mSelectedSubject) frase = "Confirme a matrícula ao lado »";
        else if (DaParaComprar()) frase = "Optativa pronta: falta só a matrícula »";
        else {
            bool regra = true;
            for (const size_t i : mGame->FechadaPara(mSelectedSubject)) {
                regra = regra && materias.RegraCumprida(mSelectedSubject, mGame->Sessoes()[i].progresso);
            }
            frase = regra ? "Faltam horas para se matricular »" : "Optativa trancada: veja o que falta »";
        }
        cor = DaParaComprar() ? Color::Gold : Color::LightPink;

    } else if (!mGame->IsStageUnlocked(mSelectedSubject)) {
        frase = materias.ExigenciaDe(mSelectedSubject);
        if (frase.empty()) frase = "Ainda fechada";
        // Na dupla, quando so um dos dois ainda nao chegou nela, o cartao diz quem.
        const std::vector<size_t> fechadaPara = mGame->FechadaPara(mSelectedSubject);
        if (mGame->QuantosJogadores() > 1 && fechadaPara.size() == 1) {
            // "Precisa passar em INF 213" vira "J2 precisa passar em INF 213".
            const std::string quem = "J" + std::to_string(fechadaPara.front() + 1);
            frase = frase.rfind("Precisa", 0) == 0 ? quem + " precisa" + frase.substr(7) : quem + ": " + frase;
        }
        cor = Color::LightPink;

    } else if (m && m->chefe.empty()) {
        // Seis das onze materias ainda nao tem batalha.
        frase = "Batalha ainda nao pronta";
        cor = Color::LightBlue;

    } else {
        const float nota = mGame->GetMelhorNotaNoNivel(mSelectedSubject);

        if (nota <= 0.0f) {
            // Na secreta, quem chega pela primeira vez e o desafiante novo.
            frase = CartaoGamer() ? "NOVO DESAFIANTE!" : "Ainda nao jogou";
        } else {
            // Duas casas pelo mesmo motivo da barra de nota da batalha.
            std::stringstream ss;
            ss << (CartaoGamer() ? "HI-SCORE  " : "Maior nota: ") << std::fixed << std::setprecision(2) << nota;
            frase = ss.str();
        }

        // O dourado entra aqui tambem, e nao so na batalha.
        if (Nota::ECheia(nota))                 cor = Color::Gold;
        else if (nota >= Nota::kNotaAprovacao)  cor = Color::LightGreen;
        else if (nota > 0.0f)                   cor = Color::LightPink;
        else                                    cor = Color::White;
    }

    EscreverNoCartao(mEstadoAtor, frase, cor);

    // O rival da turma: so na materia aberta e com batalha, na lista do modo e do nivel da vez.
    std::string rival;
    Vector3 corDoRival = Color::LightBlue;
    if (m && !m->chefe.empty() && mGame->IsStageUnlocked(mSelectedSubject)) {
        std::vector<std::string> alunos;
        for (size_t i = 0; i < mGame->QuantosJogadores(); ++i) alunos.push_back(mGame->MatriculaDe(i));
        const Rival::Turma turma = Rival::DaTurma(mFichas, mSelectedSubject, mGame->NivelDeDificuldade(), alunos,
                                                  mGame->Sessoes().front().progresso);
        const Rival::Situacao s = Rival::Da(turma.colegas, turma.nota);
        rival = Rival::Frase(s);
        if (s.tipo == Rival::Tipo::Atras) corDoRival = Color::LightYellow;
        else if (s.tipo == Rival::Tipo::Lider) corDoRival = Color::LightGreen;
    }
    EscreverNoCartao(mRivalAtor, rival, corDoRival);

    // A fileira so aparece na materia que tem batalha; centrada, com as mencoes que ela tem.
    if (mMencoes) mMencoes->Mostrar(Mencoes::Da(mGame->Sessoes().front().progresso, materias, mSelectedSubject));

    // A medalha do 100 no Dificil: na materia aberta, com batalha, e so para quem ja tirou a nota cheia la.
    if (mMedalha) {
        mMedalha->SetIsVisible(m && !m->chefe.empty() && mGame->IsStageUnlocked(mSelectedSubject) &&
                               mGame->CemNoDificil(mSelectedSubject));
    }

    AtualizarMatricula();
}

bool StageSelect::CartaoGamer() const {
    const Materias::Materia* m = Materias::Carregadas().Por(mSelectedSubject);
    return m && m->secreta && !mGame->MateriaEscondida(mSelectedSubject);
}

namespace {
    /// O neon que corre pelo magenta, o ciano e o amarelo.
    SDL_Color Neon(const float t, const Uint8 alfa) {
        static const SDL_Color cores[3] = {{255, 60, 230, 255}, {60, 230, 255, 255}, {255, 220, 80, 255}};
        const float u = std::fmod(std::max(0.0f, t), 3.0f);
        const int k = static_cast<int>(u);
        const float f = u - static_cast<float>(k);
        const SDL_Color& a = cores[k % 3];
        const SDL_Color& b = cores[(k + 1) % 3];
        const auto mistura = [&](const Uint8 x, const Uint8 y) {
            return static_cast<Uint8>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * f);
        };
        return SDL_Color{mistura(a.r, b.r), mistura(a.g, b.g), mistura(a.b, b.b), alfa};
    }

    /// Um numero de 0 a 1 que so depende de 'k': cada faisca, cada fatia do glitch.
    float Sorte(const float k) {
        const float x = std::sin(k * 12.9898f) * 43758.5453f;
        return x - std::floor(x);
    }
}

void StageSelect::AtualizarCartaoGamer(const float deltaTime) {
    if (!mNeonDoCartao) return;
    mNeonDoCartao->Limpar();
    const bool gamer = CartaoGamer() && !Revelando();
    const auto mostrar = [&](Actor* a, const bool sim) {
        if (auto* dc = a ? a->GetComponent<DrawTextComponent>() : nullptr) dc->SetIsVisible(sim);
    };
    if (!gamer) {
        if (mEraGamer) {
            // De volta ao cartao de sempre.
            if (mMolduraDoCartao) {
                mMolduraDoCartao->SetMoldura(kCorDaMolduraDoCartao);
                mMolduraDoCartao->SetFundo(kCorDoFundoDoCartao);
            }
            mostrar(mSombraVermelha, false);
            mostrar(mSombraCiano, false);
            mostrar(mSeloSecreto, false);
            UpdateStageInfo();
        }
        mEraGamer = false;
        return;
    }
    if (!mEraGamer) {
        mEraGamer = true;
        mTempoGamer = 0.0f;
        UpdateStageInfo();   // as linhas que falam como jogo
    }
    mTempoGamer += deltaTime;
    const float t = mTempoGamer;
    const float meiaL = kCartaoLargura / 2.0f, meiaA = kCartaoAltura / 2.0f;
    const Vector2 de(kCartaoX - meiaL, kCartaoY - meiaA), ate(kCartaoX + meiaL, kCartaoY + meiaA);

    // A moldura em neon, e o brilho em volta: tres contornos que se apagam para fora.
    const SDL_Color neon = Neon(t * 0.6f, 255);
    if (mMolduraDoCartao) {
        mMolduraDoCartao->SetMoldura(neon);
        mMolduraDoCartao->SetFundo(SDL_Color{18, 6, 32, 232});
    }
    const auto contorno = [&](const Vector2& a, const Vector2& b, const SDL_Color c) {
        mNeonDoCartao->Acrescentar(a, Vector2(b.x, a.y), c);
        mNeonDoCartao->Acrescentar(Vector2(b.x, a.y), b, c);
        mNeonDoCartao->Acrescentar(b, Vector2(a.x, b.y), c);
        mNeonDoCartao->Acrescentar(Vector2(a.x, b.y), a, c);
    };
    for (int k = 1; k <= 3; ++k) {
        const Vector2 folga(3.0f * static_cast<float>(k), 3.0f * static_cast<float>(k));
        contorno(de - folga, ate + folga, Neon(t * 0.6f, static_cast<Uint8>(150 / k)));
    }
    // Os cantos de mira, grossos.
    const float braco = 28.0f;
    for (const Vector2& canto : {de, Vector2(ate.x, de.y), ate, Vector2(de.x, ate.y)}) {
        const float sx = canto.x < kCartaoX ? 1.0f : -1.0f, sy = canto.y < kCartaoY ? 1.0f : -1.0f;
        const Vector2 c = canto + Vector2(-sx * 8.0f, -sy * 8.0f);
        mNeonDoCartao->Preencher(c, c + Vector2(sx * braco, sy * 4.0f), SDL_Color{255, 255, 255, 230});
        mNeonDoCartao->Preencher(c, c + Vector2(sx * 4.0f, sy * braco), SDL_Color{255, 255, 255, 230});
    }

    // A tela de tubo: as linhas de varredura, e a barra clara que desce.
    for (float y = de.y + 2.0f; y < ate.y; y += 4.0f) {
        mNeonDoCartao->Acrescentar(Vector2(de.x + 2.0f, y), Vector2(ate.x - 2.0f, y), SDL_Color{0, 0, 0, 70});
    }
    const float barra = de.y + std::fmod(t, 2.4f) / 2.4f * kCartaoAltura;
    mNeonDoCartao->Preencher(Vector2(de.x + 2.0f, barra), Vector2(ate.x - 2.0f, std::min(ate.y, barra + 3.0f)),
                             SDL_Color{neon.r, neon.g, neon.b, 46});

    // O glitch: de vez em quando, umas fatias do cartao escorregam para o lado, em magenta e ciano.
    const bool glitch = std::fmod(t, 2.2f) < 0.14f;
    if (glitch) {
        const float vez = std::floor(t / 2.2f);
        for (int k = 0; k < 3; ++k) {
            const float y = de.y + 10.0f + Sorte(vez * 7.0f + static_cast<float>(k)) * (kCartaoAltura - 30.0f);
            const float h = 4.0f + 8.0f * Sorte(vez * 11.0f + static_cast<float>(k));
            const float dx = (Sorte(vez * 13.0f + static_cast<float>(k)) - 0.5f) * 28.0f;
            const SDL_Color c = k % 2 == 0 ? SDL_Color{255, 40, 200, 90} : SDL_Color{40, 230, 255, 90};
            mNeonDoCartao->Preencher(Vector2(de.x + 4.0f + dx, y), Vector2(ate.x - 4.0f + dx, y + h), c);
        }
    }
    // O titulo com aberracao cromatica: as sombras se afastam no glitch.
    if (mSombraVermelha) mSombraVermelha->SetPosition(Vector2(kCartaoX - (glitch ? 7.0f : 3.0f), kCartaoY - 86.f));
    if (mSombraCiano) mSombraCiano->SetPosition(Vector2(kCartaoX + (glitch ? 7.0f : 3.0f), kCartaoY - 86.f));
    mostrar(mSombraVermelha, true);
    mostrar(mSombraCiano, true);
    mostrar(mSeloSecreto, std::fmod(t, 0.9f) < 0.6f);

    // As faiscas de pixel, correndo pela beira do cartao.
    const float perimetro = 2.0f * (kCartaoLargura + kCartaoAltura);
    for (int k = 0; k < 12; ++k) {
        float s = std::fmod(Sorte(static_cast<float>(k) + 1.0f) * perimetro + t * 60.0f, perimetro);
        Vector2 p;
        const float fora = 16.0f;
        if (s < kCartaoLargura) p = Vector2(de.x + s, de.y - fora);
        else if ((s -= kCartaoLargura) < kCartaoAltura) p = Vector2(ate.x + fora, de.y + s);
        else if ((s -= kCartaoAltura) < kCartaoLargura) p = Vector2(ate.x - s, ate.y + fora);
        else p = Vector2(de.x - fora, ate.y - (s - kCartaoLargura));
        const float brilho = 0.5f + 0.5f * std::sin(t * 6.0f + static_cast<float>(k) * 1.7f);
        const float lado = 2.0f + 3.0f * brilho;
        mNeonDoCartao->Preencher(p - Vector2(lado, lado) * 0.5f, p + Vector2(lado, lado) * 0.5f,
                                 Neon(t * 0.6f + static_cast<float>(k) * 0.25f, static_cast<Uint8>(120 + 135 * brilho)));
    }

    // As letras em neon, trocando de cor dez vezes por segundo (cada troca refaz a letra).
    static constexpr float kTrocas = 0.1f;
    if (std::fmod(t, kTrocas) < deltaTime || t < deltaTime * 1.5f) {
        const auto vetor = [](const SDL_Color c) {
            return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f, static_cast<float>(c.b) / 255.0f);
        };
        if (auto* dc = mNomeAtor ? mNomeAtor->GetComponent<DrawTextComponent>() : nullptr) dc->SetColor(vetor(Neon(t * 0.6f + 1.0f, 255)));
        if (auto* dc = mEstadoAtor ? mEstadoAtor->GetComponent<DrawTextComponent>() : nullptr) {
            const float nota = mGame->GetMelhorNotaNoNivel(mSelectedSubject);
            if (nota <= 0.0f) dc->SetColor(std::fmod(t, 0.5f) < 0.25f ? Vector3(1.0f, 0.85f, 0.3f) : Vector3(1.0f, 0.3f, 0.9f));
            else dc->SetColor(Vector3(1.0f, 0.85f, 0.3f));
        }
    }
}

void StageSelect::AtualizarRodape(const std::string& acao) const {
    if (!mTrocarAtor) return;
    if (auto* dc = mTrocarAtor->GetComponent<DrawTextComponent>()) {
        dc->SetText(Painel::Rodape({{Painel::Jogador::Um, Painel::Botao::Um, acao},
                                    {Painel::Jogador::Um, Painel::Botao::Dois, "dificuldade"},
                                    {Painel::Jogador::Um, Painel::Botao::Tres, "boletim"},
                                    Painel::BotaoQuatro(Painel::Jogador::Um, "trocar aluno(s)"),
                        Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Start, "menu")},
                                   mGame->JeitoDoRodape()));
    }
}

void StageSelect::CriarMatricula() {
    const float topo = kMatriculaY - kMatriculaAltura / 2.0f;
    const float esquerda = kMatriculaX - kMatriculaLargura / 2.0f;
    const auto caixa = [&](const Vector2& onde, const float w, const float h, const SDL_Color& moldura,
                           const SDL_Color& fundo, const int espessura, const int ordem) {
        auto ator = std::make_unique<Actor>(this);
        ator->SetPosition(onde);
        auto* c = ator->AddComponent<DrawCaixaComponent>(static_cast<int>(w), static_cast<int>(h), moldura, fundo,
                                                         espessura, ordem);
        mMatricula.push_back(AddActor(std::move(ator)));
        return c;
    };
    const auto texto = [&](const Vector2& onde, const int tamanho, const int largura, const Vector3& cor,
                           const bool aEsquerda) {
        auto* dc = CriarTexto(*this, mStageSelectFont.get(), " ", onde, tamanho, largura, tamanho + 8, kOrdemDoCartao + 3);
        dc->SetColor(cor);
        dc->SetAEsquerda(aEsquerda);
        mMatricula.push_back(dc->GetOwner());
        return dc->GetOwner();
    };

    const SDL_Color ouro{255, 214, 72, 235};
    mMolduraDaMatricula = caixa(Vector2(kMatriculaX, kMatriculaY), kMatriculaLargura, kMatriculaAltura, ouro,
                                SDL_Color{16, 18, 32, 230}, 2, kOrdemDoCartao);
    mAbaDaMatricula = caixa(Vector2(kMatriculaX, topo + 14.0f), kMatriculaLargura, 28.0f, ouro, ouro, 0, kOrdemDoCartao + 1);
    mTituloDaMatricula = texto(Vector2(kMatriculaX, topo + 14.0f), 17, static_cast<int>(kMatriculaLargura) - 20,
                               Vector3(0.12f, 0.09f, 0.02f), false);

    // O que a optativa pede: uma marca e uma linha por item.
    const int larguraDoItem = static_cast<int>(kMatriculaLargura) - 60;
    for (int k = 0; k < kItensDaMatricula; ++k) {
        const float y = topo + 47.0f + 20.0f * static_cast<float>(k);
        mMarcas.push_back(caixa(Vector2(esquerda + 24.0f, y), 14.0f, 14.0f, SDL_Color{0, 0, 0, 0}, SDL_Color{0, 0, 0, 0}, 2,
                                kOrdemDoCartao + 2));
        mItens.push_back(texto(Vector2(esquerda + 40.0f + static_cast<float>(larguraDoItem) / 2.0f, y), 15, larguraDoItem,
                               Color::White, true));
    }

    // As horas: o saldo contra o preco, em blocos.
    mHorasDaMatricula = texto(Vector2(kMatriculaX, topo + 148.0f), 15, static_cast<int>(kMatriculaLargura) - 30,
                              Color::LightYellow, false);
    const float passo = 18.0f;
    const float x0 = kMatriculaX - passo * static_cast<float>(kBlocosDaMatricula - 1) / 2.0f;
    for (int k = 0; k < kBlocosDaMatricula; ++k) {
        mBlocos.push_back(caixa(Vector2(x0 + passo * static_cast<float>(k), topo + 170.0f), 14.0f, 12.0f,
                                SDL_Color{90, 98, 130, 220}, SDL_Color{34, 38, 58, 230}, 1, kOrdemDoCartao + 2));
    }

    // O botao, e o premio embaixo.
    mBotaoDaMatricula = caixa(Vector2(kMatriculaX, topo + 205.0f), 320.0f, 34.0f, SDL_Color{20, 16, 6, 255},
                              SDL_Color{60, 64, 80, 235}, 2, kOrdemDoCartao + 2);
    mTextoDoBotao = texto(Vector2(kMatriculaX, topo + 205.0f), 17, 300, Color::White, false);
    mPremioDaMatricula = texto(Vector2(kMatriculaX, topo + 243.0f), 14, static_cast<int>(kMatriculaLargura) - 24,
                               Color::LightGreen, false);
    MostrarMatricula(false);
}

void StageSelect::MostrarMatricula(const bool mostrar) const {
    for (Actor* a : mMatricula) {
        if (auto* dc = a ? a->GetComponent<DrawComponent>() : nullptr) dc->SetIsVisible(mostrar);
    }
}

void StageSelect::AtualizarMatricula() const {
    if (!mMolduraDaMatricula) return;
    const Materias::Lista& materias = Materias::Carregadas();
    const int preco = materias.PrecoDe(mSelectedSubject);
    const std::vector<size_t> quem = mGame->FechadaPara(mSelectedSubject);
    const bool vale = preco > 0 && !mGame->IsStageUnlocked(mSelectedSubject) && !quem.empty();
    MostrarMatricula(vale);
    if (!vale) {
        AtualizarRodape("jogar");
        return;
    }

    // A lista e a de quem ainda nao tem a optativa (na dupla, o primeiro deles).
    const size_t aluno = quem.front();
    const Progresso& p = mGame->Sessoes()[aluno].progresso;
    const bool dupla = mGame->QuantosJogadores() > 1;
    EscreverNoCartao(mTituloDaMatricula, std::string("MATRÍCULA NA OPTATIVA") +
                                             (dupla ? "  ·  J" + std::to_string(aluno + 1) : std::string()),
                     Vector3(0.12f, 0.09f, 0.02f));
    const std::vector<Materias::ItemDaExigencia> itens = materias.Itens(mSelectedSubject, p);
    bool regra = true;
    for (size_t k = 0; k < mItens.size(); ++k) {
        const bool tem = k < itens.size();
        if (auto* dc = mItens[k]->GetComponent<DrawTextComponent>()) dc->SetIsVisible(tem);
        mMarcas[k]->SetIsVisible(tem);
        if (!tem) continue;
        const bool ok = itens[k].cumprido;
        regra = regra && ok;
        EscreverNoCartao(mItens[k], itens[k].texto, ok ? Color::LightGreen : Color::LightPink);
        // Cumprido: o quadrado cheio, verde. Faltando: so a borda, rosa.
        mMarcas[k]->SetMoldura(ok ? SDL_Color{60, 170, 90, 255} : SDL_Color{255, 150, 170, 255});
        mMarcas[k]->SetFundo(ok ? SDL_Color{110, 230, 140, 255} : SDL_Color{20, 18, 30, 255});
    }

    // As horas em blocos: cada bloco e um pedaco do preco; o saldo enche da esquerda para a direita.
    const int saldo = Horas::Saldo(p.Atividades(), materias);
    const int blocos = std::min(preco, kBlocosDaMatricula);
    const bool chega = saldo >= preco;
    for (int k = 0; k < kBlocosDaMatricula; ++k) {
        DrawCaixaComponent* b = mBlocos[static_cast<size_t>(k)];
        b->SetIsVisible(k < blocos);
        const bool cheio = static_cast<float>(saldo) >= static_cast<float>(preco) * static_cast<float>(k + 1) / static_cast<float>(blocos);
        b->SetFundo(cheio ? (chega ? SDL_Color{255, 210, 70, 255} : SDL_Color{200, 160, 70, 255}) : SDL_Color{34, 38, 58, 230});
        b->SetMoldura(cheio ? SDL_Color{120, 90, 20, 255} : SDL_Color{90, 98, 130, 220});
    }
    EscreverNoCartao(mHorasDaMatricula,
                     "Preço: " + std::to_string(preco) + " h de horas complementares  ·  você tem " +
                         std::to_string(saldo) + " h",
                     chega ? Color::Gold : Color::LightPink);

    // O botao: apagado, pronto (piscando, em OnUpdate) ou pedindo a confirmacao.
    const bool pode = DaParaComprar();
    std::string rotulo;
    Vector3 corDoRotulo = Color::White;
    if (mConfirmandoCompra == mSelectedSubject && pode) {
        mBotaoDaMatricula->SetFundo(SDL_Color{230, 100, 50, 245});
        mBotaoDaMatricula->SetMoldura(SDL_Color{255, 230, 200, 255});
        rotulo = "CONFIRMAR: BOTÃO 1 DE NOVO";
        AtualizarRodape("confirmar a matrícula");
    } else if (pode) {
        mBotaoDaMatricula->SetFundo(SDL_Color{255, 214, 72, 240});
        mBotaoDaMatricula->SetMoldura(SDL_Color{120, 80, 10, 255});
        rotulo = "MATRICULAR-SE  ·  " + std::to_string(preco) + " h";
        corDoRotulo = Vector3(0.12f, 0.09f, 0.02f);
        AtualizarRodape("matricular-se");
    } else {
        mBotaoDaMatricula->SetFundo(SDL_Color{52, 56, 72, 235});
        mBotaoDaMatricula->SetMoldura(SDL_Color{90, 98, 130, 220});
        rotulo = !regra ? std::string("FALTA O QUE ESTÁ EM ROSA")
                        : "FALTAM " + std::to_string(preco - saldo) + " h PARA SE MATRICULAR";
        corDoRotulo = Color::LightPink;
        AtualizarRodape("jogar");
    }
    EscreverNoCartao(mTextoDoBotao, rotulo, corDoRotulo);

    // O premio: o professor dela vira orientador do TCC.
    const Materias::Materia* m = materias.Por(mSelectedSubject);
    EscreverNoCartao(mPremioDaMatricula,
                     "Prêmio: o Prof. " + (m ? m->professor : std::string()) + " vira seu orientador no TCC",
                     Color::LightGreen);
}
