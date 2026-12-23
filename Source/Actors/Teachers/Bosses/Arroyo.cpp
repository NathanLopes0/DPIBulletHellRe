//
// O chefe da INF 332 - Projeto e Analise de Algoritmos.
//

#include "Arroyo.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "BossesProjectiles/BossProjectile.h"

namespace {
    /// Comeca e termina devagar: o passo que o olho acompanha.
    float Suave(const float u) {
        const float v = std::clamp(u, 0.0f, 1.0f);
        return v * v * (3.0f - 2.0f * v);
    }

    Vector2 Entre(const Vector2& a, const Vector2& b, const float u) {
        return a + (b - a) * u;
    }
}

Arroyo::Arroyo(Scene* scene) : Boss(scene) {
}

void Arroyo::SortearALuta() {
    mLutaSorteada = true;
    const Dificuldade::Nivel n = NivelDeDificuldade();
    mDegrauDaTorre = Hanoi::DegrauDo(n);
    mDegrauDosParadigmas = Paradigmas::DegrauDo(n);
    mDegrauDasRainhas = Rainhas::DegrauDo(n);
    mDegrauDoCaixeiro = Caixeiro::DegrauDo(n);

    // A tecnica e o tabuleiro sao da luta, e o quadro os mostra desde o comeco da fase.
    Variacao::Sorteio tecnica = SorteioDaFase(std::string(Paradigmas::kFase) + "#tecnica");
    mTecnica = Paradigmas::Sortear(tecnica);
    Variacao::Sorteio tabuleiro = SorteioDaFase(std::string(Rainhas::kFase) + "#tamanho");
    mTamanho = Rainhas::SortearTamanho(tabuleiro);

    const std::string daTecnica = Paradigmas::Titulo(mTecnica);
    RegistrarAnuncio(Paradigmas::kFase, daTecnica);
    RegistrarTitulo(Paradigmas::kFase, daTecnica);
    const std::string dasRainhas = "Backtracking: " + std::to_string(mTamanho) + " rainhas";
    RegistrarAnuncio(Rainhas::kFase, dasRainhas);
    RegistrarTitulo(Rainhas::kFase, dasRainhas);
}

Variacao::Sorteio Arroyo::SorteioDaVez(const char* fase) const {
    return SorteioDaFase(std::string(fase) + "#" + std::to_string(mVez));
}

// ---- O que as fases dividem ----

BossProjectile* Arroyo::Um(const char* gatilho, const Vector2 onde, const std::string& cara, const float escala,
                           const std::optional<Vector2> velocidade) {
    std::optional<float> centro, rapidez;
    if (velocidade) {
        centro = Math::ToDegrees(Math::Atan2(velocidade->y, velocidade->x));
        rapidez = velocidade->Length();
    }
    const auto criados = DispararEm(gatilho, onde, 1, centro, 0.0f, rapidez);
    if (criados.empty()) return nullptr;
    BossProjectile* p = criados.front();
    for (size_t i = 1; i < criados.size(); ++i) criados[i]->Kill();
    p->SetPosition(onde);
    p->SetScale(escala);
    if (!cara.empty()) {
        if (auto* anim = p->GetComponent<DrawAnimatedComponent>()) anim->SetAnimation(cara);
    }
    return p;
}

float Arroyo::AnguloAteOAluno(const Vector2 de) const {
    const Vector2 d = PosicaoDoAluno() - de;
    return Math::ToDegrees(Math::Atan2(d.y, d.x));
}

void Arroyo::LequeNoAluno(const char* gatilho, const Vector2 de, const int quantos) {
    if (quantos <= 0) return;
    DispararEm(gatilho, de, quantos, AnguloAteOAluno(de), std::min(110.0f, 15.0f * static_cast<float>(quantos - 1)));
}

void Arroyo::Grossa(const Vector2 de, const Vector2 ate, const SDL_Color cor) {
    const Vector2 d = ate - de;
    const Vector2 lado = std::fabs(d.x) > std::fabs(d.y) ? Vector2(0.0f, 1.0f) : Vector2(1.0f, 0.0f);
    Linha(de, ate, cor);
    Linha(de + lado, ate + lado, cor);
    Linha(de - lado, ate - lado, cor);
}

float Arroyo::AlturaDoProfessor() const {
    return Campo().y + 62.0f;
}

std::optional<Vector2> Arroyo::AlvoDoMovimento() const {
    return mAlvo;
}

void Arroyo::Desmontar() {
    DesmontarTorre();
    DesmontarParadigmas();
    DesmontarRainhas();
    DesmontarCaixeiro();
    mComecou = false;
    if (mLinhas) mLinhas->Limpar();
    mAlvo.reset();
}

void Arroyo::AoTerminarABatalha() {
    Desmontar();
}

void Arroyo::OnDerrubou(BossProjectile* qual) {
    // So conta do disco no ar se derruba (a de pilha e cenario, blindada): o buraco fica ate ele pousar.
    for (size_t d = 0; d < mContas.size() && d < mLascadas.size(); ++d) {
        auto& contas = mContas[d];
        for (size_t j = 0; j < contas.size(); ++j) {
            if (contas[j] != qual) continue;
            contas[j] = nullptr;
            if (j < mLascadas[d].size()) mLascadas[d][j] = true;
            return;
        }
    }
}

void Arroyo::OnUpdate(const float deltaTime) {
    if (!mLutaSorteada && !EhClone()) SortearALuta();
    Boss::OnUpdate(deltaTime);
    if (EhClone()) return;

    const auto* fsm = GetComponent<FSMComponent>();
    const std::string fase = fsm ? fsm->GetStateName() : std::string();
    const float t = fsm ? fsm->GetStateTime() : 0.0f;
    if (fase != mFase) {
        Desmontar();
        // A volta depois do exame: as provas recomecam, com outros sorteios.
        if (fase == Hanoi::kFase && !mFase.empty()) ++mVez;
        mFase = fase;
    }
    if (!mLinhas && mScene) {
        auto ator = std::make_unique<Actor>(mScene);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdemDasLinhas);
        mScene->AddActor(std::move(ator));
    }
    if (mLinhas) mLinhas->Limpar();

    if (fase == Hanoi::kFase) AtualizarTorre(t);
    else if (fase == Paradigmas::kFase) AtualizarParadigmas(t);
    else if (fase == Rainhas::kFase) AtualizarRainhas(t);
    else if (fase == Caixeiro::kFase) AtualizarCaixeiro(t, deltaTime);
}

