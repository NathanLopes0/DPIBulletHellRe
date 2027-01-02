//
// O que os poderes do aluno dividem na luta (Campo.h).
//

#include "Campo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../Agravantes/ZonasEmCampo.h"
#include "../../TextoDeCena.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Curso/Aprendizados/Alvos.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Interface/Conforto.h"
#include "../../../Interface/EstrelasDoBolso.h"
#include "../../../Interface/Hud.h"
#include "../../../Motor/AudioSystem.h"
#include "../../../Motor/Game.h"

namespace {
    Aprendizados::Alvos::Marcas MarcasDe(const BossProjectile& p) {
        return {!p.Posto().empty(), p.Enfeite(), p.Abrigo(), p.Falso(), p.Cenario()};
    }
}

namespace PoderesDoAluno {

    namespace {
        /// Os carimbos em cima do aluno: do ultimo desenho ao primeiro, e de um ao outro (px).
        constexpr float kFolga = 8.0f;
        constexpr float kEntreLinhas = 20.0f;
        /// Os lugares dos desenhos: onde comecam, por fora do corpo do aluno, e ate onde vao (px). Mais longe que isto,
        /// nao parecem mais dele, e tomam a tela.
        constexpr float kEmCima = 38.0f;
        constexpr float kAteEmCima = 130.0f;
        constexpr float kDoLado = 34.0f;
        constexpr float kAteDoLado = 120.0f;
        /// Os de um lado, na altura do aluno, vao ate aqui para baixo do centro dele (px): o chao do campo.
        constexpr float kEmBaixo = 64.0f;
        /// Entre uma figura em volta do aluno e os lugares (px).
        constexpr float kDaFigura = 3.0f;
        /// Uma fileira em cima do aluno: a fita da maquina de Turing, com o estado dela, ocupa uma.
        constexpr float kFileira = 170.0f;
    }

    Campo::Campo(Battle& b, Player& a, const int ordem)
        : batalha(b), aluno(a), mEmCima(kEmCima, kAteEmCima, kFileira), mAEsquerda(kDoLado, kAteDoLado, 0.0f),
          mADireita(kDoLado, kAteDoLado, 0.0f), mOrdem(ordem) {
        // As estrelas do bolso ficam dos lados do aluno: os lugares de la comecam por fora delas.
        if (a.CabemNoBolso() > 0) {
            mAEsquerda.Livrar(EstrelasDoBolso::kAte);
            mADireita.Livrar(EstrelasDoBolso::kAte);
        }
        auto efeitos = std::make_unique<Actor>(&b);
        mLinhas = efeitos->AddComponent<DrawLinhasComponent>(ordem);
        b.AddActor(std::move(efeitos));
    }

    Hud::Caixa Campo::DentroDaMoldura() const {
        const SDL_FRect f = batalha.GetPlayfieldBounds();
        const Hud::Caixa campo{f.x, f.y, f.x + f.w, f.y + f.h};
        const auto* desenho = aluno.GetComponent<DrawAnimatedComponent>();
        if (!desenho) return campo;
        return Hud::AreaDoAluno(campo, static_cast<float>(desenho->GetSpriteWidth()),
                                static_cast<float>(desenho->GetSpriteHeight()));
    }

    Vector2 CentroDoAluno(const Player& aluno) {
        return CentroDe(aluno);
    }

    Vector2 Campo::Centro() const { return CentroDoAluno(aluno); }

    SDL_Color Campo::Cor(const Uint8 alfa) const {
        const Hud::Rgb c = Hud::CorDoAluno(aluno.Quem());
        return SDL_Color{c.r, c.g, c.b, alfa};
    }

    bool Campo::EmDupla() const { return batalha.Jogadores().size() >= 2; }

    DrawTextComponent* Campo::Texto(const int tamanho, const int largura, const bool doCarimbo) {
        DrawTextComponent* t =
            CriarTexto(batalha, batalha.FonteDoPlacar(), " ", Vector2::Zero, tamanho, largura, tamanho + 8, mOrdem + 2);
        t->SetIsVisible(false);
        if (!doCarimbo) mTextos.push_back(t);
        return t;
    }

