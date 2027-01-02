//
// A revelacao da materia secreta, na selecao de fases (Curso/Revelacao.h).
//

#include "RevelacaoDaSecreta.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Components/DrawComponents/DrawRodapeComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Curso/Revelacao.h"
#include "../../Entrada/Painel.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Interface/Conforto.h"

namespace {
    const SDL_Color kOuro{255, 214, 90, 255};
    const SDL_Color kCiano{120, 230, 255, 255};
    const SDL_Color kBranco{255, 255, 255, 255};

    SDL_Color ComAlfa(const SDL_Color c, const float opacidade) {
        return SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(std::clamp(opacidade, 0.0f, 1.0f) * static_cast<float>(c.a))};
    }

    SDL_Color CorDe(const int k) {
        return k == 0 ? kOuro : (k == 1 ? kCiano : kBranco);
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

RevelacaoDaSecreta::RevelacaoDaSecreta(Scene& cena, Font* fonte, const int materia, StageSelectButton& botao)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mMateria(materia), mBotao(botao) {

    // O losango de verdade so aparece no fim: ate la, quem esta em cena e o grande.
    if (auto* a = mBotao.GetComponent<DrawAnimatedComponent>()) a->SetIsVisible(false);
    if (auto* t = mBotao.GetComponent<DrawTextComponent>()) t->SetIsVisible(false);

    auto fundo = std::make_unique<Actor>(&mCena);
    mFundo = fundo->AddComponent<DrawLinhasComponent>(kOrdem);
    mCena.AddActor(std::move(fundo));

    auto grande = std::make_unique<Actor>(&mCena);
    grande->SetScale(0.0f);
    auto* desenho = grande->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Icons/DPIBHLosango.png"),
                                                                Caminhos::Asset("Icons/DPIBHLosango.json"),
                                                                kOrdem + 20);
    // O mesmo reflexo do foco, e na escala da arte: os pixels crescem inteiros.
    desenho->AddAnimation("Foco", {1, 2, 3, 4, 5, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7});
    desenho->SetAnimation("Foco");
    desenho->SetAnimFPS(14.0f);
    desenho->SetEscalaPropria(2.0f);
    mLosangoGrande = mCena.AddActor(std::move(grande));

    auto frente = std::make_unique<Actor>(&mCena);
    mFrente = frente->AddComponent<DrawLinhasComponent>(kOrdem + 30);
    mCena.AddActor(std::move(frente));

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(materia);
    const int ordem = kOrdem + 40;
    auto texto = [&](const std::string& conteudo, const float y, const int tamanho, const Vector3& cor) {
        auto* dc = CriarTexto(mCena, mFonte, conteudo, Vector2(largura / 2.0f, y), tamanho, 1100,
                              tamanho + 10, ordem);
        dc->SetColor(cor);
        dc->SetIsVisible(false);
        return dc->GetOwner();
    };
    mTitulo = texto("MATÉRIA SECRETA DESBLOQUEADA!", -60.0f, 50, Color::Gold);
    if (m) {
        mNomes.push_back(texto(m->nome + "  ·  " + m->nomeCompleto, altura * 0.70f, 30, Color::White));
        mNomes.push_back(texto("Prof. " + m->professor, altura * 0.755f, 24, Color::LightBlue));
    }
    mNomes.push_back(texto(Revelacao::Parabens(materias.QuantasDoCurso()), altura * 0.815f, 26, Color::Gold));
    mAviso = CriarDica(mCena, mFonte, {{Painel::Jogador::Um, Painel::Botao::Um, "continuar"}},
                       Vector2(largura / 2.0f, altura * 0.92f), 24, 600, ordem);
    SDL_Log("SELECAO: a revelacao de %s.", m ? m->codigo.c_str() : "?");
}

void RevelacaoDaSecreta::Ler(const Uint8* keyState) {
    bool apertou = keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    for (const Painel::Jogador quem : Painel::kJogadores) apertou = apertou || Painel::Apertado(keyState, quem, Painel::Botao::Um);
    // A borda anda sempre: o botao ja apertado quando a tela abriu nao conta.
    const bool bateu = mBorda.Bateu(apertou);
    if (mDesdeOBotao >= 0.0f || mTempo < Revelacao::kPodeSeguir || !bateu) return;
    mDesdeOBotao = 0.0f;
    if (auto* audio = mGame->GetAudio()) audio->PlaySound("toque.wav", false);
    for (Actor* a : mNomes) a->GetComponent<DrawTextComponent>()->SetIsVisible(false);
    mTitulo->GetComponent<DrawTextComponent>()->SetIsVisible(false);
    mAviso->SetIsVisible(false);
}

