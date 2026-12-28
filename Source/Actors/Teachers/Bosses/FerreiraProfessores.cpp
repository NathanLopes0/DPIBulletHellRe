//
// A Fase Final da INF 216 na prova final do semestre: os professores que o motor instancia no atualizar(dt)
// (AulasDaFinal.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>

#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Curso/Materias.h"
#include "../../../Curso/MateriasArquivo.h"
#include "../../../Curso/Semestre.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../Player/Player.h"
#include "../BossFactory/IBossFactory.h"
#include "../PosesDaFolha.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    constexpr int kOrdemDoProfessor = 96;
    constexpr float kMostraOLema = 3.4f;
    /// A etiqueta fica em cima dele, contada do meio: dois vizinhos nunca na mesma altura, para uma nao cobrir a outra.
    /// Embaixo ela esconderia os blocos de quem joga.
    constexpr std::array<float, 2> kAlturaDaEtiqueta = {-76.0f, -114.0f};

    DrawAnimatedComponent* DesenhoDe(Actor* a) { return a ? a->GetComponent<DrawAnimatedComponent>() : nullptr; }

    void Mostrar(Actor* a, const bool mostrar) {
        if (auto* d = DesenhoDe(a)) d->SetIsVisible(mostrar);
    }
}

SDL_Color Ferreira::CorDaVaga(const int vaga) {
    constexpr std::array<SDL_Color, AulasDaFinal::kDeUmaVez> kCores = {kLaranja, SDL_Color{96, 190, 255, 230}, SDL_Color{255, 120, 210, 230}};
    return vaga < 0 || vaga >= static_cast<int>(kCores.size()) ? kLaranja : kCores[static_cast<size_t>(vaga)];
}

std::vector<MotorDoJogo::Casa> Ferreira::CasasDosAlunos() const {
    const JogosDigitais::Campo campo = CampoPuro();
    std::vector<MotorDoJogo::Casa> casas;
    for (const Player* a : Jogadores()) casas.push_back(MotorDoJogo::CasaDe(a->GetPosition(), campo));
    if (casas.empty()) casas.push_back(MotorDoJogo::CasaDe(PosicaoDoAluno(), campo));
    return casas;
}

std::vector<MotorDoJogo::Casa> Ferreira::CasasDosProfessores(const ProfessorVivo* menos) const {
    std::vector<MotorDoJogo::Casa> casas;
    for (const ProfessorVivo& p : mTruques.professores) {
        if (&p != menos) casas.push_back(p.casa);
    }
    return casas;
}

// ---- new Thiago() ----

void Ferreira::ChamarOProfessor(const float te, const float entra, const int minimo, const bool anuncia) {
    using namespace TruquesDoMotor;
    std::vector<ProfessorVivo>& eles = mTruques.professores;
    mTruques.passosDesdeOProfessor = 0;
    if (eles.size() >= AulasDaFinal::kDeUmaVez) DispensarOProfessor(0);
    if (!mScene || !mScene->GetGame()) return;
    Game* jogo = mScene->GetGame();
    const Semestre::Andamento* semestre = jogo->SemestreEmCurso();
    if (!semestre) return;
    // As provas que mais custaram a quem joga por ultimo; sem a final, que e dele mesmo.
    std::vector<float> notas = semestre->Notas();
    notas.resize(std::min(notas.size(), static_cast<size_t>(semestre->Regulares())));
    const std::vector<int> quem = QuemVolta(notas, kQuantosVoltam);
    if (quem.size() <= eles.size()) return;
    int prova = -1;
    do {
        prova = quem[mTruques.professoresChamados++ % quem.size()];
    } while (std::any_of(eles.begin(), eles.end(), [prova](const ProfessorVivo& p) { return p.prova == prova; }));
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
    while (std::any_of(eles.begin(), eles.end(), [&p](const ProfessorVivo& o) { return o.vaga == p.vaga; })) ++p.vaga;
    p.prova = prova;
    p.anuncia = anuncia;
    p.corpo = corpo;
    p.chefe = materia->chefe;
    p.nome = materia->professor;
    p.nome.erase(std::remove(p.nome.begin(), p.nome.end(), ' '), p.nome.end());
    p.casa = AulasDaFinal::EntradaDa(CasasDosAlunos(), campo, CasasDosProfessores());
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
    eles.push_back(p);
    TocarSom("gamer_racha.wav");
}

void Ferreira::DispensarOProfessor(const size_t k) {
    std::vector<ProfessorVivo>& eles = mTruques.professores;
    if (k >= eles.size()) return;
    ProfessorVivo& p = eles[k];
    if (Battle* b = Batalha()) b->Faiscar(p.onde, Hud::Faisca::Dissolvido);
    Mostrar(p.corpo, false);
    Matar(p.p);
    DissolverOsBlocosDe(p.vaga);
    if (const auto vaga = static_cast<size_t>(p.vaga); vaga < mEtiquetasDosProfessores.size()) mEtiquetasDosProfessores[vaga]->Mostrar(false);
    eles.erase(eles.begin() + static_cast<std::ptrdiff_t>(k));
}

void Ferreira::DispensarOsProfessores() {
    while (!mTruques.professores.empty()) DispensarOProfessor(0);
}

void Ferreira::AtualizarOsProfessores(const float te, const float deltaTime) {
    std::vector<ProfessorVivo>& eles = mTruques.professores;
    if (eles.empty()) return;
    for (size_t k = 0; k < eles.size();) {
        if (AtualizarOProfessor(eles[k], te, deltaTime)) ++k;
        else DispensarOProfessor(k);
    }
    // Sem ninguem, o atualizar(dt) volta a ser o do motor, do comeco.
    if (eles.empty()) mMotor.passos = 0;
}

