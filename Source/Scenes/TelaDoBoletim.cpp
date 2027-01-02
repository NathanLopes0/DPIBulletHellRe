//
// A tela do boletim do semestre: as materias do aluno, periodo a periodo.
//

#include "TelaDoBoletim.h"

#include <SDL_scancode.h>
#include <cstdio>

#include "FundoDeCena.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Aluno/FichaArquivo.h"
#include "../Aluno/Matricula.h"
#include "../Aluno/Ranking.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Curso/MateriasArquivo.h"
#include "../Curso/Semestre.h"
#include "../Entrada/Painel.h"
#include "../Interface/Hud.h"
#include "../Interface/Idioma.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/Game.h"
#include "../Regras/Nota.h"

namespace {
    /// As colunas, em fracao da largura: o periodo numa coluna estreita (so na primeira materia
    /// dele), a materia, e o resto em colunas estreitas.
    constexpr float kColunaPeriodo    = 0.03f;
    constexpr float kColunaMateria    = 0.12f;
    constexpr float kColunaProfessor  = 0.42f;
    constexpr float kColunaNota       = 0.515f;
    constexpr float kColunaSituacao   = 0.59f;
    constexpr float kColunaTentativas = 0.685f;
    constexpr float kColunaMencoes    = 0.73f;

    /// O titulo e o nome (da altura): com os broches, eles sobem e dao o lugar.
    constexpr float kTituloEm = 0.075f, kTituloComBroches = 0.04f;
    constexpr float kNomeEm = 0.13f, kNomeComBroches = 0.086f;
    constexpr float kBrochesEm = 0.136f;
    constexpr int kLetraDoNome = 24;
    /// O quadro do broche do cursor, por cima do comeco da tabela.
    constexpr float kQuadroEm = 0.232f;
    constexpr float kLarguraDoQuadro = 820.0f;
    constexpr float kAlturaDoQuadro = 104.0f;
    constexpr int kOrdemDoQuadro = 300;
    const SDL_Color kMolduraDoQuadro{255, 214, 90, 230};
    const SDL_Color kFundoDoQuadro{14, 18, 36, 250};

    constexpr float kTopoDaTabela = 0.215f;
    constexpr float kPassoDaTabela = 0.034f;
    constexpr int kLetraDaTabela = 18;
    /// A largura da coluna da materia: o nome que passa dela e encurtado ate caber.
    constexpr int kLarguraDoNome = 362;
    const SDL_Color kCorDoFio{96, 118, 170, 110};

    const Vector3 kApagado(0.55f, 0.57f, 0.62f);
    const Vector3 kTituloDaColuna(0.62f, 0.78f, 0.95f);

    Vector3 CorDa(const Boletim::Linha& l) {
        switch (l.situacao) {
            case Boletim::Situacao::Aprovade:  return Nota::ECheia(l.melhor) ? Color::Gold : Color::LightGreen;
            case Boletim::Situacao::Reprovade: return Color::LightPink;
            case Boletim::Situacao::ACursar:   return Color::White;
            case Boletim::Situacao::Fechada:   return kApagado;
        }
        return Color::White;
    }
}

