//
// A Fase Final da INF 216 na prova final do semestre: o motor mexe no proprio jogo (TruquesDoMotor.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTelaInclinadaComponent.h"
#include "../../../Curso/Materias.h"
#include "../../../Curso/MateriasArquivo.h"
#include "../../../Curso/Semestre.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Personagem/ComporPersonagem.h"
#include "../../../Personagem/PersonagensArquivo.h"
#include "../../../Regras/Nota.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "../BossFactory/IBossFactory.h"
#include "../PosesDaFolha.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    constexpr int kOrdemDaCopia = 99;
    constexpr int kOrdemDoProfessor = 96;
    constexpr int kQuantosProfessores = 4;
    constexpr float kMostraOLema = 5.0f;
    constexpr float kAlturaDoGigante = 236.0f;    ///< o meio dele, no horizonte da tela tombada
    constexpr float kEscalaNoHorizonte = 1.75f;
    constexpr float kEscalaSegurando = 2.55f;
    constexpr float kEscalaDaMao = 2.3f;

    SDL_Color Apagada(SDL_Color cor, const float alfa) {
        cor.a = static_cast<Uint8>(std::clamp(static_cast<float>(cor.a) * alfa, 0.0f, 255.0f));
        return cor;
    }

    void Mostrar(Actor* a, const bool mostrar) {
        if (auto* d = a ? a->GetComponent<DrawAnimatedComponent>() : nullptr) d->SetIsVisible(mostrar);
    }

    DrawAnimatedComponent* DesenhoDe(Actor* a) { return a ? a->GetComponent<DrawAnimatedComponent>() : nullptr; }

    /// 'valor' a caminho de 1 ou de 0, em 'leva' segundos.
    float Rumo(const float valor, const bool sobe, const float leva, const float dt) {
        return std::clamp(valor + (sobe ? dt : -dt) / leva, 0.0f, 1.0f);
    }
}

// ---- Os corpos ----

void Ferreira::CriarOsTruques(Actor& palco) {
    mTela = palco.AddComponent<DrawTelaInclinadaComponent>(kOrdemDaTela);
    palco.AddComponent<DrawFimDaTelaInclinadaComponent>(mTela, true, kOrdemDoFimDoCampo);
    palco.AddComponent<DrawFimDaTelaInclinadaComponent>(mTela, false, kOrdemDoFimDaTela);
    const auto criar = [this](const char* folha) {
        auto ator = std::make_unique<Actor>(mScene);
        const std::string caminho = Caminhos::Asset(std::string("Teachers/") + folha);
        auto* d = ator->AddComponent<DrawAnimatedComponent>(caminho + ".png", caminho + ".json", kOrdemDoFimDaTela);
        d->SetIsVisible(false);
        Actor* cru = ator.get();
        mScene->AddActor(std::move(ator));
        return cru;
    };
    // Fora da tela, quem a segura e o mesmo motor, em tamanho grande.
    mGigante = criar("DPIBHFerreiraMotor");
    if (auto* d = DesenhoDe(mGigante)) {
        d->AddAnimation("Parado", {0, 1, 2, 3, 4, 5});
        d->AddAnimation("Atacando", {6, 7, 8});
        d->SetAnimFPS(8.0f);
        d->SetAnimation("Parado");
    }
    for (size_t k = 0; k < mMaosDoGigante.size(); ++k) {
        mMaosDoGigante[k] = criar("DPIBHFerreiraMotorMaos");
        mMaosDoGigante[k]->SetScale(kEscalaDaMao);
        if (auto* d = DesenhoDe(mMaosDoGigante[k])) {
            d->AddAnimation("Mao", {k == 0 ? 2 : 1});
            d->SetAnimation("Mao");
        }
    }
}

void Ferreira::DesmontarOsTruques() {
    for (CopiaViva& c : mTruques.copias) Matar(c.p);
    for (BossProjectile*& p : mTruques.naFila) Matar(p);
    if (mTruques.professor) Matar(mTruques.professor->p);
    MatarTodos(mTruques.cubos);
    MatarTodos(mTruques.gotas);
    for (CaixaSolta& c : mTruques.caixas) Matar(c.p);
    for (FormacaoViva& f : mTruques.palco.formacoes) {
        for (NaveViva& n : f.naves) Matar(n.p);
    }
    for (Actor* a : mCorposDasCopias) Mostrar(a, false);
    for (const auto& [prova, corpo] : mCorposDosProfessores) Mostrar(corpo, false);
    for (auto* grupo : {&mEtiquetasDosTruques, &mEtiquetaDoProfessor, &mEtiquetaDoJogando}) Esconder(*grupo);
    if (mTela) mTela->Soltar();
    mTruques = EstadoDosTruques{};
}

void Ferreira::EscreverOTruque(const std::string& texto, const Vector2 onde, const SDL_Color moldura) {
    EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDosTruques, 0, 190, 42, kOrdemDoContador + 2, 27);
    if (!e) return;
    e->Pintar(moldura, SDL_Color{10, 6, 24, 225}, SDL_Color{255, 245, 255, 255});
    Escrever(e, texto, onde);
}

