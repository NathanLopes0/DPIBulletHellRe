//
// As cartas de um aluno na escolha do aprendizado.
//

#include "MesaDeCartas.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

#include <SDL_scancode.h>

#include "PainelDosPoderes.h"
#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawFaiscasComponent.h"
#include "../Components/DrawComponents/DrawIconeDoPoderComponent.h"
#include "../Components/DrawComponents/DrawSimboloDaClasseComponent.h"
#include "../Components/DrawComponents/DrawSimboloDaTrocaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/SimboloDaClasse.h"
#include "../Curso/Aprendizados/Combos.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Curso/Aprendizados/Estrelas.h"
#include "../Curso/Aprendizados/Foco.h"
#include "../Curso/MateriasArquivo.h"
#include "../Entrada/Painel.h"
#include "../Interface/Hud.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Interface/QuadroDosPoderes.h"
#include "../Interface/Rodape.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/EscalaDaTela.h"
#include "../Motor/Font.h"
#include "../Motor/Game.h"

namespace {
    // As cores das cartas do orientador, para as duas escolhas parecerem da mesma familia.
    const DrawCartaoComponent::Cores kCarta{{96, 118, 170, 220}, {12, 16, 34, 240}};
    const SDL_Color kFundoEmFoco{22, 28, 54, 250};
    const SDL_Color kMolduraDaPrevia{70, 86, 130, 230};
    const SDL_Color kFundoDaPrevia{6, 8, 18, 235};
    const SDL_Color kNada{0, 0, 0, 0};
    const SDL_Color kDourado{255, 214, 0, 255};
    const SDL_Color kBranco{255, 255, 255, 255};
    /// O ciano das conexoes: outro que o dourado do combo, para as duas nao se confundirem.
    const SDL_Color kCiano{110, 225, 235, 255};

    const Vector3 kCinza(0.62f, 0.65f, 0.72f);

    /// Quanto a carta sem o cursor escurece, e o clarao da escolhida no instante da escolha.
    constexpr float kForcaDoVeu = 74.0f;
    constexpr float kForcaDoClarao = 190.0f;
    constexpr float kDuracaoDoClarao = 0.24f;
    /// O carimbo cresce ate o tamanho dele neste tempo (s).
    constexpr float kDuracaoDoCarimbo = 0.2f;
    constexpr int kLarguraDoCarimbo = 270;
    constexpr int kAlturaDoCarimbo = 48;
    /// O tanto que a tela escurece atras de quem fecha um combo, e quando ela volta a clarear, antes de a
    /// carta voar para o caderno (s, contando do fim do anuncio).
    constexpr float kForcaDoVeuDaTela = 165.0f;
    constexpr float kClareia = 0.8f;
    /// Quanto a carta sai para o lado no meio do voo (px).
    constexpr float kCurvaDoVoo = 46.0f;
    /// As faiscas da carta que fecha um combo, e quanto delas se ve com o cursor noutra.
    constexpr int kFaiscasDaCarta = 18;
    constexpr float kFaiscasSemFoco = 0.6f;

    // ---- A mesa ----

    /// Uma linha de texto da mesa: a altura do meio dela, a letra, a largura e quantas linhas cabem (px).
    struct Linha {
        float y;
        int letra;
        int largura;
        int linhas;
    };
    /// As linhas da mesa e a altura do meio das cartas, com a tela inteira e com metade dela.
    struct Medidas {
        Linha caderno;
        Linha conexoes;
        float cartas;
        Linha estado;
        /// A altura da linha de estado com o lembrete da conexao embaixo dela, e a dele.
        float estadoComLembrete;
        Linha lembrete;
    };
    // Tudo acima do rodape (Rodape::kAltura), que comeca em y = 752.
    constexpr Medidas kTelaInteira{{88.0f, 18, 1100, 1}, {110.0f, 16, 1100, 1}, 398.0f, {733.0f, 18, 1170, 1}, 721.0f, {742.0f, 16, 1170, 1}};
    constexpr Medidas kMetade{{80.0f, 16, 570, 2}, {110.0f, 14, 570, 1}, 398.0f, {729.0f, 15, 570, 2}, 720.0f, {742.0f, 14, 570, 1}};
    const Medidas& MedidasDa(const MesaDeCartas::Lugar& lugar) { return lugar.metade ? kMetade : kTelaInteira; }

    // ---- Os poderes, por cima da mesa ----

    /// O fundo que cobre a mesa, do titulo da tela ao rodape. Sozinho, a mesa e a tela inteira, e o titulo acaba aqui (px).
    const SDL_Color kFundoDosPoderes{8, 10, 24, 255};
    constexpr float kTituloDaTela = 76.0f;
    /// O titulo deles, logo acima do painel, que comeca em y = 116; e a margem dos lados (px).
    constexpr float kTituloDosPoderesEm = 95.0f;
    constexpr float kMargemDosPoderes = 40.0f;
    constexpr float kMargemNaMetade = 12.0f;

    // ---- O botao da troca ----

    constexpr int kLadoDoBotao = 44;
    /// Do pe da carta ao meio do botao (px).
    constexpr float kBotaoAbaixo = 28.0f;
    /// O botao sem troca para fazer.
    const SDL_Color kApagado{84, 92, 116, 150};

    // ---- A carta ----

    constexpr float kLargura = 300.0f;
    constexpr float kAltura = 520.0f;
    constexpr float kEntreCartas = 370.0f;
    /// O que a carta mostra, de cima para baixo, em px a partir do topo dela.
    constexpr float kEtiquetasEm = 24.0f;
    /// A etiqueta da classe com a conta ("RASPAO 2/3"), e a do combo que a carta fecha - ou a do Ponto
    /// Extra, na que o libera -, entre a materia e o campo em miniatura (px).
    constexpr int kLarguraDaEtiqueta = 176;
    constexpr float kComboEm = 126.0f;
    constexpr int kLarguraDoCombo = 250;
    /// A etiqueta da conexao que a carta ativa (Aprendizados::Conexoes), no pe da carta, embaixo dos
    /// numeros (px).
    constexpr float kConexaoEm = 504.0f;
    constexpr int kLarguraDaConexao = 270;
    constexpr float kNomeEm = 66.0f;
    constexpr float kMateriaEm = 100.0f;
    constexpr float kPreviaEm = 236.0f;   ///< o meio do campo em miniatura
    /// A frase do que o poder faz, no meio do lugar dela, e a letra: a menor em que ainda se le (px).
    constexpr float kFraseEm = 382.0f;
    constexpr float kAlturaDaFrase = 92.0f;
    constexpr int kLetraDaFrase = 18;
    constexpr int kMenorLetra = 12;
    /// Os numeros dele: os icones, e o texto de cada um embaixo.
    constexpr float kIconesEm = 445.0f;
    constexpr float kNumerosEm = 472.0f;
    constexpr int kLetraDoNumero = 16;
    /// O campo em miniatura: o professor em cima e o aluno embaixo, como na batalha.
    constexpr float kPreviaLargura = PreviaDoPoder::kLargura;
    constexpr float kPreviaAltura = PreviaDoPoder::kAltura;
    /// A previa de cada carta anda um pouco depois da anterior, para as tres nao baterem juntas.
    constexpr float kAtrasoEntrePrevias = 0.5f;
    /// O simbolo da classe, a esquerda da etiqueta dela (px, a partir do meio da carta).
    constexpr float kSimboloEm = -111.0f;
    constexpr float kRaioDoSimbolo = 13.0f;
    /// Em foco, a carta inteira sobe isto (px).
    constexpr float kSobe = 12.0f;
    /// O que a folha leva alem da carta: o brilho em volta dela (px).
    constexpr float kFolgaDaFolha = 26.0f;
    /// O nome embaixo da carta encolhida: a distancia dela, e a largura (px).
    constexpr float kNomeAbaixo = 21.0f;
    constexpr int kLarguraDoNome = 116;
}