    std::vector<BossProjectile*> Campo::TirosSoltos() const {
        std::vector<BossProjectile*> soltos;
        if (ProjectileManager* gerente = batalha.GerenteDeProjeteis()) {
            for (const auto& p : gerente->GetBossProjectiles()) {
                if (!p || p->GetState() != ActorState::Active) continue;
                if (Aprendizados::Alvos::Solto(MarcasDe(*p))) soltos.push_back(p.get());
            }
        }
        return soltos;
    }

    void Campo::Empurrar(BossProjectile& tiro, const float dx) {
        tiro.SetPosition(tiro.GetPosition() + Vector2(dx, 0.0f));
        mEmpurrados[&tiro] += dx;
    }

    std::vector<BossProjectile*> Campo::TirosEmVolta(const float alcance, const int quantos) const {
        const SDL_FRect f = batalha.GetPlayfieldBounds();
        std::vector<BossProjectile*> visiveis;
        std::vector<Vector2> onde;
        for (BossProjectile* p : TirosSoltos()) {
            // O da classe do aluno passa por ele.
            if (p->Classe() >= 0 && p->Classe() == aluno.Classe()) continue;
            const Vector2 c = CentroDoTiro(*p);
            if (c.x < f.x || c.x > f.x + f.w || c.y < f.y || c.y > f.y + f.h) continue;
            visiveis.push_back(p);
            onde.push_back(c);
        }
        std::vector<BossProjectile*> perto;
        for (const std::size_t k : Aprendizados::Alvos::OsMaisPerto(Centro(), onde, alcance, quantos)) {
            perto.push_back(visiveis[k]);
        }
        return perto;
    }

    std::vector<const BossProjectile*> Campo::Perigos() const {
        std::vector<const BossProjectile*> perigos;
        if (ProjectileManager* gerente = batalha.GerenteDeProjeteis()) {
            for (const auto& p : gerente->GetBossProjectiles()) {
                if (!p || p->GetState() != ActorState::Active) continue;
                if (Aprendizados::Alvos::Perigo(MarcasDe(*p))) perigos.push_back(p.get());
            }
        }
        return perigos;
    }

    bool Campo::EmZona(const Vector2 onde, const float em) const {
        const ZonasEmCampo* zonas = batalha.Zonas();
        return zonas && zonas->Perigosa(onde, em);
    }

    bool Campo::MinhaNoAr(const PlayerProjectile* duvida) const {
        return duvida && duvida->GetState() == ActorState::Active && duvida->Dono() == &aluno;
    }

    bool Campo::ContaParaSeguir(const PlayerProjectile& duvida) const {
        return !duvida.Extra() || DoLote(duvida.Id());
    }

    void PassoDoProfessor::Medir(const Boss* professor, const float deltaTime) {
        if (professor != mProfessor) {
            mProfessor = professor;
            mTemUltimo = false;
            mVelocidade = Vector2::Zero;
        }
        if (!professor || deltaTime <= 0.0f) return;
        const Vector2 agora = CentroDe(*professor);
        if (mTemUltimo) mVelocidade = Aprendizados::Predicao::Media(mVelocidade, agora - mUltimo, deltaTime);
        mUltimo = agora;
        mTemUltimo = true;
    }

    Boss* Campo::ProfessorMaisPerto(const Vector2 onde) const {
        Boss* melhor = nullptr;
        float perto = 0.0f;
        for (Boss* corpo : batalha.Corpos()) {
            if (!corpo || corpo->GetState() != ActorState::Active) continue;
            const float d = (corpo->GetPosition() - onde).LengthSq();
            if (!melhor || d < perto) {
                melhor = corpo;
                perto = d;
            }
        }
        return melhor;
    }