int Ferreira::PerguntasEm(const Vector2 centro, const float raio) {
    Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    if (!gerente) return 0;
    int quantas = 0;
    for (const auto& p : gerente->GetPlayerProjectiles()) {
        if (!p || p->GetState() != ActorState::Active || !p->AlcancaCirculo(centro, raio)) continue;
        p->Gastar();
        ++quantas;
    }
    // Acertar o que e dele vale o mesmo que acerta-lo: ninguem perde nota por limpar o campo.
    if (quantas > 0) b->Conquistar(Nota::kGanhoPorAcerto * FatorDoGanho() * static_cast<float>(quantas));
    return quantas;
}

void Ferreira::AtualizarOsTruques(const float te, const float deltaTime) {
    const std::vector<Player*> alunos = Jogadores();
    for (size_t i = 0; i < alunos.size() && i < mTrilhas.size(); ++i) mTrilhas[i].Pisar(alunos[i]->GetPosition(), mRelogio);
    mTruques.mouse.reset();
    AtualizarAsCopias(te);
    AtualizarOProfessor(te, deltaTime);
}

// ---- processarEntrada(): copiar e colar ----

Actor* Ferreira::CorpoDaCopia(const size_t k) {
    while (mCorposDasCopias.size() <= k) {
        // Na dupla, metade delas de cada um.
        const size_t quem = Jogadores().size() > 1 ? mCorposDasCopias.size() % 2 : 0;
        Game* jogo = mScene->GetGame();
        const Personagens::Composta c = Personagens::Compor(jogo, Personagens::Carregado(), jogo->AparenciaDe(quem), jogo->ComCapelo(quem));
        auto ator = std::make_unique<Actor>(mScene);
        auto* d = ator->AddComponent<DrawAnimatedComponent>(c.ok ? c.chaveDaTextura : Caminhos::Asset("Player/DPIBHPlayer.png"),
                                                            c.ok ? c.atlas : Caminhos::Asset("Player/DPIBHPlayer.json"), kOrdemDaCopia);
        d->AddAnimation("Moving", {0, 1, 2, 3});
        d->SetAnimation("Moving");
        d->SetIsVisible(false);
        mCorposDasCopias.push_back(ator.get());
        mScene->AddActor(std::move(ator));
    }
    return mCorposDasCopias[k];
}

void Ferreira::ColarUmaCopia(const float quando, const float atraso, const float ate) {
    const size_t alunos = std::max<size_t>(1, Jogadores().size());
    mTruques.copias.push_back(CopiaViva{mTruques.copias.size() % std::min<size_t>(2, alunos), quando, atraso, ate, nullptr});
}

void Ferreira::AtualizarAsCopias(const float te) {
    using namespace TruquesDoMotor;
    Battle* b = Batalha();
    for (size_t k = 0; k < mTruques.copias.size(); ++k) {
        CopiaViva& c = mTruques.copias[k];
        Actor* corpo = CorpoDaCopia(k);
        DrawAnimatedComponent* d = DesenhoDe(corpo);
        if (te >= c.ate) {
            if (d && d->IsVisible() && b) b->Faiscar(corpo->GetPosition(), Hud::Faisca::Dissolvido);
            Mostrar(corpo, false);
            Matar(c.p);
            continue;
        }
        if (te < c.quando) continue;
        if (d && !d->IsVisible()) TocarSom("gamer_tecla.wav");
        const Vector2 onde = mTrilhas[c.aluno].Em(mRelogio - c.atraso);
        corpo->SetPosition(onde);
        const float u = std::clamp((te - c.quando) / kMaterializa, 0.0f, 1.0f);
        if (d) {
            d->SetIsVisible(true);
            d->DefinirFantasma(0.25f + 0.55f * u, u < 1.0f ? kCiano : kMagenta);
        }
        if (u < 1.0f) continue;
        // Encostar nela machuca: um colisor sem cara embaixo do desenho, como o da cobrinha.
        if (!c.p) {
            c.p = Peca(kGatilhoDaCopia, onde, "Vazia");
            if (c.p) c.p->DefinirCenario(true);
        }
        if (c.p) {
            c.p->SetPosition(onde);
            c.p->RenovarTempoDeVida();
        }
    }
    mTruques.copias.erase(std::remove_if(mTruques.copias.begin(), mTruques.copias.end(),
                                         [&](const CopiaViva& c) { return te >= c.ate; }), mTruques.copias.end());
}

