//
// O chefe da INF 340 - Linguagens de Programacao.
//

#include "Luizinho.h"

#include <algorithm>
#include <cmath>

#include "../../../Attacks/Anel.h"
#include "../../../Motor/Random.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../Player/Player.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

namespace {

    // Os paineis e os cantos de codigo, nas cores do editor do Turbo Pascal: o azul do fundo, o amarelo do
    // texto e o cinza da moldura.
    constexpr SDL_Color kMolduraDoPainel{120, 130, 200, 200};
    constexpr SDL_Color kFundoDoPainel{0, 0, 150, 70};
    constexpr SDL_Color kMolduraDoCanto{170, 170, 170, 235};
    constexpr SDL_Color kFundoDoCanto{0, 0, 128, 235};
    constexpr SDL_Color kTintaDoCanto{255, 255, 85, 255};
    constexpr float kAlturaDoCanto = 26.0f;
    constexpr int kOrdemDosCantos = 57;

    // A linha de codigo que roda, a direita do placar da fase.
    constexpr int kLetraDoCodigo = 24;
    constexpr float kAlturaDoCodigo = 36.0f;
    constexpr float kEsquerdaDoCodigo = 384.0f;
    constexpr float kYDoCodigo = 38.0f;

    /// A primeira e a ultima linha de um texto do placar.
    std::string PrimeiraLinha(const std::string& texto) { return texto.substr(0, texto.find('\n')); }
    std::string UltimaLinha(const std::string& texto) {
        const size_t quebra = texto.rfind('\n');
        return quebra == std::string::npos ? texto : texto.substr(quebra + 1);
    }

    /// A largura do canto que cabe o texto, na fonte do placar.
    float LarguraDoCanto(const std::string& texto) {
        return static_cast<float>(texto.size()) * 9.5f + 18.0f;
    }
}

Luizinho::Luizinho(Scene* scene) : Boss(scene) {
}

void Luizinho::SortearALuta() {
    mLutaSorteada = true;
    const Dificuldade::Nivel nivel = NivelDeDificuldade();
    mDegrauDasAmarracoes = Amarracao::DegrauDo(nivel);
    mDegrauDosConjuntos = Conjuntos::DegrauDo(nivel);
    mDegrauDoTermina = Termina::DegrauDo(nivel);
    mDegrauDasExcecoes = Excecao::DegrauDo(nivel);
    {
        Variacao::Sorteio sorteio = SorteioDaFase(Amarracao::kFaseDasAmarracoes);
        mPrograma = Amarracao::SortearPrograma(sorteio);
        mFAEsquerda = sorteio.Chance(0.5f);
    }
    {
        Variacao::Sorteio sorteio = SorteioDaFase(Conjuntos::kFaseDosConjuntos);
        mFormasDosConjuntos = Conjuntos::OrdemDaLuta(sorteio);
        mIndicesDosConjuntos = Conjuntos::IndicesDaLuta(sorteio);
    }
    mSorteioDasRodadas = SorteioDaFase(Excecao::kFaseDasExcecoes);
}

void Luizinho::OnUpdate(const float deltaTime) {
    if (!mLutaSorteada && !EhClone()) SortearALuta();

    Boss::OnUpdate(deltaTime);

    ComecarLinhas(kOrdemDasLinhas);

    AtualizarAmarracoes();
    AtualizarConjuntos();
    AtualizarTermina();
    AtualizarExcecoes();
}

void Luizinho::AoTerminarABatalha() {
    // A tela da nota fica limpa: os projeteis a batalha ja levou.
    for (PainelDeCodigo* p : mPaineis) if (p) p->Mostrar(false);
    for (EtiquetaDeCodigo* c : mCantos) if (c) c->Mostrar(false);
    for (PainelDeCodigo* p : mColunas) if (p) p->Mostrar(false);
    for (EtiquetaDeCodigo* c : mIndices) if (c) c->Mostrar(false);
    EscreverOCodigo("");
    if (mLinhas) mLinhas->Limpar();
    if (mCaixaDoTermina) mCaixaDoTermina->Mostrar(false);
    for (EtiquetaDeCodigo* e : {mPerguntaDoTermina, mRespostaDoTermina, mContador}) if (e) e->Mostrar(false);
    for (const FaixaEmCampo& f : mFaixas) {
        if (f.painel) f.painel->Mostrar(false);
        if (f.canto) f.canto->Mostrar(false);
    }
}

std::vector<BossProjectile*> Luizinho::DispararEm(const char* gatilho, const Vector2 onde, const int quantos,
                                     const std::optional<float> centro,
                                     const std::optional<float> abertura, const float rapidez) {
    // O disparo dirigido do Boss, com o fator de rapidez do Disparar no lugar da velocidade.
    return Boss::DispararEm(gatilho, onde, quantos, centro, abertura, std::nullopt, -1, rapidez);
}

void Luizinho::EscreverOCodigo(const std::string& linha) {
    if (linha.empty()) {
        if (mCodigo) mCodigo->Mostrar(false);
        return;
    }
    if (!mCodigo && mScene) {
        auto codigo = std::make_unique<EtiquetaDeCodigo>(mScene, linha, static_cast<int>(kAlturaDoCodigo),
                                                         static_cast<int>(kAlturaDoCodigo), kOrdemDosCantos, kLetraDoCodigo);
        codigo->Pintar(kMolduraDoCanto, kFundoDoCanto, kTintaDoCanto);
        mCodigo = codigo.get();
        mScene->AddActor(std::move(codigo));
    }
    if (!mCodigo) return;
    const float largura = LarguraDoCanto(linha) * static_cast<float>(kLetraDoCodigo) /
                          static_cast<float>(EtiquetaDeCodigo::kTamanhoDaLetra);
    mCodigo->Escrever(linha);
    mCodigo->Redimensionar(static_cast<int>(largura), static_cast<int>(kAlturaDoCodigo));
    const SDL_FRect campo = Campo();
    mCodigo->SetPosition(Vector2(campo.x + kEsquerdaDoCodigo + largura / 2.0f, campo.y + kYDoCodigo));
    mCodigo->Mostrar(true);
}

