//
// A INF 216, a repescagem: o lancamento.
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

// ---- A prova final: o lancamento ----

namespace {
    /// Um numero de 0 a 1 que parece sorteado, de 'k' e do quadro: so para o desenho (o glitch, o
    /// confete), sem mexer no sorteio da luta.
    float Ruido(const int k, const float relogio) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + std::floor(relogio * 30.0f) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }

    /// O mesmo, so de 'k': sempre o mesmo numero para o mesmo 'k'.
    float Sorte(const int k) {
        return Ruido(k, 0.0f);
    }

    /// As cores do confete: o ouro do obrigado e as do glitch.
    constexpr std::array<SDL_Color, 5> kCoresDoConfete = {SDL_Color{255, 214, 90, 255}, SDL_Color{255, 60, 230, 255},
                                                          SDL_Color{60, 240, 255, 255}, SDL_Color{120, 255, 120, 255},
                                                          SDL_Color{245, 245, 250, 255}};
}

void Ferreira::AtualizarLancamento(const float t, const float deltaTime) {
    using namespace Lancamento;
    const int etapa = JogosDigitais::Etapa(kDuracoes, t);
    const float te = JogosDigitais::NaEtapa(kDuracoes, t);
    // Cada troca de etapa e um bug na tela.
    if (TrocouDeEtapa(etapa)) mGlitch = kGlitch;
    mDisco = false;
    mSemLevarTiro = false;
    if (etapa == 0) {
        Varrer(t, 0.3f, 8.0f);
        AtualizarHitbox(te);
    } else if (etapa == 1) {
        Varrer(t, 0.3f, 8.0f);
        AtualizarCrash(te);
    } else if (etapa == 2) {
        AtualizarFrota(te, deltaTime);
    } else if (etapa == 3) {
        AtualizarCreditos(te, deltaTime);
    }
    DesenharOGlitch(deltaTime);
}

void Ferreira::DesenharOGlitch(const float deltaTime) {
    if (mGlitch <= 0.0f) return;
    const float forca = std::clamp(mGlitch / Lancamento::kGlitch, 0.0f, 1.0f);
    mGlitch -= deltaTime;
    const SDL_FRect c = Campo();
    // Faixas da tela que saem do lugar, em magenta e ciano, e uns blocos de pixel morto.
    for (int k = 0; k < 9; ++k) {
        const float y = c.y + c.h * Ruido(k, mRelogio);
        const float h = 4.0f + 22.0f * Ruido(k + 40, mRelogio);
        const float dx = (Ruido(k + 80, mRelogio) - 0.5f) * 90.0f;
        const SDL_Color cor = k % 3 == 0 ? SDL_Color{255, 60, 230, static_cast<Uint8>(110.0f * forca)}
                            : k % 3 == 1 ? SDL_Color{60, 240, 255, static_cast<Uint8>(90.0f * forca)}
                                         : SDL_Color{240, 244, 255, static_cast<Uint8>(60.0f * forca)};
        Preencher(Vector2(c.x + std::max(0.0f, dx), y), Vector2(c.x + c.w + std::min(0.0f, dx), y + h), cor);
    }
    for (int k = 0; k < 14; ++k) {
        const Vector2 p(c.x + c.w * Ruido(k + 120, mRelogio), c.y + c.h * Ruido(k + 160, mRelogio));
        const float lado = 6.0f + 18.0f * Ruido(k + 200, mRelogio);
        Preencher(p, p + Vector2(lado, lado * 0.6f), SDL_Color{10, 10, 18, static_cast<Uint8>(200.0f * forca)});
    }
}

// ---- O que ele atira solto, e onde mira ----

Vector2 Ferreira::OndeApanha(const Player* aluno) {
    if (!aluno) return Vector2::Zero;
    return aluno->HitboxNoGemeo() ? aluno->OndeDoGemeo() : aluno->GetPosition();
}

Vector2 Ferreira::OndeMirar() const {
    if (const Player* aluno = Aluno()) return OndeApanha(aluno);
    return PosicaoDoAluno();
}

std::vector<BossProjectile*> Ferreira::LequeEm(const char* gatilho, const int quantos, const float abertura,
                                               const float velocidade, const Vector2 alvo) {
    const Vector2 de = GetPosition() + Vector2(0.0f, 40.0f);
    const Vector2 d = alvo - de;
    const float centro = Math::ToDegrees(Math::Atan2(d.y, d.x));
    auto criados = DispararEm(gatilho, de, std::max(1, quantos), centro, abertura, velocidade);
    DarVelocidade(criados, centro, abertura, velocidade);
    for (BossProjectile* p : criados) Cara(p, "Tiro");
    SomDoDisparo();
    return criados;
}

void Ferreira::AtirarSolto(const float te, const float desde) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    if (te < desde) return;
    if (te >= mProximoAnel) {
        mProximoAnel = te + g.entreAneis;
        for (BossProjectile* p : Anel(kGatilhoDoAnel, g.tirosDoAnel, g.velocidade, "Tiro")) mTiros.push_back(p);
    }
    if (te >= mProximoLeque) {
        mProximoLeque = te + g.entreLeques;
        for (BossProjectile* p : LequeEm(kGatilhoDoTiro, g.tirosDoLeque, 24.0f, g.velocidade + 50.0f, OndeMirar())) mTiros.push_back(p);
    }
}