MesaDeCartas::MesaDeCartas(Scene& cena, const Letras& letras, const std::size_t quem, const Lugar& lugar,
                           std::shared_ptr<DrawFolhaComponent::Textura> textura)
    : mCena(cena), mGame(cena.GetGame()), mLetras(letras), mQuem(quem), mLugar(lugar),
      mMeio(lugar.tela.x + lugar.tela.w / 2.0f), mTexturaDasFolhas(std::move(textura))
{
    const Medidas& medidas = MedidasDa(mLugar);
    CriarCaderno();
    if (const Aprendizados::Caderno* parceiro = DoParceiro()) mDoParceiroVistos = parceiro->Itens().size();
    auto veu = std::make_unique<Actor>(&mCena);
    veu->SetPosition(Vector2(mMeio, mLugar.tela.y + mLugar.tela.h / 2.0f));
    mVeuDaTela = veu->AddComponent<DrawCaixaComponent>(static_cast<int>(mLugar.tela.w), static_cast<int>(mLugar.tela.h),
                                                       kNada, kNada, 0, kOrdemDoVeuDaTela);
    mCena.AddActor(std::move(veu));

    for (const Aprendizados::Id id : mGame->CartasDoSemestre(mQuem)) {
        CartaNaTela carta;
        carta.id = id;
        mCartas.push_back(std::move(carta));
    }
    // As cartas centradas, quantas vierem (ate tres). Na meia tela elas sao desenhadas no meio da mesa, e a
    // fila as leva para o lado (AnimarCarta).
    const float primeira = -0.5f * static_cast<float>(mCartas.size() - (mCartas.empty() ? 0 : 1));
    for (std::size_t i = 0; i < mCartas.size(); ++i) {
        const float deLado = mLugar.metade ? 0.0f : (primeira + static_cast<float>(i)) * kEntreCartas;
        mCartas[i].centro = Vector2(mMeio + deLado, medidas.cartas);
    }
    for (std::size_t i = 0; i < mCartas.size(); ++i) CriarCarta(i);
    mEstado = Texto(" ", Vector2(mMeio, medidas.estado.y), medidas.estado.letra, medidas.estado.largura, kCinza,
                    medidas.estado.linhas, kOrdemDasFaiscas);
    mLembrete = Texto(" ", Vector2(mMeio, medidas.lembrete.y), medidas.lembrete.letra, medidas.lembrete.largura,
                      Color::LightYellow, medidas.lembrete.linhas, kOrdemDasFaiscas);
    if (mLugar.metade) CriarEspera();
    CriarBotaoDaTroca();

    mPodeTrocar = !mCartas.empty() && mGame->CartaDaTrocaDoSemestre(NaMesa(), mQuem).has_value();
    AtualizarEstado();
    if (!mCartas.empty()) mCartas[static_cast<std::size_t>(mCursor)].foco = 1.0f;
    Animar(0.0f);
}

MesaDeCartas::~MesaDeCartas() = default;

const Aprendizados::Caderno* MesaDeCartas::Caderno() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    return a ? &a->Caderno(mQuem) : nullptr;
}

const Aprendizados::Caderno* MesaDeCartas::DoParceiro() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    return a ? a->DoParceiro(mQuem) : nullptr;
}

std::vector<Aprendizados::Conexao> MesaDeCartas::ComOParceiro(const Aprendizados::Id carta) const {
    const Aprendizados::Caderno* meu = Caderno();
    const Aprendizados::Caderno* parceiro = DoParceiro();
    if (!meu || !parceiro) return {};
    return Aprendizados::Conexoes::FechaComOParceiro(*meu, *parceiro, carta);
}

std::optional<Aprendizados::Id> MesaDeCartas::NoCursor() const {
    if (mCartas.empty() || Decidiu()) return std::nullopt;
    return mCartas[static_cast<std::size_t>(mCursor)].id;
}

void MesaDeCartas::VerOParceiro(const std::optional<Aprendizados::Id> carta) {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const Aprendizados::Caderno* meu = Caderno();
    const Aprendizados::Caderno* parceiro = DoParceiro();
    if (!a || !meu || !parceiro || !mConexoes) return;

    // O parceiro aprendeu mais um, e o que as cartas da mesa fecham com ele pode ter mudado: ele fechou sozinho a
    // conexao que uma delas prometia, ou, no Veterano, em que as materias dos dois sao outras, trouxe o par de uma.
    if (parceiro->Itens().size() != mDoParceiroVistos) {
        mDoParceiroVistos = parceiro->Itens().size();
        if (!Decidiu()) {
            for (std::size_t i = 0; i < mCartas.size(); ++i) {
                if (ComOParceiro(mCartas[i].id) != mCartas[i].comOParceiro) Remontar(i);
            }
            AtualizarEstado();
        }
    }

    // A linha das conexoes: o convite enquanto ele olha uma carta que se conecta com as deste aluno; senao, as que
    // valem. A escolhida deste aluno so entra nela quando pousa.
    if (mEscolhida >= 0 && !mPousou) return;
    const std::string convite =
        carta ? QuadroDoSemestre::Convite(*carta, Aprendizados::Conexoes::FechaComOParceiro(*parceiro, *meu, *carta), Parceiro())
              : std::string();
    const std::string linha = convite.empty() ? QuadroDoSemestre::Conexoes(*a, mQuem) : convite;
    if (linha == mConexoesEscritas) return;
    mConexoesEscritas = linha;
    mConexoes->SetText(linha.empty() ? " " : linha);
    mConexoes->SetColor(convite.empty() ? ParaVector3(kCiano) : CorDoTextoDoAluno(Parceiro()));
}

DrawTextComponent* MesaDeCartas::Texto(const std::string& conteudo, const Vector2& onde, const int tamanho,
                                       const int largura, const Vector3& cor, const int linhas, const int ordem) {
    DrawTextComponent* t = CriarTexto(mCena, mLetras.texto, conteudo, onde, tamanho, largura, (tamanho + 8) * linhas, ordem);
    t->SetColor(cor);
    // Numa linha so, o texto comprido encolhe ate caber. Quebrado em duas, encolheria bem mais.
    if (linhas == 1) t->SetLarguraDeQuebra(static_cast<unsigned>(largura) * 2);
    return t;
}