void Ferreira::MarcarACopia(const float te) {
    using namespace TruquesDoMotor;
    const float ha = te - kCopiaEm;
    if (ha < 0.0f) return;
    // O mouse arrasta uma selecao justa em volta de quem joga, e a segue: e ele que vai ser copiado.
    const Vector2 o = PosicaoDoAluno(), meia(38.0f, 42.0f);
    if (ha < kPegaACopia + 0.5f) {
        const float u = std::clamp(ha / kPegaACopia, 0.0f, 1.0f);
        const Vector2 de = o - meia, ate = de + meia * (2.0f * u);
        Preencher(de, ate, SDL_Color{80, 190, 255, static_cast<Uint8>(u < 1.0f ? 50 : 100)});
        Retangulo(de, ate, u < 1.0f ? kCiano : SDL_Color{255, 255, 255, 255});
        mTruques.mouse = ate;
        if (u >= 1.0f) EscreverOTruque("Ctrl+C", o + Vector2(0.0f, -76.0f), kCiano);
        else Esconder(mEtiquetasDosTruques);
        return;
    }
    if (mTruques.coladas > 0 && te < kColadas[mTruques.coladas - 1].quando + 0.8f) {
        EscreverOTruque("Ctrl+V", o + Vector2(0.0f, -76.0f - (Aceso(te, 0.08f) ? 4.0f : 0.0f)), kMagenta);
    } else {
        Esconder(mEtiquetasDosTruques);
    }
}

void Ferreira::DissolverAFila() {
    if (!mTruques.fila) return;
    Battle* b = Batalha();
    for (int k = 0; k < TruquesDoMotor::kNaFila; ++k) {
        Actor* corpo = CorpoDaCopia(static_cast<size_t>(k));
        const DrawAnimatedComponent* d = DesenhoDe(corpo);
        if (d && d->IsVisible() && b) b->Faiscar(corpo->GetPosition(), Hud::Faisca::Dissolvido);
        Mostrar(corpo, false);
    }
    for (BossProjectile*& p : mTruques.naFila) Matar(p);
    Esconder(mEtiquetasDosTruques);
    mTruques.fila.reset();
    mTruques.filaAcabou = -1.0f;
}

void Ferreira::AtualizarAFila(const float te, const float deltaTime, const float acaba) {
    using namespace TruquesDoMotor;
    Battle* b = Batalha();
    const JogosDigitais::Campo campo = CampoPuro();
    // Apagada a fila inteira, ele cola outra.
    if (mTruques.fila && Restam(*mTruques.fila) == 0) {
        if (mTruques.filaAcabou < 0.0f) mTruques.filaAcabou = te;
        if (te < mTruques.filaAcabou + kOutraFilaEm || !CabeOutraFila(te, acaba)) {
            Esconder(mEtiquetasDosTruques);
            return;
        }
        mTruques.fila.reset();
        mTruques.filaAcabou = -1.0f;
    }
    if (!mTruques.fila) {
        const float vida = static_cast<float>(kVidaNaFila) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
        mTruques.fila = FilaNova(campo, mSorteio.Chance(0.5f) ? 1.0f : -1.0f, static_cast<int>(std::lround(vida)));
        mTruques.filaDesde = te;
        mTruques.proximoPassoDaFila = te + kEntreColas * static_cast<float>(kNaFila) + kMaterializa;
        mTruques.proximoTiroDaFila = mTruques.proximoPassoDaFila;
    }
    Fila& f = *mTruques.fila;
    const float ha = te - mTruques.filaDesde;
    const int prontas = std::min(kNaFila, static_cast<int>(ha / kEntreColas) + 1);
    const bool montando = te < mTruques.proximoPassoDaFila && prontas < kNaFila;
    if (Restam(f) > 0 && ha < 1.6f) {
        EscreverOTruque("Ctrl+V x" + std::to_string(prontas), f.canto + Vector2(kEntreColunas * 2.5f, kEntreLinhas * 2.0f), kMagenta);
        mTruques.mouse = OndeNaFila(f, prontas - 1);
    } else {
        Esconder(mEtiquetasDosTruques);
    }
    if (montando && static_cast<int>((ha - deltaTime) / kEntreColas) + 1 != prontas) TocarSom("gamer_tecla.wav");
    for (int k = 0; k < kNaFila; ++k) {
        const auto i = static_cast<size_t>(k);
        Actor* corpo = CorpoDaCopia(i);
        DrawAnimatedComponent* d = DesenhoDe(corpo);
        if (f.vidas[i] <= 0 || k >= prontas) {
            Mostrar(corpo, false);
            Matar(mTruques.naFila[i]);
            continue;
        }
        const Vector2 onde = OndeNaFila(f, k);
        corpo->SetPosition(onde);
        mTruques.apanhou[i] = std::max(0.0f, mTruques.apanhou[i] - deltaTime);
        // Como as outras copias, ela primeiro e so um contorno: da para sair de baixo.
        const float u = std::clamp((ha - kEntreColas * static_cast<float>(k)) / kMaterializa, 0.0f, 1.0f);
        if (d) {
            d->SetIsVisible(true);
            d->DefinirFantasma(0.25f + 0.65f * u, mTruques.apanhou[i] > 0.0f ? SDL_Color{255, 255, 255, 255} : u < 1.0f ? kCiano : kMagenta);
        }
        if (u < 1.0f) continue;
        if (!mTruques.naFila[i]) {
            mTruques.naFila[i] = Peca(kGatilhoDaCopia, onde, "Vazia");
            if (mTruques.naFila[i]) mTruques.naFila[i]->DefinirCenario(true);
        }
        if (mTruques.naFila[i]) {
            mTruques.naFila[i]->SetPosition(onde);
            mTruques.naFila[i]->RenovarTempoDeVida();
        }
        // As perguntas que as acertam tambem gastam o motor: elas sao dele.
        const int levou = PerguntasEm(onde, 30.0f);
        if (levou <= 0) continue;
        mMotor.levados += static_cast<float>(levou);
        mTruques.apanhou[i] = 0.08f;
        f.vidas[i] -= levou;
        if (f.vidas[i] > 0) continue;
        Mostrar(corpo, false);
        Matar(mTruques.naFila[i]);
        if (b) {
            b->Faiscar(onde, Hud::Faisca::Derrubada);
            b->Conquistar(kPremioDaCopia);
        }
        TocarSom("gamer_quebra1.wav");
    }
    if (te < mTruques.proximoPassoDaFila) return;
    mTruques.proximoPassoDaFila = te + EntrePassosDaFila(f);
    Marchar(f, campo);
    if (te < mTruques.proximoTiroDaFila) return;
    mTruques.proximoTiroDaFila = te + kEntreTirosDaFila;
    if (const int quem = QuemAtiraNaFila(f, mSorteio); quem >= 0) {
        Um(MotorDoJogo::kGatilhoDoLixo, OndeNaFila(f, quem) + Vector2(0.0f, 30.0f), "Lixo", Vector2(0.0f, kTiroDaFila));
        SomDoDisparo();
    }
}