// ---- Fase 1: as Torres de Hanoi ----

float Arroyo::XDoPino(const int pino) const {
    return Hanoi::XDoPino(pino, mPalco.esquerda, mPalco.largura);
}

Vector2 Arroyo::EmRepouso(const int disco) const {
    const int pino = Hanoi::PinoDo(mTorres, disco);
    if (pino < 0) return Vector2(XDoPino(1), mPalco.base);
    const auto& pilha = mTorres[static_cast<size_t>(pino)];
    const auto altura = static_cast<int>(std::find(pilha.begin(), pilha.end(), disco) - pilha.begin());
    return Vector2(XDoPino(pino), Hanoi::YNaAltura(altura, mPalco.base));
}

void Arroyo::PorODisco(const int disco, const Vector2 centro, const bool voando) {
    if (disco < 1 || disco > static_cast<int>(mContas.size())) return;
    auto& contas = mContas[static_cast<size_t>(disco - 1)];
    contas.resize(static_cast<size_t>(Hanoi::Contas(disco)), nullptr);
    mLascadas.resize(mContas.size());
    auto& lascadas = mLascadas[static_cast<size_t>(disco - 1)];
    lascadas.resize(contas.size(), false);
    // O disco que pousou volta inteiro.
    if (!voando) std::fill(lascadas.begin(), lascadas.end(), false);
    const std::string cor = std::to_string(disco);
    for (int j = 0; j < Hanoi::Contas(disco); ++j) {
        const Vector2 onde(Hanoi::XDaConta(j, disco, centro.x), centro.y);
        BossProjectile*& conta = contas[static_cast<size_t>(j)];
        if (lascadas[static_cast<size_t>(j)]) continue;
        if (Vivo(conta)) {
            conta->SetPosition(onde);
        } else {
            // As pontas arredondadas, o numero no meio: o disco se le como um disco.
            const char* parte = j == 0 ? "E" : (j == 2 * disco ? "D" : (j == disco ? "N" : "M"));
            conta = Um(Hanoi::kGatilhoDaConta, onde, parte + cor);
            if (!conta) continue;
            conta->DefinirCenario(true);
        }
        // So o disco no ar machuca, e aceso; o que esta na pilha e cenario, apagado - e tapa o tiro:
        // quem se esconde no pe da torre nao alcanca o professor.
        conta->DefinirEnfeite(!voando);
        conta->DefinirBlindado(!voando);
        if (auto* anim = conta->GetComponent<DrawAnimatedComponent>()) {
            if (voando) anim->SetColor(255, 255, 255);
            else anim->SetColor(kApagado, kApagado, kApagado);
        }
    }
}

void Arroyo::DesenharRota(const Hanoi::Rota& rota, const SDL_Color cor, const float cheio) {
    const float total = Hanoi::Comprimento(rota);
    float andado = 0.0f;
    const float ate = std::clamp(cheio, 0.0f, 1.0f) * total;
    for (size_t i = 1; i < rota.size(); ++i) {
        const Vector2 de = rota[i - 1];
        const Vector2 para = rota[i];
        const float lado = (para - de).Length();
        if (andado + lado <= ate) {
            Grossa(de, para, cor);
        } else if (andado >= ate) {
            Tracejada(de, para, cor, 6.0f);
        } else {
            const Vector2 meio = Entre(de, para, (ate - andado) / lado);
            Grossa(de, meio, cor);
            Tracejada(meio, para, cor, 6.0f);
        }
        andado += lado;
    }
}

void Arroyo::DesmontarTorre() {
    for (auto& contas : mContas) MatarTodos(contas);
    mContas.clear();
    mLascadas.clear();
    for (BossProjectile*& p : mRotulos) Matar(p);
    mPlano = Hanoi::Plano{};
    mRotas.clear();
    mInicios.clear();
    mAplicados = 0;
    mBateu = false;
    mQuandoBateu = -10.0f;
    mQuandoFicouPronta = -10.0f;
}