DrawTextComponent* MesaDeCartas::TextoDaCarta(const std::size_t indice, const std::string& conteudo,
                                              const Vector2& onde, const int tamanho, const int largura,
                                              const Vector3& cor, const int linhas, const int ordem) {
    DrawTextComponent* t = Texto(conteudo, onde, tamanho, largura, cor, linhas, OrdemDaCarta(indice, ordem));
    mCartas[indice].pecas.emplace_back(t->GetOwner(), onde);
    return t;
}

DrawTextComponent* MesaDeCartas::Etiqueta(const std::size_t indice, const std::string& conteudo,
                                          const Vector2& centro, const int largura, const SDL_Color cor) {
    auto caixa = std::make_unique<Actor>(&mCena);
    caixa->SetPosition(centro);
    caixa->AddComponent<DrawCaixaComponent>(largura, 22, cor, kFundoDaPrevia, 1, OrdemDaCarta(indice, kDaCartaAPrevia + 2));
    mCartas[indice].pecas.emplace_back(mCena.AddActor(std::move(caixa)), centro);
    return TextoDaCarta(indice, conteudo, centro, 14, largura - 6, ParaVector3(cor), 1, kDaCartaAPrevia + 3);
}

void MesaDeCartas::CriarCaderno() {
    const Medidas& medidas = MedidasDa(mLugar);
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (a) {
        mCaderno = Texto(QuadroDoSemestre::Caderno(*a, mQuem), Vector2(mMeio, medidas.caderno.y), medidas.caderno.letra,
                         medidas.caderno.largura, mLugar.metade ? CorDoTextoDoAluno(mQuem) : Color::LightYellow,
                         medidas.caderno.linhas);
    }
    // As conexoes que ele ja tem, logo embaixo.
    const std::string conexoes = a ? QuadroDoSemestre::Conexoes(*a, mQuem) : "";
    mConexoes = Texto(conexoes.empty() ? " " : conexoes, Vector2(mMeio, medidas.conexoes.y), medidas.conexoes.letra,
                      medidas.conexoes.largura, ParaVector3(kCiano), medidas.conexoes.linhas);
    mConexoesEscritas = conexoes;
}

void MesaDeCartas::CriarCarta(const std::size_t indice) {

    CartaNaTela& carta = mCartas[indice];
    const Aprendizados::Descricao& d = Aprendizados::Da(carta.id);
    const Vector2 topo = carta.centro + Vector2(0.0f, -kAltura / 2.0f);
    const int largura = static_cast<int>(kLargura) - 30;
    const int w = static_cast<int>(kLargura), h = static_cast<int>(kAltura);
    const SDL_Color cor = SimboloDaClasse::Cor(d.tipo);

    const auto ator = [&](const Vector2& onde) {
        auto novo = std::make_unique<Actor>(&mCena);
        novo->SetPosition(onde);
        return mCena.AddActor(std::move(novo));
    };
    // Um ator no lugar 'onde' da carta, que anda com ela.
    const auto peca = [&](const Vector2& onde) {
        Actor* nova = ator(onde);
        carta.pecas.emplace_back(nova, onde);
        return nova;
    };

    // A folha abre antes de tudo o que e da carta, e fecha depois (DrawFolhaComponent). O verso fica fora
    // dela, no lugar da carta na tela, como as faiscas (AnimarCarta).
    Actor* fundo = peca(carta.centro);
    carta.folha = fundo->AddComponent<DrawFolhaComponent>(SDL_FRect{}, mTexturaDasFolhas, OrdemDaCarta(indice, kDaCartaAFolha));
    carta.caixa = fundo->AddComponent<DrawCartaoComponent>(w, h, kCarta, DrawCartaoComponent::Cores{cor, kFundoEmFoco},
                                                           OrdemDaCarta(indice, kDaCartaACaixa));
    const DrawCartaoComponent::Cores semCor{kNada, kNada};
    carta.veu = fundo->AddComponent<DrawCartaoComponent>(w, h, semCor, semCor, OrdemDaCarta(indice, kDaCartaOVeu));
    fundo->AddComponent<DrawFimDaFolhaComponent>(carta.folha, OrdemDaCarta(indice, kDaCartaOFimDaFolha));
    carta.verso = ator(carta.centro)->AddComponent<DrawVersoDaCartaComponent>(d.tipo, w, h, OrdemDaCarta(indice, kDaCartaOVerso));

    // Em cima, a classe, com o simbolo dela, e quantos dela o aluno ja tem (S12): tres da mesma dao o
    // combo dela.
    const Aprendizados::Caderno* caderno = Caderno();
    const std::string classe = caderno ? Aprendizados::Combos::Etiqueta(*caderno, d.tipo) : Aprendizados::NomeDoTipo(d.tipo);
    carta.classe = Etiqueta(indice, classe, topo + Vector2(0.0f, kEtiquetasEm), kLarguraDaEtiqueta, cor);
    peca(topo + Vector2(kSimboloEm, kEtiquetasEm))
        ->AddComponent<DrawSimboloDaClasseComponent>(d.tipo, kRaioDoSimbolo, OrdemDaCarta(indice, kDaCartaAPrevia + 3));
    // A carta que fecha a classe diz qual combo vem junto.
    const std::optional<Aprendizados::Id> combo = caderno ? Aprendizados::Combos::Fecha(*caderno, carta.id) : std::nullopt;
    if (combo) {
        Etiqueta(indice, "+ COMBO: " + Aprendizados::Da(*combo).nome, topo + Vector2(0.0f, kComboEm), kLarguraDoCombo,
                 kDourado);
    }
    // E a primeira da classe Ponto Extra, ou da classe Foco, que ela o libera: nunca fecha a classe junto.
    if (caderno && Aprendizados::Estrelas::Libera(*caderno, carta.id)) {
        Etiqueta(indice, "LIBERA O PONTO EXTRA", topo + Vector2(0.0f, kComboEm), kLarguraDoCombo, cor);
    }
    if (caderno && Aprendizados::Foco::Libera(*caderno, carta.id)) {
        Etiqueta(indice, "LIBERA O MODO FOCO", topo + Vector2(0.0f, kComboEm), kLarguraDoCombo, cor);
    }

    TextoDaCarta(indice, d.nome, topo + Vector2(0.0f, kNomeEm), 28, largura, Color::White);

    // A materia de onde ele vem, e quem a da.
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(materias.IndiceDe(d.materia));
    std::string deOnde = m ? m->nome : d.materia;
    if (m && !m->professor.empty()) deOnde += " · Prof. " + m->professor;
    TextoDaCarta(indice, deOnde, topo + Vector2(0.0f, kMateriaEm), 17, largura, Color::LightYellow);

    // O campo em miniatura, e o poder funcionando dentro dele.
    const Vector2 meio = topo + Vector2(0.0f, kPreviaEm);
    Actor* campo = peca(meio);
    campo->AddComponent<DrawCaixaComponent>(static_cast<int>(kPreviaLargura) + 8, static_cast<int>(kPreviaAltura) + 8,
                                            kMolduraDaPrevia, kFundoDaPrevia, 1, OrdemDaCarta(indice, kDaCartaAPrevia));
    // Os rotulos andam com a previa, e nao com as pecas (DesenharPrevias).
    carta.previa.Criar(mCena, campo, mLetras.rotulo, OrdemDaCarta(indice, kDaCartaAPrevia + 1));
    carta.canto = meio - Vector2(kPreviaLargura / 2.0f, kPreviaAltura / 2.0f);

    // A carta que fecha uma conexao, com o que o aluno ja tem ou com o que o parceiro tem, diz qual, no pe dela. A do
    // parceiro, na cor dele.
    const std::vector<Aprendizados::Conexao> conexoes =
        caderno ? Aprendizados::Conexoes::Fecha(*caderno, carta.id) : std::vector<Aprendizados::Conexao>{};
    carta.comOParceiro = ComOParceiro(carta.id);
    const bool conecta = !conexoes.empty() || !carta.comOParceiro.empty();
    CriarDescricao(indice, topo);
    if (conecta) {
        const Hud::Rgb doParceiro = Hud::CorDoAluno(Parceiro());
        Etiqueta(indice, QuadroDoSemestre::EtiquetaDasConexoes(conexoes, carta.comOParceiro, Parceiro()),
                 topo + Vector2(0.0f, kConexaoEm), kLarguraDaConexao,
                 carta.comOParceiro.empty() ? kCiano : SDL_Color{doParceiro.r, doParceiro.g, doParceiro.b, 255});
    }

    // A que fecha um dos dois se destaca antes da escolha: as faiscas em volta, na cor da etiqueta.
    const SDL_Color festa = conecta ? kCiano : kDourado;
    if (combo || conecta) {
        carta.faiscas = ator(carta.centro)->AddComponent<DrawFaiscasComponent>(w, h, festa, kFaiscasDaCarta, kOrdemDasFaiscas);
    }

    // O carimbo da escolhida, no campo em miniatura, com a fita atras dele.
    const DrawCartaoComponent::Cores fita{festa, {14, 16, 30, 255}};
    carta.fita = peca(meio)->AddComponent<DrawCartaoComponent>(kLarguraDoCarimbo, kAlturaDoCarimbo, fita, fita,
                                                               OrdemDaCarta(indice, kDaCartaOCarimbo));
    carta.fita->SetIsVisible(false);
    carta.carimbo = TextoDaCarta(indice, " ", meio, 34, kLarguraDoCarimbo - 16, ParaVector3(festa), 1, kDaCartaOCarimbo + 1);
    carta.carimbo->SetIsVisible(false);

    if (mLugar.metade) {
        carta.nome = Texto(d.nome, carta.centro, 15, kLarguraDoNome, Color::White, 1, kOrdemDasFaiscas);
        carta.nome->SetIsVisible(false);
    }
}