// ---- A hitbox: o Ctrl+D ----

void Ferreira::Duplicar(const std::optional<float> meio, const bool noGemeo) {
    // Quem tem a hitbox fica aceso; o outro e um desenho apagado, que o tiro atravessa.
    constexpr Uint8 kAceso = 255, kApagado = 92;
    for (Player* a : Jogadores()) a->DefinirGemeo(meio, noGemeo, noGemeo ? kApagado : kAceso, noGemeo ? kAceso : kApagado);
}

void Ferreira::AtualizarHitbox(const float te) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    const float meio = c.x + c.w / 2.0f;
    AtirarSolto(te, 0.9f);

    const int trocas = TrocasAte(te);
    if (trocas < 0) return;
    if (trocas != mTrocasFeitas) {
        // O Ctrl+D, ou a hitbox que pula: um clarao verde do modo debug.
        mTrocasFeitas = trocas;
        Duplicar(meio, HitboxNoGemeo(te));
        // A chuva vai para a metade de quem acabou de receber a hitbox: ele tem que cruzar o meio.
        const std::vector<Player*> alunos = Jogadores();
        if (!alunos.empty()) mLadoDaChuva = LadoDaChuva(OndeApanha(alunos.front()).x, meio);
        mClarao = 0.12f;
        mCorDoClarao = SDL_Color{120, 255, 120, 255};
        SomDoDisparo();
    }

    // O espelho: a linha do meio, tracejada, como uma guia do editor.
    Tracejada(Vector2(meio, c.y), Vector2(meio, c.y + c.h), kDebugFraco, 12.0f);
    // A metade em que chove: um vermelho de leve, e a borda de cima, de onde as gotas saem.
    const float x0 = mLadoDaChuva == 0 ? c.x : meio, x1 = mLadoDaChuva == 0 ? meio : c.x + c.w;
    if (ChoveEm(te)) {
        Preencher(Vector2(x0, c.y), Vector2(x1, c.y + c.h), SDL_Color{255, 90, 80, 12});
        Preencher(Vector2(x0, c.y), Vector2(x1, c.y + 4.0f), kPerigo);
        if (te >= mProximaGota) {
            // As gotas sao vermelhas, da cor da metade: nao se confundem com os aneis.
            mProximaGota = te + g.entreGotas;
            Um(kGatilhoDaChuva, Vector2(mSorteio.Real(x0 + 10.0f, x1 - 10.0f), c.y + 6.0f), "SemDt",
               Vector2(0.0f, g.velocidadeDaChuva));
        }
    }

    // A hitbox: o circulo do modo debug em quem a tem, e a caixa de selecao do editor em volta.
    const float aviso = AvisoDaTroca(te);
    for (const Player* a : Jogadores()) {
        const Vector2 h = OndeApanha(a);
        const float r = RaioDe(a);
        Circulo(h, r + 2.0f, kDebug, 12);
        Retangulo(h - Vector2(30.0f, 34.0f), h + Vector2(30.0f, 34.0f), kDebugFraco);
        if (aviso < 0.0f) continue;
        // O aviso: o fio ate o outro, e o circulo dele piscando cada vez mais rapido, fechando.
        const Vector2 outro = a->HitboxNoGemeo() ? a->GetPosition() : a->OndeDoGemeo();
        Tracejada(h, outro, kDebug, 8.0f);
        if (Aceso(te, aviso > 0.6f ? 0.05f : 0.1f)) Circulo(outro, r + 2.0f + 18.0f * (1.0f - aviso), kDebug, 14);
    }
}

// ---- O crash ----

void Ferreira::Travar(const int k) {
    using namespace Lancamento;
    mTravou[static_cast<size_t>(k)] = true;
    mTravadaAberta = k;
    mEscolhaPendente = Escolha::Nenhuma;
    mTravados.clear();
    // O jogo inteiro trava: todo tiro em campo para - os desta etapa e os que vieram da hitbox.
    const Battle* b = Batalha();
    if (ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr) {
        for (const auto& p : gerente->GetBossProjectiles()) {
            if (!p || p->GetState() != ActorState::Active || p->Enfeite()) continue;
            mTravados.push_back({p.get(), VelocidadeDe(p.get())});
            Parar(p.get());
        }
    }
    // A janela abre no primeiro ponto do caminho, e os botoes nascem nela.
    mJanela = JanelaArrastada(0.0f, CampoPuro());
    mUltimaCopia = mJanela;
    mRastro.clear();
    for (BossProjectile*& botao : mBotoes) Matar(botao);
    mBotoes[0] = Peca(kGatilhoDoBotao, mJanela, "Esperar");
    mBotoes[1] = Peca(kGatilhoDoBotao, mJanela, "Fechar");
    PorAJanela(mJanela);
    mClarao = 0.18f;
    mCorDoClarao = SDL_Color{255, 255, 255, 255};
    SomDoDisparo();
}