bool Ferreira::AtualizarOProfessor(ProfessorVivo& p, const float te, const float deltaTime) {
    using namespace TruquesDoMotor;
    const JogosDigitais::Campo campo = CampoPuro();
    const bool chegando = te - p.entrou < p.entra;
    const SDL_Color cor = chegando ? kCiano : CorDaVaga(p.vaga);
    const Vector2 para = MotorDoJogo::CentroDa(p.casa, campo);
    p.onde += (para - p.onde) * std::clamp(deltaTime * (chegando ? 4.5f / p.entra : 16.0f), 0.0f, 1.0f);
    p.corpo->SetPosition(p.onde);
    p.apanhou = std::max(0.0f, p.apanhou - deltaTime);
    if (chegando) mTruques.mouse = p.onde + Vector2(20.0f, -20.0f);
    if (DrawAnimatedComponent* d = DesenhoDe(p.corpo)) {
        const char* pose = p.comecou >= 0.0f && mMotor.batida > 0.3f && d->TemAnimacao("Atacando") ? "Atacando" : "Idle";
        if (d->TemAnimacao(pose) && d->GetAnimation() != pose) d->SetAnimation(pose);
        d->DefinirContorno(true, p.apanhou > 0.0f ? SDL_Color{255, 255, 255, 255} : cor);
    }
    // Ele chega, sobrescreve a funcao, e mostra a linha da materia dele; depois, so os blocos.
    const std::vector<MotorDoJogo::Casa> outros = CasasDosProfessores(&p);
    const auto aEsquerda = std::count_if(outros.begin(), outros.end(), [&p](const MotorDoJogo::Casa& o) { return o.coluna < p.casa.coluna; });
    const float faz = p.comecou < 0.0f ? 0.0f : te - p.comecou;
    if (EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDosProfessores, static_cast<size_t>(p.vaga), 330, 36, kOrdemDoContador + 2, 21)) {
        if (faz > kMostraOLema) {
            e->Mostrar(false);
        } else {
            e->Pintar(cor, SDL_Color{10, 6, 24, 225}, SDL_Color{255, 245, 255, 255});
            Escrever(e, p.comecou < 0.0f ? "new " + p.nome + "();" : faz < 1.0f ? p.nome + "::atualizar(dt)" : AulasDaFinal::LemaDa(p.chefe),
                     p.onde + Vector2(0.0f, kAlturaDaEtiqueta[static_cast<size_t>(aEsquerda) % kAlturaDaEtiqueta.size()]));
        }
    }
    // A vida dele, embaixo.
    const float resta = AulasDaFinal::RestaDele(p.levou, p.vida, p.passos, p.minimo);
    Preencher(p.onde + Vector2(-38.0f, 60.0f), p.onde + Vector2(38.0f, 67.0f), SDL_Color{12, 8, 26, 230});
    Preencher(p.onde + Vector2(-37.0f, 61.0f), p.onde + Vector2(-37.0f + 74.0f * resta, 66.0f), cor);
    if (chegando) return true;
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
    if (resta > 0.0f || !b) return true;
    // Caiu: o que ele pos no campo se desfaz com ele.
    b->Conquistar(kPremioDoConvidado);
    for (int k = 0; k < 6; ++k) b->Faiscar(p.onde + Vector2(90.0f * (Sorte(k * 5) - 0.5f), 100.0f * (Sorte(k * 5 + 2) - 0.5f)), Hud::Faisca::Derrubada);
    TocarSom("gamer_quebra2.wav");
    return false;
}

// ---- Thiago::atualizar(dt) ----

bool Ferreira::PassoDosProfessores(const float te) {
    using namespace AulasDaFinal;
    std::vector<ProfessorVivo>& eles = mTruques.professores;
    if (eles.empty()) return false;
    const JogosDigitais::Campo campo = CampoPuro();
    const std::vector<MotorDoJogo::Casa> alunos = CasasDosAlunos();
    for (ProfessorVivo& p : eles) {
        if (te - p.entrou < p.entra) continue;
        const int passo = p.passos++;
        if (passo < 0) continue;
        if (passo == 0) {
            // O que era do motor se desfaz, e dali em diante sao eles que poem os blocos.
            p.comecou = te;
            DissolverOsBlocosDe(kDoMotor);
            mGlitch = JogosDigitais::kGlitch;
            TocarSom("destrancou.wav");
            if (p.anuncia) Anunciar(p.nome + "::atualizar(dt)", 0.95f);
        }
        if (passo % kPassosDoPasseio == kPassosDoPasseio - 1) p.casa = Passear(p.casa, p.rumo, alunos, campo, CasasDosProfessores(&p));
        // Na dupla, a aula e um pouco para cada um; e dois professores nunca comecam pelo mesmo.
        const Casa aluno = alunos[static_cast<size_t>(passo / kMinimoNoLaco + p.vaga) % alunos.size()];
        std::vector<Bloco> novos = NoPasso(p.chefe, passo, p.casa, aluno, p.memoria, mSorteio, campo);
        if (eles.size() > 1 && !novos.empty()) novos = ComSaida(std::move(novos), OsBlocosNaGrade(), alunos, campo);
        PorOsBlocos(novos, p.vaga);
    }
    return true;
}