void Arroyo::AtualizarTorre(const float t) {
    using namespace Hanoi;
    if (!mComecou) {
        mComecou = true;
        Variacao::Sorteio plano = SorteioDaVez(kFase);
        mPlano = Planejar(plano, mDegrauDaTorre.discos, mDegrauDaTorre.chanceDeErro, 64);
        const SDL_FRect c = Campo();
        mPalco = PalcoDo(c.x, c.y, c.w, c.h, mPlano.discos);
        mRotas = Rotas(mPlano, mPalco);
        mInicios = Inicios(mPlano, mRotas, mDegrauDaTorre);
        mTorres = Inicio(mPlano.discos, mPlano.origem);
        mAplicados = 0;
        mBateu = false;
        mContas.assign(static_cast<size_t>(mPlano.discos), {});
        mLascadas.assign(static_cast<size_t>(mPlano.discos), {});
    }
    const float base = mPalco.base;
    const int lances = static_cast<int>(mPlano.lances.size());

    // O lance da vez e o ultimo que ja saiu; os de antes que ninguem viu pousar entram nas torres.
    int vez = -1;
    while (vez + 1 < lances && mInicios[static_cast<size_t>(vez + 1)] <= t) ++vez;
    while (mAplicados < vez) {
        Aplicar(mTorres, mPlano.lances[static_cast<size_t>(mAplicados)]);
        ++mAplicados;
        mBateu = false;
    }

    int noAr = 0;
    Vector2 ondeNoAr;
    if (vez >= 0 && mAplicados == vez) {
        const Lance& l = mPlano.lances[static_cast<size_t>(vez)];
        const Rota& rota = mRotas[static_cast<size_t>(vez)];
        const float ida = Ida(rota, mDegrauDaTorre);
        const float decorrido = t - mInicios[static_cast<size_t>(vez)];
        if (decorrido >= Duracao(l, ida)) {
            Aplicar(mTorres, l);
            ++mAplicados;
            mBateu = false;
            if (l.completou) {
                mQuandoFicouPronta = t;
                mOndeFicouPronta = l.para;
            }
        } else {
            noAr = l.disco;
            ondeNoAr = NaRota(rota, Avanco(l, decorrido, ida));
            // O erro: o disco maior chega em cima do menor, bate e volta pelo mesmo caminho.
            if (l.tipo == Tipo::Erro && decorrido >= ida && !mBateu) {
                mBateu = true;
                mQuandoBateu = t;
                mOndeBateu = rota.back();
            }
            DesenharRota(rota, l.tipo == Tipo::Erro ? kArcoErrado : kArcoCerto, 1.0f);
        }
    }

    // O aviso do proximo lance: o caminho aparece tracejado e vai se enchendo, as vezes com o disco
    // anterior ainda no ar; o disco sai quando ele enche.
    const int proximo = vez + 1;
    if (proximo < lances) {
        const float sai = mInicios[static_cast<size_t>(proximo)];
        if (t >= sai - mDegrauDaTorre.aviso) {
            const Lance& l = mPlano.lances[static_cast<size_t>(proximo)];
            DesenharRota(mRotas[static_cast<size_t>(proximo)], l.tipo == Tipo::Erro ? kArcoErrado : kArcoCerto,
                         1.0f - (sai - t) / mDegrauDaTorre.aviso);
        }
    }

    // A batida do erro, e a torre pronta: so desenho.
    if (t - mQuandoBateu < 0.45f) {
        const float r = 14.0f + 40.0f * (t - mQuandoBateu);
        Grossa(mOndeBateu + Vector2(-r, -r), mOndeBateu + Vector2(r, r), kArcoErrado);
        Grossa(mOndeBateu + Vector2(-r, r), mOndeBateu + Vector2(r, -r), kArcoErrado);
    }
    if (t - mQuandoFicouPronta < kTorrePronta) {
        const float u = (t - mQuandoFicouPronta) / kTorrePronta;
        const Vector2 meio(XDoPino(mOndeFicouPronta), base - kAlturaDoDisco * static_cast<float>(mPlano.discos) / 2.0f);
        Circulo(meio, MeiaLargura(mPlano.discos) + 10.0f + 60.0f * u, kCaminho);
    }

    // Os pinos, as bases e o nome de cada pino.
    const float alturaDoPino = kAlturaDoDisco * (static_cast<float>(mPlano.discos) + 0.7f);
    for (int p = 0; p < kPinos; ++p) {
        const float x = XDoPino(p);
        Grossa(Vector2(x, base), Vector2(x, base - alturaDoPino), kPino);
        Grossa(Vector2(x - MeiaLargura(mPlano.discos) - 14.0f, base + 2.0f),
               Vector2(x + MeiaLargura(mPlano.discos) + 14.0f, base + 2.0f), kPino);
        BossProjectile*& rotulo = mRotulos[static_cast<size_t>(p)];
        if (!Vivo(rotulo)) {
            rotulo = Um(kGatilhoDoPino, Vector2(x, base + 16.0f), "P" + NomeDoPino(p));
            if (rotulo) rotulo->DefinirEnfeite(true);
        }
    }

    // Os discos: o do lance no ar, e os outros nas pilhas.
    for (int d = 1; d <= mPlano.discos; ++d) PorODisco(d, d == noAr ? ondeNoAr : EmRepouso(d), d == noAr);

    // O professor fica em cima do pino para onde a torre vai (o do lance no ar, ou o do proximo): so
    // anda quando a torre muda de destino.
    const int daVez = std::clamp(mAplicados, 0, std::max(0, lances - 1));
    const int destino = lances > 0 ? mPlano.lances[static_cast<size_t>(daVez)].destino : 1;
    mAlvo = Vector2(XDoPino(destino), AlturaDoProfessor());
}

// ---- Fase 2: a tecnica sorteada ----

void Arroyo::DesmontarParadigmas() {
    for (BossProjectile*& p : mElementos) Matar(p);
    for (auto& linha : mCasas) MatarTodos(linha);
    mCasas.clear();
    mTrocoDaVez = -1;
    mMoedas.clear();
    mInicioDaOrdenacao = -1.0f;
    mNivelDaVez = -1;
    mTabelaDaVez = -1;
    mOrdemDosPares.clear();
    mLugarDaTabela = -1;
}

void Arroyo::AtualizarParadigmas(const float t) {
    if (!mComecou) {
        mComecou = true;
        mSorteioDosParadigmas = SorteioDaVez(Paradigmas::kFase);
    }
    switch (mTecnica) {
        case Paradigmas::Tecnica::Guloso: AtualizarGuloso(t); break;
        case Paradigmas::Tecnica::DivisaoEConquista: AtualizarQuicksort(t); break;
        case Paradigmas::Tecnica::Dinamica: AtualizarTabela(t); break;
    }
}

