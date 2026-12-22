//
// A escolha da dificuldade, antes da selecao de fases.
//

#include "EscolhaDaDificuldade.h"
#include "TextoDeCena.h"

#include <cstdio>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Entrada/Painel.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Fontes.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Regras/Variacao.h"

namespace {
    constexpr int kLarguraDoCartao = 420;
    constexpr int kAlturaDoCartao = 300;
    constexpr float kEntreCartoes = 250.0f;   ///< do meio da tela ao meio de cada cartao

    /// A faixa do semestre, embaixo dos dois cartoes e da largura deles juntos.
    constexpr int kLarguraDaFaixa = 2 * static_cast<int>(kEntreCartoes) + kLarguraDoCartao;
    constexpr int kAlturaDaFaixa = 92;
    /// O azul do aluno (Hud::CorDoAluno): o semestre e um caminho dele.
    const SDL_Color kMolduraDoSemestre{110, 190, 255, 150};
    const SDL_Color kFundoDoSemestre{26, 40, 58, 190};

    // As cores da linha escolhida das Opcoes e do menu: o mesmo dourado.
    const SDL_Color kMolduraEscolhida{255, 214, 90, 255};
    const SDL_Color kFundoEscolhido{58, 52, 34, 210};
    const SDL_Color kMoldura{235, 235, 235, 90};
    const SDL_Color kFundo{34, 38, 48, 170};

    /// "1,2 s" - com virgula, que e texto para quem le, e nao dado.
    std::string Segundos(const float s) {
        char buffer[16];
        std::snprintf(buffer, sizeof(buffer), "%.1f s", static_cast<double>(s));
        std::string t = buffer;
        for (char& c : t) if (c == '.') c = ',';
        return t;
    }
}

EscolhaDaDificuldade::EscolhaDaDificuldade(Game* game)
    : Scene(game, SceneType::EscolhaDaDificuldade),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

void EscolhaDaDificuldade::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;
    const float yDosCartoes = altura * 0.50f;

    Texto("DIFICULDADE", meio, altura * 0.15f, 52, 760);
    Texto(mGame->QuantosJogadores() > 1 ? "Escolham juntos como vão encarar o semestre."
                                        : "Como você vai encarar o semestre?",
          meio, altura * 0.24f, 24, 900);

    for (int k = 0; k < Dificuldade::kQuantos; ++k) {
        const Dificuldade::Nivel n = Dificuldade::kNiveis[k];
        const float x = meio + (k == 0 ? -kEntreCartoes : kEntreCartoes);

        auto cartao = std::make_unique<Actor>(this);
        cartao->SetPosition(Vector2(x, yDosCartoes));
        mCartoes[static_cast<size_t>(k)] = cartao->AddComponent<DrawCaixaComponent>(
            kLarguraDoCartao, kAlturaDoCartao, kMoldura, kFundo, 3, 100);
        AddActor(std::move(cartao));

        // O nome na cor do nivel: o vermelho do Dificil e o do selo da batalha.
        auto* nome = Texto(Dificuldade::Nome(n), x, yDosCartoes - 95.0f, 44, 380)
                         ->GetComponent<DrawTextComponent>();
        if (n == Dificuldade::Nivel::Dificil) {
            const float* c = Dificuldade::kCorDoDificil;
            nome->SetColor(Vector3(c[0], c[1], c[2]));
        }
        Texto(Dificuldade::Descricao(n), x, yDosCartoes - 28.0f, 22, 360, 3);
        // O que o nivel da a mais, dourado: no Dificil, o caminho para as optativas.
        if (const std::string vantagem = Dificuldade::Vantagem(n); !vantagem.empty()) {
            Texto(vantagem, x, yDosCartoes + 46.0f, 20, 360, 2)->GetComponent<DrawTextComponent>()->SetColor(Color::Gold);
        }
        Texto("Depois de um acerto, " + Segundos(Dificuldade::Invencibilidade(n)) + " piscando.",
              x, yDosCartoes + 95.0f, 20, 360);
    }

    // O Modo Semestre, para quem ja passou numa secreta e joga sozinho (requisitos-semestre.md, D1).
    if (mGame->SemestreLiberado()) {
        const float yDaFaixa = yDosCartoes + kAlturaDoCartao / 2.0f + 22.0f + kAlturaDaFaixa / 2.0f;
        auto faixa = std::make_unique<Actor>(this);
        faixa->SetPosition(Vector2(meio, yDaFaixa));
        mFaixaDoSemestre = faixa->AddComponent<DrawCaixaComponent>(kLarguraDaFaixa, kAlturaDaFaixa,
                                                                  kMolduraDoSemestre, kFundoDoSemestre, 3, 100);
        AddActor(std::move(faixa));
        Texto("MODO SEMESTRE", meio, yDaFaixa - 18.0f, 34, 600)->GetComponent<DrawTextComponent>()->SetColor(
            Vector3(110.0f / 255.0f, 190.0f / 255.0f, 1.0f));
        Texto("Seis matérias: a primeira no Normal, as outras no Difícil. Reprovar encerra o semestre.", meio,
              yDaFaixa + 22.0f, 20, kLarguraDaFaixa - 40);
    }

    Texto(Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                          {Painel::Jogador::Um, Painel::Botao::Um, "confirmar"},
                          {Painel::Jogador::Um, Painel::Botao::Dois, "trocar aluno"},
                          {Painel::Jogador::Um, Painel::Botao::Tres, "personagem"}},
                         mGame->JeitoDoRodape()),
          meio, altura * (mFaixaDoSemestre ? 0.93f : 0.89f), 22, static_cast<int>(largura * 0.96f));

    // O cursor comeca onde a partida esta.
    mEscolhido = mGame->NivelDeDificuldade();
    Mostrar();
}

