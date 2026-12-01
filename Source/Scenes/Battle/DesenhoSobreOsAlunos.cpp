//
// O que se desenha por cima dos alunos.
//

#include "DesenhoSobreOsAlunos.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "../Scene.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Player/Player.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Botoes.h"
#include "../../Interface/Comunicacao.h"
#include "../../Interface/Hud.h"
#include "../../Regras/Branco.h"
#include "../../Regras/Juntos.h"
#include "../../Regras/PontoExtra.h"

namespace {

/// O centro do colisor do aluno, ou a posicao dele se nao houver colisor.
Vector2 CentroDe(const Player* p) {
    const auto* c = p->GetComponent<CircleColliderComponent>();
    return c ? c->GetCenter() : p->GetPosition();
}

} // namespace

DesenhoSobreOsAlunos::DesenhoSobreOsAlunos(Scene& cena) : mCena(cena) {}

void DesenhoSobreOsAlunos::Feixe(const Player* de, const Player* ate) {
    mFeixes.push_back(FeixeEmCampo{de, ate, 0.0f});
}

void DesenhoSobreOsAlunos::Sinal(const Player* quem, const std::size_t cor) {
    mSinais.push_back(SinalEmCampo{quem, cor, 0.0f});
}

void DesenhoSobreOsAlunos::Valeu(const Player* coberto, const std::size_t cor) {
    mValeus.push_back(ValeuEmCampo{coberto, cor, 0.0f});
}

void DesenhoSobreOsAlunos::Convite(const Player* quem, const float resto) {
    mConvites.push_back(ConviteNoQuadro{quem, resto});
}

void DesenhoSobreOsAlunos::Branco(const Player* quem, const std::size_t cor, const float resto, const Player* parceiro,
                                  const float explicado, const std::size_t corDeQuemExplica) {
    mBrancos.push_back(BrancoNoQuadro{quem, cor, resto, parceiro, explicado, corDeQuemExplica});
}

