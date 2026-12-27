//
// O cartao da materia em foco, na selecao de fases.
//

#include "CartaoDaMateria.h"

#include <algorithm>
#include <cmath>

#include "PainelDaOptativa.h"
#include "../../Actors/Actor.h"
#include "../../Aluno/FichaArquivo.h"
#include "../../Aluno/Rival.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawCaixaComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Game.h"
#include "../../Regras/Nota.h"
#include "../QuadroGamer.h"
#include "../Scene.h"
#include "../TextoDeCena.h"

namespace {
    void MostrarTexto(const Actor* a, const bool sim) {
        if (auto* dc = a ? a->GetComponent<DrawTextComponent>() : nullptr) dc->SetIsVisible(sim);
    }
}

CartaoDaMateria::CartaoDaMateria(Scene& cena, Font* fonte)
    : mCena(cena), mGame(cena.GetGame()), mFonte(fonte), mFichas(FichaArquivo::TodasAsFichas(Materias::Carregadas())) {

    auto moldura = std::make_unique<Actor>(&mCena);
    moldura->SetPosition(Vector2(kX, kY));
    mMoldura = moldura->AddComponent<DrawCaixaComponent>(
        static_cast<int>(kLargura), static_cast<int>(kAltura),
        kCorDaMoldura, kCorDoFundo, 2, kOrdem);
    mCena.AddActor(std::move(moldura));

    CriarONeon();
    CriarAMedalha();

    mCodigoAtor    = Linha(kY - 86.f, 30, Color::White);
    mNomeAtor      = Linha(kY - 46.f, 22, Color::LightYellow);
    mProfessorAtor = Linha(kY - 12.f, 20, Color::LightBlue);
    mEstadoAtor    = Linha(kY + 24.f, 22, Color::White);
    mRivalAtor     = Linha(kY + 56.f, 17, Color::LightBlue);
    // O nome comprido (o da INF 216, o da INF 310) e a exigencia de uma fechada nao quebram em duas linhas, que
    // a caixa espremeria: ficam numa linha so, um pouco menor.
    for (const Actor* ator : {mNomeAtor, mEstadoAtor}) {
        if (auto* dc = ator->GetComponent<DrawTextComponent>()) dc->SetLarguraDeQuebra(4000);
    }
    mMencoes = std::make_unique<SelosDeMencao>(
        mCena, Vector2(kX - SelosDeMencao::kLarguraDaFileira / 2.0f, kY + 88.f));
}

void CartaoDaMateria::CriarONeon() {
    // A cara de fliperama do cartao da secreta: o neon, a varredura e as faiscas (por cima do fundo e
    // por baixo das letras), as sombras do titulo e o selo. Tudo escondido ate o cursor chegar nela.
    auto neon = std::make_unique<Actor>(&mCena);
    mNeon = neon->AddComponent<DrawLinhasComponent>(kOrdemDoNeon);
    mCena.AddActor(std::move(neon));
    const auto sombra = [&](const float dx, const Vector3& cor) {
        auto* dc = CriarTexto(mCena, mFonte, " ", Vector2(kX + dx, kY - 86.f), 30,
                              static_cast<int>(kLargura) - 40, 38, 250);
        dc->SetColor(cor);
        dc->SetIsVisible(false);
        return dc->GetOwner();
    };
    mSombraVermelha = sombra(-3.0f, QuadroGamer::kSombraVermelha);
    mSombraCiano = sombra(3.0f, QuadroGamer::kSombraCiano);
    auto* selo = CriarTexto(mCena, mFonte, "FASE SECRETA", Vector2(kX + 128.f, kY - 104.f), 15, 140, 22);
    selo->SetColor(Vector3(1.0f, 0.3f, 0.9f));
    selo->SetIsVisible(false);
    mSeloSecreto = selo->GetOwner();
}

void CartaoDaMateria::CriarAMedalha() {
    // A medalha do 100 no Dificil, presa no canto de cima a esquerda do cartao.
    auto medalha = std::make_unique<Actor>(&mCena);
    medalha->SetPosition(Vector2(kX - kLargura / 2.0f + 26.0f, kY - kAltura / 2.0f + 28.0f));
    mMedalha = medalha->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Icons/DPIBHMedalha.png"),
                                                            Caminhos::Asset("Icons/DPIBHMedalha.json"), kOrdemDaMedalha);
    // Parada quase o tempo todo; a cada uns 3 s, o reflexo atravessa a moeda (quadros 1 a 6).
    std::vector<int> quadros(24, 0);
    for (int q = 1; q <= 6; ++q) quadros.push_back(q);
    mMedalha->AddAnimation("brilho", quadros);
    mMedalha->SetAnimation("brilho");
    mMedalha->SetEscalaPropria(2.0f);
    mMedalha->SetIsVisible(false);
    mCena.AddActor(std::move(medalha));
}