// A fase 1: as amarracoes.

namespace {
    constexpr SDL_Color kMolduraDoInterno{150, 160, 225, 210};
    constexpr SDL_Color kFundoDoInterno{0, 0, 170, 85};
    constexpr SDL_Color kCantoOlhado{96, 100, 116, 230};     // a busca passou e nao achou x
    constexpr SDL_Color kCantoDoDono{255, 206, 92, 255};     // quem declara o x achado
    constexpr SDL_Color kLinhaDaBusca{150, 200, 255, 220};
    constexpr SDL_Color kLinhaDaChamadaDeF{220, 140, 255, 220};   // G chama F
    constexpr float kYDoProfessorNoGlobal = 95.0f;

    size_t IndiceDoBloco(const Amarracao::Bloco b) { return static_cast<size_t>(b); }
}

Vector2 Luizinho::OndeFicaOCanto(const Amarracao::Bloco b) const {
    const SDL_FRect campo = Campo();
    const auto c = Amarracao::OndeFicaOCanto(b, mFAEsquerda, campo.w, campo.h, mLarguraDosCantos[IndiceDoBloco(b)]);
    return Vector2(campo.x + c.x, campo.y + c.y);
}

void Luizinho::PintarCanto(const Amarracao::Bloco b, const SDL_Color moldura) {
    if (EtiquetaDeCodigo* c = mCantos[IndiceDoBloco(b)]) c->Pintar(moldura, kFundoDoCanto, kTintaDoCanto);
}

void Luizinho::MontarAmarracoes() {
    const SDL_FRect campo = Campo();
    for (int i = 0; i < Amarracao::kBlocos; ++i) {
        const auto b = static_cast<Amarracao::Bloco>(i);
        const size_t k = IndiceDoBloco(b);
        const auto r = Amarracao::Area(b, mFAEsquerda, campo.w, campo.h);
        const bool interno = b == Amarracao::Bloco::Interno;
        // O global e o campo: nao tem painel, so o canto.
        if (b != Amarracao::Bloco::Global && !mPaineis[k] && mScene) {
            auto painel = std::make_unique<PainelDeCodigo>(mScene, static_cast<int>(r.w), static_cast<int>(r.h),
                                                           interno ? kOrdemDoInterno : kOrdemDosPaineis);
            mPaineis[k] = painel.get();
            mScene->AddActor(std::move(painel));
        }
        if (!mCantos[k] && mScene) {
            const std::string texto = Amarracao::Declaracao(mPrograma, b);
            mLarguraDosCantos[k] = LarguraDoCanto(texto);
            auto canto = std::make_unique<EtiquetaDeCodigo>(mScene, texto, static_cast<int>(mLarguraDosCantos[k]),
                                                            static_cast<int>(kAlturaDoCanto), kOrdemDosCantos);
            mCantos[k] = canto.get();
            mScene->AddActor(std::move(canto));
        }
        if (mPaineis[k]) {
            mPaineis[k]->SetPosition(Vector2(campo.x + r.x + r.w / 2.0f, campo.y + r.y + r.h / 2.0f));
            mPaineis[k]->Pintar(interno ? kMolduraDoInterno : kMolduraDoPainel, interno ? kFundoDoInterno : kFundoDoPainel);
            mPaineis[k]->Mostrar(true);
        }
        if (mCantos[k]) {
            mCantos[k]->SetPosition(OndeFicaOCanto(b));
            PintarCanto(b, kMolduraDoCanto);
            mCantos[k]->Mostrar(true);
        }
    }
}

void Luizinho::DesmontarAmarracoes() {
    for (PainelDeCodigo* p : mPaineis) if (p) p->Mostrar(false);
    for (EtiquetaDeCodigo* c : mCantos) if (c) c->Mostrar(false);
    mComandoEmCurso = false;
    mBuscaDoComando.clear();
    RestaurarAnuncio(Amarracao::kFaseDasAmarracoes);
    EscreverOCodigo("");
    mAlvo.reset();
    mNasAmarracoes = false;
}

void Luizinho::ComecarComando(const float agora) {
    // Do meio da fase em diante, a pegadinha: G chama F, no escopo estatico e depois no dinamico.
    if (mChamadas < 2 && agora >= Amarracao::kInicioDaChamada) {
        mComando = Amarracao::Chamada(mChamadas == 0 ? Amarracao::Regra::Estatico : Amarracao::Regra::Dinamico);
        ++mChamadas;
    } else {
        mComando = Amarracao::Proximo(Random::GetSeed(), mBlocoAnterior);
    }
    mBlocoAnterior = mComando.onde;
    mBuscaDoComando = Amarracao::Busca(mPrograma, mComando);
    mSaltos = 0;
    mRajadas = 0;
    mInicioDoComando = agora;
    mComandoEmCurso = true;
    for (int i = 0; i < Amarracao::kBlocos; ++i) PintarCanto(static_cast<Amarracao::Bloco>(i), kMolduraDoCanto);
    TrocarAnuncio(Amarracao::kFaseDasAmarracoes, Amarracao::Placar(mPrograma, mComando, false));
    // So a chamada de F por G precisa do codigo: nos outros comandos, a declaracao esta nos cantos.
    EscreverOCodigo(mComando.chamada ? "G chama F: " + UltimaLinha(Amarracao::Placar(mPrograma, mComando, false)) : "");

    const SDL_FRect campo = Campo();
    const auto onde = Amarracao::OndeFicaOProfessor(mComando.onde, mFAEsquerda, campo.w, campo.h);
    mAlvo = Vector2(campo.x + onde.x, campo.y + onde.y);
}