void DesenhoSobreOsAlunos::Atualizar(const float deltaTime, const std::vector<Player*>& jogadores, const int foco,
                                     const bool hitbox) {
    // Quem segura o foco ve a propria hitbox, mesmo com a opcao desligada: o classico dos bullet hell.
    const bool algumFocado = std::any_of(jogadores.begin(), jogadores.end(),
                                         [](const Player* p) { return p && p->Focado(); });
    if (!mLinhas) {
        if (jogadores.size() < 2 && !hitbox && !algumFocado) return;   // so a dupla tem feixe e escudo
        auto ator = std::make_unique<Actor>(&mCena);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdem);
        mCena.AddActor(std::move(ator));
    }
    mLinhas->Limpar();

    // Os feixes: a cabeca corre ate o parceiro, e depois a linha se apaga.
    for (FeixeEmCampo& f : mFeixes) f.t += deltaTime;
    mFeixes.erase(std::remove_if(mFeixes.begin(), mFeixes.end(),
        [](const FeixeEmCampo& f) { return !PontoExtra::FeixeAceso(f.t); }), mFeixes.end());
    for (const FeixeEmCampo& f : mFeixes) {
        if (!f.de || !f.ate) continue;
        const Vector2 de = CentroDe(f.de), ate = CentroDe(f.ate);
        const PontoExtra::Feixe feixe = PontoExtra::FeixeEm(de, ate, f.t);
        const auto alfa = static_cast<Uint8>(110.0f * feixe.rastro);
        if (alfa > 0) mLinhas->Acrescentar(de, ate, SDL_Color{150, 210, 255, alfa});
        if (feixe.cabeca) {
            // A cabeca tem corpo: tres tracos lado a lado, o do meio mais claro.
            Vector2 lado(ate.y - de.y, de.x - ate.x);
            if (lado.LengthSq() > 0.0f) lado.Normalize();
            mLinhas->Acrescentar(feixe.cabecaDe + lado * 2.0f, feixe.cabecaAte + lado * 2.0f, SDL_Color{150, 210, 255, 200});
            mLinhas->Acrescentar(feixe.cabecaDe - lado * 2.0f, feixe.cabecaAte - lado * 2.0f, SDL_Color{150, 210, 255, 200});
            mLinhas->Acrescentar(feixe.cabecaDe, feixe.cabecaAte, SDL_Color{235, 250, 255, 255});
        }
    }

    mPulso += deltaTime;
    for (const Player* p : jogadores) {
        if (!p || p->TempoDeImunidade() <= 0.0f) continue;
        const float pulso = 0.5f + 0.5f * Math::Sin(mPulso * (p->TempoDeImunidade() < 0.8f ? 22.0f : 8.0f));
        const auto alfa = static_cast<Uint8>(120.0f + 120.0f * pulso);
        // Dois aneis, o de dentro mais apagado: a borda do escudo tem espessura.
        for (const auto& [a, b] : PontoExtra::Anel(CentroDe(p), PontoExtra::kRaioDoEscudo)) {
            mLinhas->Acrescentar(a, b, SDL_Color{120, 190, 255, alfa});
        }
        for (const auto& [a, b] : PontoExtra::Anel(CentroDe(p), PontoExtra::kRaioDoEscudo - 3.0f)) {
            mLinhas->Acrescentar(a, b, SDL_Color{120, 190, 255, static_cast<Uint8>(alfa / 2)});
        }
    }

    DesenharComunicacao(deltaTime);
    DesenharConvites();
    DesenharBrancos();
    DesenharJuntos();
    DesenharSetas();

    // A mira presa (Papeis.h): um "v" vermelho em cima de quem o professor esta olhando. So quando ela
    // esta presa - enquanto os dois revezam ele piscaria a cada disparo, e nao diria nada.
    if (foco >= 0 && static_cast<size_t>(foco) < jogadores.size() && jogadores[static_cast<size_t>(foco)]) {
        const Vector2 c = CentroDe(jogadores[static_cast<size_t>(foco)]) + Vector2(0.0f, -kAlturaDaMira);
        const float pulso = 0.5f + 0.5f * Math::Sin(mPulso * 6.0f);
        const auto alfa = static_cast<Uint8>(170.0f + 85.0f * pulso);
        const auto v = [&](const float dy, const float abre, const SDL_Color cor) {
            mLinhas->Acrescentar(c + Vector2(-abre, dy - abre * 0.8f), c + Vector2(0.0f, dy), cor);
            mLinhas->Acrescentar(c + Vector2(abre, dy - abre * 0.8f), c + Vector2(0.0f, dy), cor);
        };
        for (float dy = -1.0f; dy <= 3.0f; dy += 1.0f) v(dy, 9.0f, SDL_Color{20, 22, 34, static_cast<Uint8>(alfa * 0.7f)});
        for (float dy = 0.0f; dy <= 2.0f; dy += 1.0f) v(dy, 7.0f, SDL_Color{255, 80, 70, alfa});
    }

    // A hitbox (opcao da tela de Opcoes, ou o foco segurado): o circulo de colisao de verdade, cheio,
    // com a borda e um ponto no meio.
    for (const Player* p : jogadores) {
        if (!p || (!hitbox && !p->Focado())) continue;
        const auto* c = p->GetComponent<CircleColliderComponent>();
        if (!c) continue;
        const SDL_Color vermelho{255, 70, 70, 230};
        // O miolo: uma faixa de um pixel por linha, da largura do circulo naquela altura.
        const Vector2 centro = c->GetCenter();
        const float r = c->GetRadius();
        for (float dy = -r; dy < r; dy += 1.0f) {
            const float meio = dy + 0.5f;
            const float meiaLargura = std::sqrt(std::max(0.0f, r * r - meio * meio));
            mLinhas->Preencher(centro + Vector2(-meiaLargura, dy), centro + Vector2(meiaLargura, dy + 1.0f),
                               SDL_Color{255, 70, 70, 150});
        }
        for (const auto& [a, b] : PontoExtra::Anel(c->GetCenter(), c->GetRadius(), 16)) {
            mLinhas->Acrescentar(a, b, vermelho);
        }
        const Vector2 m = c->GetCenter();
        mLinhas->Acrescentar(m - Vector2(2.0f, 0.0f), m + Vector2(2.0f, 0.0f), SDL_Color{255, 255, 255, 255});
    }
}