    std::optional<Vector2> Campo::CentroDoProfessor(const Vector2 maisPertoDe) const {
        const Boss* professor = ProfessorMaisPerto(maisPertoDe);
        if (!professor) return std::nullopt;
        return CentroDe(*professor);
    }

    Vector2 Campo::RumoAoProfessor(const Vector2 de) const {
        const std::optional<Vector2> professor = CentroDoProfessor(de);
        Vector2 rumo = professor ? *professor - de : Vector2(0.0f, -1.0f);
        if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
        rumo.Normalize();
        return rumo;
    }

    std::optional<Vector2> Campo::Acertar(const Vector2 de, const int quantas) const {
        const std::optional<Vector2> professor = CentroDoProfessor(de);
        for (int k = 0; professor && k < quantas; ++k) aluno.DispararExtra(*professor, Vector2(0.0f, -1.0f));
        return professor;
    }

    void Campo::Tocar(const std::string& som, const int volume) const {
        auto* audio = batalha.GetGame() ? batalha.GetGame()->GetAudio() : nullptr;
        if (!audio) return;
        const auto toque = audio->PlaySound(som, false);
        if (volume >= 0) audio->SetSoundVolume(toque, volume);
    }

    Aprendizados::Recarga Campo::AteGastar() const {
        return {false, aluno.PodeGastarPontoExtra() ? 1.0f : DaProximaEstrela()};
    }

    std::optional<float> Campo::OndaDoGasto() {
        const float soma = std::exchange(mOnda, 0.0f);
        return soma > 0.0f ? std::optional<float>(soma) : std::nullopt;
    }

    const Aprendizados::Andares& Campo::Andares(const Lado lado) const {
        return lado == Lado::EmCima ? mEmCima : lado == Lado::AEsquerda ? mAEsquerda : mADireita;
    }

    Campo::Reserva Campo::Reservar(const Lado lado, const float largura, const float altura, const Vez vez) {
        // Em cima, as fileiras se empilham na altura; de um lado, na largura.
        const int andar = lado == Lado::EmCima    ? mEmCima.Reservar(largura, altura, vez)
                          : lado == Lado::AEsquerda ? mAEsquerda.Reservar(altura, largura, vez)
                                                    : mADireita.Reservar(altura, largura, vez);
        mReservas.push_back({lado, andar});
        return mReservas.back();
    }

    std::optional<Vector2> Campo::Onde(const Reserva& reserva) const {
        const auto lugar = Andares(reserva.lado).Onde(reserva.andar);
        if (!lugar) return std::nullopt;
        switch (reserva.lado) {
            case Lado::AEsquerda: return Centro() - Vector2(lugar->pe, 0.0f);
            case Lado::ADireita: return Centro() + Vector2(lugar->pe, 0.0f);
            case Lado::EmCima: break;
        }
        return Centro() + Vector2(lugar->meio, -lugar->pe);
    }

    void Campo::Livrar(const Lado lado, const float ate) {
        switch (lado) {
            case Lado::EmCima:
                mEmCima.Livrar(ate);
                mProprios.push_back({Vector2(-0.5f * kFileira, -ate), Vector2(0.5f * kFileira, 0.0f)});
                return;
            case Lado::AEsquerda:
                mAEsquerda.Livrar(ate);
                mProprios.push_back({Vector2(-ate, -kEmCima), Vector2(0.0f, kEmBaixo)});
                return;
            case Lado::ADireita:
                mADireita.Livrar(ate);
                mProprios.push_back({Vector2(0.0f, -kEmCima), Vector2(ate, kEmBaixo)});
                return;
        }
    }

    void Campo::EmVolta(const float raio) {
        mProprios.push_back({Vector2(-raio, -raio), Vector2(raio, raio)});
        if (raio > EstrelasDoBolso::kAte) return;
        for (Aprendizados::Andares* lado : {&mEmCima, &mAEsquerda, &mADireita}) lado->Livrar(raio + kDaFigura);
    }

