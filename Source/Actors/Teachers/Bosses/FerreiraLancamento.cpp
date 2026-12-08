//
// A INF 216, a repescagem: o lancamento.
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Regras/Nota.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/FaixaDaNota.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerProjectile.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

// ---- A prova final: o lancamento ----

namespace {
    /// Um numero de 0 a 1 que parece sorteado, de 'k' e do quadro: so para o desenho do glitch, sem
    /// mexer no sorteio da luta.
    float Ruido(const int k, const float relogio) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + std::floor(relogio * 30.0f) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }
}

void Ferreira::AtualizarLancamento(const float t, const float deltaTime) {
    using namespace Lancamento;
    const int etapa = JogosDigitais::Etapa(kDuracoes, t);
    const float te = JogosDigitais::NaEtapa(kDuracoes, t);
    // Cada troca de etapa e um bug na tela.
    if (TrocouDeEtapa(etapa)) mGlitch = kGlitch;
    Varrer(t, 0.3f, 8.0f);
    if (etapa == 0) AtualizarHitbox(te);
    else if (etapa == 1) AtualizarCrash(te);
    else if (etapa == 2) AtualizarFrota(te, deltaTime);
    else AtualizarCreditos(te, deltaTime);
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

void Ferreira::ColarAHitbox() {
    if (auto* colisor = GetComponent<CircleColliderComponent>()) colisor->DefinirDeslocamento(Vector2::Zero);
}

void Ferreira::AtualizarHitbox(const float te) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;

    // O desenho vira enfeite, e a colisao vai para um tiro sem cara, que o professor conduz.
    const auto entrar = [this](const std::vector<BossProjectile*>& novos) {
        for (BossProjectile* desenho : novos) {
            desenho->DefinirEnfeite(true);
            BossProjectile* colisor = Peca(kGatilhoDoColisor, desenho->GetPosition(), "Vazio");
            mDescolados.push_back({desenho, colisor});
        }
    };
    if (te >= 0.8f && te >= mProximoAnel) {
        mProximoAnel = te + g.entreAneisDaHitbox;
        entrar(Anel(kGatilhoDoSprite, g.tirosDoAnelDaHitbox, g.velocidadeDaHitbox, "Tiro"));
    }
    if (te >= 1.4f && te >= mProximoLeque) {
        mProximoLeque = te + g.entreLequesDaHitbox;
        entrar(Leque(kGatilhoDoSprite, g.tirosDoLequeDaHitbox, 28.0f, g.velocidadeDaHitbox + 60.0f, "Tiro"));
    }

    const Vector2 fora = Descolamento(te);
    for (Descolado& d : mDescolados) {
        if (!d.desenho) {
            Matar(d.colisor);
            continue;
        }
        if (!d.colisor) continue;
        const Vector2 desenho = d.desenho->GetPosition();
        const Vector2 onde = desenho + fora;
        d.colisor->SetPosition(onde);
        Parar(d.colisor);
        Circulo(onde, 9.0f, kDebug, 10);
        Linha(desenho, onde, kDebugFraco);
    }
    mDescolados.erase(std::remove_if(mDescolados.begin(), mDescolados.end(),
                                     [](const Descolado& d) { return !d.desenho && !d.colisor; }), mDescolados.end());

    // A do professor tambem descola: o circulo dele balanca embaixo do desenho. O tiro no desenho
    // passa; o que conta e o tiro no circulo - e encostar no circulo machuca.
    if (auto* colisor = GetComponent<CircleColliderComponent>()) {
        colisor->DefinirDeslocamento(DescolamentoDoProfessor(te));
        const Vector2 centro = colisor->GetCenter();
        Circulo(centro, colisor->GetRadius(), kDebug, 28);
        Circulo(centro, 4.0f, kDebug, 8);
        Linha(GetPosition(), centro, kDebugFraco);
    }

    // O modo debug mostra todo colisor: o do aluno tambem.
    for (const Player* a : Jogadores()) Circulo(a->GetPosition(), RaioDe(a) + 1.0f, kDebug, 10);
}

Vector2 Ferreira::CentroDaJanela(const int janela) const {
    using namespace Lancamento;
    const SDL_FRect c = Campo();
    const int k = std::max(0, mTravadaAberta);
    const int n = kJanelas[static_cast<size_t>(k)];
    // A cascata e centrada no campo; a da frente e a mais para baixo e para a direita.
    const Vector2 meio(c.x + c.w / 2.0f, c.y + c.h * 0.42f);
    const Vector2 base = meio - DeslocamentoDaJanela(n - 1) * 0.5f;
    return base + DeslocamentoDaJanela(n - 1 - janela);
}