void DesenhoSobreOsAlunos::DesenharComunicacao(const float deltaTime) {
    const auto corDe = [](const size_t quem, const float alfa) {
        const Hud::Rgb c = Hud::CorDoAluno(quem);
        return SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(255.0f * alfa)};
    };

    // O sinal: um anel que abre em volta de quem chamou, e um segundo, mais apagado, logo dentro.
    for (SinalEmCampo& s : mSinais) s.t += deltaTime;
    mSinais.erase(std::remove_if(mSinais.begin(), mSinais.end(),
        [](const SinalEmCampo& s) { return Comunicacao::AlfaDoSinal(s.t) <= 0.0f; }), mSinais.end());
    for (const SinalEmCampo& s : mSinais) {
        if (!s.quem) continue;
        const float raio = Comunicacao::RaioDoSinal(s.t);
        const float alfa = Comunicacao::AlfaDoSinal(s.t);
        for (const auto& [a, b] : PontoExtra::Anel(CentroDe(s.quem), raio, 28)) {
            mLinhas->Acrescentar(a, b, corDe(s.cor, alfa));
        }
        for (const auto& [a, b] : PontoExtra::Anel(CentroDe(s.quem), raio - 5.0f, 28)) {
            mLinhas->Acrescentar(a, b, corDe(s.cor, alfa * 0.5f));
        }
    }

    // O valeu: o coracao sobe da cabeca de quem foi coberto, na cor de quem cobriu, e apaga.
    for (ValeuEmCampo& v : mValeus) v.t += deltaTime;
    mValeus.erase(std::remove_if(mValeus.begin(), mValeus.end(),
        [](const ValeuEmCampo& v) { return Comunicacao::AlfaDoValeu(v.t) <= 0.0f; }), mValeus.end());
    constexpr float p = static_cast<float>(Comunicacao::kPixelDoCoracao);
    for (const ValeuEmCampo& v : mValeus) {
        if (!v.coberto) continue;
        const Vector2 meio = CentroDe(v.coberto) -
                             Vector2(0.0f, Comunicacao::kAlturaDoValeu + Comunicacao::SubidaDoValeu(v.t));
        const Vector2 canto = meio - Vector2(p * Comunicacao::kLarguraDoCoracao, p * Comunicacao::kAlturaDoCoracao) * 0.5f;
        const SDL_Color cor = corDe(v.cor, Comunicacao::AlfaDoValeu(v.t));
        for (const Comunicacao::Faixa& f : Comunicacao::Coracao()) {
            for (int dy = 0; dy < Comunicacao::kPixelDoCoracao; ++dy) {
                const float y = canto.y + p * static_cast<float>(f.linha) + static_cast<float>(dy);
                mLinhas->Acrescentar(Vector2(canto.x + p * static_cast<float>(f.de), y),
                                     Vector2(canto.x + p * static_cast<float>(f.ate + 1) - 1.0f, y),
                                     cor);
            }
        }
    }
}

void DesenhoSobreOsAlunos::DesenharConvites() {
    // O convite da sincronia: o anel dourado que se fecha no sentido do relogio a partir de cima - o
    // que falta dele e o tempo que falta para responder -, e o Botao 2 em cima.
    const SDL_Color dourado{255, 214, 90, 235};
    for (const ConviteNoQuadro& c : mConvites) {
        if (!c.quem || c.resto <= 0.0f) continue;
        const Vector2 centro = CentroDe(c.quem);
        Arco(centro, kRaioDoConvite, c.resto, dourado);
        // O botao pisca no ritmo de quem aperta: aperte agora.
        const bool apertado = std::fmod(mPulso, 0.5f) < 0.25f;
        BotaoPequeno(centro + Vector2(0.0f, -kAlturaDoBotao), '2', apertado);
    }
    mConvites.clear();
}