// ---- atualizar(dt): new Thiago() ----

void Ferreira::ChamarOProfessor(const size_t k, const float te, const float entra, const int minimo) {
    using namespace TruquesDoMotor;
    DispensarOProfessor();
    if (!mScene || !mScene->GetGame()) return;
    Game* jogo = mScene->GetGame();
    const Semestre::Andamento* semestre = jogo->SemestreEmCurso();
    if (!semestre) return;
    // As provas que mais custaram a quem joga; sem a final, que e dele mesmo.
    std::vector<float> notas = semestre->Notas();
    notas.resize(std::min(notas.size(), static_cast<size_t>(semestre->Regulares())));
    const std::vector<int> quem = QuemVolta(notas, kQuantosProfessores);
    if (quem.empty()) return;
    const int prova = quem[k % quem.size()];
    const int indice = semestre->Provas()[static_cast<size_t>(prova)].materia;
    const Materias::Materia* materia = Materias::Carregadas().Por(indice);
    IBossFactory* fabrica = indice >= 0 ? jogo->GetFactory(static_cast<size_t>(indice)) : nullptr;
    if (!materia || !fabrica || !AulasDaFinal::TemAula(materia->chefe)) return;

    Actor*& corpo = mCorposDosProfessores[prova];
    if (!corpo) {
        const std::string retrato = Caminhos::Asset(fabrica->Retrato());
        const bool animada = std::ifstream(retrato + "Animado.json").good();
        const std::string folha = retrato + (animada ? "Animado" : "");
        auto ator = std::make_unique<Actor>(mScene);
        auto* d = ator->AddComponent<DrawAnimatedComponent>(folha + ".png", folha + ".json", kOrdemDoProfessor);
        if (animada) PosesDaFolha::Registrar(*d, folha + ".json");
        else d->AddAnimation("Idle", {0});
        corpo = ator.get();
        mScene->AddActor(std::move(ator));
    }
    const JogosDigitais::Campo campo = CampoPuro();
    ProfessorVivo p;
    p.corpo = corpo;
    p.chefe = materia->chefe;
    p.nome = materia->professor;
    p.nome.erase(std::remove(p.nome.begin(), p.nome.end(), ' '), p.nome.end());
    p.casa = AulasDaFinal::EntradaDa(CasasDosAlunos(), campo);
    const Vector2 para = MotorDoJogo::CentroDa(p.casa, campo);
    p.onde = Vector2(para.x < campo.x + campo.w / 2.0f ? campo.x - 70.0f : campo.x + campo.w + 70.0f, para.y - 40.0f);
    p.entrou = te;
    p.entra = entra;
    p.minimo = minimo;
    // No laco, que nao tem tempo a perder, a aula comeca assim que ele chega.
    p.passos = minimo < AulasDaFinal::kMinimoDaAula ? 0 : -AulasDaFinal::kPassosAntesDaAula;
    p.vida = (minimo < AulasDaFinal::kMinimoDaAula ? AulasDaFinal::kVidaNoLaco : AulasDaFinal::kVidaDoProfessor) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    corpo->SetPosition(p.onde);
    corpo->SetScale(0.85f);
    Mostrar(corpo, true);
    mTruques.professor = p;
    TocarSom("gamer_racha.wav");
}

void Ferreira::DispensarOProfessor() {
    if (!mTruques.professor) return;
    ProfessorVivo& p = *mTruques.professor;
    if (Battle* b = Batalha()) b->Faiscar(p.onde, Hud::Faisca::Dissolvido);
    Mostrar(p.corpo, false);
    Matar(p.p);
    mTruques.professor.reset();
    Esconder(mEtiquetaDoProfessor);
}