void Arroyo::AtualizarGuloso(const float t) {
    using namespace Paradigmas;
    const SDL_FRect campo = Campo();
    const int vez = std::min(kTrocos - 1, static_cast<int>(t / kDuracaoDoTroco));
    if (vez != mTrocoDaVez) {
        mTrocoDaVez = vez;
        mTroco = SortearTroco(mSorteioDosParadigmas, vez);
        mMoedas = Guloso(mTroco);
        mMoedaDaVez = 0;
        mProximaMoeda = static_cast<float>(vez) * kDuracaoDoTroco + kPrimeiraMoeda;
        mDesperdicioPago = false;
    }
    // O professor tambem e guloso: vai sempre para o melhor agora, em cima do aluno.
    const Vector2 aluno = PosicaoDoAluno();
    mAlvo = Vector2(std::clamp(aluno.x, campo.x + 80.0f, campo.x + campo.w - 80.0f), AlturaDoProfessor());

    if (mMoedaDaVez < mMoedas.size() && t >= mProximaMoeda) {
        const int valor = mMoedas[mMoedaDaVez++];
        mProximaMoeda += kEntreMoedas;
        // O caixa despeja o troco: cada moeda cai de um ponto do alto do campo, e corre para o aluno.
        const float margem = 60.0f;
        const Vector2 onde(campo.x + mSorteioDosParadigmas.Real(margem, campo.w - margem), campo.y + 24.0f);
        // A moeda grande e lenta; as pequenas, ligeiras.
        const float rapidez = mDegrauDosParadigmas.velocidadeDaMoeda * (valor >= 50 ? 0.8f : 1.0f);
        for (BossProjectile* m : DispararEm(kGatilhoDaMoeda, onde, 1, AnguloAteOAluno(onde), std::nullopt, rapidez)) {
            m->SetScale(EscalaDaMoeda(valor));
            if (auto* anim = m->GetComponent<DrawAnimatedComponent>()) anim->SetAnimation(CaraDaMoeda(valor));
        }
    }
    // O troco dado: se o guloso pagou moeda a mais que o otimo, o desperdicio estoura.
    if (!mDesperdicioPago && mMoedaDaVez >= mMoedas.size() && t >= mProximaMoeda + kAntesDoDesperdicio) {
        mDesperdicioPago = true;
        const int aMais = static_cast<int>(mMoedas.size()) - Otimo(mTroco);
        if (aMais > 0) DispararEm(kGatilhoDoDesperdicio, GetPosition() + Vector2(0.0f, 30.0f), 8 + 4 * aMais);
    }
}

Vector2 Arroyo::LugarDoValor(const int valor, const int nivel) const {
    using namespace Paradigmas;
    const SDL_FRect campo = Campo();
    const bool doInicio = nivel < 0 || mOrdenacao.niveis.empty();
    const auto& vetor = doInicio ? mOrdenacao.inicio
                                 : mOrdenacao.niveis[static_cast<size_t>(std::min<int>(nivel, static_cast<int>(mOrdenacao.niveis.size()) - 1))].depois;
    const int linha = doInicio ? 0
                               : mOrdenacao.niveis[static_cast<size_t>(std::min<int>(nivel, static_cast<int>(mOrdenacao.niveis.size()) - 1))].linha[static_cast<size_t>(valor - 1)];
    const auto casa = static_cast<int>(std::find(vetor.begin(), vetor.end(), valor) - vetor.begin());
    return Vector2(XDaCasa(casa, campo.x, campo.w), YDaLinha(linha, campo.y + 135.0f));
}

void Arroyo::AtualizarQuicksort(const float t) {
    using namespace Paradigmas;
    const SDL_FRect campo = Campo();
    if (mInicioDaOrdenacao < 0.0f) {
        mOrdenacao = Quicksort(mSorteioDosParadigmas, Embaralhado(mSorteioDosParadigmas));
        mInicioDaOrdenacao = t + 0.4f;
        mNivelDaVez = -1;
        for (BossProjectile*& p : mElementos) Matar(p);
    }
    const int niveis = static_cast<int>(mOrdenacao.niveis.size());
    const float porNivel = mDegrauDosParadigmas.porNivel;
    const float dt = t - mInicioDaOrdenacao;
    const int nivel = dt < 0.0f ? -1 : static_cast<int>(dt / porNivel);

    if (nivel != mNivelDaVez) {
        // O nivel que acabou: quem chegou ao lugar dele atira para baixo.
        if (mNivelDaVez >= 0 && mNivelDaVez < niveis) {
            for (const int v : mOrdenacao.niveis[static_cast<size_t>(mNivelDaVez)].finais) {
                DispararEm(kGatilhoDoLugar, LugarDoValor(v, mNivelDaVez) + Vector2(0.0f, 14.0f));
            }
        }
        mNivelDaVez = nivel;
        // O nivel que comeca: cada pivo sorteado atira as comparacoes da particao dele.
        if (nivel >= 0 && nivel < niveis) {
            const Nivel& nv = mOrdenacao.niveis[static_cast<size_t>(nivel)];
            for (size_t k = 0; k < nv.pivos.size(); ++k) {
                LequeNoAluno(kGatilhoDoPivo, LugarDoValor(nv.pivos[k], nivel - 1),
                             nv.comparacoes[k] + mDegrauDosParadigmas.tirosAMais);
            }
        }
    }

    // Onde cada valor esta: parado com o pivo aceso, e depois descendo para a linha de baixo.
    const float local = nivel >= 0 && nivel < niveis ? dt - static_cast<float>(nivel) * porNivel : 0.0f;
    const float u = Suave((local - kAcender) / std::max(0.05f, porNivel - kAcender));
    float somaDosPivos = 0.0f;
    int pivos = 0;
    for (int v = 1; v <= kElementos; ++v) {
        Vector2 onde;
        if (nivel < 0) {
            onde = LugarDoValor(v, -1);
        } else if (nivel >= niveis) {
            onde = LugarDoValor(v, niveis - 1);
        } else {
            const Vector2 de = LugarDoValor(v, nivel - 1);
            const Vector2 para = LugarDoValor(v, nivel);
            onde = local < kAcender ? de : Entre(de, para, u);
            if ((para - de).LengthSq() > 1.0f) Linha(de, onde, kGalho);
        }
        BossProjectile*& e = mElementos[static_cast<size_t>(v - 1)];
        if (Vivo(e)) e->SetPosition(onde);
        else e = Um(kGatilhoDoValor, onde, "V" + std::to_string(v));
    }
    if (nivel >= 0 && nivel < niveis) {
        for (const int pivo : mOrdenacao.niveis[static_cast<size_t>(nivel)].pivos) {
            const Vector2 p = LugarDoValor(pivo, local < kAcender ? nivel - 1 : nivel);
            if (local < kAcender) Circulo(p, 24.0f, kPivo, 24);
            somaDosPivos += p.x;
            ++pivos;
        }
    }

    // Ordenado: cada valor estoura no lugar, e vem outro vetor.
    if (nivel >= niveis && dt >= static_cast<float>(niveis) * porNivel + kOrdenado) {
        for (int v = 1; v <= kElementos; ++v) {
            DispararEm(kGatilhoDoDesperdicio, LugarDoValor(v, niveis - 1), 5);
            Matar(mElementos[static_cast<size_t>(v - 1)]);
        }
        mInicioDaOrdenacao = -1.0f;
    }

    const float x = pivos > 0 ? somaDosPivos / static_cast<float>(pivos) : campo.x + campo.w / 2.0f;
    mAlvo = Vector2(x, AlturaDoProfessor());
}

