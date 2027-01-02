//
// O quadro da prova final do semestre, e a animacao em que ele chega.
//

#include "AberturaDaProvaFinal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "QuadroGamer.h"
#include "Scene.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Aluno/Boletim.h"
#include "../Aluno/HorasDoSemestre.h"
#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Curso/MateriasArquivo.h"
#include "../Interface/Idioma.h"
#include "../Interface/Conforto.h"
#include "../Interface/ProvaGamerAbre.h"
#include "../Interface/SubstitutivaChega.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Game.h"

namespace Abre = ProvaGamerAbre;

namespace {
    // As camadas: o escuro atras dos cartoes da cena (100 e 255), e o quadro por cima deles.
    constexpr int kOrdemDoVeu = 90;
    constexpr int kOrdemDosCacos = 280;
    constexpr int kOrdemDoFundo = 300;
    constexpr int kOrdemDoProfessor = 306;
    constexpr int kOrdemDoNeon = 308;
    constexpr int kOrdemDasSombras = 311;
    constexpr int kOrdemDosTextos = 312;
    constexpr int kOrdemDoTubo = 320;
    constexpr int kOrdemDoClarao = 340;

    /// O quadro.
    const Vector2 kMeio(600.0f, 381.0f);
    const Vector2 kTamanho(960.0f, 352.0f);
    /// A coluna dos textos, a direita do professor.
    constexpr float kColuna = 752.0f;
    constexpr float kLarguraDaColuna = 610.0f;
    const Vector2 kProfessorEm(284.0f, 392.0f);
    constexpr float kEscalaDoProfessor = 2.5f;
    constexpr float kEstrelasEmX = 676.0f;
    constexpr float kEstrelasEmY = 434.0f;
    constexpr float kEntreEstrelas = 50.0f;
    /// As que cabem numa prova de sempre; as outras vem em neon, falhando.
    constexpr int kEstrelasDeSempre = 5;
    /// Onde os cacos caem, e o horizonte do chao de neon.
    constexpr float kChao = 716.0f;
    constexpr float kHorizonte = 565.0f;
    constexpr float kPeDaTela = 752.0f;

    const SDL_Color kBranco{255, 255, 255, 255};
    const SDL_Color kOuro{255, 214, 90, 255};
    const Vector3 kMagenta(1.0f, 0.42f, 0.92f);

    /// Uma estrela de fliperama, em pixels.
    constexpr int kLadoDaEstrela = 9;
    constexpr std::array<const char*, kLadoDaEstrela> kDaEstrela{
        "....#....", "....#....", "...###...", "#########", ".#######.", "..#####..", "..#####..", ".###.###.", ".#.....#."};

    SDL_Color ComAlfa(SDL_Color cor, const float alfa) {
        cor.a = static_cast<Uint8>(std::clamp(alfa, 0.0f, 255.0f));
        return cor;
    }
    SDL_Color Entre(const SDL_Color& a, const SDL_Color& b, const float u) {
        const auto mistura = [u](const Uint8 x, const Uint8 y) {
            return static_cast<Uint8>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * u);
        };
        return SDL_Color{mistura(a.r, b.r), mistura(a.g, b.g), mistura(a.b, b.b), mistura(a.a, b.a)};
    }
    void Quadrado(DrawLinhasComponent& onde, const Vector2& meio, const float lado, const SDL_Color cor) {
        onde.Preencher(meio - Vector2(lado, lado) * 0.5f, meio + Vector2(lado, lado) * 0.5f, cor);
    }
    void Estrela(DrawLinhasComponent& onde, const Vector2& meio, const float pixel, const SDL_Color cor) {
        const Vector2 canto = meio - Vector2(pixel, pixel) * (static_cast<float>(kLadoDaEstrela) * 0.5f);
        for (int y = 0; y < kLadoDaEstrela; ++y) {
            const char* linha = kDaEstrela[static_cast<std::size_t>(y)];
            for (int x = 0; x < kLadoDaEstrela; ++x) {
                if (linha[x] != '#') continue;
                int fim = x;
                while (fim + 1 < kLadoDaEstrela && linha[fim + 1] == '#') ++fim;
                onde.Preencher(canto + Vector2(static_cast<float>(x), static_cast<float>(y)) * pixel,
                               canto + Vector2(static_cast<float>(fim + 1), static_cast<float>(y + 1)) * pixel, cor);
                x = fim;
            }
        }
    }
}

