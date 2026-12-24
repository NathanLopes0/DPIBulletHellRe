//
// A tela que mostra as maiores notas de cada materia.
//

#include "TelaDeRanking.h"
#include "TextoDeCena.h"
#include "../Entrada/Painel.h"
#include "FundoDeCena.h"

#include <SDL_scancode.h>
#include <algorithm>
#include <iomanip>
#include <sstream>

#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "../Aluno/FichaArquivo.h"
#include "../Motor/Font.h"
#include "../Motor/Game.h"
#include "../Curso/MateriasArquivo.h"
#include "../Curso/Semestre.h"
#include "../Regras/Nota.h"
#include "../Aluno/Ranking.h"
#include "../Aluno/Matricula.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Personagem/ComporPersonagem.h"
#include "../Personagem/PersonagensArquivo.h"

namespace {

    /// Quantas posicoes cabem na tela. O resto da lista existe, so nao e exibido:
    /// quem nao esta aqui ve a propria posicao no rodape.
    constexpr size_t kQuantasLinhas = 8;

    constexpr float kPrimeiraLinha      = 0.275f;
    constexpr float kEspacoEntreLinhas  = 0.067f;

    /// As colunas, em fracao da largura.
    constexpr float kColunaPosicao   = 0.26f;
    constexpr float kColunaMatricula = 0.38f;
    constexpr float kColunaJogadas   = 0.55f;   // so no geral
    constexpr float kColunaNota      = 0.72f;

    /// O avatar fica entre a posicao e o nome: um so na lista de solo, os dois juntos na de dupla.
    constexpr float kColunaAvatar = 0.37f;
    constexpr float kColunaAvataresDaDupla[] = {0.35f, 0.385f};
    constexpr float kEscalaDoAvatar = 0.75f;

    /// A coluna da dupla ocupa o lugar da matricula, e e mais larga: cabem duas
    /// matriculas e o "+" entre elas.
    constexpr float kColunaDupla  = 0.355f;
    constexpr int   kLarguraDupla = 300;
    constexpr int   kTamanhoDupla = 26;

    /// " e ", e nao " + ".
    const std::string kEntreOsDois = " e ";

    /// As abas das listas, logo abaixo do titulo. Em fracao da largura, para caberem na tela
    /// do gabinete, que e mais estreita que a do computador.
    constexpr float kAlturaDasAbas = 0.185f;
    constexpr float kEntreAbas = 0.21f;
    constexpr float kLarguraDaAba = 0.19f;
    /// Com as seis, mais juntas e com a letra menor.
    constexpr size_t kAbasLargas = 4;
    constexpr float kEntreAbasJuntas = 0.158f;
    constexpr float kLarguraDaAbaJunta = 0.15f;
    constexpr int kAlturaDaAba = 40;

    /// A aba aberta tem a moldura e o nome em dourado, como a linha escolhida
    /// nas Opcoes; as outras ficam apagadas, mas legiveis.
    const SDL_Color kMolduraDaAba{255, 214, 90, 255};
    const SDL_Color kFundoDaAba{58, 52, 34, 190};
    const SDL_Color kMolduraApagada{235, 235, 235, 70};
    const SDL_Color kFundoApagado{34, 38, 48, 120};
    const Vector3 kNomeApagado(0.62f, 0.64f, 0.70f);

    std::string ComDuasCasas(const float nota) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(2) << nota;
        return s.str();
    }
}