void DesenhoSobreOsAlunos::BotaoPequeno(const Vector2 centro, const char numero, const bool apertado) {
    // Como o botao do tutorial, menor: a sombra embaixo, o disco (aceso quando apertado), a borda e o
    // numero escuro.
    const SDL_Color escuro{18, 20, 30, 235}, apagado{150, 156, 176, 220}, aceso{255, 214, 90, 255},
                    branco{240, 244, 255, 255};
    const Vector2 c = centro + Vector2(0.0f, apertado ? 2.0f : 0.0f);
    const auto disco = [&](const Vector2 meio, const SDL_Color cor) {
        const float r = kRaioDoBotao;
        for (float dy = -r; dy < r; dy += 1.0f) {
            const float y = dy + 0.5f;
            const float meia = std::sqrt(std::max(0.0f, r * r - y * y));
            mLinhas->Preencher(meio + Vector2(-meia, dy), meio + Vector2(meia, dy + 1.0f), cor);
        }
    };
    if (!apertado) disco(centro + Vector2(0.0f, 2.0f), escuro);
    disco(c, apertado ? aceso : apagado);
    for (const auto& [a, b] : PontoExtra::Anel(c, kRaioDoBotao, 20)) mLinhas->Acrescentar(a, b, branco);
    for (const auto& [a, b] : Botoes::Algarismo(numero, c, 14.0f)) mLinhas->Acrescentar(a, b, escuro);
}

void DesenhoSobreOsAlunos::Arco(const Vector2 centro, const float raio, const float fracao, const SDL_Color cor) {
    constexpr int kLados = 32;
    const int lados = std::max(1, static_cast<int>(std::lround(static_cast<float>(kLados) * std::clamp(fracao, 0.0f, 1.0f))));
    for (int k = 0; k < lados; ++k) {
        const float a0 = -Math::Pi / 2.0f + Math::TwoPi * static_cast<float>(k) / kLados;
        const float a1 = -Math::Pi / 2.0f + Math::TwoPi * static_cast<float>(k + 1) / kLados;
        for (float r = raio - 1.0f; r <= raio + 1.0f; r += 1.0f) {
            mLinhas->Acrescentar(centro + Vector2(Math::Cos(a0), Math::Sin(a0)) * r,
                                 centro + Vector2(Math::Cos(a1), Math::Sin(a1)) * r, cor);
        }
    }
}