AberturaDaProvaFinal::AberturaDaProvaFinal(Scene& cena, Font* fonte, const Pedido& pedido, std::vector<Cartao> cartoes,
                                           const Vector2& tamanhoDoCartao, DrawTextComponent* titulo, DrawTextComponent* subtitulo)
    : mCena(cena), mFonte(fonte), mCartoes(std::move(cartoes)), mTamanhoDoCartao(tamanhoDoCartao), mTitulo(titulo),
      mSubtitulo(subtitulo), mLugarDoTitulo(titulo->GetOwner()->GetPosition()), mTituloDeAntes("SEMESTRE CONCLUÍDO"),
      mTituloDoQuadro(pedido.substitutiva ? "CONTINUE?" : "FASE FINAL DESBLOQUEADA"), mTituloEscrito(mTituloDeAntes)
{
    for (const Cartao& c : mCartoes) {
        std::vector<Vector2> lugares;
        for (const Actor* a : c.atores) lugares.push_back(a->GetPosition());
        mLugares.push_back(std::move(lugares));
    }
    mVeu = NovasLinhas(kOrdemDoVeu);
    mCacos = NovasLinhas(kOrdemDosCacos);
    mFundo = NovasLinhas(kOrdemDoFundo);
    mNeon = NovasLinhas(kOrdemDoNeon);
    mTubo = NovasLinhas(kOrdemDoTubo);
    mClarao = NovasLinhas(kOrdemDoClarao);
    for (int lado = 0; lado < 2; ++lado) {
        mSombrasDoTitulo[lado] = CriarTexto(cena, fonte, mTituloDoQuadro, mLugarDoTitulo, 52, 1000, 60, 254);
        mSombrasDoTitulo[lado]->SetColor(lado == 0 ? QuadroGamer::kSombraVermelha : QuadroGamer::kSombraCiano);
        mSombrasDoTitulo[lado]->SetIsVisible(false);
    }
    mTerminal = CriarTexto(cena, fonte, " ", Vector2(kMeio.x, 400.0f), 34, 900, 44, kOrdemDosTextos);
    mTerminal->SetColor(Vector3(0.45f, 1.0f, 0.62f));
    mLinhaDoTerminal = Idioma::NaTela(pedido.substitutiva ? Abre::kOutraVida : Abre::kFaltouUma);   // inteira: ela sai letra a letra
    CriarQuadro(pedido);

    switch (pedido.comeco) {
        case Comeco::Inteira:      break;
        case Comeco::Substitutiva:
            mTempo = Abre::kDaSubstitutiva;
            cena.GetGame()->CalarAMusicaDasTelas();
            break;
        case Comeco::Pronta:       mTempo = Abre::kMusica; break;
    }
    Atualizar(0.0f);
}

DrawLinhasComponent* AberturaDaProvaFinal::NovasLinhas(const int ordem) {
    return mCena.AddActor(std::make_unique<Actor>(&mCena))->AddComponent<DrawLinhasComponent>(ordem);
}

AberturaDaProvaFinal::Texto& AberturaDaProvaFinal::NovoTexto(const std::string& conteudo, const Vector2& onde, const int letra,
                                                             const float largura, const Vector3& cor, const float quando) {
    Texto t;
    t.desenho = CriarTexto(mCena, mFonte, conteudo, onde, letra, static_cast<int>(largura), letra + 10, kOrdemDosTextos);
    t.desenho->SetLarguraDeQuebra(4000);
    t.desenho->SetColor(cor);
    t.lugar = onde;
    t.quando = quando;
    mTextos.push_back(t);
    return mTextos.back();
}

