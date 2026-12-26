//
// As cartas de um aluno na escolha do aprendizado.
//

#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SDL_pixels.h>
#include <SDL_rect.h>
#include <SDL_stdinc.h>

#include "PreviaDoPoder.h"
#include "../Entrada/Painel.h"
#include "../Components/DrawComponents/DrawFolhaComponent.h"
#include "../Curso/Aprendizados/Caderno.h"
#include "../Curso/Aprendizados/Catalogo.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Entrada/Borda.h"
#include "../Interface/Destaque.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Motor/Math.h"

class Actor;
class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawFaiscasComponent;
class DrawSimboloDaTrocaComponent;
class DrawTextComponent;
class DrawVersoDaCartaComponent;
class Font;
class Game;
class PainelDosPoderes;
class Scene;

/// O lado de um aluno na escolha do aprendizado (EscolhaDoAprendizado): as cartas dele, o cursor, a
/// linha do que ele ja sabe e o anuncio do que acabou de aprender. As cartas chegam de costas e viram; a
/// do cursor sobe e ganha a mira na cor da classe, e as outras recuam; a escolhida voa para o caderno do
/// aluno, no alto da mesa, e as outras se desfazem (Destaque.h). Nada disso segura o botao: confirmar
/// vale desde o primeiro quadro, e de novo pula o anuncio. Embaixo de cada carta ha o botao da troca, um
/// quadradinho com duas setas em roda: o manche para baixo leva o cursor ate ele, e o Botao 1 ali troca a
/// carta por outra da mesma materia, enquanto o aluno tem troca (Semestre::kTrocas). Cada efeito e da carta, e
/// nao do lugar dela na tela.
/// Sozinho, a mesa e a tela inteira, com as cartas lado a lado. Em dupla cada um tem metade da tela, e
/// so a carta do cursor fica inteira (Destaque::Fila); quem termina primeiro espera o outro.
class MesaDeCartas {
public:
    /// Onde a mesa fica.
    struct Lugar {
        SDL_FRect tela{};       ///< o pedaco da tela que e dela, e que escurece atras de quem fecha um combo
        bool metade = false;    ///< em dupla
    };

    /// As fontes da cena: a dos textos, e a dos rotulos das previas - a dos poderes na luta, que tem as letras
    /// gregas (Fontes::kPlacar).
    struct Letras {
        Font* texto = nullptr;
        Font* rotulo = nullptr;
    };

    /// A mesa do aluno 'quem' da dupla (0, 1), ou do unico. As mesas de uma cena usam a mesma 'textura'.
    MesaDeCartas(Scene& cena, const Letras& letras, std::size_t quem, const Lugar& lugar,
                 std::shared_ptr<DrawFolhaComponent::Textura> textura);
    ~MesaDeCartas();

    void ProcessarInput(const Uint8* keyState);
    void Atualizar(float deltaTime);

    /// O tempo da escolha acabou (no gabinete): quem ainda nao escolheu fica com a carta do cursor.
    void AcabarOTempo() { Aprender(); }
    /// Se o primeiro aperto do Botao 2 ja pediu para recusar: o segundo confirma.
    [[nodiscard]] bool Recusando() const { return mRecusando > 0.0f; }

    /// Se ha poderes dele para ver antes de escolher: o Botao 3 os abre por cima das cartas.
    [[nodiscard]] bool PodeVerOsPoderes() const;
    /// Os poderes dele estao abertos, e o manche e deles.
    [[nodiscard]] bool VendoOsPoderes() const { return mPoderes != nullptr; }

    /// O aluno nao tem o que escolher nesta materia.
    [[nodiscard]] bool Vazia() const { return mCartas.empty(); }
    /// O aluno ainda pode trocar a carta do cursor por outra da materia.
    [[nodiscard]] bool PodeTrocar() const { return mPodeTrocar && !Decidiu(); }
    /// O cursor esta no botao da troca, embaixo da carta, e nao nela.
    [[nodiscard]] bool NoBotaoDaTroca() const { return mNaTroca && PodeTrocar(); }
    /// Escolheu ou recusou, e o anuncio acabou; ou nao tinha o que escolher.
    [[nodiscard]] bool Terminou() const;
    /// Ainda tem carta para escolher.
    [[nodiscard]] bool Escolhendo() const { return !mCartas.empty() && !Decidiu(); }