Actor* CartaoDaMateria::Linha(const float y, const int tamanho, const Vector3& cor) {
    const int largura = static_cast<int>(kLargura) - 40;
    auto* dc = CriarTexto(mCena, mFonte, " ", Vector2(kX, y), tamanho, largura, tamanho + 8);
    dc->SetColor(cor);
    return dc->GetOwner();
}

void CartaoDaMateria::Mostrar(const int materia) {
    mMateria = materia;
    Escrever();
}

bool CartaoDaMateria::Gamer() const {
    const Materias::Materia* m = Materias::Carregadas().Por(mMateria);
    return m && m->secreta && !mGame->MateriaEscondida(mMateria);
}

void CartaoDaMateria::Escrever() {

    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(mMateria);

    EscreverTexto(mCodigoAtor, m ? m->nome : std::string(), Color::White);
    EscreverTexto(mNomeAtor, m ? m->nomeCompleto : std::string(), Color::LightYellow);
    EscreverTexto(mProfessorAtor, (m && !m->professor.empty()) ? ((Gamer() ? "CHEFE SECRETO: " : "Prof. ") + m->professor)
                                                              : std::string(),
                  Color::LightBlue);
    for (Actor* sombra : {mSombraVermelha, mSombraCiano}) {
        if (auto* dc = sombra ? sombra->GetComponent<DrawTextComponent>() : nullptr) dc->SetText(m ? m->nome : std::string(" "));
    }

    EscreverOEstado();
    EscreverORival();

    // A fileira so aparece na materia que tem batalha; centrada, com as mencoes que ela tem.
    if (mMencoes) mMencoes->Mostrar(Mencoes::Da(mGame->Sessoes().front().progresso, materias, mMateria));

    // A medalha do 100 no Dificil: na materia aberta, com batalha, e so para quem ja tirou a nota cheia la.
    if (mMedalha) {
        mMedalha->SetIsVisible(m && !m->chefe.empty() && mGame->IsStageUnlocked(mMateria) &&
                               mGame->CemNoDificil(mMateria));
    }
}

void CartaoDaMateria::EscreverOEstado() {

    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(mMateria);
    std::string frase;
    Vector3 cor = Color::White;

    if (PainelDaOptativa::Trancada(*mGame, mMateria)) {
        // O detalhe esta no painel ao lado: aqui so o estado, numa linha.
        frase = "Optativa trancada: veja o que falta »";
        cor = Color::LightPink;

    } else if (!mGame->IsStageUnlocked(mMateria)) {
        frase = materias.ExigenciaDe(mMateria);
        if (frase.empty()) frase = "Ainda fechada";
        // Na dupla, quando so um dos dois ainda nao chegou nela, o cartao diz quem.
        const std::vector<size_t> fechadaPara = mGame->FechadaPara(mMateria);
        if (mGame->QuantosJogadores() > 1 && fechadaPara.size() == 1) {
            // "Precisa passar em INF 213" vira "J2 precisa passar em INF 213".
            const std::string quem = "J" + std::to_string(fechadaPara.front() + 1);
            frase = frase.rfind("Precisa", 0) == 0 ? quem + " precisa" + frase.substr(7) : quem + ": " + frase;
        }
        cor = Color::LightPink;

    } else if (m && m->chefe.empty()) {
        // Seis das onze materias ainda nao tem batalha.
        frase = "Batalha ainda não pronta";
        cor = Color::LightBlue;

    } else {
        const float nota = mGame->GetMelhorNotaNoNivel(mMateria);

        if (nota <= 0.0f) {
            // Na secreta, quem chega pela primeira vez e o desafiante novo.
            frase = Gamer() ? "NOVO DESAFIANTE!" : "Ainda não jogou";
        } else {
            // Duas casas pelo mesmo motivo da barra de nota da batalha.
            frase = (Gamer() ? "HI-SCORE  " : "Maior nota: ") + Nota::ComDuasCasas(nota);
        }

        // O dourado entra aqui tambem, e nao so na batalha.
        if (Nota::ECheia(nota))                 cor = Color::Gold;
        else if (nota >= Nota::kNotaAprovacao)  cor = Color::LightGreen;
        else if (nota > 0.0f)                   cor = Color::LightPink;
        else                                    cor = Color::White;
    }

    EscreverTexto(mEstadoAtor, frase, cor);
}

