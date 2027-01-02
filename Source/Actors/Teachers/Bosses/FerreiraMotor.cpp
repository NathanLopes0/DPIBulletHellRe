//
// A INF 216 na prova final do semestre: a queda do jogo e a Fase Final, o motor do jogo (MotorDoJogo.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawMotorDoJogoComponent.h"
#include "../../../Interface/Devolutiva.h"
#include "../../../Interface/Idioma.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    /// O meio do motor, abaixo do alto do campo, e o raio em que as perguntas o acertam.
    constexpr float kAlturaDoMotor = 158.0f;
    constexpr float kRaioDoMotor = 92.0f;
    constexpr float kForaDaTela = 4.0f;   ///< a altura dele quando a tela esta nas maos dele
    /// De onde saem os tiros: a boca dele.
    const Vector2 kBocaDoMotor(0.0f, 26.0f);
    /// A ponta da seta do mouse, no desenho dele.
    const Vector2 kPontaDoMouse(-16.0f, -16.0f);
    constexpr float kOnde = 226.0f;   ///< onde o mouse e o direcional descansam, de cada lado do motor
    /// O que a devolutiva escreve: "o que mais tirou nota".
    const std::string kDaSelecao = Devolutiva::kZona + "a seleção do mouse";
    const std::string kDoRaio = Devolutiva::kZona + "o raio traçado";

    /// O nome da tecla na folha do direcional.
    const char* CaraDaTecla(const MotorDoJogo::Seta s) {
        switch (s) {
            case MotorDoJogo::Seta::Cima:     return "Cima";
            case MotorDoJogo::Seta::Baixo:    return "Baixo";
            case MotorDoJogo::Seta::Esquerda: return "Esquerda";
            case MotorDoJogo::Seta::Direita:  return "Direita";
        }
        return "Direcional";
    }
}

// ---- Os corpos dele ----

void Ferreira::CriarOMotor() {
    if (mCorpoDoMotor || !mScene) return;
    const auto criar = [this](const char* folha, const int ordem) {
        auto ator = std::make_unique<Actor>(mScene);
        const std::string caminho = std::string("Teachers/") + folha;
        auto* desenho = ator->AddComponent<DrawAnimatedComponent>(Caminhos::Asset(caminho + ".png"),
                                                                  Caminhos::Asset(caminho + ".json"), ordem);
        desenho->SetIsVisible(false);
        Actor* cru = ator.get();
        mScene->AddActor(std::move(ator));
        return cru;
    };
    mCorpoDoMotor = criar("DPIBHFerreiraMotor", kOrdemDoCorpoDoMotor);
    if (auto* d = mCorpoDoMotor->GetComponent<DrawAnimatedComponent>()) {
        d->AddAnimation("Parado", {0, 1, 2, 3, 4, 5});
        d->AddAnimation("Atacando", {6, 7, 8});
        d->AddAnimation("Malha", {9, 10, 11, 12, 13, 14});
        d->AddAnimation("Rachando", {15, 16, 17, 18});
        d->SetAnimFPS(8.0f);
        d->SetAnimation("Malha");
    }
    for (Actor** mao : {&mMouse, &mDirecional}) {
        *mao = criar("DPIBHFerreiraMotorMaos", kOrdemDasMaos);
        if (auto* d = (*mao)->GetComponent<DrawAnimatedComponent>()) {
            const std::vector<std::string> caras = {"Mouse", "MouseAperta", "Direcional", "Cima", "Baixo", "Esquerda", "Direita"};
            for (int k = 0; k < static_cast<int>(caras.size()); ++k) d->AddAnimation(caras[static_cast<size_t>(k)], {k});
            d->SetAnimation(mao == &mMouse ? "Mouse" : "Direcional");
        }
    }
    auto palco = std::make_unique<Actor>(mScene);
    mCenarioDoMotor = palco->AddComponent<DrawMotorDoJogoComponent>(Campo(), kOrdemDoCenario);
    mLinhasDoMotor = palco->AddComponent<DrawLinhasComponent>(kOrdemDoContador + 1);
    CriarOsTruques(*palco);
    mScene->AddActor(std::move(palco));
}

void Ferreira::VestirOMotor(const bool vestir) {
    if (vestir == mVestido) return;
    mVestido = vestir;
    if (auto* d = GetComponent<DrawAnimatedComponent>()) d->SetIsVisible(!vestir);
    if (auto* colisor = GetComponent<CircleColliderComponent>()) {
        if (vestir) mRaioDoProfessor = colisor->GetRadius() / std::max(0.01f, GetScale());
        colisor->DefinirRaio(vestir ? kRaioDoMotor : mRaioDoProfessor);
    }
    for (Actor* a : {mCorpoDoMotor, mMouse, mDirecional}) {
        if (auto* d = a ? a->GetComponent<DrawAnimatedComponent>() : nullptr) d->SetIsVisible(vestir);
    }
}

float Ferreira::FolgaDoRelogio() const {
    // Com o jogo caido, nem o relogio aparece.
    if (mSuprema && mFase == MotorDoJogo::kFaseDaQueda && !mVestido) return 4000.0f;
    return mVestido ? 128.0f : 0.0f;
}

bool Ferreira::Esbarra() const {
    // Com a tela tombada, ou nas maos dele, ele esta fora dela: no campo nao ha em quem esbarrar.
    return !mSuprema || (mFase != MotorDoJogo::kFaseDaQueda && mMotor.racha < 0.0f && mTruques.tombada <= 0.0f && mTruques.pega <= 0.0f);
}

void Ferreira::DesmontarOMotor() {
    // Os blocos do passo saem com o ato; os atores ficam, para o ato seguinte.
    for (BlocoVivo& b : mMotor.blocos) Matar(b.p);
    const Vector2 mouse = mMotor.ondeOMouse, direcional = mMotor.ondeODirecional;
    mMotor = EstadoDoMotor{};
    mMotor.ondeOMouse = mouse;
    mMotor.ondeODirecional = direcional;
    Esconder(mTerminal);
    Esconder(mTitulo);
    if (mLinhasDoMotor) mLinhasDoMotor->Limpar();
    DesmontarOsTruques();
    MostrarOCodigo(false);
    mTituloAte = -1.0f;
}

void Ferreira::LimparOCampo() {
    Battle* b = Batalha();
    ProjectileManager* tiros = b ? b->GerenteDeProjeteis() : nullptr;
    if (!tiros) return;
    int k = 0;
    for (const auto& p : tiros->GetBossProjectiles()) {
        if (!p || p->GetState() != ActorState::Active) continue;
        if (++k % 3 == 0) b->Faiscar(p->GetPosition(), Hud::Faisca::Dissolvido);
        p->Kill();
    }
    Sanear();
}

void Ferreira::AoSerPerguntado() {
    if (mSuprema && mMotor.racha < 0.0f && MotorDoJogo::AtoDa(mFase) != MotorDoJogo::Ato::Nenhum) mMotor.levados += 1.0f;
}