TelaDoBoletim::TelaDoBoletim(Game* game)
    : Scene(game, SceneType::Boletim),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void TelaDoBoletim::Load() {

    // Quem voltou da troca de personagem cai no mesmo aluno.
    mAluno = mGame->AlunoDoBoletim();

    CriarFundoDoCorredor(*this);

    const auto altura  = static_cast<float>(mGame->GetWindowHeight());
    const auto largura = static_cast<float>(mGame->GetWindowWidth());

    // A turma, para a posicao no curso.
    const Materias::Lista& materias = Materias::Carregadas();
    for (const auto& matricula : FichaArquivo::ListarMatriculas()) {
        Exportacao::FichaDeAluno f;
        f.matricula = matricula;
        f.progresso = FichaArquivo::Carregar(matricula, materias).progresso;
        mFichas.push_back(f);
    }

    mTituloAtor = Texto("BOLETIM DO SEMESTRE", largura / 2.0f, altura * kTituloEm, 40, 900);
    mAlunoAtor = Texto(" ", largura / 2.0f, altura * kNomeEm, kLetraDoNome, 900);
    CriarBroches();

    // Os titulos das colunas.
    const float yTitulos = altura * 0.18f;
    const auto titulo = [&](const char* t, const float x, const int w) {
        Escrever(Texto(t, largura * x, yTitulos, 18, w, true), t, kTituloDaColuna);
    };
    titulo("Período", kColunaPeriodo, 100);
    titulo("Matéria", kColunaMateria, 340);
    titulo("Professor", kColunaProfessor, 110);
    titulo("Nota", kColunaNota, 90);
    titulo("Situação", kColunaSituacao, 110);
    titulo("Tent.", kColunaTentativas - 0.01f, 60);
    titulo("Menções", kColunaMencoes, 200);

    for (size_t i = 0; i < kLinhasDaTabela; ++i) {
        const float y = altura * (kTopoDaTabela + kPassoDaTabela * static_cast<float>(i));
        LinhaDeTela l;
        l.periodo    = Texto(" ", largura * kColunaPeriodo, y, 16, 100, true);
        l.materia    = Texto(" ", largura * kColunaMateria, y, kLetraDaTabela, kLarguraDoNome, true);
        l.professor  = Texto(" ", largura * kColunaProfessor, y, kLetraDaTabela, 110, true);
        l.nota       = Texto(" ", largura * kColunaNota, y, kLetraDaTabela, 90, true);
        l.situacao   = Texto(" ", largura * kColunaSituacao, y, kLetraDaTabela, 110, true);
        l.tentativas = Texto(" ", largura * kColunaTentativas, y, kLetraDaTabela, 50, true);
        l.mencoes    = std::make_unique<SelosDeMencao>(*this, Vector2(largura * kColunaMencoes, y), 200, true);
        mLinhas.push_back(std::move(l));
    }

    // Os fios entre os periodos (redesenhados com a tabela).
    auto fios = std::make_unique<Actor>(this);
    mFios = fios->AddComponent<DrawLinhasComponent>(60);
    AddActor(std::move(fios));

    // O que cada selo quer dizer esta no Como Jogar: aqui o espaco e das materias.
    mResumoAtor  = Texto(" ", largura / 2.0f, altura * 0.865f, 24, 1100);
    mPosicaoAtor = Texto(" ", largura / 2.0f, altura * 0.91f, 18, 1100);
    mRodape = CriarRodape(*this, mFonte.get(), {});

    Redesenhar();
}

void TelaDoBoletim::CriarBroches() {
    const auto altura  = static_cast<float>(mGame->GetWindowHeight());
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    mBroches = std::make_unique<FileiraDeBroches>(*this, Vector2(meio, altura * kBrochesEm));
    mBrocheDoNome = FileiraDeBroches::CriarODoNome(*this, Vector2(meio, altura * kNomeEm));

    const float y = altura * kQuadroEm;
    mQuadro = CriarCaixa(*this, Vector2(meio, y), kLarguraDoQuadro, kAlturaDoQuadro, kMolduraDoQuadro, kFundoDoQuadro, 2,
                         kOrdemDoQuadro);
    const auto linha = [&](const float dy, const int tamanho) {
        return CriarTexto(*this, mFonte.get(), " ", Vector2(meio, y + dy), tamanho, static_cast<int>(kLarguraDoQuadro) - 30,
                          tamanho + 8, kOrdemDoQuadro + 1)->GetOwner();
    };
    mNomeDoBroche     = linha(-31.0f, 24);
    mComoGanhar       = linha(1.0f, 20);
    mSituacaoDoBroche = linha(31.0f, 18);
}

bool TelaDoBoletim::TemBroches() const {
    const Progresso& progresso = mGame->Sessoes()[mAluno].progresso;
    return Semestre::Liberado(Materias::Carregadas(), progresso) || !progresso.MencoesDoSemestre().empty() ||
           !progresso.ClassesFechadas().empty();
}