TelaDeRanking::TelaDeRanking(Game* game)
    : Scene(game, SceneType::Ranking),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void TelaDeRanking::Load() {

    CriarFundoDoCorredor(*this);

    const auto altura  = static_cast<float>(mGame->GetWindowHeight());
    const auto largura = static_cast<float>(mGame->GetWindowWidth());

    mPedido = mGame->RankingPedido();

    const Materias::Lista& materias = Materias::Carregadas();

    // As fichas sao lidas uma vez, com a aparencia de cada um e quem ja se formou.
    const Personagens::Formatura& formatura = Personagens::Carregado().formatura;
    const int materiaDaFormatura = formatura.Existe() ? materias.IndiceDe(formatura.materia) : -1;
    for (const auto& matricula : FichaArquivo::ListarMatriculas()) {
        const Ficha::Dados dados = FichaArquivo::Carregar(matricula, materias);
        Exportacao::FichaDeAluno f;
        f.matricula = matricula;
        f.progresso = dados.progresso;
        mFichas.push_back(f);
        if (!dados.aparencia.Vazia()) mAparencias[matricula] = dados.aparencia;
        if (materiaDaFormatura >= 0 && dados.progresso.Aprovado(materiaDaFormatura)) mFormados.insert(matricula);
    }

    mTituloAtor    = Texto(" ", largura / 2.0f, altura * 0.11f, 44, 900);

    // As abas: as listas das notas, as dos semestres, ou as duas.
    mListas = Ranking::Abas(!mPedido.semestre, ComSemestres());
    std::vector<std::string> nomes{"Sozinho", "Em dupla"};
    if (!mPedido.semestre) {
        nomes.clear();
        for (const Ranking::Lista& lista : mListas) nomes.push_back(Ranking::NomeDaLista(lista));
    }
    const bool juntas = nomes.size() > kAbasLargas;
    const float larguraDaAba = largura * (juntas ? kLarguraDaAbaJunta : kLarguraDaAba);
    for (size_t i = 0; i < nomes.size(); ++i) {
        const float x = largura / 2.0f + (static_cast<float>(i) - static_cast<float>(nomes.size() - 1) / 2.0f)
                                         * largura * (juntas ? kEntreAbasJuntas : kEntreAbas);
        auto aba = std::make_unique<Actor>(this);
        aba->SetPosition(Vector2(x, altura * kAlturaDasAbas));
        mAbas.push_back(aba->AddComponent<DrawCaixaComponent>(static_cast<int>(larguraDaAba),
                                                              kAlturaDaAba, kMolduraApagada, kFundoApagado,
                                                              2, 100));
        AddActor(std::move(aba));
        const auto larguraDoNome = static_cast<int>(larguraDaAba) - (juntas ? 8 : 16);
        mNomesDasAbas.push_back(Texto(nomes[i], x, altura * kAlturaDasAbas, juntas ? 19 : 22, larguraDoNome)
                                    ->GetComponent<DrawTextComponent>());
    }

    mSubtituloAtor = Texto(" ", largura / 2.0f, altura * 0.80f, 22, 1100);
    if (const auto dc = mSubtituloAtor->GetComponent<DrawTextComponent>()) {
        dc->SetColor(Color::LightBlue);   // e uma nota de rodape, nao um titulo
    }
    mRodapeAtor = Texto(" ", largura / 2.0f, altura * 0.93f, 22, 1000);

    // Comeca na lista da partida.
    const bool emDupla = mGame->QuantosJogadores() > 1;
    mLista = mPedido.semestre ? (emDupla ? 1 : 0)
                              : Ranking::IndiceDaLista(emDupla ? Progresso::Modo::Dupla : Progresso::Modo::Solo,
                                                       mGame->NivelDeDificuldade());

    // As linhas sao criadas uma vez e reescritas na troca de materia.
    for (size_t i = 0; i < kQuantasLinhas; ++i) {
        const float y = altura * (kPrimeiraLinha + kEspacoEntreLinhas * static_cast<float>(i));
        mPosicaoAtores.push_back  (Texto(" ", largura * kColunaPosicao,   y, 30, 120, true));
        mMatriculaAtores.push_back(Texto(" ", largura * kColunaMatricula, y, 30, 260, true));
        mDuplaAtores.push_back    (Texto(" ", largura * kColunaDupla, y,
                                         kTamanhoDupla, kLarguraDupla, true));
        mJogadasAtores.push_back  (Texto(" ", largura * kColunaJogadas,  y, 24, 220, true));
        mNotaAtores.push_back     (Texto(" ", largura * kColunaNota,      y, 30, 220, true));
    }

    // Duas mensagens que ocupam o lugar da lista quando ela nao serve.
    mVazioAtor = Texto(" ", largura / 2.0f, altura * 0.45f, 28, 1000);
    mSuaPosicaoAtor = Texto(" ", largura / 2.0f, altura * 0.86f, 26, 1000);

    Redesenhar();
}