void Luizinho::Responder() {
    if (mBuscaDoComando.empty()) return;
    const Amarracao::Bloco dono = mBuscaDoComando.back();
    const int valor = mPrograma.Valor(dono);
    if (valor <= 0) return;
    const Vector2 de = OndeFicaOCanto(dono);
    const float rapidez = mDegrauDasAmarracoes.velocidade / Amarracao::kVelocidade;
    const float desvio = Amarracao::DesvioDaRajada(Random::GetFloatRange(0.0f, 1.0f));
    for (BossProjectile* p : DispararEm(Amarracao::kGatilhoDaResposta, de, valor, AnguloAteOAluno(de) + desvio,
                                        Amarracao::AberturaDoLeque(valor), rapidez)) {
        Cara(p, "X" + std::to_string(valor));
    }
}

void Luizinho::DesenharBusca() {
    if (!mLinhas || mBuscaDoComando.empty()) return;
    // A chamada: G chama F, e o atira(x) roda em F.
    if (mComando.chamada) {
        mLinhas->Acrescentar(OndeFicaOCanto(Amarracao::Bloco::G), OndeFicaOCanto(Amarracao::Bloco::F), kLinhaDaChamadaDeF);
    }
    // A busca, do professor de canto em canto ate o dono.
    Vector2 de = GetPosition();
    for (size_t i = 0; i < mSaltos && i < mBuscaDoComando.size(); ++i) {
        const Vector2 ate = OndeFicaOCanto(mBuscaDoComando[i]);
        mLinhas->Acrescentar(de, ate, kLinhaDaBusca);
        de = ate;
    }
}

void Luizinho::AtualizarAmarracoes() {
    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Amarracao::kFaseDasAmarracoes && !EhClone();
    if (!aqui) {
        if (mNasAmarracoes) DesmontarAmarracoes();
        return;
    }
    if (!mNasAmarracoes) {
        mNasAmarracoes = true;
        mComandoEmCurso = false;
        mProximoComando = Amarracao::kPrimeiro;
        mChamadas = 0;
        mBlocoAnterior = Amarracao::Bloco::F;
        MontarAmarracoes();
        const SDL_FRect campo = Campo();
        mAlvo = Vector2(campo.x + campo.w / 2.0f, campo.y + kYDoProfessorNoGlobal);
    }
    const float agora = fsm->GetStateTime();
    if (!mComandoEmCurso && agora >= mProximoComando) ComecarComando(agora);

    if (mComandoEmCurso) {
        const float u = agora - mInicioDoComando;
        const float porSalto = mDegrauDasAmarracoes.porSalto;
        // A busca olha um bloco por vez: quem nao tem x apaga, e o dono acende.
        while (mSaltos < mBuscaDoComando.size() &&
               u >= Amarracao::kAntesDaBusca + porSalto * static_cast<float>(mSaltos + 1)) {
            const Amarracao::Bloco b = mBuscaDoComando[mSaltos];
            ++mSaltos;
            const bool dono = mSaltos == mBuscaDoComando.size();
            PintarCanto(b, dono ? kCantoDoDono : kCantoOlhado);
            if (dono) {
                const std::string placar = Amarracao::Placar(mPrograma, mComando, true);
                TrocarAnuncio(Amarracao::kFaseDasAmarracoes, placar);
                if (mComando.chamada) EscreverOCodigo(UltimaLinha(placar));
            }
        }
        const float resposta = Amarracao::kAntesDaBusca + porSalto * static_cast<float>(mBuscaDoComando.size()) +
                               Amarracao::kAntesDaResposta;
        while (mSaltos == mBuscaDoComando.size() && mRajadas < mDegrauDasAmarracoes.rajadas &&
               u >= resposta + Amarracao::kEntreRajadas * static_cast<float>(mRajadas)) {
            Responder();
            ++mRajadas;
        }
        if (mRajadas >= mDegrauDasAmarracoes.rajadas) {
            mComandoEmCurso = false;
            mProximoComando = agora + Random::GetFloatRange(Amarracao::kMenorPausa, Amarracao::kMaiorPausa);
        }
    }
    DesenharBusca();
}

// A fase 2: os conjuntos.

namespace {
    // As colunas do vetor: apagada, a que vai chover e a em que ja chove. O vermelho e o da linha com
    // ponto de parada do Turbo Pascal.
    constexpr SDL_Color kMolduraDaSeca{120, 130, 200, 70};
    constexpr SDL_Color kFundoDaSeca{0, 0, 150, 26};
    constexpr SDL_Color kMolduraDoAviso{255, 96, 80, 210};
    constexpr SDL_Color kFundoDoAviso{170, 0, 0, 64};
    constexpr SDL_Color kFundoDaChuva{170, 0, 0, 112};
    constexpr SDL_Color kFundoDoIndiceAceso{170, 0, 0, 235};
    constexpr SDL_Color kMolduraDoX{255, 255, 255, 255};   // o indice da coluna do aluno
    constexpr float kLarguraDoIndice = 56.0f;
    constexpr float kIndiceAcimaDoPe = 20.0f;
}

void Luizinho::MontarConjuntos() {
    const SDL_FRect campo = Campo();
    const float largura = campo.w / static_cast<float>(Conjuntos::kColunas);
    for (int i = 0; i < Conjuntos::kColunas; ++i) {
        const auto k = static_cast<size_t>(i);
        const float x = campo.x + Conjuntos::MeioDaColuna(i, campo.w);
        if (!mColunas[k] && mScene) {
            auto painel = std::make_unique<PainelDeCodigo>(mScene, static_cast<int>(largura) - 2,
                                                           static_cast<int>(campo.h), kOrdemDosPaineis);
            painel->SetPosition(Vector2(x, campo.y + campo.h / 2.0f));
            mColunas[k] = painel.get();
            mScene->AddActor(std::move(painel));
        }
        if (!mIndices[k] && mScene) {
            auto indice = std::make_unique<EtiquetaDeCodigo>(mScene, " ", static_cast<int>(kLarguraDoIndice),
                                                             static_cast<int>(kAlturaDoCanto), kOrdemDosCantos);
            indice->SetPosition(Vector2(x, campo.y + campo.h - kIndiceAcimaDoPe));
            mIndices[k] = indice.get();
            mScene->AddActor(std::move(indice));
        }
        if (mColunas[k]) mColunas[k]->Mostrar(true);
        if (mIndices[k]) mIndices[k]->Mostrar(true);
    }
}