void Ferreira::PorAJanela(const Vector2 meio) {
    using namespace Lancamento;
    // Os dois botoes embaixo da mensagem: o ESPERAR troca de lado de uma travada para a outra.
    const bool esperarAEsquerda = LadoDoEsperar(std::max(0, mTravadaAberta)) == 0;
    const Vector2 esquerda = meio + Vector2(-kBotaoX, kBotaoY), direita = meio + Vector2(kBotaoX, kBotaoY);
    const std::array<Vector2, 2> lugar = {esperarAEsquerda ? esquerda : direita, esperarAEsquerda ? direita : esquerda};
    for (size_t i = 0; i < mBotoes.size(); ++i) {
        if (!mBotoes[i]) continue;
        mBotoes[i]->SetPosition(lugar[i]);
        mBotoes[i]->RenovarTempoDeVida();
        Parar(mBotoes[i]);
    }
    Escrever(Etiqueta(mEtiquetasDoDialogo, 0, 400, 24), "DPIBulletHell não está respondendo", meio + Vector2(0.0f, -26.0f));
}

void Ferreira::Destravar(const Lancamento::Escolha escolha) {
    using namespace Lancamento;
    if (mTravadaAberta < 0) return;
    mTravadaAberta = -1;
    for (BossProjectile*& botao : mBotoes) Matar(botao);
    Esconder(mEtiquetasDoDialogo);
    // A tela redesenha: o rastro some.
    mRastro.clear();
    Battle* b = Batalha();
    if (escolha == Escolha::Fechar) {
        // Fechar o programa: cada tiro congelado estilhaca em dois.
        for (const Travado& t : mTravados) {
            if (!Vivo(t.p)) continue;
            const float centro = mSorteio.Real(0.0f, 360.0f);
            const auto cacos = DispararEm(kGatilhoDoEstilhaco, t.p->GetPosition(), 2, centro, 180.0f, 210.0f);
            DarVelocidade(cacos, centro, 180.0f, 210.0f);
            for (BossProjectile* f : cacos) Cara(f, "Fragmento");
            t.p->Kill();
        }
        mClarao = 0.25f;
        mCorDoClarao = kSave;
    } else {
        const float fator = FatorDaVolta(escolha);
        for (const Travado& t : mTravados) {
            if (Vivo(t.p)) Andar(t.p, t.v * fator);
        }
        if (escolha == Escolha::Esperar && b) b->Conquistar(kPremioPorEsperar);
    }
    mTravados.clear();
    SomDoDisparo();
}

void Ferreira::DesenharAJanela(const Vector2 meio, const float luz, const bool deVerdade) {
    using namespace Lancamento;
    const float l = std::clamp(luz, 0.0f, 1.0f);
    const auto com = [l](SDL_Color cor) {
        cor.a = static_cast<Uint8>(static_cast<float>(cor.a) * l);
        return cor;
    };
    const Vector2 meia(kMeiaLarguraDaJanela, kMeiaAlturaDaJanela);
    const Vector2 a = meio - meia, z = meio + meia;
    Preencher(a, z, com(SDL_Color{16, 18, 34, 240}));
    Preencher(a, Vector2(z.x, a.y + 22.0f), com(SDL_Color{40, 70, 190, 240}));
    Retangulo(a, z, com(kGuia));
    // O X da janela, na barra do titulo.
    const Vector2 x(z.x - 14.0f, a.y + 11.0f);
    Linha(x + Vector2(-5.0f, -5.0f), x + Vector2(5.0f, 5.0f), com(kGuia));
    Linha(x + Vector2(-5.0f, 5.0f), x + Vector2(5.0f, -5.0f), com(kGuia));
    if (deVerdade) return;
    // A copia nao redesenha: o texto e os botoes ficam como estavam, borrados.
    const SDL_Color borrado = com(SDL_Color{150, 156, 186, 150});
    Preencher(Vector2(meio.x - 170.0f, meio.y - 32.0f), Vector2(meio.x + 170.0f, meio.y - 20.0f), borrado);
    for (const float lado : {-1.0f, 1.0f}) {
        const Vector2 botao = meio + Vector2(lado * kBotaoX, kBotaoY);
        Retangulo(botao - Vector2(52.0f, 16.0f), botao + Vector2(52.0f, 16.0f), borrado);
    }
}

void Ferreira::MachucarNaJanela() {
    Battle* b = Batalha();
    if (!b || mTravadaAberta < 0) return;
    for (Player* a : Jogadores()) {
        const Vector2 h = OndeApanha(a);
        const float r = RaioDe(a);
        bool encostou = Lancamento::NaJanela(h, r, mJanela);
        for (const CopiaDaJanela& copia : mRastro) encostou = encostou || Lancamento::NaJanela(h, r, copia.meio);
        if (encostou) b->AcertarOAluno(*a, "Botao");
    }
}