void MesaDeCartas::CriarDescricao(const std::size_t indice, const Vector2& topo) {
    const Aprendizados::Descricao& d = Aprendizados::Da(mCartas[indice].id);
    const int largura = static_cast<int>(kLargura) - 30;

    // A letra so diminui se a frase nao couber no lugar dela.
    int letra = kLetraDaFrase;
    while (letra > kMenorLetra && mLetras.texto->AlturaDe(d.linha, letra, static_cast<unsigned>(largura),
                                                          EscalaDaTela(mGame->GetRenderer())) > kAlturaDaFrase) {
        --letra;
    }
    DrawTextComponent* frase = TextoDaCarta(indice, d.linha, topo + Vector2(0.0f, kFraseEm), letra, largura, Color::LightYellow, 4);
    frase->SetLarguraDeQuebra(static_cast<unsigned>(largura));

    // Os numeros, lado a lado, cada um no meio da coluna dele.
    const float coluna = static_cast<float>(largura) / static_cast<float>(std::max<std::size_t>(1, d.numeros.size()));
    for (std::size_t k = 0; k < d.numeros.size(); ++k) {
        const float x = (static_cast<float>(k) - 0.5f * static_cast<float>(d.numeros.size() - 1)) * coluna;
        const Vector2 onde = topo + Vector2(x, kIconesEm);
        auto icone = std::make_unique<Actor>(&mCena);
        icone->SetPosition(onde);
        icone->AddComponent<DrawIconeDoPoderComponent>(d.numeros[k].icone, OrdemDaCarta(indice, kDaCartaOTexto));
        mCartas[indice].pecas.emplace_back(mCena.AddActor(std::move(icone)), onde);
        TextoDaCarta(indice, d.numeros[k].texto, topo + Vector2(x, kNumerosEm), kLetraDoNumero, static_cast<int>(coluna) - 4,
                     Color::LightBlue);
    }
}

void MesaDeCartas::CriarEspera() {
    const Vector2 meio(mMeio, MedidasDa(mLugar).cartas);
    const std::string outro = mQuem == 0 ? "J2" : "J1";
    mEspera[0] = Texto("ESCOLHA FEITA", meio + Vector2(0.0f, -20.0f), 34, 400, CorDoTextoDoAluno(mQuem));
    mEspera[1] = Texto("Esperando a escolha de " + outro + ".", meio + Vector2(0.0f, 22.0f), 20, 400, kCinza);
    for (DrawTextComponent* t : mEspera) t->SetIsVisible(false);
}

void MesaDeCartas::CriarBotaoDaTroca() {
    for (const CartaNaTela& carta : mCartas) {
        auto ator = std::make_unique<Actor>(&mCena);
        ator->SetPosition(carta.centro + Vector2(0.0f, kAltura / 2.0f + kBotaoAbaixo));
        BotaoDaTroca botao;
        botao.caixa = ator->AddComponent<DrawCartaoComponent>(kLadoDoBotao, kLadoDoBotao, kCarta,
                                                              DrawCartaoComponent::Cores{kDourado, kFundoEmFoco}, kOrdemDasFaiscas);
        botao.caixa->SetCantoneiras(false);
        botao.simbolo = ator->AddComponent<DrawSimboloDaTrocaComponent>(kOrdemDasFaiscas + 1);
        mCena.AddActor(std::move(ator));
        mBotoes.push_back(botao);
    }
}