bool TelaDeRanking::ComSemestres() const {
    if (mPedido.semestre) return true;
    if (!mPedido.geral) return false;   // o de uma materia so tem as notas dela
    if (mGame->SemestreLiberado()) return true;
    const Materias::Lista& materias = Materias::Carregadas();
    return std::any_of(mFichas.begin(), mFichas.end(), [&](const Exportacao::FichaDeAluno& f) {
        return Semestre::Liberado(materias, f.progresso) || f.progresso.MelhorSemestre() ||
               f.progresso.MelhorSemestre(Progresso::Modo::Dupla);
    });
}

Actor* TelaDeRanking::Texto(const std::string& conteudo, const float x, const float y,
                            const int tamanho, const int larguraMaxima, const bool aEsquerda) {
    // Uma coluna alinhada a esquerda e desenhada a partir do x dado, e nao centrada nele.
    const Vector2 onde(aEsquerda ? x + static_cast<float>(larguraMaxima) / 2.0f : x, y);
    return CriarTexto(*this, mFonte.get(), conteudo, onde, tamanho, larguraMaxima, tamanho + 8)->GetOwner();
}

void TelaDeRanking::AcenderAAba() {
    for (size_t i = 0; i < mAbas.size(); ++i) {
        const bool aberta = static_cast<int>(i) == mLista;
        mAbas[i]->SetMoldura(aberta ? kMolduraDaAba : kMolduraApagada);
        mAbas[i]->SetFundo(aberta ? kFundoDaAba : kFundoApagado);
        mNomesDasAbas[i]->SetColor(aberta ? Color::Gold : kNomeApagado);
    }
}