void DesenhoSobreOsAlunos::DesenharBrancos() {
    const SDL_Color nuvem{205, 210, 225, 230}, escuro{18, 20, 30, 240}, vermelho{255, 80, 70, 255},
                    claro{235, 240, 255, 210};
    const auto disco = [&](const Vector2 meio, const float r, const SDL_Color cor) {
        for (float dy = -r; dy < r; dy += 1.0f) {
            const float y = dy + 0.5f;
            const float meia = std::sqrt(std::max(0.0f, r * r - y * y));
            mLinhas->Preencher(meio + Vector2(-meia, dy), meio + Vector2(meia, dy + 1.0f), cor);
        }
    };
    for (const BrancoNoQuadro& b : mBrancos) {
        if (!b.quem) continue;
        const Vector2 centro = CentroDe(b.quem);
        const Hud::Rgb rgb = Hud::CorDoAluno(b.cor);

        // Para o parceiro: a linha tracejada ate o colega, andando para ele, e o circulo de ate onde
        // chegar para explicar (Branco::kAlcance), pulsando na cor de quem deu branco - "vem aqui".
        if (b.parceiro) {
            const Vector2 de = CentroDe(b.parceiro);
            const Vector2 d = centro - de;
            const float comprimento = d.Length();
            const SDL_Color corDoColega{rgb.r, rgb.g, rgb.b, 220};
            if (comprimento > 1.0f) {
                const Vector2 u = d * (1.0f / comprimento);
                constexpr float kTraco = 12.0f, kPasso = 24.0f;
                const float desloca = std::fmod(mPulso * 70.0f, kPasso);
                for (float s = 20.0f + desloca; s + kTraco < comprimento - 30.0f; s += kPasso) {
                    mLinhas->Acrescentar(de + u * s, de + u * (s + kTraco), corDoColega);
                }
            }
            const float pulso = 0.5f + 0.5f * Math::Sin(mPulso * 5.0f);
            // O mesmo alcance da regra: o circulo nao promete o que nao explica.
            for (const auto& [a, c] : PontoExtra::Anel(centro, ::Branco::kAlcance, 36)) {
                mLinhas->Acrescentar(a, c, SDL_Color{rgb.r, rgb.g, rgb.b, static_cast<Uint8>(60.0f + 90.0f * pulso)});
            }
        }

        // O tempo que falta para passar sozinho: o anel claro que se esvazia.
        Arco(centro, kRaioDoConvite, b.resto, claro);
        // A explicacao em curso: o anel na cor de quem explica, que se enche.
        if (b.explicado > 0.0f) {
            const Hud::Rgb e = Hud::CorDoAluno(b.corDeQuemExplica);
            Arco(centro, kRaioDoConvite + 6.0f, b.explicado, SDL_Color{e.r, e.g, e.b, 255});
        }

        // Em cima: a nuvem com o "?" rabiscado...
        const Vector2 n = centro + Vector2(0.0f, -kAlturaDoBotao);
        disco(n + Vector2(-13.0f, 3.0f), 10.0f, nuvem);
        disco(n + Vector2(13.0f, 3.0f), 10.0f, nuvem);
        disco(n + Vector2(0.0f, -3.0f), 13.0f, nuvem);
        const Vector2 q = n + Vector2(0.0f, -2.0f);
        const Vector2 interrogacao[6] = {q + Vector2(-5.0f, -5.0f), q + Vector2(-2.0f, -8.0f), q + Vector2(3.0f, -8.0f),
                                         q + Vector2(5.0f, -4.0f), q + Vector2(0.0f, 0.0f), q + Vector2(0.0f, 3.0f)};
        for (int k = 0; k < 5; ++k) {
            for (float s = -1.0f; s <= 0.0f; s += 1.0f) {
                mLinhas->Acrescentar(interrogacao[k] + Vector2(s, 0.0f), interrogacao[k + 1] + Vector2(s, 0.0f), escuro);
            }
        }
        mLinhas->Preencher(q + Vector2(-1.0f, 6.0f), q + Vector2(1.0f, 8.0f), escuro);
        // ... e, ao lado dela, o Botao 1 riscado: perguntar, agora, nao da.
        const Vector2 botao = n + Vector2(34.0f, 4.0f);
        BotaoPequeno(botao, '1', false);
        for (float s = -1.0f; s <= 1.0f; s += 1.0f) {
            mLinhas->Acrescentar(botao + Vector2(-12.0f + s, -12.0f), botao + Vector2(12.0f + s, 12.0f), vermelho);
            mLinhas->Acrescentar(botao + Vector2(12.0f + s, -12.0f), botao + Vector2(-12.0f + s, 12.0f), vermelho);
        }
    }
    mBrancos.clear();
}

void DesenhoSobreOsAlunos::Fio(const Player* um, const Player* outro) {
    mFioDe = um;
    mFioAte = outro;
}

void DesenhoSobreOsAlunos::Turma(const Player* um, const Player* outro) {
    mTurmaDe = um;
    mTurmaAte = outro;
}