void CartaoDaMateria::EscreverORival() {
    const Materias::Materia* m = Materias::Carregadas().Por(mMateria);
    // O rival da turma: so na materia aberta e com batalha, na lista do modo e do nivel da vez.
    std::string rival;
    Vector3 corDoRival = Color::LightBlue;
    if (m && !m->chefe.empty() && mGame->IsStageUnlocked(mMateria)) {
        std::vector<std::string> alunos;
        for (size_t i = 0; i < mGame->QuantosJogadores(); ++i) alunos.push_back(mGame->MatriculaDe(i));
        const Rival::Turma turma = Rival::DaTurma(mFichas, mMateria, mGame->NivelDeDificuldade(), alunos,
                                                  mGame->Sessoes().front().progresso);
        const Rival::Situacao s = Rival::Da(turma.colegas, turma.nota);
        rival = Rival::Frase(s);
        if (s.tipo == Rival::Tipo::Atras) corDoRival = Color::LightYellow;
        else if (s.tipo == Rival::Tipo::Lider) corDoRival = Color::LightGreen;
    }
    EscreverTexto(mRivalAtor, rival, corDoRival);
}

void CartaoDaMateria::Atualizar(const float deltaTime, const bool escondido) {
    if (!mNeon) return;
    mNeon->Limpar();
    const bool gamer = !escondido && Gamer();
    if (!gamer) {
        if (mEraGamer) {
            // De volta ao cartao de sempre.
            if (mMoldura) {
                mMoldura->SetMoldura(kCorDaMoldura);
                mMoldura->SetFundo(kCorDoFundo);
            }
            MostrarTexto(mSombraVermelha, false);
            MostrarTexto(mSombraCiano, false);
            MostrarTexto(mSeloSecreto, false);
            Escrever();
        }
        mEraGamer = false;
        return;
    }
    if (!mEraGamer) {
        mEraGamer = true;
        mTempo = 0.0f;
        Escrever();   // as linhas que falam como jogo
    }
    mTempo += deltaTime;
    const float t = mTempo;
    DesenharONeon(t);

    // As letras em neon, trocando de cor dez vezes por segundo (cada troca refaz a letra).
    static constexpr float kTrocas = 0.1f;
    if (std::fmod(t, kTrocas) < deltaTime || t < deltaTime * 1.5f) {
        if (auto* dc = mNomeAtor ? mNomeAtor->GetComponent<DrawTextComponent>() : nullptr) dc->SetColor(ParaVector3(QuadroGamer::Neon(t * 0.6f + 1.0f, 255)));
        if (auto* dc = mEstadoAtor ? mEstadoAtor->GetComponent<DrawTextComponent>() : nullptr) {
            const float nota = mGame->GetMelhorNotaNoNivel(mMateria);
            if (nota <= 0.0f) dc->SetColor(std::fmod(t, 0.5f) < 0.25f ? Vector3(1.0f, 0.85f, 0.3f) : Vector3(1.0f, 0.3f, 0.9f));
            else dc->SetColor(Vector3(1.0f, 0.85f, 0.3f));
        }
    }
}

void CartaoDaMateria::DesenharONeon(const float t) {
    const float meiaL = kLargura / 2.0f, meiaA = kAltura / 2.0f;
    const Vector2 de(kX - meiaL, kY - meiaA), ate(kX + meiaL, kY + meiaA);

    if (mMoldura) {
        mMoldura->SetMoldura(QuadroGamer::DaMoldura(t, 255));
        mMoldura->SetFundo(QuadroGamer::kFundo);
    }
    // O brilho da moldura, os cantos de mira, a tela de tubo e o glitch; e o titulo com aberracao cromatica.
    QuadroGamer::Brilho(*mNeon, de, ate, t);
    QuadroGamer::Mira(*mNeon, de, ate, 28.0f);
    QuadroGamer::Varredura(*mNeon, de, ate, t);
    QuadroGamer::Fatias(*mNeon, de, ate, t);
    const float aberracao = QuadroGamer::Aberracao(t);
    if (mSombraVermelha) mSombraVermelha->SetPosition(Vector2(kX - aberracao, kY - 86.f));
    if (mSombraCiano) mSombraCiano->SetPosition(Vector2(kX + aberracao, kY - 86.f));
    MostrarTexto(mSombraVermelha, true);
    MostrarTexto(mSombraCiano, true);
    MostrarTexto(mSeloSecreto, std::fmod(t, 0.9f) < 0.6f);

    QuadroGamer::Faiscas(*mNeon, de, ate, t, 12);
}