void AberturaDaProvaFinal::CriarQuadro(const Pedido& pedido) {
    const Materias::Materia* m = Materias::Carregadas().Por(pedido.materia);
    const std::string nome = m ? m->nome : "?";

    // O professor: o desenho dele na luta, bem maior.
    auto professor = std::make_unique<Actor>(&mCena);
    mLugarDoProfessor = kProfessorEm;
    professor->SetPosition(mLugarDoProfessor);
    mProfessor = professor->AddComponent<DrawAnimatedComponent>(Caminhos::Asset("Teachers/DPIBHFerreiraAnimado.png"),
                                                                Caminhos::Asset("Teachers/DPIBHFerreiraAnimado.json"), kOrdemDoProfessor);
    mProfessor->AddAnimation("Idle", {0, 1, 2, 3});
    mProfessor->SetAnimation("Idle");
    mProfessor->SetAnimFPS(5.0f);
    mProfessor->SetEscalaPropria(kEscalaDoProfessor);
    mCena.AddActor(std::move(professor));

    // O nome, com as sombras dele por baixo.
    const Vector2 doNome(kColuna, 279.0f);
    for (const Vector3& cor : {QuadroGamer::kSombraVermelha, QuadroGamer::kSombraCiano}) {
        mTextos.push_back({CriarTexto(mCena, mFonte, nome, doNome, 104, 600, 120, kOrdemDasSombras), doNome, Abre::kNome, 0.0f});
        mTextos.back().desenho->SetColor(cor);
    }
    NovoTexto(nome, doNome, 104, 600.0f, Color::White, Abre::kNome);
    mNome = mTextos.size() - 1;

    const auto linha = [](const int k) { return Abre::kLinhas + Abre::kEntreLinhas * static_cast<float>(k); };
    NovoTexto(m ? m->nomeCompleto : "", Vector2(kColuna, 350.0f), 27, kLarguraDaColuna, Vector3(0.45f, 0.93f, 1.0f), linha(0));
    NovoTexto("CHEFE SECRETO: " + (m ? m->professor : ""), Vector2(kColuna, 388.0f), 24, kLarguraDaColuna, Color::White, linha(1));
    NovoTexto("DIFICULDADE", Vector2(560.0f, 433.0f), 24, 180.0f, Color::LightYellow, Abre::kEstrelas);
    if (pedido.substitutiva) {
        const std::string nota = pedido.notaDeAntes ? "Na primeira tentativa: " + Boletim::Nota(*pedido.notaDeAntes) : "A Prova Substitutiva dá mais uma tentativa";
        NovoTexto(nota, Vector2(kColuna, 476.0f), 24, kLarguraDaColuna, Color::Gold, linha(2));
    } else {
        NovoTexto("RECOMPENSA: " + HorasDoSemestre::EmHoras(pedido.horas) + " complementares", Vector2(kColuna, 476.0f), 24,
                  kLarguraDaColuna, Color::Gold, linha(2));
    }
    NovoTexto(pedido.substitutiva ? "ÚLTIMA VIDA" : "ACEITA O DESAFIO?", Vector2(kColuna, 523.0f), 32, kLarguraDaColuna, kMagenta, Abre::kFim)
        .pisca = 0.9f;
    NovoTexto("FASE FINAL", Vector2(kMeio.x + kTamanho.x / 2.0f - 84.0f, kMeio.y - kTamanho.y / 2.0f + 30.0f), 19, 130.0f, kMagenta,
              Abre::kRevela).pisca = 0.9f;
}

bool AberturaDaProvaFinal::Chegando() const { return mTempo < Abre::kFim; }

