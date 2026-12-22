//
// O Modo Semestre entre as provas, e o fim dele.
//

#include "TelaDoSemestre.h"
#include "TextoDeCena.h"

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Entrada/Painel.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Curso/MateriasArquivo.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Regras/Dificuldade.h"

namespace {
    constexpr int kLarguraDoCartao = 172;
    constexpr int kAlturaDoCartao = 250;
    constexpr float kEntreCartoes = 190.0f;   ///< de um meio de cartao ao outro

    // As molduras da escolha da dificuldade: a da vez no mesmo dourado do cursor de la.
    const SDL_Color kMoldura{235, 235, 235, 90};
    const SDL_Color kFundo{34, 38, 48, 170};
    const SDL_Color kMolduraDaVez{255, 214, 90, 255};
    const SDL_Color kFundoDaVez{58, 52, 34, 210};
    const SDL_Color kMolduraAprovada{130, 215, 150, 200};
    const SDL_Color kMolduraReprovada{235, 100, 90, 220};
    const SDL_Color kMolduraApagada{235, 235, 235, 40};
    const SDL_Color kFundoApagado{34, 38, 48, 110};

    const Vector3 kApagado(0.55f, 0.57f, 0.62f);
    const Vector3 kVerde(0.55f, 0.86f, 0.6f);
    const Vector3 kVermelho(1.0f, 0.45f, 0.42f);
}

TelaDoSemestre::TelaDoSemestre(Game* game)
    : Scene(game, SceneType::Semestre),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

DrawTextComponent* TelaDoSemestre::Texto(const std::string& conteudo, const float x, const float y,
                                         const int tamanho, const int larguraMaxima, const int linhas) {
    return CriarTexto(*this, mFonte.get(), conteudo, Vector2(x, y), tamanho, larguraMaxima, (tamanho + 8) * linhas);
}

void TelaDoSemestre::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;

    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) {
        // Sem semestre nao ha o que mostrar: so a volta.
        Texto("SEMESTRE", meio, altura * 0.15f, 52, 760);
        mRodape = Texto(" ", meio, altura * 0.89f, 22, static_cast<int>(largura * 0.96f));
        MostrarRodape();
        return;
    }

    auto* titulo = Texto(QuadroDoSemestre::Titulo(*a), meio, altura * 0.12f, 52, 900);
    if (a->Concluido()) titulo->SetColor(Color::Gold);
    Texto(QuadroDoSemestre::Subtitulo(*a, Materias::Carregadas()), meio, altura * 0.21f, 24, 1100, 2);

    const int quantas = static_cast<int>(a->Provas().size());
    const float yDosCartoes = altura * 0.50f;
    for (int k = 0; k < quantas; ++k) {
        const float x = meio + (static_cast<float>(k) - static_cast<float>(quantas - 1) / 2.0f) * kEntreCartoes;
        CriarCartao(k, x, yDosCartoes);
    }

    // O que o aluno ja aprendeu, que vai com ele para a proxima (Curso/Aprendizados/Caderno.h).
    Texto(QuadroDoSemestre::Caderno(a->Caderno()), meio, altura * 0.705f, 22, 1100)->SetColor(Color::LightYellow);
    // As conexoes, logo embaixo: e onde o aluno as consulta entre as provas (Aprendizados::Conexoes).
    const std::string conexoes = QuadroDoSemestre::Conexoes(a->Caderno());
    if (!conexoes.empty()) Texto(conexoes, meio, altura * 0.738f, 18, 1100)->SetColor(Color::LightBlue);

    // As tres primeiras aquecem; as tres ultimas sobem (requisitos-semestre.md, D3 e D4).
    if (!a->Acabou()) {
        Texto("Reprovar numa matéria encerra o semestre.", meio, altura * 0.76f, 22, 900)->SetColor(kApagado);
    } else if (!mGame->FraseDoFimDoSemestre().empty()) {
        // No fim, no mesmo lugar: o recorde e as mencoes que o semestre deu na ficha (S9).
        Texto(mGame->FraseDoFimDoSemestre(), meio, altura * 0.76f, 24, 1100)->SetColor(Color::Gold);
    }

    mAviso = Texto(" ", meio, altura * 0.815f, 24, 1000);
    mAviso->SetColor(kVermelho);
    mRodape = Texto(" ", meio, altura * 0.89f, 22, static_cast<int>(largura * 0.96f));
    MostrarRodape();
}