void MesaDeCartas::AnimarBotaoDaTroca(const std::size_t indice, const float x, const float deltaTime) {
    BotaoDaTroca& botao = mBotoes[indice];
    const bool daCartaDoCursor = static_cast<int>(indice) == mCursor;
    botao.foco = Destaque::Andar(botao.foco, daCartaDoCursor && NoBotaoDaTroca(), deltaTime);
    // Ele chega com a carta dele, e sai quando o aluno escolhe. Na meia tela, so o da carta inteira.
    const bool visivel = !Decidiu() && Destaque::AndamentoDaVirada(mTempo, static_cast<int>(indice)) >= 1.0f &&
                         (daCartaDoCursor || !mLugar.metade);
    botao.caixa->SetIsVisible(visivel);
    botao.simbolo->SetIsVisible(visivel);
    if (!visivel) return;

    botao.caixa->GetOwner()->SetPosition(Vector2(x, mCartas[indice].centro.y + kAltura / 2.0f + kBotaoAbaixo));
    const DrawCartaoComponent::Cores parado = mPodeTrocar ? kCarta : DrawCartaoComponent::Cores{kApagado, kCarta.fundo};
    botao.caixa->SetCores(parado, DrawCartaoComponent::Cores{kDourado, kFundoEmFoco});
    botao.caixa->SetFoco(botao.foco, Destaque::Pulso(mTempo));
    botao.simbolo->SetCor(!mPodeTrocar ? kApagado : botao.foco > 0.0f ? kDourado : kBranco);
}

Painel::Jogador MesaDeCartas::PainelDele() const { return mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um; }

std::string MesaDeCartas::BotaoDois() const {
    return Painel::NoTexto(PainelDele(), Painel::Botao::Dois, mGame->JeitoDosBotoes(PainelDele()));
}

std::string MesaDeCartas::BotaoDoFoco() const {
    return Painel::FocoNoTexto(PainelDele(), mGame->JeitoDosBotoes(PainelDele()));
}

std::vector<QuadroDoSemestre::Recado> MesaDeCartas::RecadosDaCarta(const CartaNaTela& carta) const {
    const Aprendizados::Caderno* caderno = Caderno();
    if (!caderno) return {};
    std::vector<QuadroDoSemestre::Recado> recados = QuadroDoSemestre::RecadosDasConexoes(
        carta.id, Aprendizados::Conexoes::Fecha(*caderno, carta.id), carta.comOParceiro, Parceiro());
    if (const std::optional<Aprendizados::Id> combo = Aprendizados::Combos::Fecha(*caderno, carta.id)) {
        recados.push_back({"FECHA O COMBO " + Aprendizados::Da(*combo).nome + ": " + Aprendizados::Da(*combo).linha, ""});
    }
    if (Aprendizados::Estrelas::Libera(*caderno, carta.id)) {
        recados.push_back({"LIBERA O PONTO EXTRA: acerte o professor para ganhar estrelas, e gaste no " + BotaoDois() + "." +
                               (mLugar.metade ? " Gastar também protege a outra pessoa." : ""), ""});
    }
    if (Aprendizados::Foco::Libera(*caderno, carta.id)) {
        recados.push_back({"LIBERA O MODO FOCO: segure " + BotaoDoFoco() +
                               " na prova para andar devagar, ver onde pode ser acertado e usar este poder.", ""});
    }
    // Eles se revezam: o numero diz que ha mais.
    if (recados.size() > 1) {
        for (std::size_t k = 0; k < recados.size(); ++k) {
            recados[k].linha = std::to_string(k + 1) + "/" + std::to_string(recados.size()) + "  " + recados[k].linha;
        }
    }
    return recados;
}

void MesaDeCartas::Dizer(const std::string& linha, const Vector3& cor, const std::string& lembrete) {
    const Medidas& medidas = MedidasDa(mLugar);
    mEstado->SetText(linha);
    mEstado->SetColor(cor);
    // Com o lembrete embaixo, a linha sobe para dar lugar a ele, e nao se quebra em duas.
    const bool numaSo = medidas.estado.linhas == 1 || !lembrete.empty();
    mEstado->SetLarguraDeQuebra(static_cast<unsigned>(medidas.estado.largura) * (numaSo ? 2 : 1));
    mEstado->GetOwner()->SetPosition(Vector2(mMeio, lembrete.empty() ? medidas.estado.y : medidas.estadoComLembrete));
    mLembrete->SetText(lembrete.empty() ? " " : lembrete);
    mLembrete->SetIsVisible(!lembrete.empty());
}

void MesaDeCartas::DesenharPrevias() {
    for (std::size_t i = 0; i < mCartas.size(); ++i) {
        CartaNaTela& carta = mCartas[i];
        const float tempo = std::max(0.0f, mTempo - (carta.chegou > 0.0f ? carta.chegou : kAtrasoEntrePrevias * static_cast<float>(i)));
        carta.previa.Desenhar(carta.id, tempo, carta.canto + carta.desvio, Vector2(kPreviaLargura, kPreviaAltura), mQuem);
    }
}

void MesaDeCartas::Aprender() {

    if (Decidiu() || mCartas.empty()) return;
    FecharOsPoderes();
    mEscolhida = mCursor;
    mAnunciando = 0.0f;
    CartaNaTela& carta = mCartas[static_cast<std::size_t>(mEscolhida)];
    // A carta que fecha a classe traz o combo junto (S12): o andamento o poe no caderno.
    const Aprendizados::Caderno* caderno = Caderno();
    const std::optional<Aprendizados::Id> combo = caderno ? Aprendizados::Combos::Fecha(*caderno, carta.id) : std::nullopt;
    const std::vector<Aprendizados::Conexao> conexoes =
        caderno ? Aprendizados::Conexoes::Fecha(*caderno, carta.id) : std::vector<Aprendizados::Conexao>{};
    const std::vector<Aprendizados::Conexao> comOParceiro = ComOParceiro(carta.id);
    const bool conectou = !conexoes.empty() || !comOParceiro.empty();
    const bool libera = caderno && Aprendizados::Estrelas::Libera(*caderno, carta.id);
    const bool liberaOFoco = caderno && Aprendizados::Foco::Libera(*caderno, carta.id);
    mGame->AprenderNoSemestre(carta.id, NaMesa(), mQuem);
    if (auto* audio = mGame->GetAudio()) {
        audio->PlaySound("powerup.wav", false);
        // A conexao tem o som dela, por cima.
        if (conectou) audio->PlaySound("destrancou.wav", false);
    }

    // As outras se desfazem (AnimarCarta); a escolhida ganha o carimbo, no meio do campo dela.
    mGrande = combo.has_value() || conectou;
    if (caderno) carta.classe->SetText(Aprendizados::Combos::Etiqueta(*caderno, Aprendizados::Da(carta.id).tipo));
    carta.carimbo->SetText(conectou ? "CONEXÃO!" : combo ? "COMBO!" : libera ? "PONTO EXTRA!" : liberaOFoco ? "MODO FOCO!" : "APRENDIDO!");
    carta.carimbo->SetIsVisible(true);
    carta.fita->SetIsVisible(true);
    std::string feito = "Você aprendeu " + Aprendizados::Da(carta.id).nome;
    if (combo) feito += (conexoes.empty() ? " e fechou o combo " : ", fechou o combo ") + Aprendizados::Da(*combo).nome;
    if (!conexoes.empty()) {
        feito += (conexoes.size() == 1 ? " e ativou a conexão " : " e ativou as conexões ") + QuadroDoSemestre::Nomes(conexoes);
    }
    if (!comOParceiro.empty()) {
        feito += " e conectou com " + QuadroDoSemestre::NomeDoAluno(Parceiro()) + ": " + QuadroDoSemestre::Nomes(comOParceiro);
    }
    if (libera) feito += " e liberou o Ponto Extra: " + BotaoDois();
    if (liberaOFoco) feito += " e liberou o Modo Foco: segure " + BotaoDoFoco();
    Dizer(feito + ".", ParaVector3(kDourado));
}