    /// A carta que o aluno esta olhando, antes de escolher; nada depois, ou sem carta nenhuma.
    [[nodiscard]] std::optional<Aprendizados::Id> NoCursor() const;
    /// Em dupla, a cada quadro: o parceiro esta olhando 'carta' (o NoCursor da mesa dele). Se ela se conecta com
    /// o caderno deste aluno, a linha das conexoes dele o diz; e o que o parceiro ja escolheu entra na mesa.
    void VerOParceiro(std::optional<Aprendizados::Id> carta);

    /// Quanto a carta escolhida fica em destaque, contando o voo dela (s); a que fecha um combo ou uma
    /// conexao fica mais.
    static constexpr float kAnuncio = 1.4f;
    static constexpr float kAnuncioDoCombo = 2.2f;
    /// Quanto as cartas recusadas levam para sair de cena, e o prazo do segundo aperto que as recusa (s).
    static constexpr float kAnuncioDaRecusa = 0.9f;
    static constexpr float kJanelaDeRecusar = 3.0f;
    /// Na simulacao com piloto, a carta do rodizio (Semestre::CartaDoPiloto) e escolhida sozinha
    /// depois disto (s).
    static constexpr float kEsperaNaSimulacao = 1.5f;

private:
    /// Uma carta na tela: o que ela oferece e o que a desenha.
    struct CartaNaTela {
        Aprendizados::Id id = Aprendizados::Id::Overclock;
        Vector2 centro;
        DrawCartaoComponent* caixa = nullptr;
        /// Por cima da carta inteira: escurece quem nao esta com o cursor, e clareia a escolhida no
        /// instante da escolha.
        DrawCartaoComponent* veu = nullptr;
        /// A carta inteira numa textura, enquanto ela vira, voa, se desfaz ou esta encolhida.
        DrawFolhaComponent* folha = nullptr;
        DrawVersoDaCartaComponent* verso = nullptr;
        /// Em volta da carta que fecha um combo ou uma conexao; nulo nas outras.
        DrawFaiscasComponent* faiscas = nullptr;
        /// A etiqueta da classe: a escolhida conta mais um.
        DrawTextComponent* classe = nullptr;
        /// "APRENDIDO!", no campo da carta escolhida, e a fita atras dele.
        DrawTextComponent* carimbo = nullptr;
        DrawCartaoComponent* fita = nullptr;
        /// Embaixo da carta encolhida, o nome do tamanho de se ler; nulo sozinho.
        DrawTextComponent* nome = nullptr;
        /// O que ela fecha com o parceiro, como a etiqueta diz.
        std::vector<Aprendizados::Conexao> comOParceiro;
        float foco = 0.0f;
        /// Quando ela chegou a mesa (s): zero para as da abertura, e a hora da troca para a que entrou nela.
        float chegou = 0.0f;
        /// Quanto as pecas estao fora do lugar delas agora: o foco sobe, a entrada desce, e em dupla a
        /// carta inteira vai para o lugar dela na fila.
        Vector2 desvio;
        /// Os atores da carta, e o lugar de cada um com ela parada.
        std::vector<std::pair<Actor*, Vector2>> pecas;
        /// O campo em miniatura: o canto de cima, a esquerda, e a previa.
        Vector2 canto;
        PreviaDoPoder previa;
    };

    /// O botao da troca embaixo de uma carta. E do lugar dela na mesa: fica quando a carta sai.
    struct BotaoDaTroca {
        DrawCartaoComponent* caixa = nullptr;
        DrawSimboloDaTrocaComponent* simbolo = nullptr;
        float foco = 0.0f;
    };

    /// O caderno do aluno, com o que ele ja escolheu.
    [[nodiscard]] const Aprendizados::Caderno* Caderno() const;
    /// O outro aluno da dupla, o caderno dele (nulo sozinho), e o que a 'carta' fecha com ele.
    [[nodiscard]] std::size_t Parceiro() const { return 1 - mQuem; }
    [[nodiscard]] const Aprendizados::Caderno* DoParceiro() const;
    [[nodiscard]] std::vector<Aprendizados::Conexao> ComOParceiro(Aprendizados::Id carta) const;