void RevelacaoDaSecreta::Atualizar(const float deltaTime) {
    using namespace Revelacao;
    if (mAcabou) return;
    mTempo += deltaTime;
    if (mDesdeOBotao >= 0.0f) mDesdeOBotao += deltaTime;
    const float t = mTempo;

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const Vector2 meio(largura / 2.0f, altura * 0.45f);
    const Vector2 sacudida = Sacudida(t);
    mFundo->Limpar();
    mFrente->Limpar();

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
    mFundo->Preencher(Vector2(0.0f, 0.0f), Vector2(largura, altura),
                      ComAlfa(SDL_Color{6, 8, 18, 255}, Veu(t, mDesdeOBotao)));
    if (mDesdeOBotao < 0.0f) {
        for (const Pixel& p : Carga(meio, t, kPixelsDaCarga)) {
            Quadrado(mFundo, p.onde + sacudida, p.lado,
                     ComAlfa(p.dourado ? kOuro : kCiano, p.opacidade));
        }
        const Contorno c = ContornoDaCarga(t);
        if (c.opacidade > 0.0f) Losango(mFundo, meio + sacudida, c.raio, ComAlfa(kOuro, c.opacidade), 2);
        for (const Onda& o : Ondas(t)) Losango(mFundo, meio, o.raio, ComAlfa(CorDe(o.cor), o.opacidade), 3);
    }

    // O losango grande: nasce no meio e, depois do botao, voa ate o lugar dele.
    Vector2 onde = meio + sacudida;
    float escala = Escala(t);
    if (mDesdeOBotao >= 0.0f) {
        const Ida ida = IdaEm(meio, mBotao.GetPosition(), mDesdeOBotao);
        onde = ida.onde;
        escala = ida.escala;
        if (ida.chegou) {
            Terminar();
            return;
        }
    }
    mLosangoGrande->SetPosition(onde);
    mLosangoGrande->SetScale(escala);

    // Atras dele, o halo que pulsa; na frente, as faiscas e o clarao.
    if (mDesdeOBotao < 0.0f) {
        const Contorno h = Halo(t);
        if (h.opacidade > 0.0f) Losango(mFundo, onde, h.raio, ComAlfa(kOuro, h.opacidade), 2);
    }
    for (const Faisca& f : Faiscas(meio, t, kFaiscas)) Quadrado(mFrente, f.onde, f.lado, ComAlfa(CorDe(f.cor), f.opacidade));
    if (const float clarao = Clarao(t); clarao > 0.0f) {
        mFrente->Preencher(Vector2(0.0f, 0.0f), Vector2(largura, altura), ComAlfa(kBranco, Conforto::Clarao(0.9f * clarao)));
    }

    // Os parabens.
    if (mDesdeOBotao < 0.0f) {
        if (auto* dc = mTitulo->GetComponent<DrawTextComponent>()) {
            const float u = DescidaDoTitulo(t);
            dc->SetIsVisible(t >= kTitulo);
            mTitulo->SetPosition(Vector2(largura / 2.0f, -60.0f + (altura * 0.14f + 60.0f) * u) + sacudida);
        }
        for (Actor* a : mNomes) a->GetComponent<DrawTextComponent>()->SetIsVisible(Nome(t) > 0.5f);
        mAviso->SetIsVisible(Aviso(t));
    }
}

void RevelacaoDaSecreta::Terminar() {
    mAcabou = true;
    for (Actor* a : {mLosangoGrande, mFundo->GetOwner(), mFrente->GetOwner(), mTitulo, mAviso->GetOwner()}) {
        a->SetState(ActorState::Destroy);
    }
    for (Actor* a : mNomes) a->SetState(ActorState::Destroy);

    // O de verdade aparece no lugar dele.
    if (auto* a = mBotao.GetComponent<DrawAnimatedComponent>()) a->SetIsVisible(true);
    if (auto* t = mBotao.GetComponent<DrawTextComponent>()) t->SetIsVisible(true);
}