void TelaDoBoletim::MostrarOBroche() {
    const bool dentro = mNoBroche >= 0;
    mBroches->Apontar(mNoBroche);
    mQuadro->SetIsVisible(dentro);
    MostrarAtores({mNomeDoBroche, mComoGanhar, mSituacaoDoBroche}, dentro);
    if (!dentro) return;

    using RecordeDoSemestre::Mencao;
    const Progresso& progresso = mGame->Sessoes()[mAluno].progresso;
    const Mencao m = RecordeDoSemestre::kTodas[static_cast<size_t>(mNoBroche)];
    const bool tem = progresso.TemMencaoDoSemestre(m);
    const bool dourada = m == Mencao::TurmaFechada && progresso.TemMencaoDoSemestre(Mencao::TurmaDourada);
    Escrever(mNomeDoBroche, RecordeDoSemestre::Nome(dourada ? Mencao::TurmaDourada : m), tem ? Color::Gold : Color::White);
    Escrever(mComoGanhar, RecordeDoSemestre::ComoGanhar(dourada ? Mencao::TurmaDourada : m), Color::White);
    std::string situacao = !tem ? "Ainda falta ganhar."
                           : progresso.Broche() == RecordeDoSemestre::Chave(m) ? "Está ao lado do seu nome."
                                                                               : "Você já ganhou.";
    if (tem && m == Mencao::TurmaFechada && !dourada) {
        situacao += " " + RecordeDoSemestre::FaltaParaADourada(progresso.ClassesFechadas());
    }
    Escrever(mSituacaoDoBroche, situacao, tem ? Color::LightGreen : kApagado);
}

void TelaDoBoletim::NosBroches(const bool confirmou, const bool voltou, const bool esquerda, const bool direita) {
    constexpr int kQuantos = static_cast<int>(RecordeDoSemestre::kBroches);
    if (voltou) {
        mNoBroche = -1;
        SonsDeMenu::Mudar(mGame);
    } else if (confirmou) {
        if (!mGame->AlternarBroche(RecordeDoSemestre::kTodas[static_cast<size_t>(mNoBroche)], mAluno)) return;
        SonsDeMenu::Confirmar(mGame);
        Redesenhar();
        return;
    } else if (esquerda || direita) {
        mNoBroche = (mNoBroche + (direita ? 1 : kQuantos - 1)) % kQuantos;
        SonsDeMenu::Mudar(mGame);
    } else {
        return;
    }
    MostrarOBroche();
    EscreverRodape();
}

Actor* TelaDoBoletim::Texto(const std::string& conteudo, const float x, const float y, const int tamanho,
                            const int larguraMaxima, const bool aEsquerda) {
    // Uma coluna alinhada a esquerda e desenhada a partir do x dado, e nao centrada nele.
    const Vector2 onde(aEsquerda ? x + static_cast<float>(larguraMaxima) / 2.0f : x, y);
    DrawTextComponent* texto = CriarTexto(*this, mFonte.get(), conteudo, onde, tamanho, larguraMaxima, tamanho + 8);
    texto->SetAEsquerda(aEsquerda);
    return texto->GetOwner();
}

void TelaDoBoletim::Escrever(Actor* ator, const std::string& texto, const Vector3& cor) {
    if (!ator) return;
    if (auto* t = ator->GetComponent<DrawTextComponent>()) {
        // Espaco, e nao vazio: texto vazio nao gera textura.
        t->SetText(texto.empty() ? " " : texto);
        t->SetColor(cor);
    }
}