void Ferreira::AtualizarOProfessor(const float te, const float deltaTime) {
    using namespace TruquesDoMotor;
    if (!mTruques.professor) return;
    ProfessorVivo& p = *mTruques.professor;
    const JogosDigitais::Campo campo = CampoPuro();
    const bool chegando = te - p.entrou < p.entra;
    const Vector2 para = MotorDoJogo::CentroDa(p.casa, campo);
    p.onde += (para - p.onde) * std::clamp(deltaTime * (chegando ? 4.5f / p.entra : 16.0f), 0.0f, 1.0f);
    p.corpo->SetPosition(p.onde);
    p.apanhou = std::max(0.0f, p.apanhou - deltaTime);
    if (chegando) mTruques.mouse = p.onde + Vector2(20.0f, -20.0f);
    if (DrawAnimatedComponent* d = DesenhoDe(p.corpo)) {
        const char* pose = p.comecou >= 0.0f && mMotor.batida > 0.3f && d->TemAnimacao("Atacando") ? "Atacando" : "Idle";
        if (d->TemAnimacao(pose) && d->GetAnimation() != pose) d->SetAnimation(pose);
        d->DefinirContorno(true, p.apanhou > 0.0f ? SDL_Color{255, 255, 255, 255} : chegando ? kCiano : kLaranja);
    }
    // Ele chega, sobrescreve a funcao, e mostra a linha da materia dele; depois, so os blocos.
    const float faz = p.comecou < 0.0f ? 0.0f : te - p.comecou;
    if (faz > kMostraOLema) {
        Esconder(mEtiquetaDoProfessor);
    } else if (EtiquetaDeCodigo* e = Etiqueta(mEtiquetaDoProfessor, 0, 330, 36, kOrdemDoContador + 2, 21)) {
        e->Pintar(chegando ? kCiano : kLaranja, SDL_Color{10, 6, 24, 225}, SDL_Color{255, 245, 255, 255});
        Escrever(e, p.comecou < 0.0f ? "new " + p.nome + "();" : faz < 1.2f ? p.nome + "::atualizar(dt)" : AulasDaFinal::LemaDa(p.chefe),
                 p.onde + Vector2(0.0f, -76.0f));
    }
    // A vida dele, embaixo.
    const float resta = AulasDaFinal::RestaDele(p.levou, p.vida, p.passos, p.minimo);
    Preencher(p.onde + Vector2(-38.0f, 60.0f), p.onde + Vector2(38.0f, 67.0f), SDL_Color{12, 8, 26, 230});
    Preencher(p.onde + Vector2(-37.0f, 61.0f), p.onde + Vector2(-37.0f + 74.0f * resta, 66.0f), kLaranja);
    if (chegando) return;
    if (!p.p) {
        p.p = Peca(kGatilhoDoProfessor, p.onde, "Vazia");
        if (p.p) {
            p.p->SetScale(p.p->GetScale() * kEscalaDoCorpoDele);
            p.p->DefinirCenario(true);
        }
    }
    if (p.p) {
        p.p->SetPosition(p.onde);
        p.p->RenovarTempoDeVida();
    }
    if (const int levou = PerguntasEm(p.onde, kRaioDoConvidado); levou > 0) {
        p.levou += static_cast<float>(levou);
        p.apanhou = 0.08f;
        mMotor.levados += static_cast<float>(levou);
    }
    Battle* b = Batalha();
    if (resta > 0.0f || !b) return;
    // Caiu: o que ele pos no campo se desfaz, e o atualizar(dt) volta a ser o do motor, do comeco.
    b->Conquistar(kPremioDoConvidado);
    for (int k = 0; k < 6; ++k) b->Faiscar(p.onde + Vector2(90.0f * (Sorte(k * 5) - 0.5f), 100.0f * (Sorte(k * 5 + 2) - 0.5f)), Hud::Faisca::Derrubada);
    TocarSom("gamer_quebra2.wav");
    DispensarOProfessor();
    DissolverOsBlocos();
    mMotor.passos = 0;
}

bool Ferreira::PassoDoProfessor(const float te) {
    using namespace AulasDaFinal;
    if (!mTruques.professor) return false;
    ProfessorVivo& p = *mTruques.professor;
    if (te - p.entrou < p.entra) return true;
    const int passo = p.passos++;
    if (passo < 0) return true;
    if (passo == 0) {
        // Thiago::atualizar(dt): o que era do motor se desfaz, e dali em diante e ele quem poe os blocos.
        p.comecou = te;
        DissolverOsBlocos();
        mGlitch = JogosDigitais::kGlitch;
        TocarSom("destrancou.wav");
        if (p.minimo >= kMinimoDaAula) Anunciar(p.nome + "::atualizar(dt)", 0.95f);
    }
    const JogosDigitais::Campo campo = CampoPuro();
    if (passo % kPassosDoPasseio == kPassosDoPasseio - 1) p.casa = Passear(p.casa, p.rumo, CasasDosAlunos(), campo);
    // Na dupla, a aula e um pouco para cada um.
    const std::vector<MotorDoJogo::Casa> alunos = CasasDosAlunos();
    PorOsBlocos(NoPasso(p.chefe, passo, p.casa, alunos[static_cast<size_t>(passo / kMinimoNoLaco) % alunos.size()], p.memoria, mSorteio, campo));
    return true;
}