    void Campo::DesenhaLonge() {
        constexpr float kSemFim = std::numeric_limits<float>::infinity();
        mProprios.push_back({Vector2(-kSemFim, -kSemFim), Vector2(kSemFim, kSemFim)});
    }

    std::optional<Aprendizados::DesenhosPresos::Traco> Campo::Ocupa(const Reserva& reserva) const {
        const auto lugar = Andares(reserva.lado).Onde(reserva.andar);
        if (!lugar) return std::nullopt;
        const float ate = lugar->pe + lugar->altura;
        switch (reserva.lado) {
            case Lado::AEsquerda: return {{Vector2(-ate, -kEmCima), Vector2(-lugar->pe, kEmBaixo)}};
            case Lado::ADireita: return {{Vector2(lugar->pe, -kEmCima), Vector2(ate, kEmBaixo)}};
            case Lado::EmCima: break;
        }
        const float metade = 0.5f * lugar->largura;
        return {{Vector2(lugar->meio - metade, -ate), Vector2(lugar->meio + metade, -lugar->pe)}};
    }

    std::optional<float> Campo::AcimaDoAluno(const LinhaDeCarimbo& linha, const void* quem) {
        float acima = mEmCima.Topo() + kFolga;
        if (linha.daConexao) {
            // Uma linha alem das tomadas: a peca que a conexao faz agir bate o carimbo dela logo depois.
            const int tomadas = std::min(mEmCima.Linhas(mRelogio) + 1, static_cast<int>(Aprendizados::Andares::kLinhas));
            acima += kEntreLinhas * static_cast<float>(tomadas);
        }
        const std::optional<int> k = (linha.daConexao ? mNomesDasConexoes : mEmCima).Linha(quem, mRelogio, Carimbo::kVida);
        if (!k) return std::nullopt;
        return std::max(acima, linha.aoMenos) + kEntreLinhas * static_cast<float>(*k);
    }

    // ---- O carimbo ----

    Carimbo::Carimbo(Campo& campo) : mTexto(campo.Texto(18, 160, true)) {}

    void Carimbo::Bater(const std::string& texto, const Campo::LinhaDeCarimbo& linha, const SDL_Color cor) {
        if (const std::optional<float> acima = linha.campo->AcimaDoAluno(linha, this)) {
            Bater(texto, *linha.campo, *acima, cor);
            return;
        }
        mIdade = -1.0f;
        mTexto->SetIsVisible(false);
    }

    void Carimbo::Bater(const std::string& texto, const Campo& campo, const float acima, const SDL_Color cor) {
        const Vector2 dele(0.0f, -acima);
        Bater(texto, campo.Centro() + dele, cor);
        mCampo = &campo;
        mOnde = dele;
    }

    void Carimbo::Bater(const std::string& texto, const Vector2& onde, const SDL_Color cor) {
        mTexto->SetText(texto);
        mTexto->SetColor(ParaVector3(cor));
        mTexto->SetIsVisible(true);
        mCampo = nullptr;
        mOnde = onde;
        mIdade = 0.0f;
        mTexto->GetOwner()->SetPosition(onde);
    }

    void Carimbo::Andar(const float deltaTime) {
        if (mIdade < 0.0f) return;
        mIdade += deltaTime;
        if (mIdade >= kVida) {
            mIdade = -1.0f;
            mTexto->SetIsVisible(false);
            return;
        }
        // Pula: sobe depressa, quica de leve e para.
        const float u = mIdade / kVida;
        const float pulo = 22.0f * (1.0f - (1.0f - u) * (1.0f - u)) + 6.0f * Math::Sin(Math::Pi * std::min(1.0f, u * 3.0f));
        const Vector2 onde = mCampo ? mCampo->Centro() + mOnde : mOnde;
        mTexto->GetOwner()->SetPosition(onde - Vector2(0.0f, pulo));
    }

    // ---- O relogio do poder e as alavancas ----