void MesaDeCartas::Recusar() {
    if (Decidiu() || mCartas.empty()) return;
    if (!Recusando()) {
        // Um aperto so, sem querer, jogaria a carta fora.
        mRecusando = kJanelaDeRecusar;
        SonsDeMenu::Mudar(mGame);
        AtualizarEstado();
        return;
    }
    mRecusando = 0.0f;
    mRecusou = true;
    mAnunciando = 0.0f;
    mGame->RecusarNoSemestre(NaMesa(), mQuem);
    SonsDeMenu::Confirmar(mGame);
    Dizer("Você seguiu sem levar carta nenhuma.", kCinza);
}

void MesaDeCartas::Animar(const float deltaTime) {
    std::vector<float> focos;
    for (std::size_t i = 0; i < mCartas.size(); ++i) {
        const bool comOCursor = static_cast<int>(i) == (mEscolhida >= 0 ? mEscolhida : mCursor);
        mCartas[i].foco = Destaque::Andar(mCartas[i].foco, comOCursor, deltaTime);
        focos.push_back(mCartas[i].foco);
    }
    const std::vector<Destaque::NaFila> fila =
        mLugar.metade ? Destaque::Fila(focos, kLargura) : std::vector<Destaque::NaFila>(mCartas.size());
    for (std::size_t i = 0; i < mCartas.size(); ++i) {
        AnimarCarta(i, fila[i]);
        AnimarBotaoDaTroca(i, mCartas[i].centro.x + fila[i].x, deltaTime);
    }

    // Atras de quem fechou um combo a tela escurece, e volta a clarear antes do voo para o caderno.
    if (mGrande) {
        const float clareia = Destaque::Suave((mAnunciando - (DuracaoDoAnuncio() - kClareia)) / 0.2f);
        const float veu = Destaque::Suave(mAnunciando / 0.18f) * (1.0f - clareia);
        mVeuDaTela->SetFundo({0, 0, 0, static_cast<Uint8>(kForcaDoVeuDaTela * veu)});
    }
    if (mEscolhida >= 0 && !mPousou && Destaque::Voo(mAnunciando, DuracaoDoAnuncio()) >= 1.0f) Pousar();
    for (DrawTextComponent* t : mEspera) {
        if (t) t->SetIsVisible(Terminou());
    }
}

void MesaDeCartas::AnimarCarta(const std::size_t indice, const Destaque::NaFila& lugar) {
    CartaNaTela& carta = mCartas[indice];
    const int i = static_cast<int>(indice);
    const bool escolhida = i == mEscolhida;
    const float foco = Destaque::EmPassos(carta.foco, Destaque::kPassosDoFoco);

    // Em foco a carta inteira sobe; entrando, ela ainda vem de baixo. Quem escolhe antes de ela chegar
    // nao espera: a carta ja esta no lugar.
    // A que entrou numa troca vira sozinha, sem esperar a vez.
    const float andamento = Decidiu() ? 1.0f : Destaque::AndamentoDaVirada(mTempo - carta.chegou, carta.chegou > 0.0f ? 0 : i);
    const Destaque::Virada virada = Destaque::ViradaEm(andamento);
    const Vector2 desvio(lugar.x, -(kSobe * foco - virada.descida));
    const Vector2 naTela = carta.centro + desvio;

    // A folha: virando na entrada, encolhida ao lado da do cursor, voando para o caderno a escolhida, e se
    // desfazendo as outras.
    DrawFolhaComponent::Pose pose;
    pose.centro = naTela;
    pose.escalaX = pose.escalaY = lugar.escala;
    bool naFolha = andamento < 1.0f || lugar.escala < 1.0f;
    if (andamento < 1.0f) {
        pose.escalaX *= virada.largura;
        pose.opacidade = virada.frente ? 1.0f : 0.0f;
    }
    const float voo = escolhida ? Destaque::Voo(mAnunciando, DuracaoDoAnuncio()) : 0.0f;
    if (Decidiu() && !escolhida) {
        naFolha = true;
        pose.desfeita = Destaque::Desfeita(mAnunciando);
    } else if (voo > 0.0f) {
        naFolha = true;
        const Vector2 caderno(mMeio, MedidasDa(mLugar).caderno.y);
        pose.centro = Vector2::Lerp(naTela, caderno, voo) + Vector2(kCurvaDoVoo * std::sin(Math::Pi * voo), 0.0f);
        pose.escalaX = pose.escalaY = Destaque::EscalaNoVoo(voo);
        pose.opacidade = voo >= 1.0f ? 0.0f : 1.0f;
    }
    if (naFolha) carta.folha->SetPose(pose);
    else carta.folha->SemPose();

    // Na meia tela a carta do canto nao caberia inteira na textura: na folha ela e desenhada no meio da mesa,
    // e a pose a leva para o lugar.
    carta.desvio = mLugar.metade && naFolha ? Vector2::Zero : desvio;
    for (const auto& [ator, dela] : carta.pecas) ator->SetPosition(dela + carta.desvio);
    const Vector2 centro = carta.centro + carta.desvio;
    carta.folha->SetArea({centro.x - kLargura / 2.0f - kFolgaDaFolha, centro.y - kAltura / 2.0f - kFolgaDaFolha,
                          kLargura + 2.0f * kFolgaDaFolha, kAltura + 2.0f * kFolgaDaFolha});
    const bool deCostas = andamento > 0.0f && !virada.frente;
    carta.verso->GetOwner()->SetPosition(naTela);
    carta.verso->SetLargura(deCostas ? virada.largura : 0.0f);
    carta.verso->SetEscala(lugar.escala);
    if (carta.nome) {
        carta.nome->GetOwner()->SetPosition(
            Vector2(naTela.x, carta.centro.y + kAltura * Destaque::kEncolhida / 2.0f + kNomeAbaixo));
        carta.nome->SetIsVisible(!Decidiu() && andamento >= 1.0f && carta.foco <= 0.0f);
    }

    // O veu de quem nao esta com o cursor; na escolhida, o clarao da escolha.
    // Com o cursor no botao da troca, a mira e dele.
    carta.caixa->SetFoco(NoBotaoDaTroca() ? 0.0f : carta.foco, Destaque::Pulso(mTempo));
    const float clarao = escolhida ? 1.0f - Destaque::Suave(mAnunciando / kDuracaoDoClarao) : 0.0f;
    const SDL_Color veu = clarao > 0.0f ? SDL_Color{255, 255, 255, static_cast<Uint8>(kForcaDoClarao * clarao)}
                                        : SDL_Color{0, 0, 0, static_cast<Uint8>(kForcaDoVeu * (1.0f - foco))};
    carta.veu->SetCores({kNada, veu}, {kNada, veu});
    if (escolhida) {
        const float cresce = std::min(1.0f, Destaque::Estalo(mAnunciando / kDuracaoDoCarimbo));
        carta.carimbo->SetTamanho(std::max(1, static_cast<int>(static_cast<float>(kLarguraDoCarimbo - 16) * cresce)),
                                  std::max(1, static_cast<int>(static_cast<float>(kAlturaDoCarimbo - 4) * cresce)));
    }

    if (!carta.faiscas) return;
    carta.faiscas->GetOwner()->SetPosition(naTela);
    carta.faiscas->SetTamanho(static_cast<int>(std::lround(kLargura * lugar.escala)),
                              static_cast<int>(std::lround(kAltura * lugar.escala)));
    carta.faiscas->SetTempo(mTempo);
    // Elas aparecem com a carta ja de frente; escolhida uma, so as dela seguem, e ate o voo.
    float vistas = andamento >= 1.0f ? kFaiscasSemFoco + (1.0f - kFaiscasSemFoco) * foco : 0.0f;
    if (Decidiu()) vistas = escolhida && voo <= 0.0f ? 1.0f : 0.0f;
    carta.faiscas->SetForca(vistas);
    carta.faiscas->SetOndas(escolhida ? mAnunciando : -1.0f);
}

