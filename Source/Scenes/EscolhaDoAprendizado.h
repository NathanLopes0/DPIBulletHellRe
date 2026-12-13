//
// Entre as provas do semestre: o que o aluno leva da que passou.
//

#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "Scene.h"
#include "../Curso/Aprendizados/Previas/Previa.h"
#include "../Entrada/Borda.h"
#include "../Motor/Math.h"

class Font;
class DrawCaixaComponent;
class DrawLinhasComponent;
class DrawTextComponent;

/// A escolha do Modo Semestre depois de cada prova aprovada (requisitos-semestre.md, S4): as cartas
/// dos aprendizados da materia em que o aluno passou (Aprendizados::Cartas) - a de tiro, a de defesa
/// e a de campo -, cada uma com o tipo, o nome, o poder funcionando num campo em miniatura
/// (Aprendizados::Previa) e as contas dele, no molde das cartas do orientador. O manche escolhe e o
/// Botao 1 aprende; depois, a tela do semestre.
class EscolhaDoAprendizado : public Scene {
public:
    explicit EscolhaDoAprendizado(Game* game);
    ~EscolhaDoAprendizado() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Quanto a carta escolhida fica em destaque antes da tela do semestre (s).
    static constexpr float kAnuncio = 1.4f;
    /// Na simulacao com piloto, a carta do rodizio (Semestre::CartaDoPiloto) e escolhida sozinha
    /// depois disto (s).
    static constexpr float kEsperaNaSimulacao = 1.5f;

private:
    /// Uma carta na tela: o que ela oferece e o que a desenha.
    struct CartaNaTela {
        Aprendizados::Id id = Aprendizados::Id::Overclock;
        Vector2 centro;
        DrawCaixaComponent* caixa = nullptr;
        /// O campo em miniatura: o canto de cima, a esquerda, e as linhas da previa.
        Vector2 canto;
        DrawLinhasComponent* previa = nullptr;
        DrawTextComponent* legenda = nullptr;
        std::string escrita;
        std::array<DrawTextComponent*, Aprendizados::kRotulos> rotulos{};
        std::array<std::string, Aprendizados::kRotulos> rotulosEscritos{};
        /// Os textos que apagam quando outra carta e escolhida.
        std::vector<DrawTextComponent*> textos;
        /// As molduras das etiquetas (a classe, o combo), que apagam junto.
        std::vector<DrawCaixaComponent*> etiquetas;
    };

    DrawTextComponent* Texto(const std::string& conteudo, const Vector2& onde, int tamanho, int largura,
                             const Vector3& cor, int linhas = 1, int ordem = kOrdemDoTexto);
    /// Uma etiqueta da carta: a caixinha com a moldura e o texto da mesma cor, que apagam com ela.
    void Etiqueta(CartaNaTela& carta, const std::string& conteudo, const Vector2& centro, int largura, SDL_Color cor);
    void CriarCabecalho();
    void CriarCarta(size_t indice);
    void CriarRodape();
    void DesenharPrevias();
    void Aprender();
    /// O cursor, as molduras e a linha de estado.
    void Atualizar();
    /// A linha de estado da carta no cursor, antes de escolher: o que a conexao e o combo que ela
    /// fecha fazem, para o aluno saber antes de confirmar.
    [[nodiscard]] std::string ExplicacaoDaCarta(const CartaNaTela& carta) const;

    std::unique_ptr<Font> mFonte;
    std::vector<CartaNaTela> mCartas;
    int mCursor = 0;
    DrawCaixaComponent* mMolduraDoCursor = nullptr;
    DrawTextComponent* mEstado = nullptr;
    /// "APRENDIDO!", carimbado no campo da carta escolhida.
    DrawTextComponent* mCarimbo = nullptr;

    float mTempo = 0.0f;
    int mEscolhida = -1;
    float mAnunciando = 0.0f;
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
    /// O cursor e uma moldura em volta da carta, com esta folga.
    static constexpr float kFolgaDoCursor = 12.0f;

    static constexpr int kOrdemDaCarta = 70;
    static constexpr int kOrdemDaPrevia = 90;
    static constexpr int kOrdemDoTexto = 110;
    static constexpr int kOrdemDoCursor = 120;
};