bool AberturaDaProvaFinal::PodePular() const { return Chegando() && mTempo >= Abre::kPodePular; }

void AberturaDaProvaFinal::Pular() {
    if (!PodePular()) return;
    if (auto* audio = mCena.GetGame()->GetAudio(); audio && mSom.IsValid()) audio->StopSound(mSom);
    mSom.Reset();
    mTempo = Abre::kMusica;
    mCena.GetGame()->TocarAProvaGamer();
    Atualizar(0.0f);
}

void AberturaDaProvaFinal::Atualizar(const float deltaTime) {
    const float antes = mTempo;
    mTempo += deltaTime;
    if (deltaTime > 0.0f) TocarOsSons(antes, mTempo);
    const float t = mTempo;
    const Vector2 tremor = Abre::Tremor(t) * Conforto::Tremor(1.0f);
    for (DrawLinhasComponent* d : {mVeu, mCacos, mFundo, mNeon, mTubo, mClarao}) d->Limpar();

    const Vector2 tela(static_cast<float>(mCena.GetGame()->GetWindowWidth()), static_cast<float>(mCena.GetGame()->GetWindowHeight()));
    mVeu->Preencher(Vector2::Zero, tela, {8, 2, 18, static_cast<Uint8>(255.0f * Abre::Veu(t))});
    DesenharOChao(t);
    DesenharOsCartoes(t, tremor);
    if (const std::string linha = Abre::Terminal(t, mLinhaDoTerminal); linha != mEscritoNoTerminal) {
        mEscritoNoTerminal = linha;
        mTerminal->SetText(linha.empty() ? " " : linha + "_");
    }
    // Engolida com o resto.
    mTerminal->SetIsVisible(!mEscritoNoTerminal.empty() && t < Abre::kSobe + 0.45f);
    DesenharOQuadro(t, tremor);
    DesenharOImpacto(t);
    DesenharAFalha(t);
    EscreverOTitulo(t, tremor);
}

void AberturaDaProvaFinal::TocarOsSons(const float antes, const float agora) {
    Game* jogo = mCena.GetGame();
    const auto passou = [&](const float quando) { return antes < quando && agora >= quando; };
    if (passou(Abre::kFalha)) jogo->CalarAMusicaDasTelas();
    if (passou(Abre::kMusica)) jogo->TocarAProvaGamer();
    auto* audio = jogo->GetAudio();
    if (!audio) return;
    for (const float falha : {Abre::kFalha, Abre::kSegundaFalha}) {
        if (passou(falha)) audio->PlaySound("gamer_falha.wav", false);
    }
    const int quantos = static_cast<int>(mCartoes.size());
    for (int k = 0; k < quantos; ++k) {
        const float quebra = Abre::QuandoQuebra(k, quantos);
        if (passou(quebra - Abre::kAntesDeQuebrar)) audio->PlaySound("gamer_racha.wav", false);
        // Os tres estilhacos, cada vez mais agudos: a pressa se ouve.
        const int qual = 1 + Abre::VezDe(k, quantos) * 3 / quantos;
        if (passou(quebra)) audio->PlaySound("gamer_quebra" + std::to_string(qual) + ".wav", false);
    }
    // Uma tecla a cada duas letras do terminal.
    const auto letras = [this](const float t) { return Abre::Terminal(t, mLinhaDoTerminal).size() / 2; };
    if (letras(antes) < letras(agora)) audio->PlaySound("gamer_tecla.wav", false);
    if (passou(Abre::kSobe)) mSom = audio->PlaySound("abertura_gamer.ogg", false);
}