void Ferreira::AtualizarCrash(const float te) {
    using namespace Lancamento;
    const SDL_FRect c = Campo();
    const int k = TravadaEm(te);
    if (k >= 0 && !mTravou[static_cast<size_t>(k)]) Travar(k);
    if (mTravadaAberta >= 0 && mEscolhaPendente != Escolha::Nenhuma) Destravar(mEscolhaPendente);
    if (mTravadaAberta >= 0 && k != mTravadaAberta) Destravar(Escolha::Nenhuma);
    mEscolhaPendente = Escolha::Nenhuma;

    if (mTravadaAberta < 0) {
        // Solto: aneis e leques - o que vai congelar.
        AtirarSolto(te, 0.3f);
        return;
    }

    // Travado: nada anda, e a tela embranquece.
    for (const Travado& t : mTravados) Parar(t.p);
    const size_t kk = static_cast<size_t>(mTravadaAberta);
    const float desde = te - kTravadas[kk];
    const float branco = std::clamp(desde / 1.2f, 0.0f, 1.0f);
    Preencher(Vector2(c.x, c.y), Vector2(c.x + c.w, c.y + c.h), SDL_Color{235, 238, 248, static_cast<Uint8>(20.0f + 70.0f * branco)});
    if (kk == 1) {
        // A segunda: ele arrasta a janela pelo campo, e ela deixa o rastro de quem nao redesenha.
        const Vector2 agora = JanelaArrastada(desde, CampoPuro());
        if ((agora - mUltimaCopia).Length() >= kPassoDoRastro) {
            mRastro.push_back({mUltimaCopia, te});
            mUltimaCopia = agora;
        }
        mJanela = agora;
        mRastro.erase(std::remove_if(mRastro.begin(), mRastro.end(),
                                     [te](const CopiaDaJanela& r) { return te - r.desde >= kVidaDoRastro; }),
                      mRastro.end());
    }
    for (const CopiaDaJanela& r : mRastro) {
        DesenharAJanela(r.meio, 1.0f - 0.5f * std::clamp((te - r.desde) / kVidaDoRastro, 0.0f, 1.0f), false);
    }
    DesenharAJanela(mJanela, 1.0f, true);
    PorAJanela(mJanela);
    MachucarNaJanela();
    // O tempo que resta para escolher, na janela.
    const float resta = std::clamp(1.0f - desde / kEsperas[kk], 0.0f, 1.0f);
    Preencher(Vector2(mJanela.x - 190.0f, mJanela.y - 4.0f), Vector2(mJanela.x - 190.0f + 380.0f * resta, mJanela.y + 2.0f), kPerigo);
    if (kk == 1) {
        // O ponteiro dele: chega do canto e pega a barra do titulo.
        const Vector2 pega = mJanela + Vector2(-kMeiaLarguraDaJanela + 70.0f, -kMeiaAlturaDaJanela + 9.0f);
        const Vector2 de(c.x + c.w - 40.0f, c.y + 40.0f);
        const float chega = std::clamp(desde / kPegaAJanela, 0.0f, 1.0f);
        DesenharOPonteiro(de + (pega - de) * chega, Arrastando(desde));
    }
}

// ---- A frota: o Space Invaders ----

void Ferreira::DescerAoTrilho(const float te) {
    using namespace Lancamento;
    const SDL_FRect c = Campo();
    // O trilho, sem passar de onde o centro do aluno pode ir (Player::PrenderNoCampo).
    const float trilho = std::min(AlturaDoTrilho(CampoPuro()), c.y + c.h - ChaoDoAluno());
    const std::vector<Player*> alunos = Jogadores();
    if (mTrilhoDe.size() != alunos.size()) {
        mTrilhoDe.clear();
        for (const Player* a : alunos) mTrilhoDe.push_back(a->GetPosition().y);
    }
    const float u = std::clamp(te / kDescidaAoTrilho, 0.0f, 1.0f);
    const float suave = u * u * (3.0f - 2.0f * u);
    for (size_t i = 0; i < alunos.size(); ++i) alunos[i]->PrenderNoTrilho(Mistura(mTrilhoDe[i], trilho, suave));
    // O chao do fliperama: a linha verde embaixo do trilho.
    Preencher(Vector2(c.x, c.y + c.h - 10.0f), Vector2(c.x + c.w, c.y + c.h - 7.0f), SDL_Color{90, 255, 120, 200});
}

void Ferreira::GastarBloco(BlocoDaBarreira& b) {
    if (!b.p) return;
    --b.vida;
    Battle* batalha = Batalha();
    if (b.vida <= 0) {
        if (batalha) batalha->Faiscar(b.onde, Hud::Faisca::Derrubada);
        Matar(b.p);
        return;
    }
    Cara(b.p, Lancamento::CaraDaBarreira(b.vida));
    if (batalha) batalha->Faiscar(b.onde, Hud::Faisca::Acerto);
}