Actor* EscolhaDaDificuldade::Texto(const std::string& conteudo, const float x, const float y,
                                   const int tamanho, const int larguraMaxima, const int linhas) {
    return CriarTexto(*this, mFonte.get(), conteudo, Vector2(x, y), tamanho, larguraMaxima,
                      (tamanho + 8) * linhas)->GetOwner();
}

void EscolhaDaDificuldade::Mostrar() {
    for (int k = 0; k < Dificuldade::kQuantos; ++k) {
        DrawCaixaComponent* c = mCartoes[static_cast<size_t>(k)];
        if (!c) continue;
        const bool escolhido = !mNoSemestre && Dificuldade::kNiveis[k] == mEscolhido;
        c->SetMoldura(escolhido ? kMolduraEscolhida : kMoldura);
        c->SetFundo(escolhido ? kFundoEscolhido : kFundo);
    }
    if (mFaixaDoSemestre) {
        mFaixaDoSemestre->SetMoldura(mNoSemestre ? kMolduraEscolhida : kMolduraDoSemestre);
        mFaixaDoSemestre->SetFundo(mNoSemestre ? kFundoEscolhido : kFundoDoSemestre);
    }
}

int EscolhaDaDificuldade::Indice() const {
    if (mNoSemestre) return Dificuldade::kQuantos;
    int i = 0;
    while (i < Dificuldade::kQuantos && Dificuldade::kNiveis[i] != mEscolhido) ++i;
    return i;
}

void EscolhaDaDificuldade::IrPara(const int indice) {
    mNoSemestre = indice >= Dificuldade::kQuantos;
    if (!mNoSemestre) mEscolhido = Dificuldade::kNiveis[indice];
}

void EscolhaDaDificuldade::OnProcessInput(const Uint8* keyState) {

    const bool voltar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Dois)
                     || keyState[SDL_SCANCODE_ESCAPE];
    if (mBordaVoltar.Bateu(voltar)) {
        mGame->RequestSceneChange(SceneType::Identificacao);
        return;
    }

    // O Botao 3 de cada painel troca a personagem daquele aluno - a de um perfil que ja existia
    // tambem, que de outro jeito nunca veria as pecas novas.
    if (mBordaPersonagemUm.Bateu(Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Tres))) {
        mGame->EditarPersonagem(0);
        return;
    }
    if (mBordaPersonagemDois.Bateu(Painel::Apertado(keyState, Painel::Jogador::Dois, Painel::Botao::Tres)) &&
        mGame->QuantosJogadores() > 1) {
        mGame->EditarPersonagem(1);
        return;
    }

    // Qualquer um dos dois escolhe: os dois jogam no mesmo nivel.
    bool esquerda = false, direita = false, confirmar = false;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        esquerda = esquerda || Painel::Apertado(keyState, quem, Painel::Direcao::Esquerda)
                            || Painel::Apertado(keyState, quem, Painel::Direcao::Cima);
        direita = direita || Painel::Apertado(keyState, quem, Painel::Direcao::Direita)
                          || Painel::Apertado(keyState, quem, Painel::Direcao::Baixo);
        confirmar = confirmar || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    }
    confirmar = confirmar || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];

    int passo = 0;
    if (mBordaEsquerda.Bateu(esquerda)) passo -= 1;
    if (mBordaDireita.Bateu(direita)) passo += 1;
    if (passo != 0) {
        if (mFaixaDoSemestre) {
            // Tres escolhas, dando a volta como Dificuldade::Mover.
            const int quantas = Dificuldade::kQuantos + 1;
            int j = (Indice() + passo) % quantas;
            if (j < 0) j += quantas;
            IrPara(j);
        } else {
            mEscolhido = Dificuldade::Mover(mEscolhido, passo);
        }
        Mostrar();
    }

    if (mBordaConfirmar.Bateu(confirmar)) {
        if (mNoSemestre) {
            // Cada semestre com a sua semente: o plano sorteado sai no log (Game::ComecarSemestre).
            if (mGame->ComecarSemestre(Variacao::SementeNova())) {
                mGame->RequestSceneChange(SceneType::Semestre);
            }
            return;
        }
        mGame->DefinirDificuldade(mEscolhido);
        mGame->IrParaASelecao();
        return;
    }
}