void Ferreira::PosarOMotor(const float te, const float deltaTime) {
    if (!mCorpoDoMotor) return;
    EstadoDoMotor& m = mMotor;
    mCorpoDoMotor->SetPosition(GetPosition());
    m.atacou = std::max(0.0f, m.atacou - deltaTime);
    if (auto* d = mCorpoDoMotor->GetComponent<DrawAnimatedComponent>()) {
        const char* cara = m.racha >= 0.0f ? "Rachando" : (mMontadoAgora < 1.0f || m.travado) ? "Malha" : m.atacou > 0.0f ? "Atacando" : "Parado";
        if (d->GetAnimation() != cara) d->SetAnimation(cara);
    }
    // As maos: descansam de cada lado dele, e vao aonde o ato as chama.
    const Vector2 boia(0.0f, 7.0f * Math::Sin(mRelogio * 2.2f));
    Vector2 mouse = GetPosition() + Vector2(kOnde, 24.0f) + boia;
    const Vector2 direcional = GetPosition() + Vector2(-kOnde, 24.0f) - boia;
    bool aperta = false;
    for (const SelecaoViva& s : m.selecoes) {
        const float ha = te - s.aperta;
        if (ha > MotorDoJogo::kArrasta + MotorDoJogo::kSolta) continue;
        mouse = MotorDoJogo::Arrastada(s.caixa, ha).ate - kPontaDoMouse;
        aperta = true;
    }
    if (mTruques.mouse) {
        mouse = *mTruques.mouse - kPontaDoMouse;
        aperta = true;
    }
    if (m.ondeOMouse.Length() < 1.0f) m.ondeOMouse = GetPosition();
    if (m.ondeODirecional.Length() < 1.0f) m.ondeODirecional = GetPosition();
    const float rapido = std::clamp(deltaTime * (aperta ? 26.0f : 9.0f), 0.0f, 1.0f);
    m.ondeOMouse += (mouse - m.ondeOMouse) * rapido;
    m.ondeODirecional += (direcional - m.ondeODirecional) * std::clamp(deltaTime * 9.0f, 0.0f, 1.0f);
    if (mMouse) {
        mMouse->SetPosition(m.ondeOMouse);
        if (auto* d = mMouse->GetComponent<DrawAnimatedComponent>()) {
            const char* cara = aperta ? "MouseAperta" : "Mouse";
            if (d->GetAnimation() != cara) d->SetAnimation(cara);
        }
    }
    if (mDirecional) {
        mDirecional->SetPosition(m.ondeODirecional);
        if (auto* d = mDirecional->GetComponent<DrawAnimatedComponent>()) {
            const std::string cara = m.teclaDoDirecional.empty() ? "Direcional" : m.teclaDoDirecional;
            if (d->GetAnimation() != cara) d->SetAnimation(cara);
        }
    }
}

// ---- O que se escreve no campo ----

void Ferreira::Anunciar(const std::string& texto, const float segundos) {
    EtiquetaDeCodigo* e = Etiqueta(mTitulo, 0, 760, 76, kOrdemDoContador + 2, 46);
    if (!e) return;
    const SDL_FRect c = Campo();
    e->Pintar(kMagenta, SDL_Color{10, 6, 24, 215}, SDL_Color{255, 240, 255, 255});
    Escrever(e, texto, Vector2(c.x + c.w / 2.0f, c.y + c.h * 0.50f));
    mTituloAte = mRelogio + segundos;
}

void Ferreira::MostrarOCodigo(const bool mostrar) {
    using namespace MotorDoJogo;
    if (!mostrar) {
        Esconder(mCodigo);
        return;
    }
    const SDL_FRect c = Campo();
    const bool quebrou = mMotor.racha >= 0.0f;
    const int agora = quebrou ? kLinhaDoBreak : LinhaDo(AtoDa(mFase) == Ato::Laco && mMotor.trecho >= 0
                                                            ? static_cast<Ato>(1 + mMotor.trecho % 3) : AtoDa(mFase));
    // O laco inteiro, atras de tudo, e a linha que ele executa agora acesa; o break entra no lugar dele.
    int linha = 0;
    const auto escrever = [&](const std::string& texto, const bool acesa) {
        EtiquetaDeCodigo* e = Etiqueta(mCodigo, static_cast<size_t>(linha), 420, 34, kOrdemDoCodigo, 25);
        if (!e) return;
        e->AEsquerda(true);
        e->Pintar(acesa ? SDL_Color{120, 240, 255, 120} : SDL_Color{0, 0, 0, 0}, acesa ? SDL_Color{40, 90, 130, 90} : SDL_Color{0, 0, 0, 0},
                  acesa ? SDL_Color{210, 250, 255, 255} : SDL_Color{92, 96, 140, 255});
        Escrever(e, texto, Vector2(c.x + 40.0f + 210.0f, c.y + c.h - 270.0f + 36.0f * static_cast<float>(linha)));
        ++linha;
    };
    for (size_t k = 0; k < kCodigo.size(); ++k) {
        if (quebrou && static_cast<int>(k) == kLinhaDoBreak) escrever(kBreak, true);
        const bool acesa = !quebrou && static_cast<int>(k) == agora;
        // Com professores em aula, o atualizar(dt) e o deles: uma linha para cada um.
        bool deles = false;
        for (const ProfessorVivo& p : mTruques.professores) {
            if (p.comecou < 0.0f || static_cast<int>(k) != LinhaDo(Ato::Atualizacao)) continue;
            escrever("    " + p.nome + ".atualizar(dt);", acesa);
            deles = true;
        }
        if (!deles) escrever(kCodigo[k], acesa);
    }
    for (size_t k = static_cast<size_t>(linha); k < mCodigo.size(); ++k) mCodigo[k]->Mostrar(false);
}

void Ferreira::DesenharAIntegridade() {
    using namespace MotorDoJogo;
    if (!mLinhasDoMotor) return;
    const Ato ato = AtoDa(mFase);
    const float total = IntegridadeDo(ato, Jogadores().size());
    const float cheia = total > 0.0f ? std::clamp(1.0f - mMotor.levados / total, 0.0f, 1.0f) : 0.0f;
    const auto* fsm = GetComponent<FSMComponent>();
    const float te = fsm ? fsm->GetStateTime() : 0.0f;
    const float piso = ato == Ato::Laco ? PisoEm(te, kFimDoLaco / kMinimoDoAto) : PisoEm(te, DuracaoDa(mFase));
    const float mostra = mMotor.racha >= 0.0f ? 0.0f : std::max(cheia, piso);
    const SDL_FRect c = Campo();
    const float x0 = c.x + c.w / 2.0f - 210.0f, x1 = x0 + 420.0f, y0 = c.y + 12.0f, y1 = y0 + 14.0f;
    DrawLinhasComponent& l = *mLinhasDoMotor;
    l.Preencher(Vector2(x0 - 4.0f, y0 - 4.0f), Vector2(x1 + 4.0f, y1 + 4.0f), SDL_Color{8, 6, 20, 235});
    l.Preencher(Vector2(x0, y0), Vector2(x1, y1), SDL_Color{44, 38, 78, 255});
    const SDL_Color cor = mostra < 0.25f ? SDL_Color{255, 80, 100, 255} : kMagenta;
    l.Preencher(Vector2(x0, y0), Vector2(x0 + (x1 - x0) * mostra, y1), SDL_Color{cor.r, cor.g, cor.b, 255});
    l.Preencher(Vector2(x0, y0), Vector2(x0 + (x1 - x0) * mostra, y0 + 4.0f), SDL_Color{255, 255, 255, 90});
    // Um traco a cada quarto, como as barras de vida.
    for (int k = 1; k < 4; ++k) {
        const float x = x0 + (x1 - x0) * static_cast<float>(k) / 4.0f;
        l.Preencher(Vector2(x - 1.0f, y0), Vector2(x + 1.0f, y1), SDL_Color{8, 6, 20, 200});
    }
}

// ---- A queda do jogo ----