void Ferreira::AtualizarBarreiras() {
    using namespace Lancamento;
    const JogosDigitais::Campo c = CampoPuro();
    if (!mBarreirasMontadas) {
        mBarreirasMontadas = true;
        for (int b = 0; b < kBarreiras; ++b) {
            for (int f = 0; f < kFileirasDaBarreira; ++f) {
                for (int col = 0; col < kColunasDaBarreira; ++col) {
                    const Vector2 onde = LugarNaBarreira(b, f, col, c);
                    BossProjectile* p = Peca(kGatilhoDaBarreira, onde, CaraDaBarreira(kVidaDoBloco));
                    // Enfeite: quem cuida da colisao dele e o professor, aqui.
                    if (p) p->DefinirEnfeite(true);
                    mBarreiras.push_back({p, onde, kVidaDoBloco});
                }
            }
        }
    }
    const float meio = kBlocoDaBarreira / 2.0f;
    const auto dentro = [meio](const Vector2 bloco, const Vector2 p, const float raio) {
        return std::fabs(p.x - bloco.x) <= meio + raio && std::fabs(p.y - bloco.y) <= meio + raio;
    };
    const auto raioDe = [](const Actor* a) {
        const auto* col = a ? a->GetComponent<CircleColliderComponent>() : nullptr;
        return col ? col->GetRadius() : 6.0f;
    };
    const Battle* b = Batalha();
    ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr;
    for (BlocoDaBarreira& bloco : mBarreiras) {
        if (!bloco.p) continue;
        bloco.p->SetPosition(bloco.onde);
        bloco.p->RenovarTempoDeVida();
        Parar(bloco.p);
        // Os tiros do professor (os da frota e as bombas do disco) param nela.
        for (BossProjectile*& tiro : mTiros) {
            if (!tiro || !bloco.p || !dentro(bloco.onde, tiro->GetPosition(), raioDe(tiro))) continue;
            tiro->Kill();
            tiro = nullptr;
            GastarBloco(bloco);
        }
        // Os do aluno tambem.
        if (gerente && bloco.p) {
            for (const auto& seu : gerente->GetPlayerProjectiles()) {
                if (!seu || seu->GetState() != ActorState::Active || seu->Murchando()) continue;
                if (!dentro(bloco.onde, seu->GetPosition(), raioDe(seu.get()))) continue;
                seu->Kill();
                GastarBloco(bloco);
                if (!bloco.p) break;
            }
        }
    }
}

void Ferreira::DesenharODisco(const Vector2 onde) {
    // O disco do fliperama embaixo dele: a aba vermelha, e as luzes que correm por ela.
    const Vector2 centro = onde + Vector2(0.0f, 44.0f);
    const SDL_Color aba{255, 90, 80, 230}, luz{255, 230, 120, 255};
    constexpr int kLados = 28;
    for (int i = 0; i < kLados; ++i) {
        const float a0 = Math::TwoPi * static_cast<float>(i) / kLados, a1 = Math::TwoPi * static_cast<float>(i + 1) / kLados;
        for (float r = 0.0f; r < 3.0f; r += 1.0f) {
            Linha(centro + Vector2(Math::Cos(a0) * (78.0f - r), Math::Sin(a0) * (18.0f - r)),
                  centro + Vector2(Math::Cos(a1) * (78.0f - r), Math::Sin(a1) * (18.0f - r)), aba);
        }
    }
    for (int i = 0; i < 6; ++i) {
        const float a = Math::TwoPi * static_cast<float>(i) / 6.0f + mRelogio * 4.0f;
        // A luz que passa por tras do disco nao aparece.
        if (Math::Sin(a) < 0.0f) continue;
        const Vector2 p = centro + Vector2(Math::Cos(a) * 66.0f, Math::Sin(a) * 12.0f);
        Preencher(p - Vector2(4.0f, 3.0f), p + Vector2(4.0f, 3.0f), luz);
    }
}

void Ferreira::AtualizarDisco(const float te) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    float u = 0.0f;
    const int k = DiscoEm(te, &u);
    if (k < 0) {
        // Entre uma travessia e outra ele espera fora do campo, do lado de onde a proxima sai; no
        // comeco, vai saindo pela esquerda - e, ainda no campo, leva tiro.
        const int ultimo = UltimoDisco(te);
        const bool aEsquerda = ultimo < 0 || ultimo % 2 == 1;
        mAlvo = Vector2(aEsquerda ? c.x - kForaDoCampo : c.x + c.w + kForaDoCampo, c.y + kAlturaDoDisco);
        mSemLevarTiro = !NoCampo(GetPosition());
        return;
    }
    // A travessia: ele e o disco, e o tiro nele vale kFatorDoDisco.
    const Vector2 onde = LugarDoDisco(k, u, CampoPuro());
    SetPosition(onde);
    mAlvo = onde;
    mDisco = NoCampo(onde);
    mSemLevarTiro = !mDisco;
    DesenharODisco(onde);
    if (mDisco && te >= mProximaBomba) {
        mProximaBomba = te + g.entreBombas;
        for (BossProjectile* p : LequeEm(kGatilhoDoTiro, 1, 0.0f, g.velocidade + 40.0f, OndeMirar())) mTiros.push_back(p);
    }
}

void Ferreira::Invadir() {
    // A frota chegou nas barreiras: a invasao acerta todo aluno, e a frota volta para o alto.
    if (Battle* b = Batalha()) {
        for (Player* a : Jogadores()) b->AcertarOAluno(*a, "Bug");
    }
    mPassosDaFrota = 0.0f;
    mGlitch = Lancamento::kGlitch;
    mClarao = 0.2f;
    mCorDoClarao = SDL_Color{255, 90, 80, 255};
    SomDoDisparo();
}