void Luizinho::DesmontarConjuntos() {
    for (PainelDeCodigo* p : mColunas) if (p) p->Mostrar(false);
    for (EtiquetaDeCodigo* c : mIndices) if (c) c->Mostrar(false);
    EscreverOCodigo("");
    mNosConjuntos = false;
    mComandoDosConjuntos = -1;
    mColunasDaChuva = {};
    mAlvo.reset();
}

void Luizinho::ComecarComandoDosConjuntos(const int k) {
    const SDL_FRect campo = Campo();
    const auto i = static_cast<size_t>(k);
    mComandoDosConjuntos = k;
    mConjunto = Conjuntos::Proximo(mFormasDosConjuntos[i], mIndicesDosConjuntos[i],
                                   Conjuntos::ColunaDe(PosicaoDoAluno().x - campo.x, campo.w), Random::GetSeed());
    mColunasDaChuva = Conjuntos::Avaliar(mConjunto);
    mLinhasDaChuva = 0;
    mAtribuiu = false;
    EscreverOCodigo(Conjuntos::Linha(mConjunto, false));
    for (int c = 0; c < Conjuntos::kColunas; ++c) {
        if (EtiquetaDeCodigo* e = mIndices[static_cast<size_t>(c)]) e->Escrever(Conjuntos::Escrito(mConjunto.indice, c));
    }
}

void Luizinho::ChoverUmaLinha(const int linha) {
    const SDL_FRect campo = Campo();
    const auto desvios = Conjuntos::DesviosDaLinha(linha);
    for (int i = 0; i < Conjuntos::kColunas; ++i) {
        if (!mColunasDaChuva[static_cast<size_t>(i)]) continue;
        const Vector2 meio(campo.x + Conjuntos::MeioDaColuna(i, campo.w), campo.y + Conjuntos::kTopoDaChuva);
        const auto chips = DispararEm(Conjuntos::kGatilhoDaChuva, meio, static_cast<int>(desvios.size()), 90.0f, 0.0f,
                                      mDegrauDosConjuntos.rapidez);
        for (size_t k = 0; k < chips.size() && k < desvios.size(); ++k) {
            chips[k]->SetPosition(meio + Vector2(desvios[k], 0.0f));
            Cara(chips[k], Conjuntos::Cara(mConjunto.indice, i));
        }
    }
}

void Luizinho::Atribuir() {
    const Vector2 de = GetPosition();
    DispararEm(Conjuntos::kGatilhoDaAtribuicao, de, Conjuntos::kTirosDaAtribuicao, AnguloAteOAluno(de),
               Conjuntos::kAberturaDaAtribuicao, mDegrauDosConjuntos.rapidez);
}

void Luizinho::PintarColunas(const int colunaDoAluno) {
    for (int i = 0; i < Conjuntos::kColunas; ++i) {
        const auto k = static_cast<size_t>(i);
        const bool acesa = mColunasDaChuva[k];
        if (PainelDeCodigo* p = mColunas[k]) {
            p->Pintar(acesa ? kMolduraDoAviso : kMolduraDaSeca,
                      !acesa ? kFundoDaSeca : mLinhasDaChuva > 0 ? kFundoDaChuva : kFundoDoAviso);
        }
        if (EtiquetaDeCodigo* e = mIndices[k]) {
            e->Pintar(i == colunaDoAluno ? kMolduraDoX : kMolduraDoCanto, acesa ? kFundoDoIndiceAceso : kFundoDoCanto,
                      kTintaDoCanto);
        }
    }
}

void Luizinho::AtualizarConjuntos() {
    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Conjuntos::kFaseDosConjuntos && !EhClone();
    if (!aqui) {
        if (mNosConjuntos) DesmontarConjuntos();
        return;
    }
    const SDL_FRect campo = Campo();
    if (!mNosConjuntos) {
        mNosConjuntos = true;
        mComandoDosConjuntos = -1;
        mColunasDaChuva = {};
        mHorariosDosConjuntos = Conjuntos::Horarios(Random::GetSeed());
        MontarConjuntos();
    }

    const float t = fsm->GetStateTime();
    mAlvo = Vector2(campo.x + campo.w / 2.0f +
                        Conjuntos::kBalanco * std::sin(2.0f * Math::Pi * t / Conjuntos::kPeriodoDoBalanco),
                    campo.y + Conjuntos::kYDoProfessor);

    // O comando da vez: o ultimo cujo horario ja chegou.
    int k = -1;
    while (k + 1 < static_cast<int>(mHorariosDosConjuntos.size()) &&
           t >= mHorariosDosConjuntos[static_cast<size_t>(k + 1)]) ++k;
    if (k >= 0 && k != mComandoDosConjuntos) ComecarComandoDosConjuntos(k);

    if (mComandoDosConjuntos >= 0) {
        const float u = t - mHorariosDosConjuntos[static_cast<size_t>(mComandoDosConjuntos)];
        while (mLinhasDaChuva < Conjuntos::kLinhas &&
               u >= Conjuntos::kAviso + Conjuntos::kEntreLinhas * static_cast<float>(mLinhasDaChuva)) {
            if (mLinhasDaChuva == 0) EscreverOCodigo(Conjuntos::Linha(mConjunto, true));
            ChoverUmaLinha(mLinhasDaChuva);
            ++mLinhasDaChuva;
        }
        if (!mAtribuiu && Conjuntos::TemAtribuicao(mComandoDosConjuntos) && u >= Conjuntos::kAtribuicao) {
            mAtribuiu = true;
            Atribuir();
        }
    }
    PintarColunas(Conjuntos::ColunaDe(PosicaoDoAluno().x - campo.x, campo.w));
}

