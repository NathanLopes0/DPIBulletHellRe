//
// O piloto da simulacao.
//

#include "PilotoDoAluno.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "Player.h"
#include "../../Components/ColliderComponents/CentroDe.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Motor/Game.h"
#include "../../Regras/Destrutivel.h"
#include "../../Scenes/Battle/Battle.h"
#include "../../Scenes/Battle/Agravantes/ZonasEmCampo.h"
#include "../../Scenes/Battle/ProjectileManager.h"
#include "../../Simulacao/PilotoQuePreve.h"
#include "../Teachers/Boss.h"
#include "../Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../Teachers/Bosses/Ferreira.h"
#include "../Teachers/Bosses/Hugo.h"
#include "../Teachers/Bosses/Mauro.h"

namespace {

    /// Os tiros do chefe que machucam este aluno, perto dele: o que o piloto que desvia olha.
    std::vector<Simulacao::Ameaca> AmeacasPerto(const Player& aluno, Battle* batalha) {
        std::vector<Simulacao::Ameaca> ameacas;
        ProjectileManager* gerente = batalha ? batalha->GerenteDeProjeteis() : nullptr;
        if (!gerente) return ameacas;
        const Vector2 eu = aluno.GetPosition();
        for (const auto& p : gerente->GetBossProjectiles()) {
            if (!p || p->GetState() != ActorState::Active) continue;
            // O que nao machuca: o enfeite, o abrigo, o tiro falso da alucinacao e o da classe do aluno.
            if (p->Enfeite() || p->Abrigo() || p->Falso()) continue;
            if (p->Classe() >= 0 && p->Classe() == aluno.Classe()) continue;
            const Vector2 onde = p->GetPosition();
            if ((onde - eu).Length() > Simulacao::kAlcanceDoOlhar) continue;
            Simulacao::Ameaca a;
            a.x = onde.x;
            a.y = onde.y;
            if (const auto* rb = p->GetComponent<RigidBodyComponent>()) {
                // Freados (o overclock e o code freeze do semestre), ele ve os tiros lentos, ou parados, como
                // todo mundo.
                const float andam = gerente->FreadoEm(onde);
                a.vx = rb->GetVelocity().x * andam;
                a.vy = rb->GetVelocity().y * andam;
            }
            if (const auto* colisor = p->GetComponent<CircleColliderComponent>()) a.raio = colisor->GetRadius();
            ameacas.push_back(a);
        }
        return ameacas;
    }

    /// As zonas da arena que o piloto que desvia ja notou (so na prova do semestre que as tem), no eixo
    /// da posicao do aluno: quem elas olham e o centro do colisor.
    std::vector<Simulacao::ZonaVista> ZonasAVista(const Player& aluno, const Battle* batalha) {
        std::vector<Simulacao::ZonaVista> vistas;
        const ZonasEmCampo* zonas = batalha ? batalha->Zonas() : nullptr;
        if (!zonas) return vistas;
        const auto* colisor = aluno.GetComponent<CircleColliderComponent>();
        const Vector2 desvio = colisor ? colisor->GetCenter() - aluno.GetPosition() : Vector2::Zero;
        for (const ZonasEmCampo::Vista& v : zonas->Vistas(Simulacao::kReacaoAZona)) {
            const Vector2 de = v.de - desvio;
            const Vector2 ate = v.ate - desvio;
            vistas.push_back({de.x, de.y, ate.x, ate.y, v.vale, v.some});
        }
        return vistas;
    }

    /// Os projeteis de contorno vermelho em campo (Destrutivel::Pode): o que o piloto que caca procura.
    std::vector<Simulacao::Presa> Presas(Battle* batalha) {
        std::vector<Simulacao::Presa> presas;
        ProjectileManager* gerente = batalha ? batalha->GerenteDeProjeteis() : nullptr;
        if (!gerente) return presas;
        for (const auto& p : gerente->GetBossProjectiles()) {
            if (!p || p->GetState() != ActorState::Active) continue;
            if (!Destrutivel::Pode(p->Derrubavel(), p->Blindado(), p->Abrigo(), p->Enfeite())) continue;
            presas.push_back(Simulacao::Presa{p->GetPosition().x, p->GetPosition().y});
        }
        return presas;
    }

    /// Com a camera de eixos invertidos (a do Lucas Ferreira), o piloto pede o contrario: e quem ja
    /// se acostumou. A suavizacao ele nao compensa - escorrega como todo mundo.
    void InverterNaCamera(Player& aluno, RigidBodyComponent& corpo) {
        const auto* b = dynamic_cast<const Battle*>(aluno.GetScene());
        const auto* f = b ? dynamic_cast<const Ferreira*>(b->Chefe()) : nullptr;
        if (f && aluno.NaCamera() && f->CameraInvertida()) corpo.SetVelocity(corpo.GetVelocity() * -1.0f);
    }