void Ferreira::AtualizarFrota(const float te, const float deltaTime) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    const JogosDigitais::Campo cp = CampoPuro();
    Battle* b = Batalha();
    // O fliperama: as linhas de varredura por cima do campo.
    for (float y = c.y; y < c.y + c.h; y += 6.0f) Preencher(Vector2(c.x, y), Vector2(c.x + c.w, y + 2.0f), SDL_Color{0, 0, 0, 34});
    DescerAoTrilho(te);
    AtualizarDisco(te);
    AtualizarBarreiras();

    const Vector2 topo(c.x + c.w / 2.0f, TopoDaFrota(mOndaDaFrota, cp));
    const float folga = (c.w - static_cast<float>(kColunasDaFrota - 1) * kEspacoX) / 2.0f - 40.0f;
    const int total = kFileiras * kColunasDaFrota;
    const auto indice = [](const int fileira, const int coluna) { return static_cast<size_t>(fileira * kColunasDaFrota + coluna); };

    // A chegada de uma onda: os lugares piscam, e os bugs aparecem.
    if (!mFrotaMontada) {
        if (mFrotaChegaEm < 0.0f) mFrotaChegaEm = te + kChegadaDaFrota;
        if (Aceso(te, 0.12f)) {
            for (int f = 0; f < kFileiras; ++f) {
                for (int col = 0; col < kColunasDaFrota; ++col) Circulo(LugarNaFrota(f, col, topo, Marcha{}), 12.0f, kDebugFraco, 8);
            }
        }
        if (te < mFrotaChegaEm) return;
        mFrotaMontada = true;
        mPassosDaFrota = 0.0f;
        mProximaQueda = te + 0.8f;
        mFrota.assign(static_cast<size_t>(total), nullptr);
        for (int f = 0; f < kFileiras; ++f) {
            for (int col = 0; col < kColunasDaFrota; ++col) {
                mFrota[indice(f, col)] = Peca(kGatilhoDoBug, LugarNaFrota(f, col, topo, Marcha{}), "Bug");
            }
        }
        SomDoDisparo();
        return;
    }

    int vivos = 0;
    for (const BossProjectile* p : mFrota) vivos += p ? 1 : 0;
    if (vivos == 0) {
        // A frota zerada (a tiro, ou pela onda do Ponto Extra): o premio, e a onda seguinte - mais
        // baixa e mais rapida.
        if (b) b->Conquistar(kPremioDaFrotaLimpa);
        mClarao = 0.2f;
        mCorDoClarao = kOuro;
        SomDoDisparo();
        ++mOndaDaFrota;
        mFrotaMontada = false;
        mFrotaChegaEm = -1.0f;
        return;
    }

    // A marcha: de um lado ao outro, um degrau para baixo a cada batida na borda - mais rapida quanto
    // menos bugs sobram, e a cada onda.
    mPassosDaFrota += deltaTime / EntrePassos(g.entrePassos, vivos, total, mOndaDaFrota);
    const Marcha m = MarchaEm(static_cast<int>(mPassosDaFrota), folga);
    std::vector<size_t> deBaixo;
    float maisBaixo = c.y;
    for (int col = 0; col < kColunasDaFrota; ++col) {
        bool achou = false;
        for (int f = kFileiras - 1; f >= 0; --f) {
            BossProjectile* p = mFrota[indice(f, col)];
            if (!p) continue;
            const Vector2 onde = LugarNaFrota(f, col, topo, m);
            p->SetPosition(onde);
            p->RenovarTempoDeVida();
            Parar(p);
            maisBaixo = std::max(maisBaixo, onde.y);
            if (!achou) deBaixo.push_back(indice(f, col));
            achou = true;
        }
    }
    if (Invadiu(maisBaixo, cp)) {
        Invadir();
        return;
    }

    // O bug de baixo de uma coluna solta um tiro: um em kMiraDaFrota, o da coluna mais perto do aluno.
    if (!deBaixo.empty() && te >= mProximaQueda) {
        mProximaQueda = te + g.entreQuedas * std::pow(0.85f, static_cast<float>(mOndaDaFrota));
        size_t qual = deBaixo[static_cast<size_t>(mSorteio.Inteiro(0, static_cast<int>(deBaixo.size()) - 1))];
        if (++mTirosDaFrota % kMiraDaFrota == 0) {
            const float x = OndeMirar().x;
            for (const size_t i : deBaixo) {
                if (std::fabs(mFrota[i]->GetPosition().x - x) < std::fabs(mFrota[qual]->GetPosition().x - x)) qual = i;
            }
        }
        if (BossProjectile* p = Um(kGatilhoDaQueda, mFrota[qual]->GetPosition() + Vector2(0.0f, 18.0f), "Tiro",
                                   Vector2(0.0f, g.velocidadeDaQueda))) {
            mTiros.push_back(p);
        }
    }
}

// ---- Os creditos ----