void Ferreira::Travar(const int k) {
    using namespace Lancamento;
    mTravou[static_cast<size_t>(k)] = true;
    mTravadaAberta = k;
    mJanelaDaVez = 0;
    mEscolhaPendente = Escolha::Nenhuma;
    mTravados.clear();
    for (BossProjectile* p : mTiros) {
        if (!p) continue;
        mTravados.push_back({p, VelocidadeDe(p)});
        Parar(p);
    }
    AbrirJanela();
    mClarao = 0.18f;
    mCorDoClarao = SDL_Color{255, 255, 255, 255};
    SomDoDisparo();
}

void Ferreira::AbrirJanela() {
    using namespace Lancamento;
    for (BossProjectile*& botao : mBotoes) Matar(botao);
    // Os dois botoes, embaixo da mensagem: ESPERAR troca de lado de uma janela para a outra.
    const Vector2 meio = CentroDaJanela(mJanelaDaVez);
    const Vector2 esquerda = meio + Vector2(-110.0f, 44.0f), direita = meio + Vector2(110.0f, 44.0f);
    const bool esperarAEsquerda = LadoDoEsperar(mTravadaAberta, mJanelaDaVez) == 0;
    mBotoes[0] = Peca(kGatilhoDoBotao, esperarAEsquerda ? esquerda : direita, "Esperar");
    mBotoes[1] = Peca(kGatilhoDoBotao, esperarAEsquerda ? direita : esquerda, "Fechar");
    Escrever(Etiqueta(mEtiquetasDoDialogo, 0, 440, 26), "DPIBulletHell não está respondendo", meio + Vector2(0.0f, -28.0f));
}

void Ferreira::Destravar(const Lancamento::Escolha escolha) {
    using namespace Lancamento;
    if (mTravadaAberta < 0) return;
    mTravadaAberta = -1;
    for (BossProjectile*& botao : mBotoes) Matar(botao);
    Esconder(mEtiquetasDoDialogo);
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

void Ferreira::AtualizarCrash(const float te) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();

    const int k = TravadaEm(te);
    if (k >= 0 && !mTravou[static_cast<size_t>(k)]) Travar(k);
    if (mTravadaAberta >= 0 && mEscolhaPendente == Escolha::Esperar &&
        mJanelaDaVez + 1 < kJanelas[static_cast<size_t>(mTravadaAberta)]) {
        // A cascata: o ESPERAR fecha a janela da frente, e a de tras passa a valer.
        ++mJanelaDaVez;
        AbrirJanela();
        mEscolhaPendente = Escolha::Nenhuma;
        SomDoDisparo();
    }
    if (mTravadaAberta >= 0 && mEscolhaPendente != Escolha::Nenhuma) Destravar(mEscolhaPendente);
    if (mTravadaAberta >= 0 && k != mTravadaAberta) Destravar(Escolha::Nenhuma);
    mEscolhaPendente = Escolha::Nenhuma;

    if (mTravadaAberta >= 0) {
        // Travado: nada anda, a tela embranquece, e as janelas esperam no meio do campo.
        for (const Travado& t : mTravados) Parar(t.p);
        const size_t kk = static_cast<size_t>(mTravadaAberta);
        const float desde = te - kTravadas[kk];
        const float branco = std::clamp(desde / 1.2f, 0.0f, 1.0f);
        Preencher(Vector2(c.x, c.y), Vector2(c.x + c.w, c.y + c.h), SDL_Color{235, 238, 248, static_cast<Uint8>(20.0f + 70.0f * branco)});
        const Vector2 meia(250.0f, 86.0f);
        const int n = kJanelas[kk];
        for (int j = n - 1; j >= mJanelaDaVez; --j) {
            const Vector2 meio = CentroDaJanela(j);
            const bool daFrente = j == mJanelaDaVez;
            Preencher(meio - meia, meio + meia, daFrente ? SDL_Color{16, 18, 34, 240} : SDL_Color{60, 62, 78, 235});
            Preencher(meio - meia, Vector2(meio.x + meia.x, meio.y - meia.y + 20.0f),
                      daFrente ? SDL_Color{40, 70, 190, 240} : SDL_Color{110, 116, 140, 235});
            Retangulo(meio - meia, meio + meia, kGuia);
            // O X da janela, na barra do titulo.
            const Vector2 x(meio.x + meia.x - 14.0f, meio.y - meia.y + 10.0f);
            Linha(x + Vector2(-5.0f, -5.0f), x + Vector2(5.0f, 5.0f), kGuia);
            Linha(x + Vector2(-5.0f, 5.0f), x + Vector2(5.0f, -5.0f), kGuia);
        }
        // O tempo que resta para escolher, na janela da frente.
        const float resta = std::clamp(1.0f - desde / kEsperas[kk], 0.0f, 1.0f);
        const Vector2 meio = CentroDaJanela(mJanelaDaVez);
        Preencher(Vector2(meio.x - 200.0f, meio.y - 2.0f), Vector2(meio.x - 200.0f + 400.0f * resta, meio.y + 4.0f), kPerigo);
        return;
    }

    // Solto: aneis cheios, que e o que vai congelar.
    if (te >= 0.4f && te >= mProximoAnel) {
        mProximoAnel = te + g.entreAneis;
        for (BossProjectile* p : Anel(kGatilhoDoAnel, g.tirosDoAnel, g.velocidade, "Tiro")) mTiros.push_back(p);
    }
    if (te >= 0.9f && te >= mProximoLeque) {
        mProximoLeque = te + g.entreAneis * 1.7f;
        for (BossProjectile* p : Leque(kGatilhoDoTiro, 3, 26.0f, g.velocidade + 45.0f, "Tiro")) mTiros.push_back(p);
    }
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
        // Os tiros do professor (os da frota e os leques) param nela.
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
        // E a frota que desce ate ela a derruba.
        for (const BossProjectile* bug : mFrota) {
            if (!bug || !bloco.p || !dentro(bloco.onde, bug->GetPosition(), 12.0f)) continue;
            bloco.vida = 1;
            GastarBloco(bloco);
        }
    }
}