void TelaDeRanking::Redesenhar() {

    AcenderAAba();
    if (ListaAtual().semestre) {
        RedesenharSemestres();
        return;
    }

    const Materias::Lista& materias = Materias::Carregadas();
    // A media do curso conta as materias de DoGeral: a secreta fica de fora.
    const std::vector<int> contadas = materias.DoGeral();

    auto escrever = [](Actor* ator, const std::string& texto) {
        if (!ator) return;
        if (const auto dc = ator->GetComponent<DrawTextComponent>()) {
            // Espaco, e nao vazio: texto vazio nao gera textura.
            dc->SetText(texto.empty() ? " " : texto);
        }
    };
    auto pintar = [](Actor* ator, const Vector3& cor) {
        if (!ator) return;
        if (const auto dc = ator->GetComponent<DrawTextComponent>()) dc->SetColor(cor);
    };

    const Ranking::Lista& lista = ListaAtual();
    const bool duplas = EmDupla();

    if (mPedido.geral) {
        escrever(mTituloAtor, "MEDIA DO CURSO");
        escrever(mSubtituloAtor,
                 "Soma das melhores notas dividida pelas "
                 + std::to_string(contadas.size()) + " materias.");
    }
    else {
        const Materias::Materia* m = materias.Por(mPedido.materia);
        escrever(mTituloAtor, "MAIORES NOTAS  -  " + (m ? m->nome : std::string("?")));
        escrever(mSubtituloAtor, "");
    }

    // As duas formas de lista sao lidas, e a que nao esta em uso sai vazia.
    const auto linhas = duplas
        ? std::vector<Ranking::Linha>{}
        : (mPedido.geral ? Ranking::Geral(mFichas, contadas, lista.nivel, kQuantasLinhas)
                         : Ranking::DaMateria(mFichas, mPedido.materia, lista.nivel, kQuantasLinhas));

    const auto deDupla = !duplas
        ? std::vector<Ranking::LinhaDeDupla>{}
        : (mPedido.geral ? Ranking::DuplasGeral(mFichas, contadas, lista.nivel, kQuantasLinhas)
                         : Ranking::DuplasDaMateria(mFichas, mPedido.materia, lista.nivel, kQuantasLinhas));

    const size_t quantasTem = duplas ? deDupla.size() : linhas.size();

    // Os avatares sao de alunos, e trocam com a lista.
    for (Actor* a : mAvatares) if (a) a->SetState(ActorState::Destroy);
    mAvatares.clear();
    const auto largura = static_cast<float>(mGame->GetWindowWidth());

    for (size_t i = 0; i < kQuantasLinhas; ++i) {

        const bool temLinha = i < quantasTem;

        const int  posicao  = temLinha ? (duplas ? deDupla[i].posicao : linhas[i].posicao) : 0;
        const float nota    = temLinha ? (duplas ? deDupla[i].nota : linhas[i].nota) : 0.0f;
        const float extra   = temLinha ? (duplas ? deDupla[i].extra : linhas[i].extra) : 0.0f;
        const int  jogadas  = temLinha ? (duplas ? deDupla[i].materiasJogadas
                                                 : linhas[i].materiasJogadas) : 0;

        escrever(mPosicaoAtores[i], temLinha ? std::to_string(posicao) : "");
        if (temLinha) {
            const float y = mPosicaoAtores[i]->GetPosition().y;
            if (duplas) {
                Avatar(deDupla[i].um, Vector2(largura * kColunaAvataresDaDupla[0], y));
                Avatar(deDupla[i].dois, Vector2(largura * kColunaAvataresDaDupla[1], y));
            } else {
                Avatar(linhas[i].matricula, Vector2(largura * kColunaAvatar, y));
            }
        }
        escrever(mNotaAtores[i],    temLinha ? ComDuasCasas(nota) : "");

        // Uma das duas colunas de nome fica vazia.
        // As matriculas dos outros saem borradas (Matricula::ParaOutros): o ranking e publico.
        escrever(mMatriculaAtores[i], (temLinha && !duplas) ? Matricula::ParaOutros(linhas[i].matricula) : "");
        escrever(mDuplaAtores[i],
                 (temLinha && duplas)
                     ? Matricula::ParaOutros(deDupla[i].um) + kEntreOsDois + Matricula::ParaOutros(deDupla[i].dois)
                     : "");

        // So no geral: no ranking de uma materia a contagem seria sempre "1 de
        // 11" e nao diria nada. La, a coluna mostra a nota extra de quem tirou 100: "+37.5".
        const bool comExtra = temLinha && !mPedido.geral && Nota::ECheia(nota) && extra > 0.0f;
        escrever(mJogadasAtores[i],
                 (temLinha && mPedido.geral)
                     ? std::to_string(jogadas) + " de " + std::to_string(contadas.size())
                     : comExtra ? Nota::TextoDaExtra(extra) : "");

        // O dourado so vale no ranking de materia.
        const bool cheia = temLinha && !mPedido.geral && Nota::ECheia(nota);
        const Vector3 cor = cheia ? Color::Gold : Color::White;
        pintar(mPosicaoAtores[i], cor);
        pintar(mMatriculaAtores[i], cor);
        pintar(mDuplaAtores[i], cor);
        pintar(mNotaAtores[i], cor);
        pintar(mJogadasAtores[i], comExtra ? Color::LightYellow : Color::LightBlue);
    }

    // A lista vazia diz de qual lista fala.
    escrever(mVazioAtor, quantasTem > 0 ? "" : "Ninguem tem nota nesta lista ainda.");

    // O manche troca de lista, dando a volta.
    escrever(mRodapeAtor, Painel::Rodape({
        Painel::Manche(Painel::Jogador::Um, "trocar de lista"),
        {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"},
    }, mGame->JeitoDoRodape()));

    // A posicao de quem esta jogando, quando ela nao cabe no topo.
    int posicao = 0;
    std::string quemEsta = "Voce esta";

    if (duplas) {
        // Jogando sozinho nao ha dupla de quem perguntar, e o rodape fica vazio.
        if (mGame->QuantosJogadores() > 1) {
            const std::string& um   = mGame->MatriculaDe(0);
            const std::string& dois = mGame->MatriculaDe(1);

            posicao = mPedido.geral
                ? Ranking::PosicaoDaDuplaNoGeral(mFichas, contadas, lista.nivel, um, dois)
                : Ranking::PosicaoDaDupla(mFichas, mPedido.materia, lista.nivel, um, dois);

            quemEsta = "Voces estao";
        }
    }
    else {
        // Do jogador 1: e ele quem abre esta tela, do menu ou da selecao de fases.
        const std::string& eu = mGame->MatriculaDe(0);
        if (!eu.empty()) {
            posicao = mPedido.geral
                ? Ranking::PosicaoNoGeral(mFichas, contadas, lista.nivel, eu)
                : Ranking::PosicaoDe(mFichas, mPedido.materia, lista.nivel, eu);
        }
    }

    escrever(mSuaPosicaoAtor,
             posicao > static_cast<int>(kQuantasLinhas)
                 ? quemEsta + " em " + std::to_string(posicao) + "o"
                 : "");
}

void TelaDeRanking::RedesenharSemestres() {

    auto escrever = [](Actor* ator, const std::string& texto) {
        if (!ator) return;
        if (const auto dc = ator->GetComponent<DrawTextComponent>()) dc->SetText(texto.empty() ? " " : texto);
    };
    auto pintar = [](Actor* ator, const Vector3& cor) {
        if (!ator) return;
        if (const auto dc = ator->GetComponent<DrawTextComponent>()) dc->SetColor(cor);
    };

    escrever(mTituloAtor, "MELHORES SEMESTRES");

    const bool duplas = EmDupla();
    struct Linha {
        int posicao;
        std::string um, dois;   // 'dois' so na dupla
        RecordeDoSemestre::Marca marca;
    };
    std::vector<Linha> linhas;
    if (duplas) {
        for (const auto& l : Ranking::DuplasNosSemestres(mFichas, kQuantasLinhas)) {
            linhas.push_back({l.posicao, l.um, l.dois, l.marca});
        }
    } else {
        for (const auto& l : Ranking::DeSemestres(mFichas, kQuantasLinhas)) {
            linhas.push_back({l.posicao, l.matricula, "", l.marca});
        }
    }
    const bool comMelhorias = std::any_of(linhas.begin(), linhas.end(),
                                          [](const Linha& l) { return l.marca.melhorias.Soma() > 0; });
    escrever(mSubtituloAtor, std::string("As provas aprovadas e, no empate, o CR. O semestre concluído sai em dourado.") +
                                 (comMelhorias ? std::string("  ") + RecordeDoSemestre::kLegendaDoAsterisco + "." : ""));

    for (Actor* a : mAvatares) if (a) a->SetState(ActorState::Destroy);
    mAvatares.clear();
    const auto largura = static_cast<float>(mGame->GetWindowWidth());

    for (size_t i = 0; i < kQuantasLinhas; ++i) {
        const bool temLinha = i < linhas.size();
        const RecordeDoSemestre::Marca* m = temLinha ? &linhas[i].marca : nullptr;
        escrever(mPosicaoAtores[i], temLinha ? std::to_string(linhas[i].posicao) : "");
        if (temLinha) {
            const float y = mPosicaoAtores[i]->GetPosition().y;
            Avatar(linhas[i].um, Vector2(largura * (duplas ? kColunaAvataresDaDupla[0] : kColunaAvatar), y));
            if (duplas) Avatar(linhas[i].dois, Vector2(largura * kColunaAvataresDaDupla[1], y));
        }
        escrever(mMatriculaAtores[i], temLinha && !duplas ? Matricula::ParaOutros(linhas[i].um) : "");
        escrever(mDuplaAtores[i], temLinha && duplas ? Matricula::ParaOutros(linhas[i].um) + kEntreOsDois +
                                                           Matricula::ParaOutros(linhas[i].dois)
                                                     : "");
        // A coluna do meio diz quantas passou, de quantas fez; a da nota, o CR.
        escrever(mJogadasAtores[i], m ? std::to_string(m->aprovadas) + " de " + std::to_string(m->provas) : "");
        escrever(mNotaAtores[i], m ? "CR " + ComDuasCasas(m->cr) + RecordeDoSemestre::Asterisco(*m) : "");
        const Vector3 cor = m && m->concluido ? Color::Gold : Color::White;
        pintar(mPosicaoAtores[i], cor);
        pintar(mMatriculaAtores[i], cor);
        pintar(mDuplaAtores[i], cor);
        pintar(mNotaAtores[i], cor);
        pintar(mJogadasAtores[i], Color::LightBlue);
    }

    escrever(mVazioAtor, !linhas.empty() ? ""
                         : duplas        ? "Nenhuma dupla terminou um semestre ainda."
                                         : "Ninguém terminou um semestre sozinho ainda.");
    escrever(mRodapeAtor, Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "trocar de lista"),
                                          {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"}},
                                         mGame->JeitoDoRodape()));

    // A posicao de quem esta jogando, quando ela nao cabe no topo. Sozinho nao ha dupla de quem perguntar.
    int posicao = 0;
    if (!duplas) posicao = Ranking::PosicaoNosSemestres(mFichas, mGame->MatriculaDe(0));
    else if (mGame->QuantosJogadores() > 1) {
        posicao = Ranking::PosicaoDaDuplaNosSemestres(mFichas, mGame->MatriculaDe(0), mGame->MatriculaDe(1));
    }
    escrever(mSuaPosicaoAtor, posicao > static_cast<int>(kQuantasLinhas)
                                  ? (duplas ? "Vocês estão em " : "Você está em ") + std::to_string(posicao) + "o"
                                  : "");
}