// A fase 3: o programa Termina.

namespace {
    constexpr SDL_Color kMolduraDoTermina{150, 170, 220, 230};
    constexpr SDL_Color kFundoDoTermina{0, 0, 110, 215};
    constexpr SDL_Color kRespostaPensando{150, 156, 176, 255};
    constexpr SDL_Color kRespostaSim{110, 230, 130, 255};
    constexpr SDL_Color kRespostaNao{255, 110, 90, 255};
    constexpr float kLarguraDaCaixa = 280.0f;
    constexpr float kAlturaDaCaixa = 96.0f;
    constexpr float kMenorXNoTermina = 360.0f;
    constexpr float kMaiorXNoTermina = 840.0f;
}

void Luizinho::MontarTermina() {
    const SDL_FRect campo = Campo();
    const Vector2 caixa(campo.x + campo.w - kLarguraDaCaixa / 2.0f - 16.0f, campo.y + kAlturaDaCaixa / 2.0f + 40.0f);
    if (!mCaixaDoTermina && mScene) {
        auto painel = std::make_unique<PainelDeCodigo>(mScene, static_cast<int>(kLarguraDaCaixa),
                                                       static_cast<int>(kAlturaDaCaixa), kOrdemDosPaineis);
        mCaixaDoTermina = painel.get();
        mScene->AddActor(std::move(painel));
        auto pergunta = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 230, static_cast<int>(kAlturaDoCanto), kOrdemDosCantos);
        mPerguntaDoTermina = pergunta.get();
        mScene->AddActor(std::move(pergunta));
        auto resposta = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 96, 32, kOrdemDosCantos);
        mRespostaDoTermina = resposta.get();
        mScene->AddActor(std::move(resposta));
        auto contador = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 120, static_cast<int>(kAlturaDoCanto), kOrdemDosCantos);
        mContador = contador.get();
        mScene->AddActor(std::move(contador));
    }
    if (mCaixaDoTermina) {
        mCaixaDoTermina->SetPosition(caixa);
        mCaixaDoTermina->Pintar(kMolduraDoTermina, kFundoDoTermina);
        mCaixaDoTermina->Mostrar(true);
    }
    if (mPerguntaDoTermina) {
        mPerguntaDoTermina->SetPosition(caixa + Vector2(0.0f, -20.0f));
        mPerguntaDoTermina->Pintar(kMolduraDoCanto, kFundoDoCanto, kTintaDoCanto);
        mPerguntaDoTermina->Escrever("Termina(P, n)");
        mPerguntaDoTermina->Mostrar(true);
    }
    if (mRespostaDoTermina) {
        mRespostaDoTermina->SetPosition(caixa + Vector2(0.0f, 20.0f));
        mRespostaDoTermina->Mostrar(true);
    }
    MostrarVeredito(std::nullopt);
    if (mContador) mContador->Mostrar(false);
}

void Luizinho::DesmontarTermina() {
    if (mCaixaDoTermina) mCaixaDoTermina->Mostrar(false);
    for (EtiquetaDeCodigo* e : {mPerguntaDoTermina, mRespostaDoTermina, mContador}) if (e) e->Mostrar(false);
    RestaurarAnuncio(Termina::kFaseDoTermina);
    EscreverOCodigo("");
    mAlvo.reset();
    mNoTermina = false;
    mRodadaDoTerminaEmCurso = false;
    mNoParadoxo = false;
}

void Luizinho::MostrarVeredito(const std::optional<bool> veredito) {
    mVeredito = veredito;
    if (!mRespostaDoTermina) return;
    const SDL_Color cor = !veredito ? kRespostaPensando : *veredito ? kRespostaSim : kRespostaNao;
    mRespostaDoTermina->Escrever(Termina::Resposta(veredito));
    mRespostaDoTermina->Pintar(cor, kFundoDoCanto, cor);
}

void Luizinho::EscreverContador(const std::string& texto, const SDL_Color moldura) {
    if (!mContador) return;
    mContador->Escrever(texto);
    mContador->Pintar(moldura, kFundoDoCanto, kTintaDoCanto);
    mContador->Mostrar(true);
}

void Luizinho::ComecarRodadaDoTermina(const float agora) {
    mRodadaDoTermina = Termina::Proxima(Random::GetSeed(), mProgramaAnterior);
    const Termina::Rodada& r = mRodadaDoTermina;
    mProgramaAnterior = static_cast<int>(r.programa);
    mValoresDoLaco = Termina::Valores(r.programa, r.n, Termina::kMaisVoltas);
    mVoltasDadas = 0;
    mCtrlC = Random::GetFloatRange(Termina::kMenorCtrlC, Termina::kMaiorCtrlC);
    mFimDaRodadaDoTermina = -1.0f;
    mInicioDaRodadaDoTermina = agora;
    mRodadaDoTerminaEmCurso = true;
    MostrarVeredito(std::nullopt);
    if (mPerguntaDoTermina) mPerguntaDoTermina->Escrever(Termina::Pergunta(r));
    TrocarAnuncio(Termina::kFaseDoTermina, Termina::Placar(r, std::nullopt));
    EscreverOCodigo(Termina::Codigo(r.programa));
    EscreverContador("n = " + std::to_string(r.n), kMolduraDoCanto);

    // O professor muda de lugar a cada rodada: a espiral sai de outro ponto.
    const SDL_FRect campo = Campo();
    mAlvo = Vector2(campo.x + Random::GetFloatRange(kMenorXNoTermina, kMaiorXNoTermina), campo.y + kYDoProfessorNoTermina);
}