void Ferreira::AtualizarFrota(const float te, const float deltaTime) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    Battle* b = Batalha();
    const Vector2 topo(c.x + c.w / 2.0f, c.y + 170.0f);
    const float folga = (c.w - static_cast<float>(kColunasDaFrota - 1) * kEspacoX) / 2.0f - 40.0f;
    const int total = kFileiras * kColunasDaFrota;
    const auto indice = [](const int fileira, const int coluna) { return static_cast<size_t>(fileira * kColunasDaFrota + coluna); };
    const Vector2 eu = GetPosition();
    AtualizarBarreiras();

    // A chegada de uma onda: os lugares piscam e os bugs aparecem - ja com o god mode ligado.
    if (!mFrotaMontada && !mJanelaAberta) {
        mGodMode = true;
        if (mFrotaChegaEm < 0.0f) mFrotaChegaEm = te + kChegadaDaFrota;
        if (Aceso(te, 0.12f)) {
            for (int f = 0; f < kFileiras; ++f) {
                for (int col = 0; col < kColunasDaFrota; ++col) Circulo(LugarNaFrota(f, col, topo, Marcha{}), 12.0f, kDebugFraco, 8);
            }
        }
        if (te >= mFrotaChegaEm) {
            mFrotaMontada = true;
            mPassosDaFrota = 0.0f;
            mProximoHotfix = te + g.hotfix;
            mFrota.assign(static_cast<size_t>(total), nullptr);
            for (int f = 0; f < kFileiras; ++f) {
                for (int col = 0; col < kColunasDaFrota; ++col) {
                    mFrota[indice(f, col)] = Peca(kGatilhoDoBug, LugarNaFrota(f, col, topo, Marcha{}), "Bug");
                }
            }
            SomDoDisparo();
        }
        return;
    }

    // A marcha: de um lado ao outro, um degrau para baixo a cada batida na borda - e mais rapida quanto
    // menos bugs sobram, e a cada onda.
    int vivos = 0;
    for (const BossProjectile* p : mFrota) vivos += p ? 1 : 0;
    if (vivos > 0) mPassosDaFrota += deltaTime / EntrePassos(g.entrePassos, vivos, total, mOndaDaFrota);
    const Marcha m = MarchaEm(static_cast<int>(mPassosDaFrota), folga);
    std::vector<size_t> deBaixo;
    std::vector<int> vazios;
    for (int col = 0; col < kColunasDaFrota; ++col) {
        bool achou = false;
        for (int f = kFileiras - 1; f >= 0; --f) {
            BossProjectile* p = mFrota[indice(f, col)];
            if (!p) {
                vazios.push_back(static_cast<int>(indice(f, col)));
                continue;
            }
            p->SetPosition(LugarNaFrota(f, col, topo, m));
            p->RenovarTempoDeVida();
            Parar(p);
            if (!achou) deBaixo.push_back(indice(f, col));
            achou = true;
        }
    }
    // O bug de baixo de uma coluna solta um tiro.
    if (!deBaixo.empty() && te >= mProximaQueda) {
        mProximaQueda = te + g.entreQuedas * std::pow(0.85f, static_cast<float>(mOndaDaFrota));
        const size_t qual = deBaixo[static_cast<size_t>(mSorteio.Inteiro(0, static_cast<int>(deBaixo.size()) - 1))];
        if (BossProjectile* p = Um(kGatilhoDaQueda, mFrota[qual]->GetPosition() + Vector2(0.0f, 18.0f), "Tiro",
                                   Vector2(0.0f, g.velocidadeDaQueda))) {
            mTiros.push_back(p);
        }
    }

    // O god mode: cada bug vivo o segura por um fio, e a gaiola do modo debug fica em volta dele.
    if (vivos > 0) {
        mGodMode = true;
        for (const BossProjectile* p : mFrota) {
            if (p) Tracejada(eu + Vector2(0.0f, 30.0f), p->GetPosition(), kDebugFraco, 7.0f);
        }
        Circulo(eu, 74.0f + 3.0f * Math::Sin(mRelogio * 7.0f), kDebug, 28);
        Circulo(eu, 80.0f, kDebugFraco, 28);
        // Em god mode ele protege a frota: um leque mirado de tanto em tanto, mais rapido a cada onda.
        if (te >= mProximoLeque) {
            mProximoLeque = te + g.entreLequesDaFrota * std::pow(0.85f, static_cast<float>(mOndaDaFrota));
            for (BossProjectile* p : Leque(kGatilhoDoTiro, g.tirosDoLequeDaFrota, 34.0f, g.velocidade + 20.0f, "Tiro")) mTiros.push_back(p);
        }
    }

    // O hotfix: um lugar vazio pisca, o fio do professor vai ate ele, e o bug volta.
    if (vivos > 0 && vivos < total && mHotfixLugar < 0 && te >= mProximoHotfix) {
        mHotfixLugar = LugarDoHotfix(vazios, mSorteio);
        mHotfixEm = te + kAvisoDoHotfix;
    }
    if (mHotfixLugar >= 0) {
        const int f = mHotfixLugar / kColunasDaFrota, col = mHotfixLugar % kColunasDaFrota;
        const Vector2 onde = LugarNaFrota(f, col, topo, m);
        if (vivos == 0 || mFrota[static_cast<size_t>(mHotfixLugar)]) {
            mHotfixLugar = -1;   // a frota acabou antes do patch: ele nao tem onde aplicar
        } else if (te < mHotfixEm) {
            Tracejada(eu + Vector2(0.0f, 30.0f), onde, kMagenta, 6.0f);
            if (Aceso(te, 0.07f)) Circulo(onde, 16.0f, kMagenta, 10);
        } else {
            mFrota[static_cast<size_t>(mHotfixLugar)] = Peca(kGatilhoDoBug, onde, "Bug");
            if (b) b->Faiscar(onde, Hud::Faisca::Coleta);
            mHotfixLugar = -1;
            mProximoHotfix = te + g.hotfix;
            ++vivos;
        }
    }

    // Zerada a frota, o god mode cai: a janela.
    if (vivos == 0 && !mJanelaAberta) {
        mJanelaAberta = true;
        mGodMode = false;
        mJanelaAte = te + g.janela;
        if (b) b->Conquistar(kPremioDaFrotaLimpa);
        mClarao = 0.2f;
        mCorDoClarao = kOuro;
        SomDoDisparo();
    }
    if (mJanelaAberta) {
        // Sem frota, ele se defende atirando; a barra embaixo dele e o tempo da janela.
        if (te >= mProximoLeque) {
            mProximoLeque = te + 0.9f;
            for (BossProjectile* p : Leque(kGatilhoDoTiro, 4, 30.0f, g.velocidade + 40.0f, "Tiro")) mTiros.push_back(p);
        }
        const float u = std::clamp((mJanelaAte - te) / std::max(g.janela, 0.1f), 0.0f, 1.0f);
        const Vector2 a(eu.x - 70.0f, eu.y + 66.0f), z(eu.x + 70.0f, eu.y + 74.0f);
        Retangulo(a, z, kOuro);
        Preencher(a, Vector2(Mistura(a.x, z.x, u), z.y), kOuro);
        if (Aceso(te, 0.15f)) Circulo(eu, 70.0f, kPerigo, 24);
        if (te >= mJanelaAte) {
            // A onda seguinte: mais rapida, e o god mode de volta.
            mJanelaAberta = false;
            mFrotaMontada = false;
            mFrotaChegaEm = -1.0f;
            ++mOndaDaFrota;
            mGodMode = true;
        }
        return;
    }
}