    /// Se quem joga e um piloto que joga de verdade - o que segue, o que desvia ou o que caca -, no Modo
    /// Semestre: so la ele usa os botoes dos aprendizados.
    bool JogaOSemestre(Player& aluno) {
        const Game* jogo = aluno.GetScene()->GetGame();
        if (!jogo || !jogo->EmSemestre()) return false;
        const Simulacao::Piloto piloto = jogo->ConfiguracaoDaSimulacao().piloto;
        return piloto == Simulacao::Piloto::Segue || piloto == Simulacao::Piloto::Esquiva || piloto == Simulacao::Piloto::Caca;
    }
}

bool PilotoDoAluno::Dirigir(Player& aluno, RigidBodyComponent& corpo, bool& andando) {
    const Simulacao::Piloto piloto = aluno.GetScene()->GetGame()->ConfiguracaoDaSimulacao().piloto;
    if (piloto == Simulacao::Piloto::Nenhum) return false;

    // O vai e vem varre a largura sem mirar: a mira dele e ruim de um jeito parecido com o de gente.
    if (piloto == Simulacao::Piloto::VaiVem) {
        mSentidoDoVaiVem = Simulacao::SentidoDoVaiVem(aluno.GetPosition().x, mSentidoDoVaiVem);
        corpo.SetVelocity(Vector2(mSentidoDoVaiVem * aluno.VelocidadeDeAndar(), 0));
        andando = true;
        return true;
    }

    // O que segue casa o x com o do chefe; no TCC, com o Hugo blindado, vai ao alvo do objetivo e ao
    // lugar que a etapa pede (em x e em y). O que desvia quer o mesmo lugar, mas olha os tiros antes; o
    // que caca desvia como ele, e vai antes para baixo do contorno vermelho mais perto.
    // O que preve segue a ordem da jogada que escolheu; a de seguir o chefe e a do que desvia.
    if (const PilotoQuePreve* preve = aluno.GetScene()->GetGame()->Preve(); preve && !preve->Agora().segueOChefe) {
        const PilotoQuePreve::Ordem& o = preve->Agora();
        if (o.desvia && !aluno.Chao()) {
            Desviar(aluno, corpo, andando, o.alvo.x, o.alvo.y);
        } else {
            const Vector2 eu = aluno.GetPosition();
            const int dx = Simulacao::Direcao(eu.x, o.alvo.x), dy = Simulacao::Direcao(eu.y, o.alvo.y);
            const float n = dx != 0 && dy != 0 ? 0.70710678f : 1.0f;
            corpo.SetVelocity(Vector2(static_cast<float>(dx), static_cast<float>(dy)) * (n * aluno.VelocidadeDeAndar()));
            andando = dx != 0 || dy != 0;
        }
        InverterNaCamera(aluno, corpo);
        return true;
    }
    const bool desvia = piloto == Simulacao::Piloto::Esquiva || piloto == Simulacao::Piloto::Caca || piloto == Simulacao::Piloto::Preve;
    if (piloto == Simulacao::Piloto::Segue || desvia) {
        // No jogo de plataforma, os dois andam pelo chao rumo ao chefe: o que segue so anda (e e
        // pego pelo que vem); o que desvia pula.
        if (const auto chao = aluno.Chao()) {
            Vector2 alvo = aluno.GetPosition();
            if (const auto b = dynamic_cast<Battle*>(aluno.GetScene())) {
                if (const auto chefe = b->Chefe()) alvo = chefe->GetPosition();
            }
            if (desvia) return Saltar(aluno, corpo, andando, alvo);
            const Vector2 t = Plataforma::AoLongo(*chao);
            const int d = Simulacao::Direcao(Vector2::Dot(aluno.GetPosition(), t), Vector2::Dot(alvo, t));
            corpo.SetVelocity(t * (static_cast<float>(d) * aluno.VelocidadeDeAndar()));
            andando = d != 0;
            return true;
        }
        if (mCasa < 0.0f) mCasa = aluno.GetPosition().y;
        float alvo = aluno.GetPosition().x, alvoY = mCasa;
        if (const auto b = dynamic_cast<Battle*>(aluno.GetScene())) {
            bool segueOChefe = false;
            if (const auto chefe = b->Chefe()) {
                alvo = chefe->GetPosition().x;
                segueOChefe = true;
            }
            if (auto* hugo = dynamic_cast<Hugo*>(b->Chefe())) {
                if (auto o = hugo->ObjetivoAtual()) { alvo = o->x; segueOChefe = false; }
                if (auto o = hugo->LugarDeIr()) { alvo = o->x; alvoY = o->y; segueOChefe = false; }
            }
            // Com o Lucas Ferreira, o que se mira nem sempre e ele: nos creditos, a letra apagada mais
            // perto; e na escolha dos poderes o piloto vai ate a capsula mais perto (em x e em y).
            if (const auto* ferreira = dynamic_cast<const Ferreira*>(b->Chefe())) {
                if (auto x = ferreira->MiraDoPiloto(aluno.GetPosition())) { alvo = *x; segueOChefe = false; }
                if (auto o = ferreira->LugarDoPiloto(aluno.GetPosition())) { alvo = o->x; alvoY = o->y; segueOChefe = false; }
            }
            // Com o Mauro, a bala de caramelo mais perto: so ela da nota. Na programacao inteira, dentro do ramo
            // que fica.
            if (const auto* mauro = dynamic_cast<const Mauro*>(b->Chefe())) {
                if (auto o = mauro->LugarDoPiloto(Vector2(alvo, alvoY), aluno.GetPosition())) { alvo = o->x; alvoY = o->y; segueOChefe = false; }
            }
            // Na dupla, o piloto parceiro (Simulacao::AlvoNaDupla): cada um do seu lado, e indo ate o
            // colega que precisa dele. As contas sao nos centros dos colisores; o alvo volta para a
            // posicao do ator, que e o que o piloto compara.
            if (const Player* outro = b->JogadorEm(1) ? b->OutroJogador(&aluno) : nullptr) {
                const Vector2 desvio = CentroDe(aluno) - aluno.GetPosition();
                Simulacao::NaDupla d;
                d.eu = b->JogadorEm(1) == &aluno ? 1 : 0;
                d.onde = CentroDe(aluno);
                d.parceiro = CentroDe(*outro);
                d.deBranco = aluno.DeBranco();
                d.parceiroDeBranco = outro->DeBranco();
                d.emFoco = aluno.GetScene()->GetGame()->ConfiguracaoDaSimulacao().emFoco;
                const Vector2 quer = Simulacao::AlvoNaDupla(d, Vector2(alvo, alvoY) + desvio, segueOChefe) - desvio;
                alvo = quer.x;
                alvoY = quer.y;
            }
        }
        if (piloto == Simulacao::Piloto::Caca) {
            const Vector2 eu = aluno.GetPosition();
            if (const auto x = Simulacao::MiraDaCaca(eu.x, eu.y, Presas(dynamic_cast<Battle*>(aluno.GetScene())))) {
                alvo = *x;
            }
        }
        if (desvia) {
            Desviar(aluno, corpo, andando, alvo, alvoY);
            InverterNaCamera(aluno, corpo);
            return true;
        }
        const float v = static_cast<float>(Simulacao::Direcao(aluno.GetPosition().x, alvo)) * aluno.VelocidadeDeAndar();
        const float vy = static_cast<float>(Simulacao::Direcao(aluno.GetPosition().y, alvoY)) * aluno.VelocidadeDeAndar();
        corpo.SetVelocity(Vector2(v, vy));
        InverterNaCamera(aluno, corpo);
        andando = v != 0.0f;
        return true;
    }

    // Parado.
    corpo.SetVelocity(Vector2(0, 0));
    andando = false;
    return true;
}