    void Poder::AgirAgora(Campo& /*campo*/) {
        if (SeuRitmo()) mRelogio.pular = true;
    }

    void Poder::Encher(Campo& /*campo*/, const float fracao) {
        if (SeuRitmo()) mRelogio.encher += fracao;
    }

    bool Poder::CabeMais(const Campo& campo) const {
        const Aprendizados::Recarga barra = Recarga(campo);
        return !barra.agindo && barra.cheia < 1.0f;
    }

    int Poder::Vezes() const {
        const Aprendizados::Ritmo* ritmo = SeuRitmo();
        return ritmo ? ritmo->Vezes(mRelogio.t) : mVezes;
    }

    // ---- Os poderes ----

    std::unique_ptr<Poder> Criar(const Aprendizados::Id id, Campo& campo, const Aprendizados::Caderno& caderno) {
        switch (id) {
            case Aprendizados::Id::ArvoreDeBusca: return CriarArvoreDeBusca(campo);
            case Aprendizados::Id::Overclock:     return CriarOverclock(campo);
            case Aprendizados::Id::Agentes:       return CriarAgentes(campo);
            case Aprendizados::Id::Retropropagacao: return CriarRetropropagacao(campo);
            case Aprendizados::Id::Neuronio:      return CriarNeuronio(campo);
            case Aprendizados::Id::Guardrails:    return CriarGuardrails(campo);
            case Aprendizados::Id::Alucinacao:    return CriarAlucinacao(campo);
            case Aprendizados::Id::Snapshot:      return CriarSnapshot(campo);
            case Aprendizados::Id::Swap:          return CriarSwap(campo);
            case Aprendizados::Id::Chmod:         return CriarChmod(campo);
            case Aprendizados::Id::Kill9:         return CriarKill9(campo);
            case Aprendizados::Id::RoundRobin:    return CriarRoundRobin(campo);
            case Aprendizados::Id::Select:       return CriarSelect(campo);
            case Aprendizados::Id::OrderBy:      return CriarOrderBy(campo);
            case Aprendizados::Id::Rollback:     return CriarRollback(campo);
            case Aprendizados::Id::Distinct:     return CriarDistinct(campo);
            case Aprendizados::Id::Limit:        return CriarLimit(campo);
            case Aprendizados::Id::Avl:          return CriarAvl(campo);
            case Aprendizados::Id::Lista:        return CriarLista(campo);
            case Aprendizados::Id::Heap:         return CriarHeap(campo);
            case Aprendizados::Id::Pilha:        return CriarPilha(campo);
            case Aprendizados::Id::Pipeline:     return CriarPipeline(campo);
            case Aprendizados::Id::Predicao:     return CriarPredicao(campo);
            case Aprendizados::Id::Ecc:          return CriarEcc(campo);
            case Aprendizados::Id::Hlt:          return CriarHlt(campo);
            case Aprendizados::Id::Turing:       return CriarTuring(campo);
            case Aprendizados::Id::Kleene:       return CriarKleene(campo);
            case Aprendizados::Id::NaoDeterminismo: return CriarNaoDeterminismo(campo);
            case Aprendizados::Id::Rejeita:      return CriarRejeita(campo);
            case Aprendizados::Id::EstadoMorto:  return CriarEstadoMorto(campo);
            case Aprendizados::Id::Divisao:       return CriarDivisao(campo);
            case Aprendizados::Id::Guloso:        return CriarGuloso(campo);
            case Aprendizados::Id::FechoConvexo:  return CriarFechoConvexo(campo);
            case Aprendizados::Id::NRainhas:      return CriarNRainhas(campo);
            case Aprendizados::Id::Particao:      return CriarParticao(campo);
            case Aprendizados::Id::Css:           return CriarCss(campo);
            case Aprendizados::Id::Promise:       return CriarPromise(campo);
            case Aprendizados::Id::Bolha:         return CriarBolha(campo);
            case Aprendizados::Id::NaoEncontrado: return CriarNaoEncontrado(campo);
            case Aprendizados::Id::Redirecionado: return CriarRedirecionado(campo);
            case Aprendizados::Id::Preguicosa:    return CriarPreguicosa(campo);
            case Aprendizados::Id::DuckTyping:    return CriarDuckTyping(campo);
            case Aprendizados::Id::TryCatch:      return CriarTryCatch(campo);
            case Aprendizados::Id::ColetorDeLixo: return CriarColetorDeLixo(campo);
            case Aprendizados::Id::Escopo:        return CriarEscopo(campo);
            case Aprendizados::Id::Return:        return CriarReturn(campo);
            case Aprendizados::Id::Ponteiro:      return CriarPonteiro(campo);
            case Aprendizados::Id::Malloc:        return CriarMalloc(campo);
            case Aprendizados::Id::Breakpoint:    return CriarBreakpoint(campo);
            case Aprendizados::Id::ErroDeCompilacao: return CriarErroDeCompilacao(campo);
            case Aprendizados::Id::Fork:          return CriarFork(campo);
            case Aprendizados::Id::Rpc:           return CriarRpc(campo);
            case Aprendizados::Id::Deadlock:      return CriarDeadlock(campo);
            case Aprendizados::Id::CondicaoDeCorrida: return CriarCondicaoDeCorrida(campo);
            case Aprendizados::Id::Semaforo:      return CriarSemaforo(campo);
            case Aprendizados::Id::Regressao:     return CriarRegressao(campo);
            case Aprendizados::Id::Correlacao:    return CriarCorrelacao(campo);
            case Aprendizados::Id::Outlier:       return CriarOutlier(campo);
            case Aprendizados::Id::KMedias:       return CriarKMedias(campo);
            case Aprendizados::Id::Histograma:    return CriarHistograma(campo);
            case Aprendizados::Id::Observer:      return CriarObserver(campo);
            case Aprendizados::Id::BalaDePrata:   return CriarBalaDePrata(campo);
            case Aprendizados::Id::CasoDeBorda:   return CriarCasoDeBorda(campo);
            case Aprendizados::Id::Testes:        return CriarTestes(campo);
            case Aprendizados::Id::Kanban:        return CriarKanban(campo);
            case Aprendizados::Id::Compilacao:   return CriarCompilacao(campo, caderno);
            case Aprendizados::Id::OffByOne:     return CriarOffByOne(campo);
            case Aprendizados::Id::Redundancia:  return CriarRedundancia(campo);
            case Aprendizados::Id::Interrupcao:  return CriarInterrupcao(campo);
            case Aprendizados::Id::Trigger:       return CriarTrigger(campo);
            case Aprendizados::Id::VetorDinamico: return CriarVetorDinamico(campo);
            case Aprendizados::Id::Dma:           return CriarDma(campo, caderno.Tem(Aprendizados::Id::Overflow));
            case Aprendizados::Id::Bombeamento:   return CriarBombeamento(campo);
            case Aprendizados::Id::Mochila:       return CriarMochila(campo);
            case Aprendizados::Id::LocalStorage:  return CriarLocalStorage(campo);
            case Aprendizados::Id::Sobrecarga:    return CriarSobrecarga(campo);
            case Aprendizados::Id::Acumulador:    return CriarAcumulador(campo);
            case Aprendizados::Id::Produtor:      return CriarProdutor(campo);
            case Aprendizados::Id::Reforco:       return CriarReforco(campo);
            case Aprendizados::Id::Bootstrap:     return CriarBootstrap(campo);
            case Aprendizados::Id::EntregaContinua: return CriarEntregaContinua(campo);
            case Aprendizados::Id::Overcommit:    return CriarOvercommit(campo);
            case Aprendizados::Id::Overflow:      return CriarOverflow(campo);
            case Aprendizados::Id::Join:          return CriarJoin(campo);
            case Aprendizados::Id::Recursao:      return CriarRecursao(campo);
            case Aprendizados::Id::Simd:          return CriarSimd(campo);
            case Aprendizados::Id::PalavraVazia:  return CriarPalavraVazia(campo);
            case Aprendizados::Id::BuscaBinaria:  return CriarBuscaBinaria(campo);
            case Aprendizados::Id::Polling:       return CriarPolling(campo);
            case Aprendizados::Id::Gerador:       return CriarGerador(campo);
            case Aprendizados::Id::While:         return CriarWhile(campo);
            case Aprendizados::Id::Mutex:         return CriarMutex(campo);
            case Aprendizados::Id::Lote:          return CriarLote(campo);
            case Aprendizados::Id::Amostragem:    return CriarAmostragem(campo);
            case Aprendizados::Id::CodeFreeze:    return CriarCodeFreeze(campo);
            case Aprendizados::Id::Sleep:         return CriarSleep(campo);
            case Aprendizados::Id::ModoKernel:    return CriarModoKernel(campo);
        }
        return nullptr;
    }