void Ferreira::SoltarBugConhecido(const float te, const Vector2 de, const float rumo) {
    using namespace Lancamento;
    const float a = Math::ToRadians(rumo);
    BossProjectile* p = Um(kGatilhoDoBug, de, "Bug", Vector2(Math::Cos(a), Math::Sin(a)) * mDegrauDoLancamento.velocidadeDosBugs);
    if (!p) return;
    mBugsConhecidos.push_back(BugConhecido{p, rumo, te});
    if (Battle* b = Batalha()) b->Faiscar(de, Hud::Faisca::Coleta);
}

void Ferreira::SoltarRevoada(const float te, const float y) {
    using namespace Lancamento;
    const SDL_FRect c = Campo();
    // "BUGS CONHECIDOS - NENHUM": e de cada letra do NENHUM que eles saem, juntos, em leque.
    const std::vector<char32_t> letras = Letras(kCreditos[static_cast<size_t>(kLinhaDosBugs)]);
    const int n = static_cast<int>(letras.size());
    const int primeira = n - kLetrasQueSoltamBugs;
    const int quantos = std::clamp(mDegrauDoLancamento.bugsDaRevoada, 1, kLetrasQueSoltamBugs);
    for (int k = 0; k < quantos; ++k) {
        const int letra = LetraDaRevoada(k, quantos, mRevoadas);
        const Vector2 de(XDaLetra(primeira + letra, n, c.x + c.w / 2.0f), y);
        const Vector2 d = OndeMirar() - de;
        SoltarBugConhecido(te, de, RumoDaRevoada(letra, Math::ToDegrees(Math::Atan2(d.y, d.x))));
    }
    ++mRevoadas;
    SomDoDisparo();
}

void Ferreira::EstourarConfete(const Vector2 onde, const int quantos) {
    for (int i = 0; i < quantos; ++i) {
        const int k = mConfetesFeitos++;
        const float a = Math::ToRadians(-90.0f + (Sorte(k * 5 + 1) - 0.5f) * 140.0f);
        const float v = 220.0f + 260.0f * Sorte(k * 5 + 2);
        mConfete.push_back(Confete{onde + Vector2((Sorte(k * 5 + 3) - 0.5f) * 420.0f, 0.0f), Vector2(Math::Cos(a), Math::Sin(a)) * v,
                                   kCoresDoConfete[static_cast<size_t>(k) % kCoresDoConfete.size()], 4.0f});
    }
}

void Ferreira::AtualizarConfete(const float deltaTime) {
    const SDL_FRect c = Campo();
    for (Confete& f : mConfete) {
        f.v.y += 220.0f * deltaTime;
        f.v.x *= std::max(0.0f, 1.0f - 0.9f * deltaTime);
        f.p = f.p + f.v * deltaTime;
        f.vida -= deltaTime;
        // Cada papel gira: ora de lado, ora de frente.
        const bool deLado = Math::Sin(mRelogio * 9.0f + f.p.x * 0.05f) > 0.0f;
        const Vector2 meia = deLado ? Vector2(4.0f, 1.5f) : Vector2(2.5f, 3.5f);
        Preencher(f.p - meia, f.p + meia, f.cor);
    }
    mConfete.erase(std::remove_if(mConfete.begin(), mConfete.end(),
                                  [&c](const Confete& f) { return f.vida <= 0.0f || f.p.y > c.y + c.h + 10.0f; }),
                   mConfete.end());
}