void DesenhoSobreOsAlunos::DesenharJuntos() {
    const Hud::Rgb c0 = Hud::CorDoAluno(0), c1 = Hud::CorDoAluno(1);
    if (mFioDe && mFioAte) {
        // O fio: cinco linhas paralelas, de borda a borda dos dois (Juntos::Aparado), cada metade na
        // cor de um aluno, com um brilho que corre nele.
        const Juntos::Trecho fio = Juntos::Aparado(CentroDe(mFioDe), CentroDe(mFioAte));
        const Vector2 a = fio.de, b = fio.ate;
        const Vector2 meio = (a + b) * 0.5f;
        Vector2 lado(a.y - b.y, b.x - a.x);
        if (lado.LengthSq() > 0.0f) lado.Normalize();
        const auto alfa = static_cast<Uint8>(190.0f + 65.0f * (0.5f + 0.5f * Math::Sin(mPulso * 12.0f)));
        for (float s = -2.0f; s <= 2.0f; s += 1.0f) {
            mLinhas->Acrescentar(a + lado * s, meio + lado * s, SDL_Color{c0.r, c0.g, c0.b, alfa});
            mLinhas->Acrescentar(meio + lado * s, b + lado * s, SDL_Color{c1.r, c1.g, c1.b, alfa});
        }
        const float u = std::fmod(mPulso * 1.5f, 1.0f);
        const Vector2 brilho = a + (b - a) * u;
        mLinhas->Acrescentar(brilho - lado * 4.0f, brilho + lado * 4.0f, SDL_Color{255, 255, 255, 230});
    } else if (mTurmaDe && mTurmaAte) {
        // A turma: pontinhos entre os dois, alternando as cores, na altura da cabeca.
        const Vector2 a = CentroDe(mTurmaDe) + Vector2(0.0f, -30.0f), b = CentroDe(mTurmaAte) + Vector2(0.0f, -30.0f);
        for (int k = 1; k < 6; ++k) {
            const Vector2 p = a + (b - a) * (static_cast<float>(k) / 6.0f);
            const Hud::Rgb c = k % 2 ? c0 : c1;
            mLinhas->Preencher(p - Vector2(1.5f, 1.5f), p + Vector2(1.5f, 1.5f), SDL_Color{c.r, c.g, c.b, 230});
        }
    }
    mFioDe = mFioAte = mTurmaDe = mTurmaAte = nullptr;
}

void DesenhoSobreOsAlunos::Seta(const Player* quem, const Vector2 alvo, const std::size_t cor, const char botao) {
    mSetas.push_back(SetaNoQuadro{quem, alvo, cor, botao});
}

void DesenhoSobreOsAlunos::DesenharSetas() {
    for (const SetaNoQuadro& s : mSetas) {
        if (!s.quem) continue;
        const Hud::Rgb c = Hud::CorDoAluno(s.cor);
        const SDL_Color cor{c.r, c.g, c.b, 230};
        const Vector2 de = CentroDe(s.quem);
        Vector2 rumo = s.alvo - de;
        const float comprimento = rumo.Length();
        // Encostado no alvo, a seta nao tem o que mostrar: so o botao.
        if (comprimento > 40.0f) {
            rumo = rumo * (1.0f / comprimento);
            const Vector2 lado(-rumo.y, rumo.x);
            const Vector2 comeco = de + rumo * 30.0f, fim = s.alvo - rumo * 14.0f;
            const float total = (fim - comeco).Length();
            // Os tracos andam para o alvo: o desenho diz "va para la".
            constexpr float kTraco = 9.0f, kVao = 7.0f;
            for (float u = std::fmod(mPulso * 40.0f, kTraco + kVao) - kVao; u < total; u += kTraco + kVao) {
                const float a = std::max(0.0f, u), b = std::min(total, u + kTraco);
                if (b <= a) continue;
                for (float d = -1.0f; d <= 1.0f; d += 1.0f) {
                    mLinhas->Acrescentar(comeco + rumo * a + lado * d, comeco + rumo * b + lado * d, cor);
                }
            }
            // A ponta: dois tracos abertos em 30 graus.
            const float c30 = 0.866f, s30 = 0.5f;
            const Vector2 asa1(-rumo.x * c30 + lado.x * s30, -rumo.y * c30 + lado.y * s30);
            const Vector2 asa2(-rumo.x * c30 - lado.x * s30, -rumo.y * c30 - lado.y * s30);
            for (float d = -1.0f; d <= 1.0f; d += 1.0f) {
                mLinhas->Acrescentar(fim + lado * d, fim + asa1 * 12.0f + lado * d, cor);
                mLinhas->Acrescentar(fim + lado * d, fim + asa2 * 12.0f + lado * d, cor);
            }
        }
        if (s.botao != '\0') {
            const bool apertado = std::fmod(mPulso, 0.6f) < 0.3f;
            BotaoPequeno(de + Vector2(0.0f, -kAlturaDoBotao), s.botao, apertado);
        }
    }
    mSetas.clear();
}