    DrawTextComponent* Texto(const std::string& conteudo, const Vector2& onde, int tamanho, int largura,
                             const Vector3& cor, int linhas = 1, int ordem = kOrdemDoTexto);
    /// Um texto da carta 'indice', na ordem 'ordem' dela, que anda com ela.
    DrawTextComponent* TextoDaCarta(std::size_t indice, const std::string& conteudo, const Vector2& onde, int tamanho,
                                    int largura, const Vector3& cor, int linhas = 1, int ordem = kDaCartaOTexto);
    /// Uma etiqueta da carta: a caixinha com a moldura e o texto da mesma cor. Devolve o texto.
    DrawTextComponent* Etiqueta(std::size_t indice, const std::string& conteudo, const Vector2& centro, int largura,
                                SDL_Color cor);
    void CriarCaderno();
    void CriarCarta(std::size_t indice);
    /// O que o poder faz, numa frase, e embaixo os numeros dele: cada um com o icone e o texto curto.
    void CriarDescricao(std::size_t indice, const Vector2& topo);
    void CriarEspera();
    void CriarBotaoDaTroca();
    /// O botao da carta 'indice': embaixo dela, aceso com o cursor nele e apagado sem troca para fazer.
    void AnimarBotaoDaTroca(std::size_t indice, float x, float deltaTime);
    /// A ordem de desenho 'dela' (kDaCarta...) da carta 'indice': cada uma tem uma faixa so sua, para a
    /// folha dela nao levar pedaco de outra.
    [[nodiscard]] int OrdemDaCarta(const std::size_t indice, const int dela) const {
        return kOrdemDasCartas + kOrdensPorCarta * static_cast<int>(kCartasPorMesa * mQuem + indice) + dela;
    }
    void DesenharPrevias();
    /// O foco, a virada, o voo e o resto do movimento das cartas, neste quadro.
    void Animar(float deltaTime);
    /// 'lugar': o da carta na fila da meia tela; sozinho, ela inteira onde ja esta.
    void AnimarCarta(std::size_t indice, const Destaque::NaFila& lugar);
    /// Quanto dura o anuncio da escolhida.
    [[nodiscard]] float DuracaoDoAnuncio() const { return mRecusou ? kAnuncioDaRecusa : mGrande ? kAnuncioDoCombo : kAnuncio; }
    /// Ja escolheu uma carta, ou recusou todas.
    [[nodiscard]] bool Decidiu() const { return mEscolhida >= 0 || mRecusou; }
    /// A carta pousou no caderno: a linha dele mostra o que entrou.
    void Pousar();
    void Aprender();
    /// O Botao 2: o primeiro aperto avisa, e o segundo segue sem carta nenhuma (a mencao Autodidata).
    void Recusar();
    /// Os atores da carta 'indice' saem de cena.
    void Desmontar(std::size_t indice);
    /// A carta 'indice' de novo no lugar dela, com o que ela diz agora.
    void Remontar(std::size_t indice);
    /// A carta do cursor sai da mesa, e outra da materia chega no lugar dela, de costas, como na abertura.
    void Trocar();
    /// A carta que entrou na troca ainda esta de costas: o aluno nao a viu, e confirmar nao vale.
    [[nodiscard]] bool Virando() const;
    [[nodiscard]] std::vector<Aprendizados::Id> NaMesa() const;
    /// Os poderes que ele ja tem por cima da mesa dele (PainelDosPoderes), e as mesmas cartas de volta.
    void AbrirOsPoderes();
    void FecharOsPoderes();
    /// A simulacao com piloto escolhe sozinha.
    void EscolherPeloPiloto();
    /// O cursor, as molduras e a linha de estado.
    void AtualizarEstado();
    [[nodiscard]] Painel::Jogador PainelDele() const;
    /// O que ele tinha na mao quando a linha de estado foi escrita.
    Painel::Jeito mJeito = Painel::Jeito::ComATecla;
    /// Como a tela chama o Botao 2 deste aluno (Painel::NoTexto): recusa a carta, e gasta o Ponto Extra na prova.
    [[nodiscard]] std::string BotaoDois() const;
    /// O mesmo, do Botao 4: o foco.
    [[nodiscard]] std::string BotaoDoFoco() const;
    /// O que a carta fecha ou libera, um recado por coisa, para o aluno saber antes de confirmar; vazio se nada.
    [[nodiscard]] std::vector<QuadroDoSemestre::Recado> RecadosDaCarta(const CartaNaTela& carta) const;
    /// Escreve a linha de estado e, embaixo dela, o lembrete do outro poder da conexao, se ha.
    void Dizer(const std::string& linha, const Vector3& cor, const std::string& lembrete = "");