void AberturaDaProvaFinal::DesenharOsCartoes(const float t, const Vector2& tremor) {
    const int quantos = static_cast<int>(mCartoes.size());
    for (int k = 0; k < quantos; ++k) {
        const auto i = static_cast<std::size_t>(k);
        const Cartao& c = mCartoes[i];
        const float quebra = Abre::QuandoQuebra(k, quantos);
        const bool inteiro = t < quebra;
        const bool racha = inteiro && t >= quebra - Abre::kAntesDeQuebrar;
        Vector2 desvio = tremor;
        if (Abre::Falhando(t)) desvio.x += Conforto::Tremor(1.0f) * (Math::RuidoFixo(k + 10 * static_cast<int>(t / 0.04f), 21) - 0.5f) * 30.0f;
        if (racha) desvio.x += Conforto::Tremor(static_cast<int>(t / 0.033f) % 2 == 0 ? 5.0f : -5.0f);
        for (std::size_t a = 0; a < c.atores.size(); ++a) {
            // Antes da primeira falha quem os move e a fila da cena.
            if (t >= Abre::kFalha) c.atores[a]->SetPosition(mLugares[i][a] + desvio);
            if (auto* desenho = c.atores[a]->GetComponent<DrawComponent>(); desenho && !inteiro) desenho->SetIsVisible(false);
        }
        if (racha) {
            // As duas rachas da substitutiva, a segunda no meio do caminho.
            for (int qual = 0; qual < 2; ++qual) {
                if (t < quebra - Abre::kAntesDeQuebrar * (qual == 0 ? 1.0f : 0.5f)) continue;
                const std::vector<Vector2> pontos = SubstitutivaChega::Racha(qual);
                for (std::size_t p = 1; p < pontos.size(); ++p) {
                    const auto naTela = [&](const Vector2& q) {
                        return c.meio + desvio + Vector2(q.x * mTamanhoDoCartao.x, q.y * mTamanhoDoCartao.y);
                    };
                    for (const float lado : {-1.0f, 0.0f, 1.0f}) {
                        mCacos->Acrescentar(naTela(pontos[p - 1]) + Vector2(lado, 0.0f), naTela(pontos[p]) + Vector2(lado, 0.0f),
                                            lado == 0.0f ? kBranco : QuadroGamer::kCiano);
                    }
                }
            }
            continue;
        }
        if (inteiro) continue;
        for (int caco = 0; caco < Abre::kCacos; ++caco) {
            const Abre::Caco p = Abre::Pedaco(t, k, caco, c.meio, mTamanhoDoCartao.x, mTamanhoDoCartao.y, quebra, kChao, kMeio);
            if (p.lado <= 0.0f) continue;
            const int coluna = caco % Abre::kColunas, fileira = caco / Abre::kColunas;
            const bool daMoldura = coluna == 0 || fileira == 0 || coluna == Abre::kColunas - 1 || fileira == Abre::kFileiras - 1;
            const SDL_Color neon = QuadroGamer::Neon(static_cast<float>(k + caco) * 0.37f, 255);
            Quadrado(*mCacos, p.onde + tremor, p.lado, Entre(daMoldura ? c.moldura : c.fundo, neon, p.neon));
        }
    }
    // O meio que engole os cacos, cada vez mais claro.
    if (t >= Abre::kSobe && t < Abre::kImpacto && !mCartoes.empty()) {
        const float u = (t - Abre::kSobe) / (Abre::kImpacto - Abre::kSobe);
        mCacos->Clarear(kMeio, 24.0f + 130.0f * u * u, ComAlfa(QuadroGamer::Neon(t * 1.5f, 255), 20.0f + 90.0f * u));
    }
}