    // ---- Os tracos ----

    SDL_Color ComAlfa(SDL_Color c, const float alfa) {
        c.a = static_cast<Uint8>(std::clamp(static_cast<float>(c.a) * alfa, 0.0f, 255.0f));
        return c;
    }

    void Circulo(DrawLinhasComponent& l, const Vector2 centro, const float raio, const SDL_Color cor, const int lados) {
        for (int k = 0; k < lados; ++k) {
            const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
            const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
            l.Acrescentar(centro + Vector2(Math::Cos(a0), Math::Sin(a0)) * raio,
                          centro + Vector2(Math::Cos(a1), Math::Sin(a1)) * raio, cor);
        }
    }

    void Retangulo(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const SDL_Color cor) {
        l.Acrescentar(de, Vector2(ate.x, de.y), cor);
        l.Acrescentar(Vector2(ate.x, de.y), ate, cor);
        l.Acrescentar(ate, Vector2(de.x, ate.y), cor);
        l.Acrescentar(Vector2(de.x, ate.y), de, cor);
    }

    void Grossa(DrawLinhasComponent& l, const Vector2 a, const Vector2 b, const float largura, const SDL_Color cor) {
        const Vector2 ao = b - a;
        const float comprimento = ao.Length();
        if (comprimento < 0.5f) return;
        const Vector2 lado = Vector2(-ao.y, ao.x) * (0.5f * largura / comprimento);
        l.Triangulo(a - lado, a + lado, b + lado, cor);
        l.Triangulo(a - lado, b + lado, b - lado, cor);
        // A linha do meio: e dela o brilho (DrawLinhasComponent::DefinirPixels).
        l.Acrescentar(a, b, cor);
    }