void MesaDeCartas::Pousar() {
    mPousou = true;
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return;
    if (mCaderno) {
        mCaderno->SetText(QuadroDoSemestre::Caderno(*a, mQuem));
        mCaderno->SetColor(ParaVector3(kDourado));
    }
    const std::string conexoes = QuadroDoSemestre::Conexoes(*a, mQuem);
    if (mConexoes && !conexoes.empty()) {
        mConexoes->SetText(conexoes);
        mConexoes->SetColor(ParaVector3(kCiano));
        mConexoesEscritas = conexoes;
    }
}

void MesaDeCartas::AtualizarEstado() {
    if (mCartas.empty()) return;
    mJeito = mGame->JeitoDosBotoes(PainelDele());
    mCursor = std::clamp(mCursor, 0, static_cast<int>(mCartas.size()) - 1);
    if (Decidiu()) return;
    if (Recusando()) {
        Dizer("Seguir sem levar nenhuma carta? Aperte o " + BotaoDois() + " de novo.", ParaVector3(kDourado));
        return;
    }
    if (NoBotaoDaTroca()) {
        const Semestre::Andamento* a = mGame->SemestreEmCurso();
        Dizer("Trocar esta carta por outra da mesma matéria. " +
                  (a ? QuadroDoSemestre::Trocas(a->Trocas(mQuem), a->TrocasDaMonitoria(mQuem)) : ""), ParaVector3(kDourado));
        return;
    }
    // A carta no cursor que fecha conexao ou combo, ou libera o Ponto Extra ou o Modo Foco, explica o que vem,
    // antes da confirmacao.
    const CartaNaTela& carta = mCartas[static_cast<std::size_t>(mCursor)];
    if (mRecadosDe != carta.id) {
        mRecadosDe = carta.id;
        mRecadosDesde = mTempo;
    }
    const std::vector<QuadroDoSemestre::Recado> recados = RecadosDaCarta(carta);
    mQuantosRecados = recados.size();
    mRecado = QuadroDoSemestre::RecadoDaVez(mQuantosRecados, mTempo - mRecadosDesde);
    if (!recados.empty()) {
        // Na cor da etiqueta: ciano a conexao, dourado o combo e o que a carta libera.
        const QuadroDoSemestre::Recado& recado = recados[mRecado];
        Dizer(recado.linha, ParaVector3(recado.lembrete.empty() ? kDourado : kCiano), recado.lembrete);
        return;
    }
    // Com que ela ainda pode se conectar, so a tela dos poderes diz (QuadroDosPoderes).
    Dizer("Os poderes agem sozinhos na prova. Só se aperta o Ponto Extra (" + BotaoDois() + "), e se segura o foco (" +
              BotaoDoFoco() + ").", kCinza);
}

bool MesaDeCartas::Terminou() const {
    return mCartas.empty() || (Decidiu() && mAnunciando >= DuracaoDoAnuncio());
}

void MesaDeCartas::ProcessarInput(const Uint8* keyState) {
    const Painel::Jogador eu = mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    const bool esquerda = Painel::Apertado(keyState, eu, Painel::Direcao::Esquerda);
    const bool direita = Painel::Apertado(keyState, eu, Painel::Direcao::Direita);
    bool confirmar = Painel::Apertado(keyState, eu, Painel::Botao::Um);
    // O Enter do teclado e do jogador 1, como nas outras telas.
    if (mQuem == 0) confirmar = confirmar || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool confirmou = mBordaConfirmar.Bateu(confirmar);
    const bool subiu = mBordaCima.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Cima));
    const bool desceu = mBordaBaixo.Bateu(Painel::Apertado(keyState, eu, Painel::Direcao::Baixo));
    const bool recusou = mBordaRecusar.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Dois));
    const bool foiEsquerda = mBordaEsquerda.Bateu(esquerda);
    const bool foiDireita = mBordaDireita.Bateu(direita);
    const bool poderes = mBordaPoderes.Bateu(Painel::Apertado(keyState, eu, Painel::Botao::Tres));
    const bool esc = mBordaEsc.Bateu(mQuem == 0 && keyState[SDL_SCANCODE_ESCAPE]);
    if (Decidiu()) {
        // Quem ja viu o anuncio segue na hora.
        if (confirmou) mAnunciando = std::max(mAnunciando, DuracaoDoAnuncio());
        return;
    }

    if (VendoOsPoderes()) {
        // Voltam como na TelaDosPoderes: com o Botao 2, o 3 ou o Esc.
        if (recusou || poderes || esc) {
            FecharOsPoderes();
            SonsDeMenu::Mudar(mGame);
        } else {
            mPoderes->ProcessarInput(keyState);
        }
        return;
    }
    if (poderes && PodeVerOsPoderes()) {
        AbrirOsPoderes();
        return;
    }
    if (recusou) {
        Recusar();
        return;
    }
    // Qualquer outra coisa que ele aperte desiste de recusar.
    if (Recusando() && (confirmou || subiu || desceu || esquerda || direita)) {
        mRecusando = 0.0f;
        AtualizarEstado();
    }

    if (foiEsquerda && mCursor > 0) {
        --mCursor;
        SonsDeMenu::Mudar(mGame);
        AtualizarEstado();
    }
    if (foiDireita && mCursor + 1 < static_cast<int>(mCartas.size())) {
        ++mCursor;
        SonsDeMenu::Mudar(mGame);
        AtualizarEstado();
    }
    // Para baixo, o botao da troca da carta; para cima, ela de novo.
    if ((desceu && !mNaTroca && PodeTrocar()) || (subiu && mNaTroca)) {
        mNaTroca = !mNaTroca;
        SonsDeMenu::Mudar(mGame);
        AtualizarEstado();
    }
    if (!confirmou || Virando()) return;
    if (NoBotaoDaTroca()) Trocar();
    else Aprender();
}