void Ferreira::AtualizarCreditos(const float te, const float deltaTime) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    const JogosDigitais::Campo cp = CampoPuro();
    const float meio = c.x + c.w / 2.0f;

    // Ele fica de lado, num canto do alto, sem levar tiro - e volta pelo lado, se estava fora.
    if (!NoCampo(GetPosition(), 60.0f)) SetPosition(Vector2(c.x + c.w + 60.0f, c.y + 84.0f));
    mAlvo = Vector2(c.x + c.w - 96.0f, c.y + 84.0f);
    mSemLevarTiro = true;

    // As linhas sobem juntas; cada uma vira letras quando entra no campo.
    if (mCreditos.size() != kCreditos.size()) mCreditos.assign(kCreditos.size(), LinhaDeCredito{});
    const float parada = ParadaDosCreditos(g.subida, cp);
    for (size_t i = 0; i < kCreditos.size(); ++i) {
        LinhaDeCredito& l = mCreditos[i];
        const int linha = static_cast<int>(i);
        const float y = YDaLinha(linha, te, g.subida, cp);
        const bool obrigado = UltimaLinha(linha);
        if (!l.montada) {
            if (y > c.y + c.h + 6.0f) continue;
            l.montada = true;
            const std::vector<char32_t> letras = Letras(kCreditos[i]);
            const int n = static_cast<int>(letras.size());
            for (int j = 0; j < n; ++j) {
                const std::string cara = CaraDaLetra(letras[static_cast<size_t>(j)], obrigado);
                if (cara.empty()) continue;
                const float x = XDaLetra(j, n, meio);
                BossProjectile* p = Peca(kGatilhoDaLetra, Vector2(x, y), cara);
                if (!p) continue;
                // De enfeite: o tiro passa, e ninguem se machuca.
                p->DefinirEnfeite(true);
                l.letras.push_back(p);
                l.xs.push_back(x);
            }
        }
        for (size_t j = 0; j < l.letras.size(); ++j) {
            if (!l.letras[j]) continue;
            // O obrigado, parado, respira.
            const float onda = obrigado && te >= parada ? 4.0f * Math::Sin(mRelogio * 3.0f + static_cast<float>(j) * 0.45f) : 0.0f;
            l.letras[j]->SetPosition(Vector2(l.xs[j], y + onda));
            l.letras[j]->RenovarTempoDeVida();
            Parar(l.letras[j]);
        }
    }
    // O obrigado chegou: os creditos param inteiros na tela, com um clarao dourado e o confete.
    if (te >= parada && !mCreditosParados) {
        mCreditosParados = true;
        mClarao = 0.25f;
        mCorDoClarao = kOuro;
        EstourarConfete(Vector2(meio, YDaLinha(static_cast<int>(kCreditos.size()) - 1, te, g.subida, cp)), 70);
        SomDoDisparo();
    }
    // Parados, o confete cai do alto, de leve.
    if (mCreditosParados && te >= mProximoConfete) {
        mProximoConfete = te + 0.07f;
        const int k = mConfetesFeitos++;
        mConfete.push_back(Confete{Vector2(c.x + c.w * Sorte(k * 7 + 1), c.y - 4.0f),
                                   Vector2((Sorte(k * 7 + 2) - 0.5f) * 60.0f, 30.0f + 50.0f * Sorte(k * 7 + 3)),
                                   kCoresDoConfete[static_cast<size_t>(k) % kCoresDoConfete.size()], 6.0f});
    }
    AtualizarConfete(deltaTime);

    // Os bugs conhecidos mergulham no aluno, virando para ele no comeco: um a um, do alto, ate a
    // linha deles subir; dai em diante, em revoadas que saem do NENHUM.
    const float yDosBugs = YDaLinha(kLinhaDosBugs, te, g.subida, cp);
    if (te >= 1.5f && te >= mProximoBug && te < kDuracoes[3] - kFimDosBugs) {
        if (yDosBugs < c.y + c.h * kRevoadaDesde) {
            mProximoBug = te + g.entreRevoadas;
            SoltarRevoada(te, yDosBugs);
        } else {
            mProximoBug = te + g.entreBugs;
            const Vector2 de(c.x + c.w * mSorteio.Real(0.1f, 0.9f), c.y + 12.0f);
            const Vector2 d = OndeMirar() - de;
            SoltarBugConhecido(te, de, Math::ToDegrees(Math::Atan2(d.y, d.x)) + mSorteio.Real(-35.0f, 35.0f));
        }
    }
    const Vector2 alvo = OndeMirar();
    for (BugConhecido& bug : mBugsConhecidos) {
        if (!bug.p) continue;
        if (te - bug.nasceu < g.cacaDoBug) {
            const Vector2 d = alvo - bug.p->GetPosition();
            bug.rumo = Virar(bug.rumo, Math::ToDegrees(Math::Atan2(d.y, d.x)), g.giroDoBug * deltaTime);
        }
        const float a = Math::ToRadians(bug.rumo);
        Andar(bug.p, Vector2(Math::Cos(a), Math::Sin(a)) * g.velocidadeDosBugs);
    }
    mBugsConhecidos.erase(std::remove_if(mBugsConhecidos.begin(), mBugsConhecidos.end(), [](const BugConhecido& b) { return !b.p; }),
                          mBugsConhecidos.end());
}

// ---- O piloto da simulacao ----

std::optional<float> Ferreira::MiraDoPiloto(const Vector2 aluno) const {
    if (mFase != Lancamento::kFase) return std::nullopt;
    // A janela travada: o ESPERAR.
    if (mTravadaAberta >= 0) {
        if (mBotoes[0]) return mBotoes[0]->GetPosition().x;
        return std::nullopt;
    }
    const auto maisPerto = [&aluno](std::optional<float>& melhor, const BossProjectile* p) {
        if (!p) return;
        const float x = p->GetPosition().x;
        if (!melhor || std::fabs(x - aluno.x) < std::fabs(*melhor - aluno.x)) melhor = x;
    };
    std::optional<float> melhor;
    // A frota: o bug mais perto, no x.
    if (mEtapaAnterior == 2) {
        for (const BossProjectile* p : mFrota) maisPerto(melhor, p);
        return melhor.value_or(aluno.x);
    }
    // Os creditos: o bug conhecido mais perto.
    if (mEtapaAnterior == 3) {
        for (const BugConhecido& b : mBugsConhecidos) maisPerto(melhor, b.p);
        return melhor.value_or(aluno.x);
    }
    return std::nullopt;
}

std::vector<Lancamento::Perigo> Ferreira::PerigosDesenhados() const {
    std::vector<Lancamento::Perigo> v;
    if (mTravadaAberta < 0) return v;
    const auto junta = [&v](const Vector2 meio) {
        for (const Lancamento::Perigo& p : Lancamento::CirculosDaJanela(meio)) v.push_back(p);
    };
    junta(mJanela);
    for (const CopiaDaJanela& r : mRastro) junta(r.meio);
    return v;
}