    void Tracejado(DrawLinhasComponent& l, const Vector2 a, const Vector2 b, const float traco, const float fase,
                   const float largura, const SDL_Color cor) {
        Vector2 rumo = b - a;
        const float comprimento = rumo.Length();
        if (comprimento < 1.0f) return;
        rumo = rumo * (1.0f / comprimento);
        const float passo = 2.0f * traco;
        for (float s = std::fmod(fase, passo) - passo; s < comprimento; s += passo) {
            const float de = std::max(0.0f, s);
            const float ate = std::min(comprimento, s + traco);
            if (ate > de) Grossa(l, a + rumo * de, a + rumo * ate, largura, cor);
        }
    }

    void PontaDeSeta(DrawLinhasComponent& l, const Vector2 ponta, const Vector2 rumo, const float tamanho,
                     const SDL_Color cor) {
        const Vector2 lado(-rumo.y, rumo.x);
        const Vector2 base = ponta - rumo * tamanho;
        const Vector2 a = base + lado * (0.55f * tamanho);
        const Vector2 b = base - lado * (0.55f * tamanho);
        l.Triangulo(ponta, a, b, cor);
        l.Acrescentar(a, ponta, cor);
        l.Acrescentar(ponta, b, cor);
        l.Acrescentar(b, a, cor);
    }