bool MesaDeCartas::PodeVerOsPoderes() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    return a && Escolhendo() && QuadroDosPoderes::TemOQueVer(*a, mQuem);
}

void MesaDeCartas::AbrirOsPoderes() {
    // Quem foi olhar os poderes desistiu de recusar.
    mRecusando = 0.0f;
    AtualizarEstado();

    const float topo = mLugar.metade ? mLugar.tela.y : kTituloDaTela;
    const float pe = mLugar.tela.y + mLugar.tela.h - static_cast<float>(Rodape::kAltura);
    mAtrasDosPoderes.push_back(CriarCaixa(mCena, Vector2(mMeio, (topo + pe) / 2.0f), mLugar.tela.w, pe - topo, kFundoDosPoderes,
                                          kFundoDosPoderes, 0, kOrdemDosPoderes)->GetOwner());
    mAtrasDosPoderes.push_back(Texto(mLugar.metade ? "PODERES DE " + QuadroDoSemestre::NomeDoAluno(mQuem) : "SEUS PODERES",
                                     Vector2(mMeio, kTituloDosPoderesEm), 24, static_cast<int>(mLugar.tela.w) - 40,
                                     mLugar.metade ? CorDoTextoDoAluno(mQuem) : Color::White, 1, kOrdemDosPoderes + 1)->GetOwner());
    const float margem = mLugar.metade ? kMargemNaMetade : kMargemDosPoderes;
    mPoderes = std::make_unique<PainelDosPoderes>(
        mCena, PainelDosPoderes::Letras{mLetras.texto, mLetras.rotulo}, mQuem,
        PainelDosPoderes::Lugar{mLugar.tela.x + margem, mLugar.tela.w - 2.0f * margem, mLugar.metade, kOrdemDosPoderes});
    SonsDeMenu::Mudar(mGame);
}

void MesaDeCartas::FecharOsPoderes() {
    if (!mPoderes) return;
    mPoderes->Fechar();
    mPoderes.reset();
    for (Actor* ator : mAtrasDosPoderes) ator->SetState(ActorState::Destroy);
    mAtrasDosPoderes.clear();
}

bool MesaDeCartas::Virando() const {
    if (mCartas.empty()) return false;
    const float chegou = mCartas[static_cast<std::size_t>(mCursor)].chegou;
    return chegou > 0.0f && Destaque::AndamentoDaVirada(mTempo - chegou, 0) < 1.0f;
}

std::vector<Aprendizados::Id> MesaDeCartas::NaMesa() const {
    std::vector<Aprendizados::Id> ids;
    for (const CartaNaTela& c : mCartas) ids.push_back(c.id);
    return ids;
}

void MesaDeCartas::Desmontar(const std::size_t indice) {
    // A cena leva os atores dela no fim do quadro, antes de desenhar.
    const CartaNaTela& velha = mCartas[indice];
    for (const auto& [ator, onde] : velha.pecas) ator->SetState(ActorState::Destroy);
    for (Actor* rotulo : velha.previa.Rotulos()) rotulo->SetState(ActorState::Destroy);
    velha.verso->GetOwner()->SetState(ActorState::Destroy);
    if (velha.faiscas) velha.faiscas->GetOwner()->SetState(ActorState::Destroy);
    if (velha.nome) velha.nome->GetOwner()->SetState(ActorState::Destroy);
}

void MesaDeCartas::Remontar(const std::size_t indice) {
    Desmontar(indice);
    const CartaNaTela& velha = mCartas[indice];
    CartaNaTela carta;
    carta.id = velha.id;
    carta.centro = velha.centro;
    carta.foco = velha.foco;
    carta.chegou = velha.chegou;
    mCartas[indice] = std::move(carta);
    CriarCarta(indice);
}

void MesaDeCartas::Trocar() {
    if (!PodeTrocar()) return;
    const std::optional<Aprendizados::Id> nova = mGame->TrocarCartaDoSemestre(NaMesa(), mQuem);
    if (!nova) return;

    const auto indice = static_cast<std::size_t>(mCursor);
    mCartas[indice].id = *nova;
    mCartas[indice].chegou = mTempo;
    Remontar(indice);
    mPodeTrocar = mGame->CartaDaTrocaDoSemestre(NaMesa(), mQuem).has_value();
    // Sem outra troca, o cursor volta para a carta.
    mNaTroca = mNaTroca && mPodeTrocar;
    if (auto* audio = mGame->GetAudio()) audio->PlaySound("powerup.wav", false);
    AtualizarEstado();
}

void MesaDeCartas::EscolherPeloPiloto() {
    // A simulacao com piloto joga o semestre inteiro sozinha: fica com a carta do rodizio (S10), ou,
    // com --aprendizados montador, com a da classe que ele mais tem (S12).
    const auto& sim = mGame->ConfiguracaoDaSimulacao();
    if (sim.piloto == Simulacao::Piloto::Nenhum || Decidiu() || mTempo < kEsperaNaSimulacao) return;
    const Aprendizados::Caderno* caderno = Caderno();
    if (caderno && sim.CadernoDe(mQuem) == "montador") {
        mCursor = std::max(0, Semestre::CartaDoMontador(*caderno, NaMesa()));
    } else {
        const Semestre::Andamento* a = mGame->SemestreEmCurso();
        mCursor = std::max(0, Semestre::CartaDoPiloto(a ? a->Feitas() - 1 : 0, static_cast<int>(mCartas.size())));
    }
    Aprender();
}

void MesaDeCartas::Atualizar(const float deltaTime) {
    mTempo += deltaTime;
    EscolherPeloPiloto();
    if (Decidiu()) mAnunciando += deltaTime;
    if (Recusando()) {
        mRecusando = std::max(0.0f, mRecusando - deltaTime);
        if (!Recusando()) AtualizarEstado();
    }
    // Trocou o teclado pelo controle, ou o contrario: a linha chama os botoes pelo nome novo.
    // E a carta com mais de um recado passa para o proximo.
    const bool lendoOsRecados = !Recusando() && !NoBotaoDaTroca();
    if (mJeito != mGame->JeitoDosBotoes(PainelDele()) ||
        (lendoOsRecados && mRecado != QuadroDoSemestre::RecadoDaVez(mQuantosRecados, mTempo - mRecadosDesde))) {
        AtualizarEstado();
    }
    Animar(deltaTime);
    // Com os poderes por cima, as previas das cartas nao se veem.
    if (mPoderes) mPoderes->Atualizar(deltaTime);
    else DesenharPrevias();
}