void Ferreira::AtualizarAQueda(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    CriarOMotor();
    const SDL_FRect c = Campo();
    if (mMotor.trecho < 0) {
        mMotor.trecho = 0;
        LimparOCampo();
        TocarSom("branco.wav");
        mMontadoAgora = 0.0f;
        mMotor.ondeOMouse = mMotor.ondeODirecional = Vector2(c.x + c.w / 2.0f, c.y + kAlturaDoMotor);
    }
    mSemLevarTiro = true;
    const bool acendeu = te >= kAcende;
    if (!acendeu) {
        if (auto* d = GetComponent<DrawAnimatedComponent>()) d->SetIsVisible(te < kApaga);
    }
    // O professor ja espera no lugar do motor, embaixo do escuro.
    mAlvo = Vector2(c.x + c.w / 2.0f, c.y + kAlturaDoMotor);
    mMontadoAgora = Montado(te);

    // O escuro: a janela morta, que o cenario empurra para cima quando se monta.
    const float preto = std::clamp(te / kApaga, 0.0f, 1.0f);
    if (mLinhasDoChao) {
        mLinhasDoChao->Preencher(Vector2(c.x, c.y), Vector2(c.x + c.w, c.y + c.h * (1.0f - mMontadoAgora)),
                                 SDL_Color{5, 5, 9, static_cast<Uint8>(255.0f * preto)});
    }
    const float some = kAcende + 0.35f;
    for (size_t k = 0; k < kTerminal.size(); ++k) {
        EtiquetaDeCodigo* e = Etiqueta(mTerminal, k, 900, 32, kOrdemDasEtiquetas, 24);
        if (!e) continue;
        const std::string linha = Idioma::NaTela(kTerminal[k]);   // inteira: o que se digita e um pedaco dela
        const int letras = LetrasNoTerminal(static_cast<int>(k), static_cast<int>(linha.size()), te);
        if (letras <= 0 || te >= some) {
            e->Mostrar(false);
            continue;
        }
        const bool erro = k == 1, ultima = k + 1 == kTerminal.size();
        e->AEsquerda(true);
        e->Pintar(SDL_Color{0, 0, 0, 0}, SDL_Color{0, 0, 0, 0},
                  erro ? SDL_Color{255, 110, 110, 255} : ultima ? SDL_Color{255, 224, 120, 255} : SDL_Color{190, 235, 190, 255});
        std::string texto = linha.substr(0, static_cast<size_t>(letras));
        if (letras < static_cast<int>(linha.size()) || (ultima && Aceso(te, 0.25f))) texto += "_";
        Escrever(e, texto, Vector2(c.x + 90.0f + 450.0f, c.y + 150.0f + 38.0f * static_cast<float>(k)));
    }

    if (acendeu) {
        SetPosition(*mAlvo);
        if (!mVestido) {
            VestirOMotor(true);
            mGlitch = JogosDigitais::kGlitch;
            mClarao = 0.25f;
            mCorDoClarao = kCiano;
            TocarSom("destrancou.wav");
        }
        if (te >= kAcende + kMontagem && mTituloAte < 0.0f) {
            Anunciar("FASE FINAL", kDuracaoDaQueda - kAcende - kMontagem);
            TocarSom("gamer_start.wav");
            mClarao = 0.2f;
            mCorDoClarao = kMagenta;
        }
        PosarOMotor(te, deltaTime);
    }
    if (mCenarioDoMotor) mCenarioDoMotor->Mostrar(mMontadoAgora, Ato::Nenhum, mRelogio, 0.0f, 1.0f, deltaTime);
}

// ---- Os atos ----

void Ferreira::AtualizarOMotor(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    const Ato ato = AtoDa(mFase);
    EstadoDoMotor& m = mMotor;
    const SDL_FRect c = Campo();
    if (m.trecho < 0) {
        // O ato abre com o campo limpo, e o nome da funcao no meio dele.
        m.trecho = 0;
        CriarOMotor();
        LimparOCampo();
        VestirOMotor(true);
        mMontadoAgora = 1.0f;
        Anunciar(std::string(NomeDo(ato)), 1.3f);
        mProximoLeque = 1.4f;
        mProximoAnel = 1.0f;
        m.proximoRaio = kPrimeiroRaio;
        TocarSom("sinal.wav");
        if (ato == Ato::Laco) m.trecho = -2;
    }
    m.batida = std::max(0.0f, m.batida - deltaTime * 4.0f);
    if (mTituloAte >= 0.0f && mRelogio >= mTituloAte) {
        Esconder(mTitulo);
        mTituloAte = -1.0f;
    }

    if (m.racha < 0.0f) {
        // Ele balanca devagar, no alto; no passo, so anda quando o passo anda. Segurando a tela, ele esta fora dela, e o
        // que as perguntas acertam e a beirada do alto.
        const float largo = ato == Ato::Atualizacao ? 0.0f : 150.0f * (1.0f - mTruques.pega);
        mAlvo = Vector2(c.x + c.w / 2.0f + largo * Math::Sin(te * 0.55f), c.y + kAlturaDoMotor + (kForaDaTela - kAlturaDoMotor) * mTruques.pega);
        AtualizarOsTruques(te, deltaTime);
        switch (ato) {
            case Ato::Entrada:     AtualizarAEntrada(te, deltaTime); break;
            case Ato::Atualizacao: AtualizarOPasso(te, EntrePassos(te, DuracaoDa(mFase)), PicosAte(te), kTravado, true); break;
            case Ato::Desenho:     AtualizarODesenho(te, deltaTime); break;
            case Ato::Laco:        AtualizarOLaco(te, deltaTime); break;
            case Ato::Nenhum:      break;
        }
    } else {
        AtualizarOBreak(te, deltaTime);
    }
    const float corre = m.travado ? 0.0f : ato == Ato::Atualizacao ? 0.2f + 3.0f * m.batida : ato == Ato::Laco ? 2.2f : 1.0f;
    if (mCenarioDoMotor) mCenarioDoMotor->Mostrar(mMontadoAgora, ato, mRelogio, m.batida, corre, deltaTime);
    PosarOMotor(te, deltaTime);
    AtualizarATela(deltaTime);
    MostrarOCodigo(mMontadoAgora >= 1.0f);
    if (mVestido) DesenharAIntegridade();

    // Quem zera a integridade passa para a funcao seguinte antes do tempo. No laco ela so conta quanto falta para o break.
    if (ato == Ato::Laco || m.pisouNoFim) return;
    const float cheia = 1.0f - m.levados / std::max(1.0f, IntegridadeDo(ato, Jogadores().size()));
    if (std::max(cheia, PisoEm(te, DuracaoDa(mFase))) > 0.0f) return;
    // Com a tela nas maos dele, ou tombada, o ato espera ela voltar para o lugar.
    if (mTruques.pega > 0.0f || mTruques.tombada > 0.0f) return;
    m.pisouNoFim = true;
    if (Battle* b = Batalha()) {
        b->Conquistar(kPremioDoAto);
        for (int k = 0; k < 6; ++k) {
            b->Faiscar(GetPosition() + Vector2(180.0f * (Sorte(k * 3) - 0.5f), 150.0f * (Sorte(k * 3 + 1) - 0.5f)), Hud::Faisca::Coleta);
        }
    }
    mClarao = 0.25f;
    mCorDoClarao = kOuro;
    TocarSom("explicou.wav");
    const char* proximo = ato == Ato::Entrada ? kFaseDaAtualizacao : ato == Ato::Atualizacao ? kFaseDoDesenho : kFaseDoLaco;
    if (auto* fsm = GetComponent<FSMComponent>()) fsm->SetState(proximo);
}

// ---- Ato 1: processarEntrada() ----

void Ferreira::AbrirSelecao(const float te) {
    using namespace MotorDoJogo;
    // Na dupla, uma para cada um.
    const std::vector<Player*> alunos = Jogadores();
    const Vector2 alvo = alunos.empty() ? PosicaoDoAluno() : alunos[mMotor.selecoesFeitas % alunos.size()]->GetPosition();
    ++mMotor.selecoesFeitas;
    mMotor.selecoes.push_back(SelecaoViva{SelecaoEm(mSorteio, alvo, CampoPuro()), te, false});
    TocarSom("toque.wav");
}