void TelaDoBoletim::Redesenhar() {

    const Materias::Lista& materias = Materias::Carregadas();
    const auto& sessoes = mGame->Sessoes();
    if (mAluno >= sessoes.size()) mAluno = 0;
    mGame->LembrarAlunoDoBoletim(mAluno);
    const bool dupla = sessoes.size() > 1;
    const std::string& matricula = mGame->MatriculaDe(mAluno);
    const bool visitante = matricula.empty() || matricula == Matricula::kVisitante;

    // Quem: a matricula, ou o aviso de que o visitante nao salva; na dupla, na cor do aluno.
    std::string quem = visitante ? std::string("Visitante - não salva") : "Matrícula " + matricula;
    if (dupla) quem = "Estudante " + std::to_string(mAluno + 1) + ": " + quem;
    const Hud::Rgb c = Hud::CorDoAluno(mAluno);
    Escrever(mAlunoAtor, quem, dupla ? Vector3(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f) : Color::LightBlue);

    // Os broches do semestre, e o que ele escolheu ao lado do nome.
    const Progresso& progresso = sessoes[mAluno].progresso;
    const bool comBroches = TemBroches();
    const auto noLugar = [this](Actor* ator, const float y) {
        ator->SetPosition(Vector2(ator->GetPosition().x, static_cast<float>(mGame->GetWindowHeight()) * y));
    };
    noLugar(mTituloAtor, comBroches ? kTituloComBroches : kTituloEm);
    noLugar(mAlunoAtor, comBroches ? kNomeComBroches : kNomeEm);
    if (comBroches) mBroches->Mostrar(progresso);
    else mBroches->Esconder();
    if (FileiraDeBroches::MostrarODoNome(mBrocheDoNome, progresso)) {
        mBrocheDoNome->GetOwner()->SetPosition(FileiraDeBroches::AoLadoDe(
            mAlunoAtor->GetPosition(), static_cast<float>(mFonte->LarguraDe(quem, kLetraDoNome))));
    }
    MostrarOBroche();

    // A tabela: uma linha por materia; o periodo so na primeira dele, com um fio em cima.
    const Boletim::Dados d = Boletim::Montar(sessoes[mAluno].progresso, materias);
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    if (mFios) mFios->Limpar();
    size_t i = 0;
    std::string secao;
    const auto vazia = [&](const LinhaDeTela& l) {
        for (Actor* a : {l.periodo, l.materia, l.professor, l.nota, l.situacao, l.tentativas}) Escrever(a, " ", Color::White);
        l.mencoes->Esconder();
    };
    for (const Boletim::Linha& l : d.linhas) {
        if (i >= mLinhas.size()) break;
        const std::string essa = Boletim::Secao(l);
        if (essa != secao) {
            secao = essa;
            Escrever(mLinhas[i].periodo, secao, l.optativa ? Color::LightBlue : Color::Gold);
            if (i > 0 && mFios) {
                const float y = altura * (kTopoDaTabela + kPassoDaTabela * (static_cast<float>(i) - 0.5f));
                mFios->Acrescentar(Vector2(largura * kColunaPeriodo, y), Vector2(largura * 0.97f, y), kCorDoFio);
            }
        } else {
            Escrever(mLinhas[i].periodo, " ", Color::White);
        }
        const Vector3 cor = CorDa(l);
        // Traduzido aqui: o nome cortado ja nao teria traducao.
        const std::string nome = Idioma::NaTela(l.nome.empty() ? l.codigo : l.codigo + " - " + l.nome);
        // Encurta letra a letra ate caber numa linha so (a medida e a da fonte de verdade).
        std::string cabe = nome;
        for (size_t letras = nome.size(); letras > 4 && mFonte->LarguraDe(cabe, kLetraDaTabela) > kLarguraDoNome - 6; --letras) {
            cabe = Boletim::Encurtar(nome, letras);
        }
        Escrever(mLinhas[i].materia, cabe,
                 l.situacao == Boletim::Situacao::Fechada ? kApagado : Color::White);
        Escrever(mLinhas[i].professor, l.professor, l.situacao == Boletim::Situacao::Fechada ? kApagado : Color::White);
        Escrever(mLinhas[i].nota, Boletim::Nota(l.melhor), cor);
        Escrever(mLinhas[i].situacao, Boletim::NomeDa(l.situacao), cor);
        Escrever(mLinhas[i].tentativas, Boletim::Tentativas(l), Color::White);
        mLinhas[i].mencoes->Mostrar(Mencoes::Da(sessoes[mAluno].progresso, materias, l.materia));
        ++i;
    }
    for (; i < mLinhas.size(); ++i) vazia(mLinhas[i]);

    // O resumo: o CR, as aprovadas e as mencoes do curso.
    const Mencoes::Total mencoes = Mencoes::DoCurso(sessoes[mAluno].progresso, materias);
    char cr[32];
    std::snprintf(cr, sizeof(cr), "%.2f", static_cast<double>(d.cr));
    std::string resumo = std::string("CR: ") + (d.cursadas > 0 ? cr : "-") + "     Aprovadas: " +
                         std::to_string(d.aprovadas) + " de " + std::to_string(d.total);
    resumo += "     Menções: " + std::to_string(mencoes.ganhas) + " de " + std::to_string(mencoes.possiveis);
    Escrever(mResumoAtor, resumo, Color::White);

    // A posicao no curso, pela media do curso no nivel da partida - so de quem tem ficha.
    std::string posicao = "O CR é a média das melhores notas das matérias cursadas.";
    if (!visitante) {
        const int p = Ranking::PosicaoNoGeral(mFichas, materias.DoGeral(), mGame->NivelDeDificuldade(), matricula);
        if (p > 0) {
            posicao = "Posição no curso: " + std::to_string(p) + "º (" +
                      (mGame->NivelDeDificuldade() == Dificuldade::Nivel::Dificil ? "Difícil" : "Normal") + ")";
        }
    }
    Escrever(mPosicaoAtor, posicao, Color::LightBlue);

    EscreverRodape();
}