float Arroyo::TopoDaTabela() const {
    return Campo().y + 115.0f;
}

float Arroyo::FimDaTabela() const {
    using namespace Paradigmas;
    return mInicioDaTabela + mDegrauDosParadigmas.porOnda * static_cast<float>(mOndas.size()) + 0.3f +
           kPorCasaDoCaminho * static_cast<float>(mCaminho.size()) + kEntreTabelas;
}

void Arroyo::AtualizarTabela(const float t) {
    using namespace Paradigmas;
    const SDL_FRect campo = Campo();
    if (mTabelaDaVez < 0 || t >= FimDaTabela()) {
        for (auto& linha : mCasas) MatarTodos(linha);
        if (mOrdemDosPares.empty()) mOrdemDosPares = OrdemDosPares(mSorteioDosParadigmas);
        ++mTabelaDaVez;
        const Par& par = Pares()[static_cast<size_t>(mOrdemDosPares[static_cast<size_t>(mTabelaDaVez) % mOrdemDosPares.size()])];
        mPalavraA = par.a;
        mPalavraB = par.b;
        mTabela = Tabela(mPalavraA, mPalavraB);
        mOndas = Ondas(static_cast<int>(mPalavraA.size()), static_cast<int>(mPalavraB.size()));
        mCaminho = Caminho(mPalavraA, mPalavraB);
        mOndaDaVez = 0;
        mCasaDoCaminho = 0;
        mInicioDaTabela = mTabelaDaVez == 0 ? 0.3f : t;
        // A tabela muda de lugar a cada vez: quem fugiu da chuva da anterior nao fica a salvo.
        int lugar = mSorteioDosParadigmas.Inteiro(0, static_cast<int>(kLugaresDaTabela.size()) - 1);
        if (lugar == mLugarDaTabela) lugar = (lugar + mSorteioDosParadigmas.Inteiro(1, 2)) % static_cast<int>(kLugaresDaTabela.size());
        mLugarDaTabela = lugar;
        mCentroDaTabela = campo.x + campo.w * kLugaresDaTabela[static_cast<size_t>(lugar)];
        mXDaOnda = mCentroDaTabela;
        mCasas.assign(mPalavraA.size() + 1, std::vector<BossProjectile*>(mPalavraB.size() + 1, nullptr));
    }
    const int colunas = static_cast<int>(mPalavraB.size());
    const float topo = TopoDaTabela();
    auto lugar = [&](const int i, const int j) { return LugarDaCasa(i, j, colunas, mCentroDaTabela, topo); };

    // Uma onda por vez: cada casa calculada chove, e a que casou chove em leque no aluno.
    while (mOndaDaVez < mOndas.size() &&
           t >= mInicioDaTabela + mDegrauDosParadigmas.porOnda * static_cast<float>(mOndaDaVez)) {
        float soma = 0.0f;
        for (const auto& [i, j] : mOndas[mOndaDaVez]) {
            const Vector2 onde = lugar(i, j);
            soma += onde.x;
            const bool casou = Casou(mPalavraA, mPalavraB, i, j);
            if (casou) LequeNoAluno(kGatilhoDoCasou, onde + Vector2(0.0f, 14.0f), 3);
            else DispararEm(kGatilhoDaChuva, onde + Vector2(0.0f, 14.0f));
        }
        mXDaOnda = soma / static_cast<float>(std::max<size_t>(1, mOndas[mOndaDaVez].size()));
        ++mOndaDaVez;
    }
    // As casas ja calculadas (as que o Ponto Extra levou voltam).
    for (size_t w = 0; w < mOndaDaVez; ++w) {
        for (const auto& [i, j] : mOndas[w]) {
            BossProjectile*& casa = mCasas[static_cast<size_t>(i)][static_cast<size_t>(j)];
            if (Vivo(casa)) continue;
            const int valor = mTabela[static_cast<size_t>(i)][static_cast<size_t>(j)];
            casa = Um(kGatilhoDaCelula, lugar(i, j), CaraDaCasa(valor, Casou(mPalavraA, mPalavraB, i, j)));
            if (casa) casa->DefinirEnfeite(true);
        }
    }
    // Pronta a tabela, o caminho de volta acende a resposta, casa por casa, e cada uma estoura.
    const float fimDasOndas = mInicioDaTabela + mDegrauDosParadigmas.porOnda * static_cast<float>(mOndas.size()) + 0.3f;
    while (mOndaDaVez >= mOndas.size() && mCasaDoCaminho < mCaminho.size() &&
           t >= fimDasOndas + kPorCasaDoCaminho * static_cast<float>(mCasaDoCaminho)) {
        const auto [i, j] = mCaminho[mCasaDoCaminho++];
        if (BossProjectile* casa = mCasas[static_cast<size_t>(i)][static_cast<size_t>(j)]; Vivo(casa)) casa->SetScale(1.3f);
        DispararEm(kGatilhoDoCaminho, lugar(i, j));
    }
    for (size_t k = 1; k < mCasaDoCaminho; ++k) {
        Linha(lugar(mCaminho[k - 1].first, mCaminho[k - 1].second), lugar(mCaminho[k].first, mCaminho[k].second), kCaminho);
    }
    // Ao lado da tabela, do lado oposto ao da onda.
    const float metade = kLarguraDaCasa * static_cast<float>(colunas) / 2.0f;
    const float x = mCentroDaTabela + (mXDaOnda < mCentroDaTabela ? 1.0f : -1.0f) * (metade + 110.0f);
    mAlvo = Vector2(std::clamp(x, campo.x + 60.0f, campo.x + campo.w - 60.0f), AlturaDoProfessor());
}