void Ferreira::PassarAsSelecoes(const float te) {
    using namespace MotorDoJogo;
    EstadoDoMotor& m = mMotor;
    while (!m.selecoesPorVir.empty() && te >= m.selecoesPorVir.front()) {
        m.selecoesPorVir.erase(m.selecoesPorVir.begin());
        AbrirSelecao(te);
    }
    Battle* b = Batalha();
    for (SelecaoViva& s : m.selecoes) {
        const float ha = te - s.aperta;
        const Caixa agora = Arrastada(s.caixa, ha);
        if (ha < kArrasta) {
            // O tamanho que ela vai ter, de leve, e o que o mouse ja cobriu.
            const float u = std::clamp(ha / kArrasta, 0.0f, 1.0f);
            Retangulo(s.caixa.de, s.caixa.ate, ComAlfa(kCiano, 0.35f + 0.3f * u));
            Preencher(s.caixa.de, s.caixa.ate, SDL_Color{60, 150, 255, static_cast<Uint8>(14.0f + 26.0f * u)});
            Preencher(agora.de, agora.ate, SDL_Color{80, 190, 255, 46});
            const float formiga = Aceso(mRelogio, 0.12f) ? 0.0f : 6.0f;
            Tracejada(agora.de + Vector2(formiga, 0.0f), Vector2(agora.ate.x, agora.de.y), kCiano, 7.0f);
            Tracejada(Vector2(agora.ate.x, agora.de.y + formiga), agora.ate, kCiano, 7.0f);
            Tracejada(agora.ate - Vector2(formiga, 0.0f), Vector2(agora.de.x, agora.ate.y), kCiano, 7.0f);
            Tracejada(Vector2(agora.de.x, agora.ate.y - formiga), agora.de, kCiano, 7.0f);
            continue;
        }
        if (!s.soltou) {
            s.soltou = true;
            mMotor.atacou = 0.3f;
            SomDoDisparo();
            const Vector2 meio = s.caixa.Centro();
            for (const Vector2& alca : Alcas(s.caixa)) {
                const Vector2 d = alca - meio;
                Um(kGatilhoDaAlca, alca, "Alca", d * (kAlcasAndam / std::max(1.0f, d.Length())));
            }
        }
        // Solto: tudo o que esta dentro foi selecionado.
        const float some = 1.0f - std::clamp((ha - kArrasta) / (kSolta * 2.0f), 0.0f, 1.0f);
        Preencher(s.caixa.de, s.caixa.ate, SDL_Color{120, 230, 255, static_cast<Uint8>(150.0f * some)});
        Retangulo(s.caixa.de, s.caixa.ate, ComAlfa(SDL_Color{255, 255, 255, 255}, some));
        if (b && ha < kArrasta + kSolta) {
            for (Player* a : Jogadores()) {
                if (Dentro(s.caixa, a->GetPosition())) b->AcertarOAluno(*a, kDaSelecao);
            }
        }
    }
    m.selecoes.erase(std::remove_if(m.selecoes.begin(), m.selecoes.end(),
                                    [te](const SelecaoViva& s) { return te - s.aperta > kArrasta + kSolta * 2.0f; }), m.selecoes.end());
}

void Ferreira::PassarASequencia(const float te) {
    using namespace MotorDoJogo;
    EstadoDoMotor& m = mMotor;
    m.teclaDoDirecional.clear();
    if (!m.sequencia) return;
    SequenciaViva& s = *m.sequencia;
    const int quantas = static_cast<int>(s.s.teclas.size());
    const float ha = te - s.comeco;
    const SDL_FRect c = Campo();
    // A lista das setas, embaixo do direcional: as que ele ja mostrou, e a que ele aperta agora.
    const Vector2 lista = m.ondeODirecional + Vector2(-26.0f * static_cast<float>(quantas - 1), 84.0f);
    for (int k = 0; k < quantas; ++k) {
        if (ha < kMostraCadaSeta * static_cast<float>(k)) break;
        const Tecla& t = s.s.teclas[static_cast<size_t>(k)];
        const float aperta = QuandoAperta(k, quantas);
        const bool nova = ha < kMostraCadaSeta * static_cast<float>(k + 1);
        const bool vez = ha >= aperta - kAvisoDaTecla && ha < aperta + 0.3f;
        if (nova || vez) m.teclaDoDirecional = CaraDaTecla(t.seta);
        const Vector2 onde = lista + Vector2(52.0f * static_cast<float>(k), 0.0f), rumo = RumoDa(t.seta);
        const SDL_Color cor = vez ? kOuro : ha > aperta ? ComAlfa(kGuia, 0.5f) : SDL_Color{235, 240, 255, 230};
        Preencher(onde - Vector2(20.0f, 20.0f), onde + Vector2(20.0f, 20.0f), SDL_Color{10, 8, 28, 190});
        Retangulo(onde - Vector2(20.0f, 20.0f), onde + Vector2(20.0f, 20.0f), cor);
        for (float o = -1.0f; o <= 1.0f; o += 1.0f) {
            const Vector2 lado(-rumo.y * o, rumo.x * o);
            Seta(onde - rumo * 12.0f + lado, onde + rumo * 13.0f + lado, cor);
        }
        // O corredor de cada tecla, ate a parede dela passar por quem joga.
        if (ha < aperta - kAvisoDaTecla || ha > aperta + 1.7f) continue;
        const bool pisca = ha < aperta && Aceso(te, 0.1f);
        const SDL_Color fio = pisca ? kOuro : kGuia;
        const float meio = kVaoDaTecla / 2.0f;
        if (NaVertical(t.seta)) {
            Preencher(Vector2(t.vao - meio, c.y), Vector2(t.vao + meio, c.y + c.h), kSeguro);
            Tracejada(Vector2(t.vao - meio, c.y), Vector2(t.vao - meio, c.y + c.h), fio, 12.0f);
            Tracejada(Vector2(t.vao + meio, c.y), Vector2(t.vao + meio, c.y + c.h), fio, 12.0f);
        } else {
            Preencher(Vector2(c.x, t.vao - meio), Vector2(c.x + c.w, t.vao + meio), kSeguro);
            Tracejada(Vector2(c.x, t.vao - meio), Vector2(c.x + c.w, t.vao - meio), fio, 12.0f);
            Tracejada(Vector2(c.x, t.vao + meio), Vector2(c.x + c.w, t.vao + meio), fio, 12.0f);
        }
    }
    // A tecla da vez: a parede entra inteira.
    if (s.apertadas < s.s.teclas.size() && ha >= QuandoAperta(static_cast<int>(s.apertadas), quantas)) {
        const Tecla& t = s.s.teclas[s.apertadas++];
        const Vector2 v = RumoDa(t.seta) * (NaVertical(t.seta) ? kPixelNaVertical : kPixelNaHorizontal);
        for (const Vector2& onde : ParedeDa(t, CampoPuro())) Um(kGatilhoDoPixel, onde, "Pixel", v);
        m.atacou = 0.3f;
        TocarSom("peca.wav");
    }
    if (ha > QuandoAperta(quantas - 1, quantas) + 1.9f) m.sequencia.reset();
}

void Ferreira::AtualizarAEntrada(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    EstadoDoMotor& m = mMotor;
    while (m.evento < kEventos.size() && te >= kEventos[m.evento].quando) {
        const Evento& e = kEventos[m.evento++];
        if (e.comando == Comando::Sequencia) {
            m.sequencia = SequenciaViva{Digitar(mSorteio, e.quantas, PosicaoDoAluno(), CampoPuro()), te, 0};
            continue;
        }
        for (int k = 0; k < e.quantas; ++k) m.selecoesPorVir.push_back(e.quando + kEntreSelecoes * static_cast<float>(k));
    }
    PassarAsSelecoes(te);
    PassarASequencia(te);
    // Ctrl+C em quem joga, Ctrl+V tres vezes, e mais duas depois; no fim, sem parar (TruquesDoMotor.h).
    MarcarACopia(te);
    while (mTruques.coladas < TruquesDoMotor::kColadas.size() && te >= TruquesDoMotor::kColadas[mTruques.coladas].quando) {
        const TruquesDoMotor::Colada& k = TruquesDoMotor::kColadas[mTruques.coladas++];
        ColarUmaCopia(te, k.atraso, TruquesDoMotor::kApagaAsCopias);
    }
    if (te >= TruquesDoMotor::kMontaAFila) {
        AtualizarAFila(te, deltaTime, kDuracaoDoAto);
        return;
    }
    // Fora da sequencia, em que se le o direcional, ele cospe o lixo da memoria em quem joga.
    if (!m.sequencia && mTruques.copias.empty() && te >= mProximoLeque) {
        mProximoLeque = te + kEntreLeques;
        Leque(kGatilhoDoLixo, kTirosDoLeque, kAberturaDoLeque, kVelocidadeDoLeque, "Lixo");
        m.atacou = 0.35f;
    }
}

// ---- Ato 2: atualizar() ----