void Luizinho::ComecarParadoxo(const float agora) {
    mParadoxoFeito = true;
    mNoParadoxo = true;
    mVirada = -1;
    mEstourou = false;
    mInicioDaRodadaDoTermina = agora;
    mProximaVolta = agora;
    MostrarVeredito(std::nullopt);
    if (mPerguntaDoTermina) mPerguntaDoTermina->Escrever("Termina(Paradoxo)");
    TrocarAnuncio(Termina::kFaseDoTermina, Termina::PlacarDoParadoxo(std::nullopt, false));
    EscreverOCodigo(PrimeiraLinha(Termina::PlacarDoParadoxo(std::nullopt, false)));
    EscreverContador("Paradoxo", kMolduraDoCanto);
    const SDL_FRect campo = Campo();
    mAlvo = Vector2(campo.x + campo.w / 2.0f, campo.y + kYDoProfessorNoTermina);
}

void Luizinho::DarVolta() {
    const int n = mDegrauDoTermina.bracos;
    const float rapidez = mDegrauDoTermina.velocidade / Termina::kVelocidade;
    DispararEm(Termina::kGatilhoDaVolta, GetPosition(), n, mGiroDaEspiral, Anel::Abertura(n), rapidez);
    mGiroDaEspiral += Termina::kGiroPorVolta;
}

void Luizinho::EstourarOTermina() {
    mEstourou = true;
    // O Termina se contradiz e estoura: um anel de cacos, de onde ele estava.
    const Vector2 de = mCaixaDoTermina ? mCaixaDoTermina->GetPosition() : GetPosition();
    const int n = Termina::kCacosDaContradicao;
    DispararEm(Termina::kGatilhoDaContradicao, de, n, Anel::Centro(n, AnguloAteOAluno(de)),
               Anel::Abertura(n), mDegrauDoTermina.velocidade / Termina::kVelocidade);
    if (mCaixaDoTermina) mCaixaDoTermina->Mostrar(false);
    if (mPerguntaDoTermina) mPerguntaDoTermina->Mostrar(false);
    if (mRespostaDoTermina) mRespostaDoTermina->Mostrar(false);
    TrocarAnuncio(Termina::kFaseDoTermina, Termina::PlacarDoParadoxo(std::nullopt, true));
    EscreverOCodigo(PrimeiraLinha(Termina::PlacarDoParadoxo(std::nullopt, true)));
    EscreverContador("repete", kRespostaNao);
}

void Luizinho::AtualizarTermina() {
    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Termina::kFaseDoTermina && !EhClone();
    if (!aqui) {
        if (mNoTermina) DesmontarTermina();
        return;
    }
    const SDL_FRect campo = Campo();
    if (!mNoTermina) {
        mNoTermina = true;
        mRodadaDoTerminaEmCurso = false;
        mProximaRodadaDoTermina = Termina::kPrimeira;
        mProgramaAnterior = -1;
        mParadoxoFeito = false;
        mNoParadoxo = false;
        mGiroDaEspiral = 90.0f;
        MontarTermina();
        mAlvo = Vector2(campo.x + campo.w / 2.0f, campo.y + kYDoProfessorNoTermina);
    }
    const float agora = fsm->GetStateTime();
    if (!mRodadaDoTerminaEmCurso && !mNoParadoxo && agora >= mProximaRodadaDoTermina) {
        if (!mParadoxoFeito && agora >= Termina::kInicioDoParadoxo) ComecarParadoxo(agora);
        else ComecarRodadaDoTermina(agora);
    }

    if (mNoParadoxo) {
        // O Termina responde, o Paradoxo faz o contrario, e ele muda de ideia - ate estourar.
        const float u = agora - mInicioDaRodadaDoTermina;
        if (!mEstourou) {
            int k = -1;
            float t = Termina::kPensando;
            if (u >= t) {
                k = 0;
                while (k < Termina::kViradas && u >= t + Termina::DuracaoDaVirada(k)) t += Termina::DuracaoDaVirada(k++);
            }
            if (k != mVirada) {
                mVirada = k;
                if (k >= Termina::kViradas) {
                    EstourarOTermina();
                } else if (k >= 0) {
                    const bool v = Termina::VereditoDaVirada(k);
                    MostrarVeredito(v);
                    TrocarAnuncio(Termina::kFaseDoTermina, Termina::PlacarDoParadoxo(v, false));
                    EscreverContador(v ? "repete" : "para", v ? kRespostaNao : kRespostaSim);
                }
            }
        }
        // Disse que para, e ele repete; depois do estouro, repete ate a fase acabar.
        const bool repete = mEstourou || (mVirada >= 0 && mVeredito && *mVeredito);
        if (repete && agora >= mProximaVolta) {
            DarVolta();
            mProximaVolta = agora + mDegrauDoTermina.porVolta;
        }
        if (!repete) mProximaVolta = agora;
    } else if (mRodadaDoTerminaEmCurso) {
        const Termina::Rodada& r = mRodadaDoTermina;
        const float u = agora - mInicioDaRodadaDoTermina;
        if (!mVeredito && u >= Termina::kPensando) {
            MostrarVeredito(Termina::Para(r.programa, r.n));
            TrocarAnuncio(Termina::kFaseDoTermina, Termina::Placar(r, mVeredito));
        }
        if (mVeredito && mFimDaRodadaDoTermina < 0.0f) {
            // O laco roda: uma volta a cada porVolta, o contador mostra o n.
            const float rodando = u - Termina::kPensando - 0.15f;
            const bool para = *mVeredito;
            while (rodando >= mDegrauDoTermina.porVolta * static_cast<float>(mVoltasDadas) &&
                   mVoltasDadas + 1 < static_cast<int>(mValoresDoLaco.size()) && (para || rodando < mCtrlC)) {
                ++mVoltasDadas;
                DarVolta();
                EscreverContador("n = " + std::to_string(mValoresDoLaco[static_cast<size_t>(mVoltasDadas)]), kMolduraDoCanto);
            }
            if (para && mVoltasDadas + 1 >= static_cast<int>(mValoresDoLaco.size())) {
                EscreverContador("fim", kRespostaSim);
                mFimDaRodadaDoTermina = agora;
            } else if (!para && rodando >= mCtrlC) {
                EscreverContador("^C", kRespostaNao);
                mFimDaRodadaDoTermina = agora;
            }
        }
        if (mFimDaRodadaDoTermina >= 0.0f && agora >= mFimDaRodadaDoTermina + Termina::kDepois) {
            mRodadaDoTerminaEmCurso = false;
            mProximaRodadaDoTermina = agora;
        }
    }
    // O contador acompanha o professor, embaixo do cartao.
    if (mContador) mContador->SetPosition(GetPosition() + Vector2(0.0f, 72.0f));
}