void TelaDoSemestre::CriarCartao(const int prova, const float x, const float y) {
    const Semestre::Andamento& a = *mGame->SemestreEmCurso();
    const Semestre::Prova& p = a.Provas()[static_cast<size_t>(prova)];
    const Materias::Materia* m = Materias::Carregadas().Por(p.materia);
    const QuadroDoSemestre::Estado estado = QuadroDoSemestre::EstadoDa(a, prova);
    const bool apagado = estado == QuadroDoSemestre::Estado::Futura || estado == QuadroDoSemestre::Estado::Fora;

    SDL_Color moldura = kMoldura, fundo = kFundo;
    switch (estado) {
        case QuadroDoSemestre::Estado::DaVez:     moldura = kMolduraDaVez; fundo = kFundoDaVez; break;
        case QuadroDoSemestre::Estado::Aprovada:  moldura = kMolduraAprovada; break;
        case QuadroDoSemestre::Estado::Reprovada: moldura = kMolduraReprovada; break;
        case QuadroDoSemestre::Estado::Futura:
        case QuadroDoSemestre::Estado::Fora:      moldura = kMolduraApagada; fundo = kFundoApagado; break;
    }
    auto cartao = std::make_unique<Actor>(this);
    cartao->SetPosition(Vector2(x, y));
    cartao->AddComponent<DrawCaixaComponent>(kLarguraDoCartao, kAlturaDoCartao, moldura, fundo, 3, 100);
    AddActor(std::move(cartao));

    const int largura = kLarguraDoCartao - 16;
    auto apagar = [&](DrawTextComponent* t) {
        if (apagado) t->SetColor(kApagado);
        return t;
    };
    apagar(Texto("PROVA " + std::to_string(prova + 1), x, y - 98.0f, 18, largura))->SetColor(kApagado);
    apagar(Texto(m ? m->nome : "?", x, y - 62.0f, 30, largura));
    apagar(Texto(m ? m->professor : "", x, y - 28.0f, 22, largura));
    auto* nivel = Texto(Dificuldade::Nome(p.nivel), x, y + 8.0f, 20, largura);
    if (p.nivel == Dificuldade::Nivel::Dificil && !apagado) {
        const float* c = Dificuldade::kCorDoDificil;
        nivel->SetColor(Vector3(c[0], c[1], c[2]));
    } else {
        apagar(nivel);
    }

    auto* fim = Texto(QuadroDoSemestre::FimDoCartao(a, prova), x, y + 62.0f, 32, largura);
    switch (estado) {
        case QuadroDoSemestre::Estado::DaVez:     fim->SetColor(Color::Gold); break;
        case QuadroDoSemestre::Estado::Aprovada:  fim->SetColor(kVerde); break;
        case QuadroDoSemestre::Estado::Reprovada: fim->SetColor(kVermelho); break;
        default:                                  fim->SetColor(kApagado); break;
    }
    // A nota nao depende so da cor: a palavra vai embaixo (o modo daltonico).
    if (estado == QuadroDoSemestre::Estado::Aprovada || estado == QuadroDoSemestre::Estado::Reprovada) {
        const bool passou = estado == QuadroDoSemestre::Estado::Aprovada;
        Texto(passou ? "aprovada" : "reprovada", x, y + 96.0f, 18, largura)->SetColor(passou ? kVerde : kVermelho);
    }
}

void TelaDoSemestre::MostrarRodape() {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    std::vector<Painel::Acao> acoes;
    if (a && !a->Acabou()) {
        acoes = {{Painel::Jogador::Um, Painel::Botao::Um, "fazer a prova"},
                 {Painel::Jogador::Um, Painel::Botao::Dois, "trancar o semestre"}};
    } else {
        acoes = {{Painel::Jogador::Um, Painel::Botao::Um, "voltar"}};
        if (a) acoes.push_back({Painel::Jogador::Um, Painel::Botao::Tres, "ver o ranking"});
    }
    if (mRodape) mRodape->SetText(Painel::Rodape(acoes, mGame->JeitoDoRodape()));
    if (mAviso) {
        mAviso->SetText(mTrancando > 0.0f ? "Aperte o Botão 2 de novo para trancar o semestre." : " ");
    }
}

void TelaDoSemestre::Seguir() {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (a && !a->Acabou()) {
        mGame->IrParaAProvaDoSemestre();
        return;
    }
    Sair();
}

void TelaDoSemestre::Sair() {
    mGame->SairDoSemestre();
    mGame->RequestSceneChange(SceneType::EscolhaDaDificuldade);
}

void TelaDoSemestre::OnUpdate(const float deltaTime) {
    mTempo += deltaTime;
    if (mTrancando > 0.0f) {
        mTrancando -= deltaTime;
        if (mTrancando <= 0.0f) {
            mTrancando = 0.0f;
            MostrarRodape();
        }
    }
    // A simulacao com piloto joga o semestre inteiro sozinha (--semestre --piloto segue).
    const auto& sim = mGame->ConfiguracaoDaSimulacao();
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!mSeguiu && sim.piloto != Simulacao::Piloto::Nenhum && a && !a->Acabou() && mTempo >= kEsperaNaSimulacao) {
        mSeguiu = true;
        mGame->IrParaAProvaDoSemestre();
    }
}

void TelaDoSemestre::OnProcessInput(const Uint8* keyState) {
    const bool confirmar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um)
                        || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];

    if (mBordaConfirmar.Bateu(confirmar)) {
        Seguir();
        return;
    }
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    // No fim, o ranking de semestres; ele volta para esta tela, com o semestre ainda aberto.
    const bool ranking = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres);
    if (mBordaRanking.Bateu(ranking) && a && a->Acabou()) {
        mGame->PedirRanking(Game::PedidoDeRanking{true, 0, SceneType::Semestre, true});
        mGame->RequestSceneChange(SceneType::Ranking);
        return;
    }
    if (!mBordaVoltar.Bateu(voltar)) return;

    if (!a || a->Acabou()) {
        Sair();
        return;
    }
    // Trancar pede dois apertos: um so, sem querer, jogaria fora o semestre inteiro.
    if (mTrancando <= 0.0f) {
        mTrancando = kJanelaDeTrancar;
        MostrarRodape();
        return;
    }
    mGame->TrancarSemestre();
    mGame->RequestSceneChange(SceneType::Semestre);
}
