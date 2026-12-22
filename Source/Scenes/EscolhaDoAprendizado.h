//
// Entre as provas do semestre: o que o aluno leva da que passou.
//

#pragma once

#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SDL_pixels.h>

#include "Scene.h"
#include "../Components/DrawComponents/DrawFolhaComponent.h"
#include "../Curso/Aprendizados/Previas/Previa.h"
#include "../Entrada/Borda.h"
#include "../Motor/Math.h"

class Font;
class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawFaiscasComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class DrawVersoDaCartaComponent;

/// A escolha do Modo Semestre depois de cada prova aprovada (requisitos-semestre.md, S4): as cartas
/// dos aprendizados da materia em que o aluno passou (Aprendizados::Cartas) - a de tiro, a de defesa
/// e a de campo -, cada uma com o tipo, o nome, o poder funcionando num campo em miniatura
/// (Aprendizados::Previa) e as contas dele, no molde das cartas do orientador. O manche escolhe e o
/// Botao 1 aprende; depois, a tela do semestre.
/// As cartas chegam de costas e viram; a do cursor sobe e brilha na cor da classe, e as outras recuam;
/// a escolhida voa para o caderno do aluno, no alto da tela, e as outras se desfazem (Destaque.h). Nada
/// disso segura o botao: confirmar vale desde o primeiro quadro, e de novo pula o anuncio. Cada efeito
/// e da carta, e nao do lugar dela na tela.
class EscolhaDoAprendizado : public Scene {
public:
    explicit EscolhaDoAprendizado(Game* game);
    ~EscolhaDoAprendizado() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Quanto a carta escolhida fica em destaque antes da tela do semestre, contando o voo dela (s); a
    /// que fecha um combo ou uma conexao fica mais.
    static constexpr float kAnuncio = 1.4f;
    static constexpr float kAnuncioDoCombo = 2.2f;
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
        /// A carta inteira numa textura, enquanto ela vira, voa ou se desfaz.
        DrawFolhaComponent* folha = nullptr;
        DrawVersoDaCartaComponent* verso = nullptr;
        /// Em volta da carta que fecha um combo ou uma conexao; nulo nas outras.
        DrawFaiscasComponent* faiscas = nullptr;
        /// A etiqueta da classe: a escolhida conta mais um.
        DrawTextComponent* classe = nullptr;
        /// "APRENDIDO!", no campo da carta escolhida, e a fita atras dele.
        DrawTextComponent* carimbo = nullptr;
        DrawCartaoComponent* fita = nullptr;
        float foco = 0.0f;
        /// Quanto a carta esta acima do lugar dela agora (px): o foco sobe, a entrada desce.
        float sobe = 0.0f;
        /// Os atores da carta, e o lugar de cada um com ela parada.
        std::vector<std::pair<Actor*, Vector2>> pecas;
        /// O campo em miniatura: o canto de cima, a esquerda, e as linhas da previa.
        Vector2 canto;
        DrawLinhasComponent* previa = nullptr;
        DrawTextComponent* legenda = nullptr;
        std::string escrita;
        std::array<DrawTextComponent*, Aprendizados::kRotulos> rotulos{};
        std::array<std::string, Aprendizados::kRotulos> rotulosEscritos{};
    };

    DrawTextComponent* Texto(const std::string& conteudo, const Vector2& onde, int tamanho, int largura,
                             const Vector3& cor, int linhas = 1, int ordem = kOrdemDoTexto);
    /// Um texto da carta 'indice', na ordem 'ordem' dela, que anda com ela.
    DrawTextComponent* TextoDaCarta(size_t indice, const std::string& conteudo, const Vector2& onde, int tamanho,
                                    int largura, const Vector3& cor, int linhas = 1, int ordem = kDaCartaOTexto);
    /// Uma etiqueta da carta: a caixinha com a moldura e o texto da mesma cor. Devolve o texto.
    DrawTextComponent* Etiqueta(size_t indice, const std::string& conteudo, const Vector2& centro, int largura,
                                SDL_Color cor);
    void CriarCabecalho();
    void CriarCarta(size_t indice);
    void CriarRodape();
    /// A ordem de desenho 'dela' (kDaCarta...) da carta 'indice': cada uma tem uma faixa so sua, para a
    /// folha dela nao levar pedaco de outra.
    static int OrdemDaCarta(const size_t indice, const int dela) {
        return kOrdemDasCartas + kOrdensPorCarta * static_cast<int>(indice) + dela;
    }
    void DesenharPrevias();
    /// O foco, a virada, o voo e o resto do movimento das cartas, neste quadro.
    void Animar(float deltaTime);
    void AnimarCarta(size_t indice, float deltaTime);
    /// Quanto dura o anuncio da escolhida.
    [[nodiscard]] float DuracaoDoAnuncio() const { return mGrande ? kAnuncioDoCombo : kAnuncio; }
    /// A carta pousou no caderno: a linha dele mostra o que entrou.
    void Pousar();
    void Aprender();
    /// O cursor, as molduras e a linha de estado.
    void Atualizar();
    /// A linha de estado da carta no cursor, antes de escolher: o que a conexao e o combo que ela
    /// fecha fazem, para o aluno saber antes de confirmar.
    [[nodiscard]] std::string ExplicacaoDaCarta(const CartaNaTela& carta) const;

    std::unique_ptr<Font> mFonte;
    std::vector<CartaNaTela> mCartas;
    int mCursor = 0;
    std::shared_ptr<DrawFolhaComponent::Textura> mTexturaDasFolhas = std::make_shared<DrawFolhaComponent::Textura>();
    /// O cabecalho com o que o aluno ja sabe: e onde a carta escolhida pousa.
    DrawTextComponent* mCaderno = nullptr;
    DrawTextComponent* mConexoes = nullptr;
    DrawTextComponent* mEstado = nullptr;
    /// Escurece a tela, atras das cartas, quando a escolhida fecha um combo ou uma conexao.
    DrawCaixaComponent* mVeuDaTela = nullptr;

    float mTempo = 0.0f;
    int mEscolhida = -1;
    float mAnunciando = 0.0f;
    /// A escolhida fechou um combo ou uma conexao: o momento dela e maior.
    bool mGrande = false;
    bool mPousou = false;
    bool mSaindo = false;

    // Comecam em true: o botao que trouxe ate aqui nao vale nesta tela.
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaConfirmar{true};

    // ---- A carta ----
    static constexpr float kLargura = 300.0f;
    static constexpr float kAltura = 520.0f;
    static constexpr float kEntreCartas = 370.0f;
    static constexpr float kCartaY = 418.0f;
    /// O que a carta mostra, de cima para baixo, em px a partir do topo dela.
    static constexpr float kEtiquetasEm = 24.0f;
    /// A etiqueta da classe com a conta ("MOVIMENTO 2/3"), e a do combo que a carta fecha, entre a
    /// materia e o campo em miniatura (px).
    static constexpr int kLarguraDaEtiqueta = 160;
    static constexpr float kComboEm = 126.0f;
    static constexpr int kLarguraDoCombo = 250;
    /// A etiqueta da conexao que a carta ativa (Aprendizados::Conexoes), no pe da carta, embaixo das
    /// contas (px).
    static constexpr float kConexaoEm = 504.0f;
    static constexpr int kLarguraDaConexao = 270;
    static constexpr float kNomeEm = 66.0f;
    static constexpr float kMateriaEm = 100.0f;
    static constexpr float kPreviaEm = 236.0f;   ///< o meio do campo em miniatura
    static constexpr float kLegendaEm = 346.0f;
    static constexpr float kLinhaEm = 392.0f;
    static constexpr float kContaEm = 456.0f;
    /// O campo em miniatura: o professor em cima e o aluno embaixo, como na batalha.
    static constexpr float kPreviaLargura = 244.0f;
    static constexpr float kPreviaAltura = 176.0f;
    /// A previa de cada carta anda um pouco depois da anterior, para as tres nao baterem juntas.
    static constexpr float kAtrasoEntrePrevias = 0.5f;
    /// O simbolo da classe, a esquerda da etiqueta dela (px, a partir do meio da carta).
    static constexpr float kSimboloEm = -103.0f;
    static constexpr float kRaioDoSimbolo = 13.0f;
    /// Em foco, a carta inteira sobe isto (px).
    static constexpr float kSobe = 12.0f;
    /// O que a folha leva alem da carta: o brilho em volta dela (px).
    static constexpr float kFolgaDaFolha = 22.0f;
    /// Onde fica a linha do caderno, no cabecalho.
    static constexpr float kCadernoY = 102.0f;

    static constexpr int kOrdemDoTexto = 110;
    static constexpr int kOrdemDoVeuDaTela = 180;
    static constexpr int kOrdemDasFaiscas = 190;
    // As cartas, por cima do cabecalho - uma delas voa ate ele -, cada uma com a faixa dela.
    static constexpr int kOrdemDasCartas = 200;
    static constexpr int kOrdensPorCarta = 40;
    static constexpr int kDaCartaAFolha = 0;
    static constexpr int kDaCartaACaixa = 1;
    static constexpr int kDaCartaAPrevia = 10;
    static constexpr int kDaCartaOTexto = 20;
    static constexpr int kDaCartaOVeu = 30;
    static constexpr int kDaCartaOCarimbo = 32;
    static constexpr int kDaCartaOFimDaFolha = 38;
    static constexpr int kDaCartaOVerso = 39;
};