// A final: as excecoes.

namespace {
    constexpr SDL_Color kMolduraDoFinally{255, 206, 92, 255};
    constexpr SDL_Color kFundoDoFinally{90, 64, 16, 140};
    constexpr SDL_Color kMolduraDoCatch{96, 222, 112, 255};
    constexpr SDL_Color kFundoDoCatch{20, 60, 36, 150};
    constexpr int kOrdemDasFaixas = 52;
}

Vector2 Luizinho::MeioDaFaixa(const int i) const {
    const SDL_FRect campo = Campo();
    const Excecao::Retangulo f = Excecao::Faixa(i, campo.w);
    return Vector2(campo.x + f.x + f.w / 2.0f, campo.y + f.y + f.h / 2.0f);
}

void Luizinho::PintarFaixa(const int i, const SDL_Color moldura, const SDL_Color fundo) {
    if (i < 0 || i >= Excecao::kMaiorPilha) return;
    const FaixaEmCampo& f = mFaixas[static_cast<size_t>(i)];
    if (f.painel) f.painel->Pintar(moldura, fundo);
    if (f.canto) f.canto->Pintar(moldura, kFundoDoCanto, kTintaDoCanto);
}

void Luizinho::Empilhar(const int i) {
    if (i < 0 || i >= Excecao::kMaiorPilha || i >= static_cast<int>(mRodada.pilha.size())) return;
    const SDL_FRect campo = Campo();
    const Excecao::Retangulo r = Excecao::Faixa(i, campo.w);
    FaixaEmCampo& f = mFaixas[static_cast<size_t>(i)];

    auto painel = std::make_unique<PainelDeCodigo>(mScene, static_cast<int>(r.w), static_cast<int>(r.h), kOrdemDasFaixas);
    painel->SetPosition(MeioDaFaixa(i));
    painel->Pintar(kMolduraDoPainel, kFundoDoPainel);
    f.painel = painel.get();
    mScene->AddActor(std::move(painel));

    const std::string texto = Excecao::Rotulo(mRodada.pilha[static_cast<size_t>(i)]);
    const float largura = LarguraDoCanto(texto);
    auto canto = std::make_unique<EtiquetaDeCodigo>(mScene, texto, static_cast<int>(largura),
                                                    static_cast<int>(kAlturaDoCanto), kOrdemDosCantos);
    canto->SetPosition(Vector2(campo.x + r.x + 10.0f + largura / 2.0f, campo.y + r.y + r.h / 2.0f));
    canto->Pintar(kMolduraDoCanto, kFundoDoCanto, kTintaDoCanto);
    f.canto = canto.get();
    mScene->AddActor(std::move(canto));
}

void Luizinho::Desempilhar(const int i, const bool quebrando) {
    if (i < 0 || i >= Excecao::kMaiorPilha) return;
    FaixaEmCampo& f = mFaixas[static_cast<size_t>(i)];
    if (!f.painel && !f.canto) return;

    if (quebrando) {
        // A faixa se quebra, e os destrocos caem numa cortina.
        const SDL_FRect campo = Campo();
        const auto xs = Excecao::Cortina(PosicaoDoAluno().x - campo.x, campo.w, mDegrauDasExcecoes.entreDestrocos);
        const float y = MeioDaFaixa(i).y;
        const auto cacos = DispararEm(Excecao::kGatilhoDoDestroco, Vector2(campo.x + campo.w / 2.0f, y),
                                      static_cast<int>(xs.size()), 90.0f, 0.0f, mDegrauDasExcecoes.rapidez);
        for (size_t k = 0; k < cacos.size() && k < xs.size(); ++k) {
            cacos[k]->SetPosition(Vector2(campo.x + xs[k], y));
            Cara(cacos[k], Excecao::kCaraDoDestroco);
        }
    }
    if (f.painel) f.painel->SetState(ActorState::Destroy);
    if (f.canto) f.canto->SetState(ActorState::Destroy);
    f = FaixaEmCampo{};
}

void Luizinho::DesmontarExcecoes() {
    for (int i = 0; i < Excecao::kMaiorPilha; ++i) Desempilhar(i, false);
    if (Vivo(mExcecao)) mExcecao->Kill();
    mExcecao = nullptr;
    RestaurarAnuncio(Excecao::kFaseDasExcecoes);
    EscreverOCodigo("");
    mNasExcecoes = false;
    mRodadaDaVez = -1;
    mPassos.clear();
    mAlvo.reset();
}

void Luizinho::ComecarRodada(const int k) {
    // O que sobrou da rodada anterior retorna, sem quebrar.
    for (int i = 0; i < Excecao::kMaiorPilha; ++i) Desempilhar(i, false);
    if (Vivo(mExcecao)) mExcecao->Kill();
    mExcecao = nullptr;

    mRodadaDaVez = k;
    mRodada = Excecao::RodadaDaLuta(mSorteioDasRodadas, k);

    mPassos = Excecao::Propagar(mRodada);
    mProximoPasso = 0;
    mEmpilhados = 0;
    mLancou = false;
    mRetornou = false;
    mCapturouEm = -1;
    const float fracao = static_cast<float>(Random::GetSeed() % 1001u) / 1000.0f;
    mXDaRodada = Campo().x + Excecao::kXMinimo + fracao * (Excecao::kXMaximo - Excecao::kXMinimo);
    TrocarAnuncio(Excecao::kFaseDasExcecoes, Excecao::PlacarDasChamadas(mRodada));
    EscreverOCodigo("");
}