std::vector<MotorDoJogo::Casa> Ferreira::CasasDosAlunos() const {
    const JogosDigitais::Campo campo = CampoPuro();
    std::vector<MotorDoJogo::Casa> casas;
    for (const Player* a : Jogadores()) casas.push_back(MotorDoJogo::CasaDe(a->GetPosition(), campo));
    if (casas.empty()) casas.push_back(MotorDoJogo::CasaDe(PosicaoDoAluno(), campo));
    return casas;
}

// ---- desenhar(): a camera em perspectiva ----

void Ferreira::AtualizarAGravidade(const float te, const float deltaTime, const float comeca, const float acaba) {
    using namespace TruquesDoMotor;
    const bool nascem = te >= comeca && te < acaba;
    const JogosDigitais::Campo campo = CampoPuro();
    const float gira = mTruques.gira;
    if (nascem && te >= mTruques.proximaGota) {
        mTruques.proximaGota = te + kEntreGotas;
        if (BossProjectile* p = Peca(MotorDoJogo::kGatilhoDoFoton, NasceAGota(mSorteio, gira, campo), "Foton")) mTruques.gotas.push_back(p);
    }
    for (BossProjectile*& p : mTruques.gotas) {
        if (!p) continue;
        const Vector2 onde = p->GetPosition();
        if (!DentroDoCampo(onde, 12.0f)) Matar(p);
        else Andar(p, CaindoPor(VelocidadeDe(p), gira, deltaTime));
    }
    Sanear(mTruques.gotas, true);
    // As caixas soltas caem junto, mais devagar, e as perguntas as quebram.
    if (nascem && te >= mTruques.proximaCaixa) {
        mTruques.proximaCaixa = te + kEntreCaixas;
        if (BossProjectile* p = Peca(kGatilhoDoCubo, NasceAGota(mSorteio, gira, campo), "Quadro")) {
            p->SetScale(p->GetScale() * kEscalaDaCaixa);
            const float vida = static_cast<float>(kVidaDaCaixa) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
            mTruques.caixas.push_back(CaixaSolta{p, static_cast<int>(std::lround(vida))});
        }
    }
    for (CaixaSolta& c : mTruques.caixas) {
        const Vector2 onde = c.p->GetPosition(), meia(kRaioDaCaixa * 0.86f, kRaioDaCaixa * 0.86f);
        const int levou = PerguntasEm(onde, kRaioDaCaixa);
        c.vida -= levou;
        mMotor.levados += static_cast<float>(levou);
        if (DentroDoCampo(onde, 20.0f) && c.vida > 0) {
            Andar(c.p, CaindoPor(VelocidadeDe(c.p), gira, deltaTime, kMaximaDaCaixa));
            c.p->RenovarTempoDeVida();
            Retangulo(onde - meia, onde + meia, levou > 0 ? SDL_Color{255, 255, 255, 255} : kOuro);
            continue;
        }
        if (Battle* b = c.vida <= 0 ? Batalha() : nullptr) {
            for (int k = 0; k < 3; ++k) b->Faiscar(onde + Vector2(40.0f * (Sorte(k * 5) - 0.5f), 40.0f * (Sorte(k * 5 + 2) - 0.5f)), Hud::Faisca::Derrubada);
            b->Conquistar(kPremioDaCaixa);
            TocarSom("gamer_quebra1.wav");
        }
        Matar(c.p);
    }
    mTruques.caixas.erase(std::remove_if(mTruques.caixas.begin(), mTruques.caixas.end(), [](const CaixaSolta& c) { return !c.p; }), mTruques.caixas.end());
    AtualizarOClique(te, comeca, acaba);
    // Quem joga escorrega junto.
    const Vector2 puxa = Escorregao(gira) * deltaTime;
    for (Player* a : Jogadores()) {
        const Vector2 corpo = TamanhoDoAluno(), onde = a->GetPosition() + puxa;
        a->SetPosition(Vector2(std::clamp(onde.x, campo.x + corpo.x, campo.x + campo.w - corpo.x),
                               std::clamp(onde.y, campo.y + corpo.y, campo.y + campo.h - corpo.y)));
    }
}