    Scene& mCena;
    Game* mGame;
    Letras mLetras;
    std::size_t mQuem;
    Lugar mLugar;
    /// O x do meio da mesa.
    float mMeio;
    std::shared_ptr<DrawFolhaComponent::Textura> mTexturaDasFolhas;

    std::vector<CartaNaTela> mCartas;
    std::vector<BotaoDaTroca> mBotoes;
    int mCursor = 0;
    /// O cursor desceu para o botao da troca da carta mCursor.
    bool mNaTroca = false;
    /// O que o aluno ja sabe: e onde a carta escolhida pousa.
    DrawTextComponent* mCaderno = nullptr;
    DrawTextComponent* mConexoes = nullptr;
    /// O que a linha das conexoes diz agora, e quantos poderes do parceiro a mesa ja contou.
    std::string mConexoesEscritas;
    std::size_t mDoParceiroVistos = 0;
    DrawTextComponent* mEstado = nullptr;
    DrawTextComponent* mLembrete = nullptr;
    /// De que carta sao os recados na linha de estado, desde quando (s), quantos sao e qual aparece.
    std::optional<Aprendizados::Id> mRecadosDe;
    float mRecadosDesde = 0.0f;
    std::size_t mQuantosRecados = 0;
    std::size_t mRecado = 0;
    /// Escurece a mesa, atras das cartas, quando a escolhida fecha um combo ou uma conexao.
    DrawCaixaComponent* mVeuDaTela = nullptr;
    /// Em dupla, no lugar das cartas de quem ja terminou.
    std::array<DrawTextComponent*, 2> mEspera{};

    float mTempo = 0.0f;
    int mEscolhida = -1;
    float mAnunciando = 0.0f;
    /// A escolhida fechou um combo ou uma conexao: o momento dela e maior.
    bool mGrande = false;
    bool mPousou = false;
    bool mPodeTrocar = false;
    bool mRecusou = false;
    /// Os segundos que faltam para o segundo aperto do Botao 2; zero sem o primeiro.
    float mRecusando = 0.0f;
    /// Os poderes dele, enquanto os ve; e o fundo e o titulo atras deles.
    std::unique_ptr<PainelDosPoderes> mPoderes;
    std::vector<Actor*> mAtrasDosPoderes;

    // Comecam em true: o botao que trouxe ate aqui nao vale nesta tela.
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaConfirmar{true};
    Borda mBordaRecusar{true};
    Borda mBordaPoderes{true};
    Borda mBordaEsc{true};
    Borda mBordaCima{true};
    Borda mBordaBaixo{true};

    static constexpr int kOrdemDoTexto = 110;
    static constexpr int kOrdemDoVeuDaTela = 180;
    static constexpr int kOrdemDasFaiscas = 190;
    // As cartas, por cima do cabecalho - uma delas voa ate ele -, cada uma com a faixa dela.
    static constexpr int kOrdemDasCartas = 200;
    static constexpr int kOrdensPorCarta = 40;
    static constexpr std::size_t kCartasPorMesa = 3;
    // Os poderes abertos, por cima de todas as cartas das duas mesas.
    static constexpr int kOrdemDosPoderes = kOrdemDasCartas + kOrdensPorCarta * static_cast<int>(2 * kCartasPorMesa);
    static constexpr int kDaCartaAFolha = 0;
    static constexpr int kDaCartaACaixa = 1;
    static constexpr int kDaCartaAPrevia = 10;
    static constexpr int kDaCartaOTexto = 20;
    static constexpr int kDaCartaOVeu = 30;
    static constexpr int kDaCartaOCarimbo = 32;
    static constexpr int kDaCartaOFimDaFolha = 38;
    static constexpr int kDaCartaOVerso = 39;
};