// ---- Fase 3: as N rainhas ----

SDL_FRect Arroyo::Tabuleiro() const {
    const SDL_FRect c = Campo();
    return SDL_FRect{c.x + 14.0f, c.y + 100.0f, c.w - 28.0f, c.h - 108.0f};
}

Vector2 Arroyo::Casa(const int linha, const int coluna) const {
    const SDL_FRect b = Tabuleiro();
    return Rainhas::Lugar(linha, coluna, mTamanho, b.x, b.y, b.w, b.h);
}

void Arroyo::Pulso(const char* gatilho, const Vector2 de, const float velocidade) {
    const SDL_FRect b = Tabuleiro();
    const float n = static_cast<float>(mTamanho);
    for (const float a : Rainhas::Direcoes(b.w / n, b.h / n)) DispararEm(gatilho, de, 1, a, 0.0f, velocidade);
}

void Arroyo::LinhasDaRainha(const int linha, const int coluna, const SDL_Color cor, const bool tracejada) {
    const SDL_FRect b = Tabuleiro();
    const int n = mTamanho;
    const Vector2 meia(b.w / static_cast<float>(2 * n), b.h / static_cast<float>(2 * n));
    auto riscar = [&](const Vector2 de, const Vector2 ate) {
        if (tracejada) Tracejada(de, ate, cor, 10.0f);
        else Linha(de, ate, cor);
    };
    const Vector2 q = Casa(linha, coluna);
    riscar(Vector2(b.x, q.y), Vector2(b.x + b.w, q.y));
    riscar(Vector2(q.x, b.y), Vector2(q.x, b.y + b.h));
    // As diagonais, de borda a borda do tabuleiro.
    const int a1 = std::min(linha, coluna), b1 = std::min(n - 1 - linha, n - 1 - coluna);
    riscar(Casa(linha - a1, coluna - a1) - meia, Casa(linha + b1, coluna + b1) + meia);
    const int a2 = std::min(linha, n - 1 - coluna), b2 = std::min(n - 1 - linha, coluna);
    riscar(Casa(linha - a2, coluna + a2) + Vector2(meia.x, -meia.y), Casa(linha + b2, coluna - b2) + Vector2(-meia.x, meia.y));
}

void Arroyo::DesmontarRainhas() {
    for (Rainha& r : mRainhas) Matar(r.p);
    mRainhas.clear();
    mInicioDaProcura = -1.0f;
    mPassosFeitos = 0;
    mSolucaoAtirou = false;
}

void Arroyo::AtualizarRainhas(const float t) {
    using namespace Rainhas;
    const SDL_FRect campo = Campo();
    if (!mComecou) {
        mComecou = true;
        mSorteioDasRainhas = SorteioDaVez(kFase);
    }
    if (mInicioDaProcura < 0.0f) {
        const bool primeira = mRainhas.empty();
        mProcura = Sortear(mSorteioDasRainhas, mTamanho, kMinimoDePassos, kMaximoDePassos);
        mInicioDaProcura = primeira ? kPrimeiroPasso : t + 0.35f;
        mPassosFeitos = 0;
        mSolucaoAtirou = false;
        for (Rainha& r : mRainhas) Matar(r.p);
        mRainhas.assign(static_cast<size_t>(mTamanho), Rainha{});
    }
    const auto& passos = mProcura.passos;
    const float porPasso = mDegrauDasRainhas.porPasso;

    // Os passos que ja chegaram: a rainha posta aparece; a tirada some com um X de tiros.
    while (mPassosFeitos < static_cast<int>(passos.size()) &&
           t >= mInicioDaProcura + porPasso * static_cast<float>(mPassosFeitos)) {
        const Passo& p = passos[static_cast<size_t>(mPassosFeitos++)];
        Rainha& r = mRainhas[static_cast<size_t>(p.linha)];
        if (p.coloca) {
            Matar(r.p);
            r.p = Um(kGatilhoDaRainha, Casa(p.linha, p.coluna), "");
            if (r.p) r.p->DefinirEnfeite(true);
            r.coluna = p.coluna;
            r.nasceu = t;
            r.ultimoPulso = -1.0f;
            mUltimaColuna = p.coluna;
        } else {
            if (r.coluna >= 0) DispararEm(kGatilhoDaRetirada, Casa(p.linha, r.coluna));
            Matar(r.p);
            r.coluna = -1;
        }
    }

    // A solucao: depois do aviso da ultima rainha, todas atiram juntas; um tempo depois, a busca
    // recomeca com outra ordem.
    const bool achou = mPassosFeitos >= static_cast<int>(passos.size());
    const float ultimoPasso = mInicioDaProcura + porPasso * static_cast<float>(std::max<int>(0, static_cast<int>(passos.size()) - 1));
    if (achou && !mSolucaoAtirou && t >= ultimoPasso + mDegrauDasRainhas.aviso) {
        mSolucaoAtirou = true;
        for (int l = 0; l < mTamanho; ++l) {
            Rainha& r = mRainhas[static_cast<size_t>(l)];
            if (r.coluna < 0) continue;
            Pulso(kGatilhoDaSolucao, Casa(l, r.coluna), mDegrauDasRainhas.velocidade * kRapidezDaSolucao);
            r.ultimoPulso = t;
        }
    }
    if (achou && t >= ultimoPasso + mDegrauDasRainhas.aviso + kSolucaoNaTela) {
        for (Rainha& r : mRainhas) Matar(r.p);
        mInicioDaProcura = -1.0f;
        mRainhas.assign(static_cast<size_t>(mTamanho), Rainha{});
    }

    // As rainhas de pe: o Ponto Extra pode leva-las, e elas voltam; passado o aviso, atiram de tempos
    // em tempos pelas oito direcoes.
    for (int l = 0; l < static_cast<int>(mRainhas.size()); ++l) {
        Rainha& r = mRainhas[static_cast<size_t>(l)];
        if (r.coluna < 0) continue;
        if (!Vivo(r.p)) {
            r.p = Um(kGatilhoDaRainha, Casa(l, r.coluna), "");
            if (r.p) r.p->DefinirEnfeite(true);
        }
        if (t - r.nasceu < mDegrauDasRainhas.aviso) continue;
        if (r.ultimoPulso < 0.0f || t - r.ultimoPulso >= mDegrauDasRainhas.entrePulsos) {
            r.ultimoPulso = t;
            Pulso(kGatilhoDoAtaque, Casa(l, r.coluna), mDegrauDasRainhas.velocidade);
        }
    }

    // O tabuleiro, e o que cada rainha ataca: tracejado no aviso, cheio depois.
    const SDL_FRect b = Tabuleiro();
    for (int k = 0; k <= mTamanho; ++k) {
        const float y = b.y + b.h * static_cast<float>(k) / static_cast<float>(mTamanho);
        const float x = b.x + b.w * static_cast<float>(k) / static_cast<float>(mTamanho);
        Linha(Vector2(b.x, y), Vector2(b.x + b.w, y), kTabuleiro);
        Linha(Vector2(x, b.y), Vector2(x, b.y + b.h), kTabuleiro);
    }
    for (int l = 0; l < static_cast<int>(mRainhas.size()); ++l) {
        const Rainha& r = mRainhas[static_cast<size_t>(l)];
        if (r.coluna < 0) continue;
        const bool avisando = t - r.nasceu < mDegrauDasRainhas.aviso;
        LinhasDaRainha(l, r.coluna, avisando ? kAvisoDaRainha : kAtaqueDaRainha, avisando);
    }

    // Em cima do tabuleiro, na coluna da ultima rainha posta.
    mAlvo = Vector2(std::clamp(Casa(0, mUltimaColuna).x, campo.x + 60.0f, campo.x + campo.w - 60.0f), campo.y + 52.0f);
}