bool PilotoDoAluno::Atira(Player& aluno) const {
    const PilotoQuePreve* preve = aluno.GetScene()->GetGame()->Preve();
    return !preve || preve->Agora().atira;
}

bool PilotoDoAluno::GastaOPontoExtra(Player& aluno) const {
    if (const PilotoQuePreve* preve = aluno.GetScene()->GetGame()->Preve()) return preve->Agora().gasta;
    if (!JogaOSemestre(aluno)) return false;
    auto* batalha = dynamic_cast<Battle*>(aluno.GetScene());
    // Na dupla, ele protege o parceiro: e o aperto dele que conta.
    const Player* outro = batalha ? batalha->OutroJogador(&aluno) : nullptr;
    if (outro && outro->TempoDeImunidade() > 0.0f) return false;
    const Player& quem = outro ? *outro : aluno;
    const std::vector<Simulacao::Ameaca> ameacas = AmeacasPerto(quem, batalha);
    const auto perto = std::count_if(ameacas.begin(), ameacas.end(), [&](const Simulacao::Ameaca& a) {
        return (Vector2(a.x, a.y) - quem.GetPosition()).Length() <= Simulacao::kPertoDemais;
    });
    return Simulacao::GastarPontoExtra(aluno.PontosExtras(), aluno.CabemNoBolso(), static_cast<int>(perto),
                                       static_cast<int>(ameacas.size()));
}