void Ferreira::QuebrarLetra(BossProjectile* letra) {
    using namespace Lancamento;
    if (!letra) return;
    const Vector2 onde = letra->GetPosition();
    // Os cacos caem em quem a quebrou: para baixo, abrindo um pouco.
    for (const float graus : {72.0f, 108.0f}) {
        const float a = Math::ToRadians(graus);
        Um(kGatilhoDoCaco, onde, "Fragmento", Vector2(Math::Cos(a), Math::Sin(a)) * mDegrauDoLancamento.velocidadeDosCacos);
    }
    if (Battle* b = Batalha()) b->Conquistar(kPremioPorLetra);
}

void Ferreira::AtualizarCreditos(const float te, const float deltaTime) {
    using namespace Lancamento;
    const Degrau& g = mDegrauDoLancamento;
    const SDL_FRect c = Campo();
    const float meio = c.x + c.w / 2.0f;
    const float parada = c.y + c.h * kParadaDoObrigado;

    // Uma linha nova desce do alto: cada letra, um bloco; o espaco e o ponto do meio deixam passar.
    if (te >= 0.8f && te >= mProximaLinha && mLinhasFeitas < static_cast<int>(kCreditos.size())) {
        mProximaLinha = te + g.entreLinhas;
        LinhaDeCredito l;
        l.y = c.y - 18.0f;
        l.texto = mLinhasFeitas++;
        const bool obrigado = UltimaLinha(l.texto);
        const std::vector<char32_t> letras = Letras(kCreditos[static_cast<size_t>(l.texto)]);
        const int n = static_cast<int>(letras.size());
        for (int i = 0; i < n; ++i) {
            const std::string cara = CaraDaLetra(letras[static_cast<size_t>(i)], obrigado);
            if (cara.empty()) continue;
            const float x = XDaLetra(i, n, meio);
            BossProjectile* p = Peca(kGatilhoDaLetra, Vector2(x, l.y), cara);
            if (!p) continue;
            // O obrigado nao machuca, e o ponto do meio nao e um bloco.
            if (obrigado || !LetraSolida(letras[static_cast<size_t>(i)])) p->DefinirEnfeite(true);
            l.letras.push_back(p);
            l.xs.push_back(x);
        }
        mCreditos.push_back(std::move(l));
    }

    for (LinhaDeCredito& l : mCreditos) {
        const bool obrigado = UltimaLinha(l.texto);
        l.y += g.descida * deltaTime;
        if (obrigado) l.y = std::min(l.y, parada);
        for (size_t i = 0; i < l.letras.size(); ++i) {
            if (!l.letras[i]) continue;
            // O obrigado, parado, respira.
            const float onda = obrigado && l.y >= parada ? 4.0f * Math::Sin(mRelogio * 3.0f + static_cast<float>(i) * 0.45f) : 0.0f;
            l.letras[i]->SetPosition(Vector2(l.xs[i], l.y + onda));
            l.letras[i]->RenovarTempoDeVida();
            Parar(l.letras[i]);
        }
    }
    // A linha que passou do fundo sai.
    while (!mCreditos.empty() && mCreditos.front().y > c.y + c.h + 24.0f) {
        MatarTodos(mCreditos.front().letras);
        mCreditos.erase(mCreditos.begin());
    }

    if (te >= 2.0f && te >= mProximoLeque && mLinhasFeitas < static_cast<int>(kCreditos.size())) {
        mProximoLeque = te + 1.5f;
        Leque(kGatilhoDoTiro, 1, 0.0f, g.velocidade, "Tiro");
    }
}