void Ferreira::AtualizarOClique(const float te, const float comeca, const float acaba) {
    using namespace TruquesDoMotor;
    std::optional<Vector2>& clique = mTruques.clique;
    const float em = mTruques.proximoClique;
    if (te < comeca || te >= acaba || !CabeOClique(em, acaba)) {
        clique.reset();
        return;
    }
    if (!clique && te >= em - kMiraOClique) {
        std::vector<Vector2> alunos;
        for (const Player* a : Jogadores()) alunos.push_back(a->GetPosition());
        clique = OndeClica(mSorteio, alunos, CampoPuro());
        TocarSom("toque.wav");
    }
    if (!clique) return;
    // A mira, que se fecha no ponto ate ele clicar.
    const float falta = std::clamp((em - te) / kMiraOClique, 0.0f, 1.0f);
    Circulo(*clique, 14.0f + 84.0f * falta, Aceso(te, 0.08f) ? kPerigo : kCiano, 28);
    Circulo(*clique, 12.0f, kPerigo, 14);
    if (te < em) return;
    const float centro = mSorteio.Real(0.0f, 360.0f), abertura = 360.0f - 360.0f / static_cast<float>(kTirosDoClique);
    auto anel = DispararEm(MotorDoJogo::kGatilhoDoFoton, *clique, kTirosDoClique, centro, abertura, kVelocidadeDoClique);
    AndarEmLeque(anel, centro, abertura, kVelocidadeDoClique);
    for (BossProjectile* p : anel) Cara(p, "Lixo");
    if (Battle* b = Batalha()) b->Faiscar(*clique, Hud::Faisca::Coleta);
    TocarSom("gamer_tecla.wav");
    mTruques.clicou = 0.25f;
    mTruques.proximoClique = em + kEntreCliques;
    clique.reset();
}

void Ferreira::AtualizarATela(const float deltaTime) {
    using namespace TruquesDoMotor;
    if (!mTela || !mScene || !mScene->GetGame()) return;
    EstadoDosTruques& t = mTruques;
    // Uma coisa de cada vez: ela so vai para as maos dele depois de voltar ao lugar.
    t.tombada = Rumo(t.tombada, t.querTombar && t.pega <= 0.0f, kLevaParaTombar, deltaTime);
    t.pega = Rumo(t.pega, t.querPegar && t.tombada <= 0.0f, t.querPegar ? kLevaParaPegar : kLevaParaDevolver, deltaTime);
    const bool fora = t.tombada > 0.0f || t.pega > 0.0f;
    for (Actor* a : {mCorpoDoMotor, mMouse, mDirecional}) Mostrar(a, mVestido && !fora);
    if (!fora) {
        mTela->Soltar();
        return;
    }
    const float largura = static_cast<float>(mScene->GetGame()->GetWindowWidth());
    const float altura = static_cast<float>(mScene->GetGame()->GetWindowHeight());
    DrawTelaInclinadaComponent::Quadro q;
    auto* rosto = DesenhoDe(mGigante);
    if (rosto) {
        const char* cara = mMotor.atacou > 0.0f ? "Atacando" : "Parado";
        if (rosto->GetAnimation() != cara) rosto->SetAnimation(cara);
        q.atras.push_back(rosto);
    }
    const float boia = 8.0f * Math::Sin(mRelogio * 1.7f);
    if (t.tombada > 0.0f) {
        const SDL_FRect c = Campo();
        const auto* fsm = GetComponent<FSMComponent>();
        const bool noAto = MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Desenho && fsm;
        q.pose = PoseTombada(t.tombada, CampoPuro(), noAto ? TomboEm(fsm->GetStateTime()) : kGrausDoTombo);
        q.area = c;
        q.neblina = t.tombada;
        q.horizonte = SDL_Color{150, 60, 130, 255};
        PorOsSolidos(q.solidos, fsm ? fsm->GetStateTime() : 0.0f);
        for (const Player* a : Jogadores()) q.aVista.push_back(a->GetPosition());
        // O que bate no chao sacode a camera.
        if (t.palco.tremor > 0.0f) {
            const float forca = 60.0f * t.palco.tremor;
            q.pose.leva = Vector2((Ruido(5, mRelogio) - 0.5f) * forca, (Ruido(6, mRelogio) - 0.5f) * forca);
        }
        // Do tamanho de sempre, no lugar de sempre, ate o horizonte.
        const float u = t.tombada * t.tombada * (3.0f - 2.0f * t.tombada);
        const Vector2 longe(c.x + c.w / 2.0f + (GetPosition().x - c.x - c.w / 2.0f) * 1.2f, c.y + kAlturaDoGigante + boia);
        mGigante->SetPosition(GetPosition() + (longe - GetPosition()) * u);
        mGigante->SetScale(1.0f + (kEscalaNoHorizonte - 1.0f) * u);
    } else {
        q.pose = PoseNasMaos(t.pega, t.gira, largura, altura);
        q.moldura = kMolduraNasMaos * t.pega;
        q.horizonte = SDL_Color{52, 24, 78, 255};
        mGigante->SetPosition(Vector2(largura / 2.0f, 176.0f + 60.0f * (1.0f - t.pega) + boia));
        mGigante->SetScale(kEscalaSegurando * (0.75f + 0.25f * t.pega));
        // Cada mao num lado da moldura; na volta inteira, elas ficam, e a tela passa por elas.
        const float vira = std::clamp(t.gira, -30.0f, 30.0f) * (t.gira > 40.0f ? std::max(0.0f, 1.0f - (t.gira - 40.0f) / 40.0f) : 1.0f);
        TelaInclinada::Pose daMao = q.pose;
        daMao.gira = vira;
        for (size_t k = 0; k < mMaosDoGigante.size(); ++k) {
            const float x = k == 0 ? -kMolduraNasMaos * 2.4f : largura + kMolduraNasMaos * 2.4f;
            Vector2 onde = TelaInclinada::NaTela(Vector2(x, altura * 0.60f), daMao).onde + Vector2(0.0f, 260.0f * (1.0f - t.pega) + boia);
            if (k == 1) {
                // A do mouse vai ate onde clica, com a ponta da seta no ponto, e volta para a beirada.
                const Vector2 ponta(16.0f * kEscalaDaMao, 16.0f * kEscalaDaMao);
                t.clicou = std::max(0.0f, t.clicou - deltaTime);
                if (t.clique) t.ondeClica = TelaInclinada::NaTela(*t.clique, q.pose).onde + ponta;
                t.mira = Rumo(t.mira, t.clique || t.clicou > 0.0f, 0.35f, deltaTime);
                const float u = t.mira * t.mira * (3.0f - 2.0f * t.mira);
                onde += (t.ondeClica - onde) * u;
                mMaosDoGigante[k]->SetScale(kEscalaDaMao * (t.clicou > 0.13f ? 0.86f : 1.0f));
            }
            mMaosDoGigante[k]->SetPosition(onde);
            if (auto* d = DesenhoDe(mMaosDoGigante[k])) q.naFrente.push_back(d);
        }
    }
    mTela->Mostrar(std::move(q));
}