void Luizinho::ExecutarPasso(const Excecao::Passo& p) {
    switch (p.o) {
        case Excecao::Acontece::Finally: {
            // O finally roda de qualquer jeito: um anel de onde a excecao passa.
            PintarFaixa(p.quadro, kMolduraDoFinally, kFundoDoFinally);
            const Vector2 onde(mXDaRodada - Excecao::kAEsquerda, MeioDaFaixa(p.quadro).y);
            const int n = Excecao::kAnelDoFinally;
            const auto anel = DispararEm(Excecao::kGatilhoDoFinally, onde, n,
                                         Anel::Centro(n, AnguloAteOAluno(onde)), Anel::Abertura(n),
                                         mDegrauDasExcecoes.rapidez);
            for (BossProjectile* a : anel) Cara(a, Excecao::kCaraDoFinally);
            break;
        }
        case Excecao::Acontece::Desempilha:
            Desempilhar(p.quadro, true);
            // O ponto de execucao sobe para quem chamou.
            if (p.quadro > 0) mAlvo = Vector2(mXDaRodada, MeioDaFaixa(p.quadro - 1).y);
            break;
        case Excecao::Acontece::Captura:
            mCapturouEm = p.quadro;
            PintarFaixa(p.quadro, kMolduraDoCatch, kFundoDoCatch);
            if (Vivo(mExcecao)) mExcecao->Kill();
            mExcecao = nullptr;
            mAlvo = Vector2(mXDaRodada, MeioDaFaixa(p.quadro).y);
            TrocarAnuncio(Excecao::kFaseDasExcecoes, Excecao::PlacarDoDesfecho(mRodada));
            EscreverOCodigo(UltimaLinha(Excecao::PlacarDoDesfecho(mRodada)));
            break;
        case Excecao::Acontece::Escapa:
            // Ninguem tratou: o programa aborta.
            if (Vivo(mExcecao)) mExcecao->Kill();
            mExcecao = nullptr;
            TrocarAnuncio(Excecao::kFaseDasExcecoes, Excecao::PlacarDoDesfecho(mRodada));
            EscreverOCodigo(UltimaLinha(Excecao::PlacarDoDesfecho(mRodada)));
            break;
    }
}

void Luizinho::AtualizarExcecoes() {
    if (mExcecao && !Vivo(mExcecao)) mExcecao = nullptr;

    const auto* fsm = GetComponent<FSMComponent>();
    const bool aqui = fsm && fsm->GetStateName() == Excecao::kFaseDasExcecoes && !EhClone();
    if (!aqui) {
        if (mNasExcecoes) DesmontarExcecoes();
        return;
    }
    if (!mNasExcecoes) {
        mNasExcecoes = true;
        mRodadaDaVez = -1;
        mAlvo = Vector2(Campo().x + Campo().w / 2.0f, MeioDaFaixa(0).y);
    }

    const float t = fsm->GetStateTime();
    if (t < Excecao::kPrimeiro) return;
    const int k = std::min(Excecao::kRodadas - 1, static_cast<int>((t - Excecao::kPrimeiro) / Excecao::kPorRodada));
    if (k != mRodadaDaVez) ComecarRodada(k);
    const float u = t - (Excecao::kPrimeiro + static_cast<float>(k) * Excecao::kPorRodada);

    // As chamadas empilham, e o professor desce ate a mais funda.
    while (mEmpilhados < mRodada.pilha.size() && u >= static_cast<float>(mEmpilhados) * Excecao::kEntreChamadas) {
        Empilhar(static_cast<int>(mEmpilhados));
        mAlvo = Vector2(mXDaRodada, MeioDaFaixa(static_cast<int>(mEmpilhados)).y);
        ++mEmpilhados;
    }

    // O lancamento: a excecao nasce no professor, na faixa de quem lanca.
    const int ultimo = static_cast<int>(mRodada.pilha.size()) - 1;
    if (!mLancou && u >= Excecao::kLancamento) {
        mLancou = true;
        TrocarAnuncio(Excecao::kFaseDasExcecoes, Excecao::PlacarDoLancamento(mRodada));
        EscreverOCodigo(UltimaLinha(Excecao::PlacarDoLancamento(mRodada)));
        const auto criada = DispararEm(Excecao::kGatilhoDaExcecao,
                                       Vector2(mXDaRodada - Excecao::kAEsquerda, MeioDaFaixa(ultimo).y), 1);
        if (!criada.empty()) {
            mExcecao = criada.front();
            mExcecao->DefinirEnfeite(true);
            Cara(mExcecao, Excecao::CaraDaExcecao(mRodada.lancada));
        }
    }
    if (!mLancou) return;

    // Ela sobe uma faixa a cada kPorQuadro.
    const float subindo = u - Excecao::kLancamento;
    if (Vivo(mExcecao)) {
        const float passo = Excecao::kAlturaDaFaixa + Excecao::kEntreFaixas;
        const float y = MeioDaFaixa(ultimo).y - passo * subindo / Excecao::kPorQuadro;
        mExcecao->SetPosition(Vector2(mXDaRodada - Excecao::kAEsquerda, y));
    }
    while (mProximoPasso < mPassos.size() && subindo >= mPassos[mProximoPasso].quando) {
        ExecutarPasso(mPassos[mProximoPasso++]);
    }

    // Quem sobrou retorna, depois do desfecho.
    if (!mRetornou && !mPassos.empty() && subindo >= mPassos.back().quando + Excecao::kRetorno) {
        mRetornou = true;
        for (int i = 0; i < Excecao::kMaiorPilha; ++i) Desempilhar(i, false);
        // A ultima rodada chega ao fim do programa: o "end" do Pascal com o ponto final.
        if (mRodadaDaVez == Excecao::kRodadas - 1) EscreverOCodigo(Excecao::kFimDoPrograma);
    }
}