// ---- O exame: o caixeiro viajante ----

SDL_FRect Arroyo::Mapa() const {
    const SDL_FRect c = Campo();
    return SDL_FRect{c.x + 70.0f, c.y + 140.0f, c.w - 140.0f, c.h - 200.0f};
}

void Arroyo::DesmontarCaixeiro() {
    MatarTodos(mCidades);
    mCidades.clear();
    for (Vendedor& v : mVendedores) Matar(v.p);
    mVendedores.clear();
    mOndeCidades.clear();
    mVizinho.clear();
    mRota.clear();
    mRiscos.clear();
    mMudanca.reset();
    mArestasMontadas = 0;
    mClientesQueChegaram = 0;
}

void Arroyo::SairOsVendedores() {
    const int n = static_cast<int>(mRota.size());
    if (n == 0) return;
    for (int k = 0; k < mDegrauDoCaixeiro.caixeiros; ++k) {
        Vendedor v;
        const int i = (k * n / std::max(1, mDegrauDoCaixeiro.caixeiros)) % n;
        v.sentido = k % 2 == 0 ? 1 : -1;
        v.onde = mOndeCidades[static_cast<size_t>(mRota[static_cast<size_t>(i)])];
        v.alvo = mRota[static_cast<size_t>((i + v.sentido + n) % n)];
        v.p = Um(Caixeiro::kGatilhoDoCaixeiro, v.onde, "");
        mVendedores.push_back(v);
    }
}