void AberturaDaProvaFinal::DesenharOChao(const float t) {
    const float d = t - Abre::kImpacto;
    if (d < 0.0f) return;
    const float chega = std::min(1.0f, d / 0.8f);
    const float largura = static_cast<float>(mCena.GetGame()->GetWindowWidth());
    const SDL_Color cor = QuadroGamer::DaMoldura(t, static_cast<Uint8>(58.0f * chega));
    // O chao em perspectiva: as linhas que vem para perto, e as que saem do ponto de fuga.
    constexpr int kFaixas = 9;
    for (int k = 0; k < kFaixas; ++k) {
        const float u = (static_cast<float>(k) + std::fmod(t * 0.9f, 1.0f)) / static_cast<float>(kFaixas);
        const float y = kHorizonte + (kPeDaTela - kHorizonte) * u * u;
        mVeu->Acrescentar(Vector2(0.0f, y), Vector2(largura, y), cor);
    }
    constexpr int kRaios = 13;
    for (int k = -kRaios; k <= kRaios; ++k) {
        const float x = static_cast<float>(k);
        mVeu->Acrescentar(Vector2(kMeio.x + x * 46.0f, kHorizonte), Vector2(kMeio.x + x * 170.0f, kPeDaTela), cor);
    }
    // Os pixels que sobem dos dois lados do quadro.
    constexpr int kPixels = 34;
    for (int k = 0; k < kPixels; ++k) {
        const float vida = 3.0f + 3.0f * Math::RuidoFixo(k, 31);
        const float u = std::fmod(t / vida + Math::RuidoFixo(k, 32), 1.0f);
        const float x = largura * Math::RuidoFixo(k, 33);
        const float luz = 190.0f * chega * std::sin(Math::Pi * u);
        Quadrado(*mVeu, Vector2(x, kPeDaTela - (kPeDaTela - 40.0f) * u), 3.0f + 4.0f * Math::RuidoFixo(k, 34),
                 QuadroGamer::Neon(static_cast<float>(k) * 0.31f, static_cast<Uint8>(luz)));
    }
}

void AberturaDaProvaFinal::DesenharOQuadro(const float t, const Vector2& tremor) {
    const Vector2 aberto = Abre::Aberto(t);
    const bool naTela = aberto.x > 0.0f;
    const Vector2 meia(kTamanho.x * 0.5f * aberto.x, kTamanho.y * 0.5f * aberto.y);
    const Vector2 meio = kMeio + tremor;
    const Vector2 de = meio - meia, ate = meio + meia;
    const float noQuadro = t - Abre::kImpacto;
    const bool inteiro = aberto.y >= 1.0f && noQuadro >= 0.25f;

    if (naTela) {
        mFundo->Preencher(de, ate, SDL_Color{18, 6, 32, 244});
        const SDL_Color moldura = QuadroGamer::DaMoldura(noQuadro, 255);
        // A luz atras do professor, que pulsa.
        if (inteiro) mFundo->Clarear(mLugarDoProfessor + tremor, 142.0f + 8.0f * std::sin(t * 3.0f), ComAlfa(moldura, 70.0f));
        for (int k = 0; k < 3; ++k) {
            const Vector2 folga(static_cast<float>(k), static_cast<float>(k));
            QuadroGamer::Contorno(*mNeon, de - folga, ate + folga, moldura);
        }
        QuadroGamer::Brilho(*mNeon, de - Vector2(2.0f, 2.0f), ate + Vector2(2.0f, 2.0f), noQuadro);
        if (inteiro) {
            QuadroGamer::Mira(*mNeon, de, ate, 40.0f);
            QuadroGamer::Varredura(*mTubo, de, ate, noQuadro);
            QuadroGamer::Fatias(*mTubo, de, ate, noQuadro);
            QuadroGamer::Faiscas(*mNeon, de, ate, noQuadro, 26);
        }
    }

    // O professor: a silhueta, com o contorno em neon, ate acender.
    const bool aceso = t >= Abre::kRevela;
    mProfessor->SetIsVisible(inteiro);
    mProfessor->GetOwner()->SetPosition(mLugarDoProfessor + tremor);
    const Uint8 cor = aceso ? 255 : 0;
    mProfessor->SetColor(cor, cor, cor);
    mProfessor->DefinirContorno(true, QuadroGamer::DaMoldura(noQuadro + 1.0f, 255));

    for (std::size_t k = 0; k < mTextos.size(); ++k) {
        const Texto& texto = mTextos[k];
        const bool aparece = t >= texto.quando && (texto.pisca <= 0.0f || std::fmod(t - texto.quando, texto.pisca) < texto.pisca * 0.67f);
        texto.desenho->SetIsVisible(aparece);
        Vector2 onde = texto.lugar + tremor;
        // As sombras do nome vem antes dele na lista.
        if (k + 2 == mNome || k + 1 == mNome) {
            const float longe = std::max(Abre::Aberracao(t), QuadroGamer::Aberracao(std::max(0.0f, noQuadro)) + 1.0f);
            onde.x += k + 2 == mNome ? -longe : longe;
        }
        texto.desenho->GetOwner()->SetPosition(onde);
    }
    if (inteiro) DesenharAsEstrelas(t, tremor);
}