void TelaDeRanking::Avatar(const std::string& matricula, const Vector2& onde) {
    const auto aparencia = mAparencias.find(matricula);
    if (aparencia == mAparencias.end()) return;
    const Personagens::Composta c = Personagens::Compor(mGame, Personagens::Carregado(), aparencia->second,
                                                        mFormados.count(matricula) > 0);
    if (!c.ok) return;
    auto ator = std::make_unique<Actor>(this);
    ator->SetPosition(onde);
    ator->SetScale(kEscalaDoAvatar);
    // Parado: numa lista de oito, oito alunos andando distraem do que ela diz.
    auto* desenho = ator->AddComponent<DrawAnimatedComponent>(c.chaveDaTextura, c.atlas, 100);
    desenho->AddAnimation("Parado", {0});
    desenho->SetAnimation("Parado");
    mAvatares.push_back(AddActor(std::move(ator)));
}

void TelaDeRanking::OnProcessInput(const Uint8* keyState) {

    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];
    if (mBordaVoltar.Bateu(voltar)) {
        // Volta para onde veio, e nao sempre para o menu.
        mGame->RequestSceneChange(mPedido.voltarPara);
        return;
    }

    // O manche para os lados troca de lista, dando a volta; o botao 3 anda para a seguinte.
    const bool esquerda = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Esquerda);
    const bool direita = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Direita);
    const bool alternar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres);

    int passo = 0;
    if (mBordaEsquerda.Bateu(esquerda)) passo -= 1;
    // As duas bordas sao lidas sempre: um || pularia a segunda.
    const bool paraDireita = mBordaDireita.Bateu(direita);
    const bool alternou = mBordaAlternar.Bateu(alternar);
    if (paraDireita || alternou) passo += 1;

    if (passo != 0) {
        mLista = Ranking::MoverLista(mLista, passo, static_cast<int>(mListas.size()));

        // As fichas nao sao relidas: a lista muda, a turma nao.
        Redesenhar();
    }
}