void Arroyo::AtualizarCaixeiro(const float t, const float deltaTime) {
    using namespace Caixeiro;
    const SDL_FRect campo = Campo();
    const SDL_FRect mapa = Mapa();
    if (!mComecou) {
        mComecou = true;
        mSorteioDoCaixeiro = SorteioDaVez(kFase);
        mOndeCidades = Cidades(mSorteioDoCaixeiro, mDegrauDoCaixeiro.cidades, mapa.x, mapa.y, mapa.w, mapa.h);
        mVizinho = VizinhoMaisProximo(mOndeCidades, mSorteioDoCaixeiro.Inteiro(0, static_cast<int>(mOndeCidades.size()) - 1));
        mOndeMexeu = mOndeCidades[static_cast<size_t>(mVizinho.front())];
    }
    auto cidade = [&](const int k) { return mOndeCidades[static_cast<size_t>(k)]; };

    // O cliente que se muda desliza ate o endereco novo.
    if (mMudanca) {
        const float u = (t - mMudanca->comeco) / kMudanca;
        mOndeCidades[static_cast<size_t>(mMudanca->cidade)] = Entre(mMudanca->de, mMudanca->para, Suave(u));
        if (u >= 1.0f) mMudanca.reset();
    }
    // As cidades: o Ponto Extra pode leva-las, e elas voltam.
    mCidades.resize(mOndeCidades.size(), nullptr);
    for (size_t k = 0; k < mOndeCidades.size(); ++k) {
        if (Vivo(mCidades[k])) {
            mCidades[k]->SetPosition(mOndeCidades[k]);
            continue;
        }
        mCidades[k] = Um(kGatilhoDaCidade, mOndeCidades[k], "Cidade");
        if (mCidades[k]) mCidades[k]->DefinirEnfeite(true);
    }

    const int n = static_cast<int>(mOndeCidades.size());
    if (mRota.empty()) {
        // O vizinho mais proximo, aresta por aresta; cada cidade a que ele chega atira.
        while (mArestasMontadas < n && t >= kComeco + mDegrauDoCaixeiro.porAresta * static_cast<float>(mArestasMontadas + 1)) {
            ++mArestasMontadas;
            const int chegou = mVizinho[static_cast<size_t>(mArestasMontadas % n)];
            DispararEm(kGatilhoDaVisita, cidade(chegou), 0, AnguloAteOAluno(cidade(chegou)));
            Cara(mCidades[static_cast<size_t>(chegou)], "Acesa");
            mOndeMexeu = cidade(chegou);
        }
        for (int k = 0; k < mArestasMontadas; ++k) {
            Linha(cidade(mVizinho[static_cast<size_t>(k)]), cidade(mVizinho[static_cast<size_t>((k + 1) % n)]), kMontando);
        }
        if (mArestasMontadas >= n) {
            mRota = mVizinho;
            mProximaTroca = t + mDegrauDoCaixeiro.porTroca;
            for (BossProjectile* c : mCidades) Cara(c, "Cidade");
            SairOsVendedores();
        }
    } else {
        // Os clientes novos entram na rota onde ela cresce menos.
        while (mClientesQueChegaram < std::size(kClientesNovos) && t >= kClientesNovos[mClientesQueChegaram]) {
            ++mClientesQueChegaram;
            const Vector2 nova = LugarNovo(mSorteioDoCaixeiro, mOndeCidades, -1, mapa.x, mapa.y, mapa.w, mapa.h);
            mOndeCidades.push_back(nova);
            const int indice = static_cast<int>(mOndeCidades.size()) - 1;
            mRota.insert(mRota.begin() + OndeInserir(mOndeCidades, mRota, indice), indice);
            if ((PosicaoDoAluno() - nova).Length() > kPertoDoAluno) DispararEm(kGatilhoDoOtimoLocal, nova);
            mOndeMexeu = nova;
            mProximaTroca = std::max(mProximaTroca, t + mDegrauDoCaixeiro.porTroca * 0.5f);
        }
        // O 2-opt: uma troca que encurta, sorteada entre as que existem. Sem nenhuma, a rota e um
        // otimo local - cada cidade estoura, e um cliente se muda.
        if (t >= mProximaTroca && !mMudanca) {
            mProximaTroca = t + mDegrauDoCaixeiro.porTroca;
            const auto melhoras = Melhoras(mOndeCidades, mRota);
            const int m = static_cast<int>(mRota.size());
            if (!melhoras.empty()) {
                const Troca& troca = mSorteioDoCaixeiro.Um(melhoras);
                const Vector2 a = cidade(mRota[static_cast<size_t>(troca.i)]);
                const Vector2 b = cidade(mRota[static_cast<size_t>(troca.i + 1)]);
                const Vector2 c = cidade(mRota[static_cast<size_t>(troca.j)]);
                const Vector2 d = cidade(mRota[static_cast<size_t>((troca.j + 1) % m)]);
                mRiscos.push_back({a, b, t + 0.45f});
                mRiscos.push_back({c, d, t + 0.45f});
                Vector2 onde;
                if (!Cruzam(a, b, c, d, &onde)) onde = (a + b + c + d) * 0.25f;
                DispararEm(kGatilhoDaTroca, onde);
                mOndeMexeu = onde;
                Aplicar(mRota, troca);
            } else {
                for (const Vector2& c : mOndeCidades) {
                    if ((PosicaoDoAluno() - c).Length() > kPertoDoAluno) DispararEm(kGatilhoDoOtimoLocal, c);
                }
                Mudanca mudanca;
                mudanca.cidade = mSorteioDoCaixeiro.Inteiro(0, static_cast<int>(mOndeCidades.size()) - 1);
                mudanca.de = cidade(mudanca.cidade);
                mudanca.para = LugarNovo(mSorteioDoCaixeiro, mOndeCidades, mudanca.cidade, mapa.x, mapa.y, mapa.w, mapa.h);
                mudanca.comeco = t;
                mMudanca = mudanca;
                mOndeMexeu = mudanca.para;
                mProximaTroca = t + kMudanca + mDegrauDoCaixeiro.porTroca * 0.5f;
            }
        }
        // Os caixeiros correm a rota da vez; a cidade a que um chega atira no aluno - menos a que
        // esta em cima dele, onde o caixeiro ja e a ameaca.
        const int m = static_cast<int>(mRota.size());
        const float passo = mDegrauDoCaixeiro.velocidade * deltaTime;
        for (Vendedor& v : mVendedores) {
            const Vector2 destino = cidade(v.alvo);
            const Vector2 falta = destino - v.onde;
            if (falta.Length() <= passo) {
                v.onde = destino;
                if ((PosicaoDoAluno() - destino).Length() > kPertoDoAluno) {
                    DispararEm(kGatilhoDaVisita, destino, 0, AnguloAteOAluno(destino));
                }
                const auto i = static_cast<int>(std::find(mRota.begin(), mRota.end(), v.alvo) - mRota.begin());
                v.alvo = mRota[static_cast<size_t>((i + v.sentido + m) % m)];
            } else {
                v.onde = v.onde + falta * (passo / falta.Length());
            }
            if (Vivo(v.p)) v.p->SetPosition(v.onde);
            else v.p = Um(kGatilhoDoCaixeiro, v.onde, "");
            if (v.p) v.p->DefinirCenario(true);
        }
        for (size_t k = 0; k < mRota.size(); ++k) {
            Linha(cidade(mRota[k]), cidade(mRota[(k + 1) % mRota.size()]), kRota);
        }
    }
    mRiscos.erase(std::remove_if(mRiscos.begin(), mRiscos.end(), [t](const Risco& r) { return t >= r.ate; }), mRiscos.end());
    for (const Risco& r : mRiscos) Grossa(r.de, r.para, kRiscada);

    // O professor vai para cima de onde a rota mexeu por ultimo.
    mAlvo = Vector2(std::clamp(mOndeMexeu.x, campo.x + 60.0f, campo.x + campo.w - 60.0f), AlturaDoProfessor());
}