void AberturaDaProvaFinal::DesenharAsEstrelas(const float t, const Vector2& tremor) {
    for (int k = 0; k < Abre::kQuantasEstrelas; ++k) {
        const float tamanho = Abre::Estrela(t, k);
        if (tamanho <= 0.0f) break;
        Vector2 onde = Vector2(kEstrelasEmX + kEntreEstrelas * static_cast<float>(k), kEstrelasEmY) + tremor;
        const float pixel = 3.4f * tamanho;
        if (k < kEstrelasDeSempre) {
            Estrela(*mNeon, onde, pixel, tamanho > 1.3f ? kBranco : kOuro);
            continue;
        }
        // As que nao cabem: em neon, e tremendo.
        const int vez = static_cast<int>(t / 0.09f);
        onde = onde + Vector2(std::round((Math::RuidoFixo(vez, 41 + k) - 0.5f) * 5.0f), std::round((Math::RuidoFixo(vez, 61 + k) - 0.5f) * 5.0f));
        Estrela(*mNeon, onde + Vector2(-3.0f, 0.0f), pixel, ComAlfa(QuadroGamer::kCiano, 150.0f));
        Estrela(*mNeon, onde + Vector2(3.0f, 0.0f), pixel, ComAlfa(QuadroGamer::kMagenta, 200.0f));
        Estrela(*mNeon, onde, pixel, tamanho > 1.3f ? kBranco : SDL_Color{255, 92, 120, 255});
    }
}

void AberturaDaProvaFinal::DesenharOImpacto(const float t) {
    const float d = t - Abre::kImpacto;
    const Vector2 tela(static_cast<float>(mCena.GetGame()->GetWindowWidth()), static_cast<float>(mCena.GetGame()->GetWindowHeight()));
    if (const float clarao = Abre::Clarao(t); clarao > 0.0f) mClarao->Preencher(Vector2::Zero, tela, ComAlfa(kBranco, Conforto::Clarao(210.0f * clarao)));
    // As ondas do impacto: o contorno do quadro, que se abre para fora da tela.
    for (int k = 0; k < 4; ++k) {
        const float u = (d - 0.09f * static_cast<float>(k)) / 0.7f;
        if (u <= 0.0f || u >= 1.0f) continue;
        const Vector2 meia = kTamanho * 0.5f + Vector2(520.0f, 360.0f) * u;
        const SDL_Color cor = QuadroGamer::Neon(static_cast<float>(k) * 0.75f, static_cast<Uint8>(230.0f * (1.0f - u)));
        for (int g = 0; g < 4; ++g) {
            const Vector2 folga(static_cast<float>(g), static_cast<float>(g));
            QuadroGamer::Contorno(*mClarao, kMeio - meia - folga, kMeio + meia + folga, cor);
        }
    }
    // Os pixels que saltam dele, para todo lado.
    constexpr int kPixels = 110;
    constexpr float kVida = 1.3f;
    if (d < 0.0f || d >= kVida) return;
    for (int k = 0; k < kPixels; ++k) {
        const float angulo = 2.0f * Math::Pi * Math::RuidoFixo(k, 51);
        const Vector2 rumo(std::cos(angulo), std::sin(angulo));
        const Vector2 sai(rumo.x * kTamanho.x * 0.5f, rumo.y * kTamanho.y * 0.5f);
        const float corre = (260.0f + 620.0f * Math::RuidoFixo(k, 52)) * d * (1.0f - 0.35f * d / kVida);
        const Vector2 onde = kMeio + sai + rumo * corre + Vector2(0.0f, 340.0f * d * d);
        Quadrado(*mClarao, onde, 5.0f + 9.0f * Math::RuidoFixo(k, 53) * (1.0f - d / kVida),
                 QuadroGamer::Neon(3.0f * Math::RuidoFixo(k, 54), static_cast<Uint8>(255.0f * (1.0f - d / kVida))));
    }
}