bool PilotoDoAluno::SeguraOFoco(Player& aluno) const {
    const Game* jogo = aluno.GetScene()->GetGame();
    // Com o foco pedido na linha de comando, e ela quem diz.
    return JogaOSemestre(aluno) && !jogo->ConfiguracaoDaSimulacao().FocoPedido() && jogo->PilotoNoFoco();
}

bool PilotoDoAluno::Desviar(Player& aluno, RigidBodyComponent& corpo, bool& andando, const float alvoX, const float alvoY) {
    auto* batalha = dynamic_cast<Battle*>(aluno.GetScene());
    const Vector2 eu = aluno.GetPosition();
    const std::vector<Simulacao::Ameaca> ameacas = AmeacasPerto(aluno, batalha);
    Simulacao::Faixa faixa{eu.x - 1.0f, eu.y - 1.0f, eu.x + 1.0f, eu.y + 1.0f};
    if (batalha) {
        const SDL_FRect c = batalha->GetPlayfieldBounds();
        // Nao sobe ate o professor: do terco de cima para baixo.
        faixa = Simulacao::Faixa{c.x + 16.0f, c.y + c.h * 0.3f, c.x + c.w - 16.0f, c.y + c.h - 16.0f};
    }
    float raio = 6.0f;
    if (const auto* colisor = aluno.GetComponent<CircleColliderComponent>()) raio = colisor->GetRadius();
    // O impulso que desce tem hora de acabar; o que alguem renova a cada quadro nao desce.
    Simulacao::Impulso impulso;
    const float resta = aluno.RestaDoImpulso();
    if (resta > 0.0f && resta < mRestaDoImpulso) impulso = {aluno.FatorDoImpulso(), resta};
    mRestaDoImpulso = resta;
    const Simulacao::Rumo r = Simulacao::Desviar(eu.x, eu.y, raio, aluno.VelocidadeDeAndar(), ameacas, alvoX, alvoY, faixa,
                                                 Simulacao::Rumo{mRumoX, mRumoY}, ZonasAVista(aluno, batalha), impulso);
    mRumoX = r.dx;
    mRumoY = r.dy;
    const float n = (r.dx != 0 && r.dy != 0) ? 0.70710678f : 1.0f;
    corpo.SetVelocity(Vector2(static_cast<float>(r.dx), static_cast<float>(r.dy)) * (n * aluno.VelocidadeDeAndar()));
    andando = r.dx != 0 || r.dy != 0;
    return true;
}

bool PilotoDoAluno::Saltar(Player& aluno, RigidBodyComponent& corpo, bool& andando, const Vector2 alvo) {
    const Plataforma::Lado l = *aluno.Chao();
    const Vector2 g = Plataforma::Direcao(l), t = Plataforma::AoLongo(l);
    auto* batalha = dynamic_cast<Battle*>(aluno.GetScene());
    const Vector2 eu = aluno.GetPosition();
    // Onde o centro dele pode ir: o campo menos um desenho de cada lado (Player::PrenderNoCampo).
    Simulacao::Chao chao{Vector2::Dot(eu, g), Vector2::Dot(eu, t) - 1.0f, Vector2::Dot(eu, t) + 1.0f};
    if (batalha) {
        const SDL_FRect c = batalha->GetPlayfieldBounds();
        const auto* desenho = aluno.GetComponent<DrawAnimatedComponent>();
        const float w = desenho ? static_cast<float>(desenho->GetSpriteWidth()) : 64.0f;
        const float h = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 64.0f;
        const Vector2 menor(c.x + w, c.y + h), maior(c.x + c.w - w, c.y + c.h - h);
        chao.limite = std::max(Vector2::Dot(menor, g), Vector2::Dot(maior, g));
        chao.de = std::min(Vector2::Dot(menor, t), Vector2::Dot(maior, t));
        chao.ate = std::max(Vector2::Dot(menor, t), Vector2::Dot(maior, t));
    }
    float raio = 6.0f;
    if (const auto* colisor = aluno.GetComponent<CircleColliderComponent>()) raio = colisor->GetRadius();
    const float rapidez = aluno.VelocidadeDeAndar();
    const Simulacao::Salto s = Simulacao::Saltar(eu, Vector2::Dot(corpo.GetVelocity(), g), aluno.NoChao(), l, chao, raio, rapidez,
                                                 AmeacasPerto(aluno, batalha), Vector2::Dot(alvo, t),
                                                 Simulacao::Salto{mAnda, mPula});
    mAnda = s.anda;
    mPula = s.pula;
    // A velocidade que ele pede e a intencao: o Player a le como o manche do jogo de plataforma.
    corpo.SetVelocity(t * (static_cast<float>(s.anda) * rapidez) + g * (s.pula ? -rapidez : 0.0f));
    andando = s.anda != 0;
    return true;
}