    void Disco(DrawLinhasComponent& l, const Vector2 centro, const float raio, const SDL_Color cor) {
        constexpr int kLados = 16;
        Vector2 antes = centro + Vector2(raio, 0.0f);
        for (int k = 1; k <= kLados; ++k) {
            const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
            const Vector2 agora = centro + Vector2(Math::Cos(a), Math::Sin(a)) * raio;
            l.Triangulo(centro, antes, agora, cor);
            antes = agora;
        }
    }

    void Estrela(DrawLinhasComponent& l, const Vector2 centro, const float raio, const SDL_Color cor, const bool cheia) {
        // Uma ponta e um canto de dentro, oito vezes: a forma da classe (Aprendizados::Sinais).
        Vector2 antes = centro + Vector2(raio, 0.0f);
        for (int k = 1; k <= 8; ++k) {
            const float a = 0.25f * Math::Pi * static_cast<float>(k);
            const float r = k % 2 == 0 ? raio : 0.4f * raio;
            const Vector2 agora = centro + Vector2(Math::Cos(a), Math::Sin(a)) * r;
            if (cheia) l.Triangulo(centro, antes, agora, cor);
            l.Acrescentar(antes, agora, cor);
            antes = agora;
        }
    }

    void Xis(DrawLinhasComponent& l, const Vector2 centro, const float meio, const SDL_Color cor) {
        constexpr float kLargura = 3.0f;
        Grossa(l, centro + Vector2(-meio, -meio), centro + Vector2(meio, meio), kLargura, cor);
        Grossa(l, centro + Vector2(-meio, meio), centro + Vector2(meio, -meio), kLargura, cor);
    }

    void Clarao(DrawLinhasComponent& l, const Vector2 centro, const float raio, const float u, const SDL_Color cor) {
        if (u < 0.0f || u >= 1.0f) return;
        const float abre = 1.0f - (1.0f - u) * (1.0f - u);
        l.Clarear(centro, raio * (0.6f + 0.6f * abre), ComAlfa(cor, Conforto::Clarao(0.6f * (1.0f - u) * (1.0f - u))));
        Circulo(l, centro, raio * (0.3f + 0.7f * abre), ComAlfa(cor, 1.0f - u * u), 32);
    }

    void OndaQuadrada(DrawLinhasComponent& l, const float x0, const float x1, const float y, const float meio,
                      const float altura, const float fase, const SDL_Color cor) {
        if (meio <= 0.5f || x1 <= x0) return;
        float desloc = std::fmod(fase, 2.0f * meio);
        if (desloc < 0.0f) desloc += 2.0f * meio;
        float borda = x0 - desloc;
        int k = 0;
        while (borda < x1) {
            const float yNivel = (k % 2 == 0) ? y - altura / 2.0f : y + altura / 2.0f;
            const float a = std::max(borda, x0);
            const float b = std::min(borda + meio, x1);
            if (b > a) l.Acrescentar(Vector2(a, yNivel), Vector2(b, yNivel), cor);
            const float proxima = borda + meio;
            if (proxima > x0 && proxima < x1) {
                l.Acrescentar(Vector2(proxima, y - altura / 2.0f), Vector2(proxima, y + altura / 2.0f), cor);
            }
            borda = proxima;
            ++k;
        }
    }

    void Contorno(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        Circulo(l, c + Vector2(0.0f, -9.0f), 6.0f, cor, 10);
        l.Acrescentar(c + Vector2(-6.0f, -1.0f), c + Vector2(6.0f, -1.0f), cor);
        l.Acrescentar(c + Vector2(-6.0f, -1.0f), c + Vector2(-10.0f, 15.0f), cor);
        l.Acrescentar(c + Vector2(6.0f, -1.0f), c + Vector2(10.0f, 15.0f), cor);
        l.Acrescentar(c + Vector2(-10.0f, 15.0f), c + Vector2(10.0f, 15.0f), cor);
    }
}