void AberturaDaProvaFinal::DesenharAFalha(const float t) {
    if (!Abre::Falhando(t) || Conforto::Reduzido()) return;
    // As faixas da tela que escorregam, trocando a cada kPorVez.
    constexpr float kPorVez = 0.053f;
    const int vez = static_cast<int>(t / kPorVez);
    const float largura = static_cast<float>(mCena.GetGame()->GetWindowWidth());
    const float altura = static_cast<float>(mCena.GetGame()->GetWindowHeight());
    for (int k = 0; k < 9; ++k) {
        const int semente = vez * 16 + k;
        const float y = altura * Math::RuidoFixo(semente, 71);
        const float h = 4.0f + 26.0f * Math::RuidoFixo(semente, 72);
        const float dx = (Math::RuidoFixo(semente, 73) - 0.5f) * 500.0f;
        const SDL_Color cor = k % 3 == 0 ? SDL_Color{0, 0, 0, 170} : ComAlfa(k % 3 == 1 ? QuadroGamer::kMagenta : QuadroGamer::kCiano, 105.0f);
        mClarao->Preencher(Vector2(dx, y), Vector2(largura + dx, y + h), cor);
    }
}

void AberturaDaProvaFinal::EscreverOTitulo(const float t, const Vector2& tremor) {
    // "SEMESTRE CONCLUIDO", que falha e vira pergunta, some no escuro, e volta como o do quadro.
    std::string titulo;
    if (t < Abre::kFalha) titulo = mTituloDeAntes;
    else if (Abre::Falhando(t)) titulo = static_cast<int>(t / Conforto::Metade(0.053f)) % 2 == 0 ? "S3M3STR3 C0NCLU!D0" : "5EM&STR# CO#CLU?DO";
    else if (t < Abre::kQuebras.back()) titulo = mTituloDeAntes + "?";
    else if (t >= Abre::kNome) titulo = mTituloDoQuadro;
    if (titulo != mTituloEscrito) {
        mTituloEscrito = titulo;
        mTitulo->SetText(titulo.empty() ? " " : titulo);
        mTitulo->SetColor(t >= Abre::kNome ? Color::White : t >= Abre::kFalha ? kMagenta : Color::Gold);
    }
    mTitulo->SetIsVisible(!titulo.empty());
    mTitulo->GetOwner()->SetPosition(mLugarDoTitulo + tremor);
    const float noQuadro = std::max(0.0f, t - Abre::kImpacto);
    for (int lado = 0; lado < 2; ++lado) {
        mSombrasDoTitulo[lado]->SetIsVisible(t >= Abre::kNome);
        const float longe = std::max(Abre::Aberracao(t), QuadroGamer::Aberracao(noQuadro));
        mSombrasDoTitulo[lado]->GetOwner()->SetPosition(mLugarDoTitulo + tremor + Vector2(lado == 0 ? -longe : longe, 0.0f));
    }
    if (mSubtitulo) mSubtitulo->SetIsVisible(t < Abre::kFalha || t >= Abre::kFim);
}