void Ferreira::DissolverOsBlocos() {
    Battle* b = Batalha();
    int k = 0;
    for (BlocoVivo& v : mMotor.blocos) {
        if (Vivo(v.p) && ++k % 3 == 0 && b) b->Faiscar(v.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(v.p);
    }
    mMotor.blocos.clear();
}

void Ferreira::DissolverOsBlocosDe(const int vaga) {
    Battle* b = Batalha();
    int k = 0;
    for (BlocoVivo& v : mMotor.blocos) {
        if (v.vaga != vaga) continue;
        if (Vivo(v.p) && ++k % 3 == 0 && b) b->Faiscar(v.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(v.p);
    }
    mMotor.blocos.erase(std::remove_if(mMotor.blocos.begin(), mMotor.blocos.end(), [vaga](const BlocoVivo& v) { return v.vaga == vaga; }), mMotor.blocos.end());
}

void Ferreira::PorOsBlocos(const std::vector<AulasDaFinal::Bloco>& novos, const int vaga) {
    using namespace MotorDoJogo;
    if (novos.empty()) return;
    for (const AulasDaFinal::Bloco& b : novos) mMotor.blocos.push_back(BlocoVivo{b, 0, nullptr, false, vaga});
    mMotor.atacou = 0.25f;
    SomDoDisparo();
}

std::vector<AulasDaFinal::NaGrade> Ferreira::OsBlocosNaGrade() const {
    std::vector<AulasDaFinal::NaGrade> naGrade;
    for (const BlocoVivo& v : mMotor.blocos) naGrade.push_back(AulasDaFinal::NaGrade{&v.b, v.idade});
    return naGrade;
}

void Ferreira::AbrirASaida(const AulasDaFinal::Pulo& pulo) {
    const std::vector<size_t> fecham = AulasDaFinal::QuemFecha(OsBlocosNaGrade(), CasasDosAlunos(), CampoPuro(), pulo);
    // Do fim para o comeco: a posicao dos outros nao muda.
    for (auto k = fecham.rbegin(); k != fecham.rend(); ++k) {
        BlocoVivo& v = mMotor.blocos[*k];
        if (Battle* b = Vivo(v.p) ? Batalha() : nullptr) b->Faiscar(v.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(v.p);
        mMotor.blocos.erase(mMotor.blocos.begin() + static_cast<std::ptrdiff_t>(*k));
    }
}

void Ferreira::DesenharOsBlocos(const float te, const float falta, const int casas) {
    using namespace MotorDoJogo;
    const JogosDigitais::Campo campo = CampoPuro();
    const float meio = kCasa / 2.0f - 3.0f;
    const auto quadrado = [&](const Casa k, const float lado, const SDL_Color cor) {
        if (!NoCampo(k, campo, 0)) return;
        const Vector2 centro = CentroDa(k, campo);
        Retangulo(centro - Vector2(lado, lado), centro + Vector2(lado, lado), cor);
    };
    for (const BlocoVivo& v : mMotor.blocos) {
        const Casa agora = AulasDaFinal::Onde(v.b, v.idade);
        const bool vale = AulasDaFinal::Valendo(v.b, v.idade), vai = AulasDaFinal::Valendo(v.b, v.idade + casas);
        // Cada professor tem a cor dele; no pico, tudo pisca.
        const SDL_Color cor = CorDaVaga(v.vaga);
        // A aresta ate o bloco de cima, que nao machuca.
        if ((v.b.liga.coluna != 0 || v.b.liga.linha != 0) && (vale || vai)) {
            Linha(CentroDa(agora, campo), CentroDa(Casa{agora.coluna + v.b.liga.coluna, agora.linha + v.b.liga.linha}, campo), ComAlfa(cor, vale ? 0.5f : 0.25f));
        }
        if (vai && (vale || mMotor.travado)) {
            const Casa para = AulasDaFinal::Onde(v.b, v.idade + casas);
            quadrado(para, meio, !mMotor.travado ? ComAlfa(cor, 0.35f + 0.6f * (1.0f - falta)) : !Aceso(te, 0.08f) ? cor : casas < 0 ? kCiano : kPerigo);
            if (mMotor.travado && NoCampo(para, campo, 0) && v.p) Tracejada(v.p->GetPosition(), CentroDa(para, campo), ComAlfa(kPerigo, 0.45f), 6.0f);
        } else if (!vale && v.idade < v.b.rascunho) {
            // O contorno do que ainda vai nascer enche a casa ate o passo em que ele vale.
            const float u = (static_cast<float>(v.idade) + 1.0f - falta) / static_cast<float>(v.b.rascunho);
            quadrado(agora, meio * (0.45f + 0.55f * u), ComAlfa(kPerigo, 0.45f + 0.55f * u));
        }
    }
}

void Ferreira::AtualizarOPasso(const float te, const float entre, const int picos, const float trava, const bool trazProfessor) {
    using namespace MotorDoJogo;
    EstadoDoMotor& m = mMotor;
    const JogosDigitais::Campo campo = CampoPuro();
    const SDL_FRect c = Campo();
    if (m.proximoPasso < 0.0f) {
        m.proximoPasso = te + m.primeiroPasso;
        m.comeco = mSorteio.Inteiro(0, kCheias + kVazias - 1);
        m.passos = 0;
    }
    // A grade, que agora manda: acende a cada passo.
    if (mLinhasDoChao) {
        const SDL_Color fio{255, 170, 90, static_cast<Uint8>(20.0f + 46.0f * m.batida)};
        for (int k = 1; k < Colunas(campo); ++k) {
            const float x = c.x + kCasa * static_cast<float>(k);
            mLinhasDoChao->Preencher(Vector2(x, c.y), Vector2(x + 1.0f, c.y + c.h), fio);
        }
        for (int k = 1; k <= Linhas(campo); ++k) {
            const float y = c.y + kCasa * static_cast<float>(k);
            mLinhasDoChao->Preencher(Vector2(c.x, y), Vector2(c.x + c.w, y + 1.0f), fio);
        }
    }
    // O pico de dt: o laco trava, e o contorno ja mostra para onde tudo vai pular.
    if (!m.travado && picos > m.picos) {
        // Enquanto tudo esta parado, o mouse traz um professor.
        if (trazProfessor) ChamarOProfessor(te, TruquesDoMotor::kEntraOProfessor, AulasDaFinal::kMinimoDaAula, true);
        ++m.picos;
        m.travado = true;
        m.trava = trava;
        m.casasDoPico = TruquesDoMotor::CasasNoPico(m.picos - 1);
        AbrirASaida(AulasDaFinal::Pulo{AulasDaFinal::kParadoNoPico, m.casasDoPico});
        m.proximoPasso = te + trava;
        TocarSom("cadeado.wav");
    }
    const int casas = m.travado ? m.casasDoPico : 1;
    if (m.travado) {
        // Logo abaixo do motor, sem esconder nenhum contorno de quem joga.
        EscreverOTruque(casas < 0 ? "dt = -dt;" : "dt = " + std::to_string(casas) + " * dt;", Vector2(c.x + c.w / 2.0f, c.y + 290.0f),
                        casas < 0 ? kCiano : kPerigo);
    } else {
        Esconder(mEtiquetasDosTruques);
    }
    const float falta = std::clamp((m.proximoPasso - te) / std::max(0.05f, m.travado ? m.trava : entre), 0.0f, 1.0f);
    DesenharOsBlocos(te, falta, casas);
    if (te < m.proximoPasso) return;

    // O passo: tudo pula de uma vez. O contador do motor anda com o dt, para a frente ou para tras.
    m.passos += casas;
    for (BlocoVivo& v : m.blocos) v.idade += casas;
    if (m.travado) {
        m.travado = false;
        mClarao = 0.08f;
        mCorDoClarao = kLaranja;
    }
    m.batida = 1.0f;
    m.proximoPasso = std::max(m.proximoPasso + entre, te);

    // E, sem esperar o de antes cair, o mouse traz outro.
    ++mTruques.passosDesdeOProfessor;
    if (trazProfessor && m.picos > 0 && AulasDaFinal::VemOutro(mTruques.passosDesdeOProfessor, mTruques.professores.size(), te)) {
        ChamarOProfessor(te, TruquesDoMotor::kEntraOProfessor, AulasDaFinal::kMinimoDaAula, false);
    }

    // Com professores no campo, o atualizar(dt) e o deles; sem ninguem, o do motor: as fileiras, os trens e o anel.
    if (!PassoDosProfessores(te)) {
        const auto por = [&](const std::vector<Andante>& novos) {
            std::vector<AulasDaFinal::Bloco> blocos;
            for (const Andante& a : novos) blocos.push_back(AulasDaFinal::DoMotor(a));
            PorOsBlocos(blocos);
        };
        const int passo = m.passos - 1;
        if (passo % kPassosEntreFileiras == 0) {
            if (passo > 0) m.comeco = ProximoComeco(mSorteio, m.comeco);
            por(Fileira(m.comeco, campo));
        }
        if (passo % kPassosEntreTrens == kPassosEntreTrens - 1) {
            const int linha = std::clamp(CasaDe(PosicaoDoAluno(), campo).linha + mSorteio.Inteiro(-1, 1), 7, Linhas(campo) - 1);
            por(Trem(linha, mSorteio.Chance(0.5f), campo));
        }
        if (passo % kPassosEntreAneis == kPassosEntreAneis - 2) por(AnelNaGrade(CasaDe(GetPosition() + Vector2(0.0f, 90.0f), campo)));
    }

    // E cada bloco vai para onde a idade dele diz: o contorno ganha corpo, e o que acabou some.
    for (BlocoVivo& v : m.blocos) {
        const Casa k = AulasDaFinal::Onde(v.b, v.idade);
        if (!AulasDaFinal::Valendo(v.b, v.idade) || !NoCampo(k, campo, 0)) {
            Matar(v.p);
            v.nasceu = false;
            continue;
        }
        if (!v.p) {
            v.p = Peca(kGatilhoDoQuadro, CentroDa(k, campo), AulasDaFinal::CaraDaVaga(v.vaga));
            if (!v.p) continue;
            v.p->SetScale(v.p->GetScale() * kTamanhoDoQuadro);
            v.nasceu = true;
        }
        Mover(v.p, CentroDa(k, campo), Vector2::Zero);
        v.p->RenovarTempoDeVida();
    }
    m.blocos.erase(std::remove_if(m.blocos.begin(), m.blocos.end(),
                                  [&](const BlocoVivo& v) { return AulasDaFinal::Acabou(v.b, v.idade, campo); }), m.blocos.end());
}

// ---- Ato 3: desenhar() ----

void Ferreira::AnelDeFotons(const int quantos) {
    using namespace MotorDoJogo;
    Anel(kGatilhoDoFoton, quantos, kVelocidadeDoAnel, "Foton");
    mMotor.atacou = 0.25f;
}

void Ferreira::TracarRaios(const float te, const int quantos) {
    using namespace MotorDoJogo;
    const Vector2 de = GetPosition() + kBocaDoMotor;
    mMotor.raios.push_back(RaiosVivos{de, Raios(AnguloAteOAluno(de), quantos), te, false});
    TocarSom("sinal.wav");
}

void Ferreira::PassarOsRaios(const float te) {
    using namespace MotorDoJogo;
    if (!mLinhasDoMotor) return;
    Battle* b = Batalha();
    const JogosDigitais::Campo campo = CampoPuro();
    for (RaiosVivos& r : mMotor.raios) {
        const float ha = te - r.nasceu;
        const bool acesos = ha >= kTraca && ha < kTraca + kAcesos;
        if (acesos && !r.acenderam) {
            r.acenderam = true;
            mMotor.atacou = kAcesos;
            TocarSom("prova8.wav");
        }
        for (const float graus : r.graus) {
            const Vector2 rumo = RumoDe(graus), lado(-rumo.y, rumo.x);
            const Vector2 ate = AteABorda(r.de, rumo, campo);
            if (!acesos) {
                // So o traco, que se fecha ate o raio.
                const float u = std::clamp(ha / kTraca, 0.0f, 1.0f);
                const float abre = kMeioRaio + 16.0f * (1.0f - u);
                const SDL_Color cor = ComAlfa(kRaio, 0.20f + 0.45f * u);
                mLinhasDoMotor->Acrescentar(r.de, ate, cor);
                mLinhasDoMotor->Acrescentar(r.de + lado * abre, ate + lado * abre, ComAlfa(kPerigo, 0.25f + 0.55f * u));
                mLinhasDoMotor->Acrescentar(r.de - lado * abre, ate - lado * abre, ComAlfa(kPerigo, 0.25f + 0.55f * u));
                continue;
            }
            const float v = (ha - kTraca) / kAcesos;
            const float meio = kMeioRaio * (v < 0.75f ? 1.0f : (1.0f - v) * 4.0f);
            const auto faixa = [&](const float m, const SDL_Color cor) {
                mLinhasDoMotor->Triangulo(r.de + lado * m, r.de - lado * m, ate + lado * m, cor);
                mLinhasDoMotor->Triangulo(ate + lado * m, r.de - lado * m, ate - lado * m, cor);
            };
            faixa(meio * 1.7f, SDL_Color{255, 190, 90, 80});
            faixa(meio, SDL_Color{255, 226, 140, 230});
            faixa(meio * 0.45f, SDL_Color{255, 255, 255, 255});
        }
        if (!b || !acesos) continue;
        for (Player* a : Jogadores()) {
            for (const float graus : r.graus) {
                if (DistanciaAoRaio(a->GetPosition(), r.de, graus) > kMeioRaio + RaioDe(a)) continue;
                b->AcertarOAluno(*a, kDoRaio);
                break;
            }
        }
    }
    mMotor.raios.erase(std::remove_if(mMotor.raios.begin(), mMotor.raios.end(),
                                      [te](const RaiosVivos& r) { return te - r.nasceu >= kTraca + kAcesos; }), mMotor.raios.end());
}

void Ferreira::Escurecer(const float quanto, const float te) {
    using namespace MotorDoJogo;
    if (!mLinhasDoContador || quanto <= 0.01f) return;
    const JogosDigitais::Campo campo = CampoPuro();
    const float linha = LinhaDeVarredura(te, campo);
    struct Luz {
        Vector2 onde;
        float raio;
    };
    std::vector<Luz> luzes;
    for (const Player* a : Jogadores()) luzes.push_back({a->GetPosition(), kLuz});
    luzes.push_back({GetPosition(), kLuzDoMotor});
    // Faixas de kFaixa px: em cada uma, o escuro pula os trechos que alguma luz alcanca. A luz tem uma beirada, em
    // que o escuro entra pela metade.
    constexpr float kFaixa = 5.0f;
    constexpr float kBeirada = 0.80f;
    const auto pintar = [&](const float y, const float vezes, const float alfa) {
        std::vector<std::pair<float, float>> claros;
        for (const Luz& l : luzes) {
            const float dy = y + kFaixa / 2.0f - l.onde.y, raio = l.raio * vezes;
            if (std::fabs(dy) >= raio) continue;
            const float meia = std::sqrt(raio * raio - dy * dy);
            claros.emplace_back(l.onde.x - meia, l.onde.x + meia);
        }
        std::sort(claros.begin(), claros.end());
        const SDL_Color cor{3, 3, 8, static_cast<Uint8>(255.0f * alfa)};
        const float ate = std::min(y + kFaixa, campo.y + campo.h);
        float x = campo.x;
        for (const auto& [de, fim] : claros) {
            if (de > x) mLinhasDoContador->Preencher(Vector2(x, y), Vector2(std::min(de, campo.x + campo.w), ate), cor);
            x = std::max(x, fim);
        }
        if (x < campo.x + campo.w) mLinhasDoContador->Preencher(Vector2(x, y), Vector2(campo.x + campo.w, ate), cor);
    };
    for (float y = campo.y; y < campo.y + campo.h; y += kFaixa) {
        const float luz = LuzDaVarredura(y, linha);
        const float alfa = quanto * (1.0f - 0.9f * luz);
        // Duas demaos, uma ate a beirada e a outra ate o meio da luz: juntas dao o escuro inteiro.
        const float demao = 1.0f - std::sqrt(std::max(0.0f, 1.0f - 0.985f * alfa));
        pintar(y, 1.0f, demao);
        pintar(y, kBeirada, demao);
    }
    // A beirada da luz de cada um, para se saber ate onde se ve.
    for (const Player* a : Jogadores()) {
        constexpr int kLados = 40;
        for (int k = 0; k < kLados; k += 2) {
            const Vector2 p = a->GetPosition() + RumoDe(360.0f * static_cast<float>(k) / kLados + mRelogio * 12.0f) * kLuz;
            const Vector2 q = a->GetPosition() + RumoDe(360.0f * static_cast<float>(k + 1) / kLados + mRelogio * 12.0f) * kLuz;
            if (p.y > campo.y + campo.h || q.y > campo.y + campo.h) continue;
            mLinhasDoContador->Acrescentar(p, q, SDL_Color{200, 230, 255, static_cast<Uint8>(46.0f * quanto)});
        }
    }
    // A linha de varredura: o monitor desenhando.
    if (linha < campo.y + campo.h) {
        const Uint8 a = static_cast<Uint8>(200.0f * quanto);
        mLinhasDoContador->Preencher(Vector2(campo.x, linha - 1.0f), Vector2(campo.x + campo.w, linha + 2.0f), SDL_Color{190, 255, 210, a});
        mLinhasDoContador->Preencher(Vector2(campo.x, linha - 5.0f), Vector2(campo.x + campo.w, linha + 6.0f),
                                     SDL_Color{120, 255, 170, static_cast<Uint8>(a / 5)});
    }
}

void Ferreira::AtualizarODesenho(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    using namespace TruquesDoMotor;
    EstadoDoMotor& m = mMotor;
    // Primeiro a tela por desenhar; depois ela desenhada demais: tombada, e nas maos dele (TruquesDoMotor.h).
    m.escuro = std::clamp(std::min((te - 0.5f) / 0.9f, (kEscuroAte - te) / 0.4f), 0.0f, 1.0f);
    if (te >= mProximoAnel && te < kEscuroAte - 1.0f) {
        mProximoAnel = te + kEntreAneis;
        AnelDeFotons(kTirosDoAnel);
    }
    if (te >= m.proximoRaio && te < kEscuroAte - kTraca) {
        m.proximoRaio = te + EntreRaiosEm(te, kDuracaoDoAto);
        TracarRaios(te, te < kEscuroAte * 0.5f ? 3 : 5);
    }
    Escurecer(m.escuro, te);
    PassarOsRaios(te);

    const auto anuncia = [&](const float em, const char* texto) {
        if (te >= em && te - deltaTime < em) {
            Anunciar(texto, 1.2f);
            TocarSom("gamer_racha.wav");
            mGlitch = JogosDigitais::kGlitch;
        }
    };
    anuncia(kTombaEm, "camera.projecao = PERSPECTIVA;");
    anuncia(kPegaEm, "this->segurar(tela);");
    mTruques.querTombar = te >= kTombaEm && te < kDestombaEm;
    SeguirORoteiro(PalcoEm3D::kNoAto.data(), PalcoEm3D::kNoAto.data() + PalcoEm3D::kNoAto.size(), te - kTombaEm, kDestombaEm - kTombaEm, te);
    AtualizarOPalco(te, deltaTime);
    mTruques.querPegar = te >= kPegaEm && te < kDevolveEm;
    mTruques.gira = GiroEm(te);
    if (te >= kPegaEm) AtualizarAGravidade(te, deltaTime, kPegaEm + kLevaParaPegar, kAcabaDeCair);
}

// ---- Ato 4: while (jogando) ----

void Ferreira::AtualizarOLaco(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    using namespace TruquesDoMotor;
    EstadoDoMotor& m = mMotor;
    if (te >= kFimDoLaco && te < kDuracaoDoLaco - kRacha - 0.6f && Nota() >= Nota::kNotaAprovacao) {
        // A variavel do laco fica ao alcance das perguntas; quando ela e false, vem o break.
        if (AtualizarOJogando(te, deltaTime)) m.racha = te;
        return;
    }
    if (mTruques.jogando) {
        // A nota caiu no meio do caminho: o laco segue.
        mTruques.jogando = false;
        Esconder(mEtiquetaDoJogando);
    }
    // O que os blocos soltos deixam para tras: eles somem na borda do campo.
    for (BossProjectile*& p : mTiros) {
        if (p && !DentroDoCampo(p->GetPosition(), 16.0f)) Matar(p);
    }
    // Sem a nota de passar ninguem o quebra: ele segue na ultima volta ate o tempo acabar.
    const NoLaco agora = LacoEm(te < kFimDoLaco ? te : te - kVoltas.back());
    const int volta = agora.volta + (te < kFimDoLaco ? 0 : 1);
    const int trecho = volta * 3 + static_cast<int>(agora.ato) - static_cast<int>(Ato::Entrada);
    const float ha = agora.ha, desde = te - ha, acaba = desde + agora.dura;
    if (trecho != m.trecho) {
        m.trecho = trecho;
        TrocarDeTrecho(agora.ato, volta, desde);
    }
    switch (agora.ato) {
        case Ato::Entrada:
            if (volta == 0) {
                AtualizarAFila(te, deltaTime, acaba);
            } else if (te >= mProximoLeque) {
                mProximoLeque = te + 1.25f;
                Leque(kGatilhoDoLixo, kTirosDoLeque, kAberturaDoLeque, kVelocidadeDoLeque, "Lixo");
                m.atacou = 0.3f;
            }
            break;
        case Ato::Atualizacao:
            // Um professor atras do outro.
            if (AulasDaFinal::VemOutroNoLaco(mTruques.passosDesdeOProfessor, mTruques.professores.size(), volta, agora.dura - ha)) {
                ChamarOProfessor(te, kEntraNoLaco, AulasDaFinal::kMinimoNoLaco, false);
            }
            AtualizarOPasso(te, kPassoNoLaco, volta > 0 && ha >= kPicoNoLaco ? 1 : 0, kTravaNoLaco, false);
            break;
        case Ato::Desenho:
            if (volta == 0) {
                mTruques.querTombar = ha < agora.dura - kVoltaATela;
                SeguirORoteiro(PalcoEm3D::kNoLaco.data(), PalcoEm3D::kNoLaco.data() + PalcoEm3D::kNoLaco.size(), ha, agora.dura - kVoltaATela, te);
            } else {
                mTruques.querPegar = ha < kParaDeGirar;
            }
            break;
        default:
            break;
    }
    const bool nasMaos = agora.ato == Ato::Desenho && volta > 0;
    mTruques.gira = nasMaos ? GiroNoLaco(ha) : 0.0f;
    // Fora dali nada nasce: o que sobrou so acaba de cair.
    AtualizarAGravidade(te, deltaTime, desde + 0.5f, nasMaos ? desde + kParaDeGirar : desde);
    AtualizarOPalco(te, deltaTime);
    PassarAsSelecoes(te);
    PassarOsRaios(te);
}

void Ferreira::TrocarDeTrecho(const MotorDoJogo::Ato ato, const int volta, const float desde) {
    using namespace MotorDoJogo;
    using namespace TruquesDoMotor;
    EstadoDoMotor& m = mMotor;
    // A funcao anterior acabou, e o que e dela se desfaz com ela.
    DissolverOsBlocos();
    DispensarOsProfessores();
    DissolverAFila();
    DissolverOPalco();
    for (CaixaSolta& c : mTruques.caixas) {
        if (Battle* b = Batalha()) b->Faiscar(c.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(c.p);
    }
    mTruques.caixas.clear();
    m.proximoPasso = -1.0f;
    m.primeiroPasso = kPrimeiroPassoNoLaco;
    m.travado = false;
    m.picos = 0;
    m.batida = 1.0f;
    mTruques.querTombar = mTruques.querPegar = false;
    mTruques.proximoClique = desde + kPrimeiroClique;
    mProximoLeque = desde + 0.6f;
    if (ato == Ato::Desenho) {
        mTruques.palco.chamadas = 0;
        mTruques.palco.fechou = false;
        TocarSom("gamer_racha.wav");
    }
    if (ato != Ato::Entrada) return;
    // No laco so voltam os professores que mais custaram.
    if (volta == 0) mTruques.professoresChamados = kComecamNoLaco;
    // Cada volta comeca com a tela limpa: os blocos da anterior nao se somam as selecoes.
    MatarTodos(mTiros);
    mTiros.clear();
    if (volta == 0) {
        for (const float ha : kSelecoesComAFila) m.selecoesPorVir.push_back(desde + ha);
        return;
    }
    for (const float ha : kSelecoesComAsCopias) m.selecoesPorVir.push_back(desde + ha);
    const float acaba = desde + kVoltas.back() / 3.0f;
    for (int k = 0; k < kCopiasNoLaco; ++k) {
        ColarUmaCopia(desde + kEntreCopiasNoLaco * static_cast<float>(k), kColadas[static_cast<size_t>(k)].atraso, acaba);
    }
}

void Ferreira::AtualizarOBreak(const float te, const float deltaTime) {
    using namespace MotorDoJogo;
    EstadoDoMotor& m = mMotor;
    Battle* b = Batalha();
    const SDL_FRect c = Campo();
    const Vector2 casa(c.x + c.w / 2.0f, c.y + kAlturaDoMotor);
    const float ha = te - m.racha;
    mSemLevarTiro = true;
    if (!m.pisouNoFim) {
        // O break: tudo para. Nada mais machuca, e o jogo volta para o lugar.
        m.pisouNoFim = true;
        mTruques.querTombar = mTruques.querPegar = false;
        mTruques.gira = 0.0f;
        for (CopiaViva& k : mTruques.copias) Matar(k.p);
        DispensarOsProfessores();
        DissolverAFila();
        DissolverOPalco();
        Esconder(mEtiquetaDoJogando);
        LimparOCampo();
        m.selecoes.clear();
        m.selecoesPorVir.clear();
        m.raios.clear();
        m.blocos.clear();
        Anunciar("break;", kRacha);
        RegistrarEtapas(mFase, {{kDuracaoDoLaco, "return 0;"}});
        mGlitch = JogosDigitais::kGlitch;
        mClarao = 0.25f;
        mCorDoClarao = SDL_Color{255, 255, 255, 255};
        TocarSom("gamer_quebra3.wav");
        // A musica para com ele, diz o tema inteiro quando ele estoura, e se apaga (Ferramentas/musicas/motor_do_jogo.py).
        if (b) b->AdiantarOFimDaMusica();
    }
    if (ha < kRacha) {
        // Racha tremendo cada vez mais, com as faiscas saindo dele.
        const float forca = 3.0f + 9.0f * ha / kRacha;
        mAlvo = GetPosition();
        const Vector2 treme((Ruido(1, mRelogio) - 0.5f) * forca, (Ruido(2, mRelogio) - 0.5f) * forca);
        SetPosition(casa + (GetPosition() - casa) * std::max(0.0f, 1.0f - 3.0f * deltaTime) * 1.0f + treme * 0.5f);
        if (b && Aceso(te, 0.07f)) {
            const int k = static_cast<int>(te * 40.0f);
            b->Faiscar(GetPosition() + Vector2(190.0f * (Sorte(k) - 0.5f), 170.0f * (Sorte(k + 7) - 0.5f)), Hud::Faisca::Derrubada);
        }
        return;
    }
    if (!m.estourou) {
        // Estoura: o motor some, e o professor esta la, com o confete.
        m.estourou = true;
        VestirOMotor(false);
        mClarao = 0.4f;
        mCorDoClarao = SDL_Color{255, 255, 255, 255};
        for (int k = 0; k < 4; ++k) EstourarConfete(GetPosition() + Vector2(140.0f * (static_cast<float>(k) - 1.5f), 30.0f), 45);
        if (b) {
            for (int k = 0; k < 16; ++k) {
                b->Faiscar(GetPosition() + RumoDe(22.5f * static_cast<float>(k)) * (50.0f + 50.0f * Sorte(k)), Hud::Faisca::Derrubada);
            }
        }
        Anunciar("Obrigado por jogar", 60.0f);
        TocarSom("formatura.wav");
    }
    mAlvo = casa + Vector2(0.0f, 20.0f);
    // O editor se desmonta, e o caderno volta.
    mMontadoAgora = std::clamp(1.0f - (ha - kRacha - 0.4f) / 1.2f, 0.0f, 1.0f);
    if (te >= mProximoConfete) {
        mProximoConfete = te + 0.05f;
        EstourarConfete(Vector2(c.x + c.w * Sorte(mConfetesFeitos * 7 + 1), c.y + c.h), 1);
    }
    AtualizarConfete(deltaTime);
}

// ---- O piloto da simulacao ----

std::optional<Vector2> Ferreira::LugarNoMotor(const Vector2 aluno) const {
    using namespace MotorDoJogo;
    const auto* fsm = GetComponent<FSMComponent>();
    const float te = fsm ? fsm->GetStateTime() : 0.0f;
    const JogosDigitais::Campo campo = CampoPuro();
    // Sair de cima do que vai machucar vem antes de tudo; fora dali, o que a hora pede.
    const std::optional<Vector2> livre = LugarLivre(aluno);
    if (livre && (*livre - aluno).LengthSq() > 1.0f) return livre;
    if (mMotor.sequencia) return mMotor.sequencia->s.seguro;
    // No passo, o que os contornos dizem: o caminho livre dos passos seguintes, e, dentro dele, para baixo do professor
    // mais perto, que e onde as perguntas o acertam.
    if (!mMotor.blocos.empty()) {
        const Casa aqui = CasaDe(aluno, campo);
        int quer = Colunas(campo) / 2;
        const std::vector<Casa> eles = CasasDosProfessores();
        const auto perto = std::min_element(eles.begin(), eles.end(), [&](const Casa a, const Casa b) { return std::abs(a.coluna - aqui.coluna) < std::abs(b.coluna - aqui.coluna); });
        if (perto != eles.end()) quer = perto->coluna;
        AulasDaFinal::Pulo pulo;
        if (mMotor.travado) {
            // No pico, tantas casas quantas ainda da para andar ate tudo pular.
            const float falta = std::max(0.0f, (mMotor.proximoPasso - te) / mMotor.trava);
            pulo = {static_cast<int>(falta * 2.0f * static_cast<float>(AulasDaFinal::kParadoNoPico)), mMotor.casasDoPico};
        }
        const Casa vai = AulasDaFinal::Caminho(OsBlocosNaGrade(), aqui, campo, pulo, quer)[1];
        return CentroDa(vai, campo) + Vector2(kCasa / 2.0f, 0.0f);
    }
    // O vao da parede de cubos mais perto de chegar.
    if (!mTruques.cubos.empty() && mTruques.vao > 0.0f) {
        const float chao = campo.y + campo.h - 110.0f;
        const BossProjectile* perto = nullptr;
        for (const BossProjectile* p : mTruques.cubos) {
            if (p && p->GetPosition().y < aluno.y + 40.0f && (!perto || p->GetPosition().y > perto->GetPosition().y)) perto = p;
        }
        if (perto) {
            // O vao dela: o buraco entre os cubos da mesma fileira.
            std::vector<float> xs;
            for (const BossProjectile* p : mTruques.cubos) {
                if (p && std::fabs(p->GetPosition().y - perto->GetPosition().y) < 4.0f) xs.push_back(p->GetPosition().x);
            }
            std::sort(xs.begin(), xs.end());
            for (size_t k = 1; k < xs.size(); ++k) {
                if (xs[k] - xs[k - 1] > TruquesDoMotor::kCubo * 1.5f) return Vector2((xs[k] + xs[k - 1]) / 2.0f, chao);
            }
        }
    }
    // O raio: para o lado dele em que ja se esta.
    for (const RaiosVivos& r : mMotor.raios) {
        for (const float graus : r.graus) {
            if (DistanciaAoRaio(aluno, r.de, graus) > kMeioRaio + 26.0f) continue;
            const Vector2 rumo = RumoDe(graus), lado(-rumo.y, rumo.x), d = aluno - r.de;
            const float s = d.x * lado.x + d.y * lado.y >= 0.0f ? 1.0f : -1.0f;
            return aluno + lado * (s * 60.0f);
        }
    }
    // Com um deles aceso ao lado e mais nada a seguir, ele fica: voltar para o lugar de sempre seria entrar nele.
    return livre;
}