void TelaDoBoletim::EscreverRodape() {
    std::vector<Painel::Acao> itens;
    if (mNoBroche >= 0) {
        const Progresso& progresso = mGame->Sessoes()[mAluno].progresso;
        const RecordeDoSemestre::Mencao m = RecordeDoSemestre::kTodas[static_cast<size_t>(mNoBroche)];
        itens.push_back(Painel::Manche(Painel::Jogador::Um, "escolher"));
        if (progresso.TemMencaoDoSemestre(m)) {
            const bool usa = progresso.Broche() == RecordeDoSemestre::Chave(m);
            itens.emplace_back(Painel::Jogador::Um, Painel::Botao::Um, usa ? "tirar do nome" : "pôr ao lado do nome");
        }
        itens.emplace_back(Painel::Jogador::Um, Painel::Botao::Dois, "voltar");
        mRodape->SetAcoes(itens);
        return;
    }
    if (TemBroches()) itens.emplace_back(Painel::Jogador::Um, Painel::Botao::Um, "broches");
    if (mGame->Sessoes().size() > 1) itens.push_back(Painel::Manche(Painel::Jogador::Um, "trocar de boletim", Painel::kParaOsLados));
    itens.push_back(Painel::Manche(Painel::Jogador::Um, "personagem", Painel::kSoParaCima));
    itens.emplace_back(Painel::Jogador::Um, Painel::Botao::Dois, "voltar");
    itens.emplace_back(Painel::Jogador::Um, Painel::Botao::Tres, "ranking");
    mRodape->SetAcoes(itens);
}

void TelaDoBoletim::OnProcessInput(const Uint8* keyState) {

    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];
    const bool confirmar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um) ||
                           keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool confirmou = mBordaConfirmar.Bateu(confirmar);
    const bool voltou = mBordaVoltar.Bateu(voltar);
    const bool esquerda = mBordaEsquerda.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Esquerda));
    const bool direita = mBordaDireita.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Direita));
    if (mNoBroche >= 0) {
        NosBroches(confirmou, voltou, esquerda, direita);
        return;
    }
    if (confirmou && TemBroches()) {
        mNoBroche = 0;
        SonsDeMenu::Confirmar(mGame);
        MostrarOBroche();
        EscreverRodape();
        return;
    }
    if (voltou) {
        mGame->RequestSceneChange(SceneType::StageSelect);
        return;
    }

    // A personagem do aluno em tela, quando ele quiser: a criacao de personagem volta para ca.
    if (mBordaPersonagem.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Cima))) {
        mGame->EditarPersonagem(mAluno, SceneType::Boletim);
        return;
    }

    // O ranking da materia em foco na selecao - ou o do curso, se nenhuma estiver.
    const bool ranking = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres);
    if (mBordaRanking.Bateu(ranking)) {
        const int materia = mGame->MateriaEmFoco();
        mGame->PedirRanking(Game::PedidoDeRanking{materia < 0, materia < 0 ? 0 : materia, SceneType::Boletim});
        mGame->RequestSceneChange(SceneType::Ranking);
        return;
    }

    // Na dupla, o manche para os lados troca de aluno.
    const size_t quantos = mGame->Sessoes().size();
    if ((esquerda || direita) && quantos > 1) {
        mAluno = (mAluno + (direita ? 1 : quantos - 1)) % quantos;
        Redesenhar();
    }
}