// ---- while (jogando): a variavel do laco ----

bool Ferreira::AtualizarOJogando(const float te, const float deltaTime) {
    using namespace TruquesDoMotor;
    EstadoDosTruques& t = mTruques;
    const SDL_FRect c = Campo();
    const Vector2 meio(c.x + c.w / 2.0f, c.y + 372.0f);
    const float total = kVidaDoJogando * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    if (!t.jogando) {
        t.jogando = true;
        LimparOCampo();
        for (CopiaViva& k : t.copias) k.ate = te;
        DispensarOProfessor();
        DissolverAFila();
        DissolverOPalco();
        mMotor.selecoes.clear();
        mMotor.selecoesPorVir.clear();
        mMotor.raios.clear();
        mMotor.blocos.clear();
        mMotor.travado = false;
        t.querTombar = t.querPegar = false;
        mProximoLeque = te + 0.8f;
        mProximoAnel = te + 1.3f;
        mClarao = 0.2f;
        mCorDoClarao = kCiano;
        TocarSom("destrancou.wav");
    }
    t.gira = 0.0f;
    // Ela inteira e alvo: circulos lado a lado, da largura dela.
    int levou = 0;
    for (float x = -kMeiaLarguraDoJogando; x <= kMeiaLarguraDoJogando; x += kMeiaAlturaDoJogando) {
        levou += PerguntasEm(meio + Vector2(x, 0.0f), kMeiaAlturaDoJogando);
    }
    const std::string antes = ValorDoJogando(t.levou / total);
    t.levou += static_cast<float>(levou);
    if (levou > 0) t.tremeu = 0.1f;
    t.tremeu = std::max(0.0f, t.tremeu - deltaTime);
    const std::string agora = ValorDoJogando(t.levou / total);
    if (agora != antes) {
        TocarSom("gamer_quebra1.wav");
        if (Battle* b = Batalha()) b->Faiscar(meio + Vector2(150.0f, 0.0f), Hud::Faisca::Derrubada);
        mGlitch = JogosDigitais::kGlitch * 0.6f;
    }
    const Vector2 treme = t.tremeu > 0.0f ? Vector2((Ruido(3, mRelogio) - 0.5f) * 14.0f, (Ruido(4, mRelogio) - 0.5f) * 10.0f) : Vector2::Zero;
    if (EtiquetaDeCodigo* e = Etiqueta(mEtiquetaDoJogando, 0, 680, 80, kOrdemDoContador + 2, 54)) {
        e->Pintar(t.tremeu > 0.0f ? SDL_Color{255, 255, 255, 255} : kCiano, SDL_Color{10, 6, 24, 235},
                  agora == "true" ? SDL_Color{150, 240, 255, 255} : SDL_Color{255, 170, 150, 255});
        Escrever(e, "bool jogando = " + agora + ";", meio + treme);
    }
    // Uma seta para ela, enquanto ninguem a acertou.
    if (t.levou <= 0.0f && Aceso(te, 0.18f)) {
        for (const float x : {-240.0f, 0.0f, 240.0f}) SetaGrande(meio + Vector2(x, 86.0f), Vector2(0.0f, -1.0f), 26.0f, kOuro);
    }
    // Ela nao se defende sozinha: um leque, um anel, um leque.
    if (te >= mProximoAnel) {
        mProximoAnel = te + 2.0f;
        AnelDeFotons(MotorDoJogo::kTirosDoAnel);
    }
    if (te >= mProximoLeque) {
        mProximoLeque = te + 1.0f;
        Leque(MotorDoJogo::kGatilhoDoLixo, MotorDoJogo::kTirosDoLeque, MotorDoJogo::kAberturaDoLeque, MotorDoJogo::kVelocidadeDoLeque, "Lixo");
        mMotor.atacou = 0.3f;
    }
    return t.levou >= total || te >= kMaisTardar;
}
