//
// O Modo Semestre entre as provas, e o fim dele.
//

#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "AberturaDaProvaFinal.h"
#include "BotaoDasHoras.h"
#include "ChegadaDaSubstitutiva.h"
#include "EntradaEmFila.h"
#include "Scene.h"
#include "../Entrada/Borda.h"
#include "../Interface/Confirmacao.h"
#include "../Interface/QuadroDoSemestre.h"

class Font;
class Actor;
class DrawCartaoComponent;
class DrawCursorDeMenuComponent;
class DrawTextComponent;

/// As provas do semestre (Curso/Semestre.h) lado a lado: as feitas com a nota, a da vez em
/// destaque e as que faltam apagadas. Embaixo delas, as opcoes: ir para a prova da vez, em que o cursor comeca,
/// ver os poderes em detalhe (TelaDosPoderes), que o Botao 3 tambem abre e so existe com algum poder, gastar as
/// horas complementares (TelaDasMelhorias), e trancar o semestre, confirmado duas vezes. Ela guarda o semestre ao abrir (Game::GuardarSemestre): fechar o jogo aqui nao o
/// perde, e o Botao 2 sai para continuar depois. Quem joga sem matricula nao guarda: o Botao 2, apertado duas vezes,
/// tranca. Acabado, a mesma tela e o fim dele: como acabou, as notas e o CR, e as horas
/// complementares que ele rendeu, que o Botao 1 leva para gastar (TelaDasMelhorias) e o Botao 2 guarda, de volta
/// a escolha da dificuldade. Sem horas, os dois voltam.
/// Para quem pode fazer a prova final (Semestre::AbreAFinal), o fim do semestre vira outra coisa: os cartoes quebram, e o
/// quadro dela chega bem grande no meio (AberturaDaProvaFinal), com a pergunta: enfrentar, sair e continuar depois, ou
/// encerrar sem ela, confirmado duas vezes. Quem aceita passa antes pela escolha livre (EscolhaLivre).
/// O que cada aluno aprendeu, os combos e as conexoes ficam so em TelaDosPoderes. Em dupla as provas e as notas sao dos
/// dois; qualquer um dos dois segue.
/// No comeco e no fim as provas entram em fila; entre duas, o brilho passa da aprovada para a
/// proxima, e o semestre concluido acende todas, uma atras da outra (Interface/Destaque.h). Quem reprovou e tem a
/// Prova Substitutiva ve o cartao da prova se quebrar, e o dela chegar no lugar (ChegadaDaSubstitutiva).
class TelaDoSemestre : public Scene {
public:
    explicit TelaDoSemestre(Game* game);
    ~TelaDoSemestre() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Quanto o segundo aperto tem para trancar o semestre.
    static constexpr float kJanelaDeTrancar = 3.0f;
    /// Na simulacao com piloto, a tela segue sozinha para a prova da vez depois disto.
    static constexpr float kEsperaNaSimulacao = 1.5f;

private:
    enum class Opcao { Prova, Poderes, Horas, Trancar };

    /// Um texto centrado em (x, y), no molde da escolha da dificuldade.
    DrawTextComponent* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima,
                             int linhas = 1, int ordem = 255);
    void CriarCartao(int prova, float x, float y);
    /// O cartao da prova no estado 'estado', com 'fim' embaixo; 'ordem' poe a caixa numa camada, e o texto logo acima.
    ChegadaDaSubstitutiva::Cartao MontarCartao(int prova, Vector2 onde, QuadroDoSemestre::Estado estado,
                                               const std::string& fim, int ordemDaCaixa, int ordemDoTexto);
    /// No fim, o recorde e as mencoes que o semestre deu na ficha (S9).
    void CriarFrasesDoFim(float y);
    /// As opcoes embaixo dos cartoes, quando ha outra alem da prova.
    void CriarOpcoes();
    void VerOsPoderes();
    /// A loja das horas complementares, que volta para esta tela.
    void AbrirALoja();
    /// O quadro da prova final no lugar dos cartoes, e a animacao dele se ela ainda nao foi vista.
    void AbrirAFinal(DrawTextComponent* titulo, DrawTextComponent* subtitulo);
    /// Com o quadro no lugar: a frase e os botoes.
    void ConvidarParaAFinal();
    /// O primeiro aperto avisa, e o segundo tranca: um so, sem querer, jogaria fora o semestre inteiro - ou, na
    /// pergunta da prova final, ela.
    void Trancar();
    /// O brilho de cada cartao como ele esta agora.
    void Brilhar();
    /// O rodape e o aviso do trancar.
    void MostrarRodape();
    void Seguir();
    /// A pergunta da prova final esta na tela.
    [[nodiscard]] bool PerguntaDaFinal() const;
    void IrParaAProva();
    /// No fim, o semestre rendeu horas e ainda ha melhoria para comprar: o Botao 1 vai para a tela delas.
    [[nodiscard]] bool TemOQueGastar() const;
    /// Fecha o semestre e volta para a escolha da dificuldade, com o cursor nele.
    void Sair();

    /// O brilho sai da prova aprovada e chega na da vez neste tempo (s).
    static constexpr float kPassagem = 0.7f;
    /// No semestre concluido, cada prova acende este tanto depois da anterior (s).
    static constexpr float kOndaEntreProvas = 0.16f;

    std::unique_ptr<Font> mFonte;
    std::vector<DrawCartaoComponent*> mCartoes;
    /// A largura de cada um: com a prova final sao nove, e eles se apertam.
    int mLarguraDoCartao = 0;
    /// So enquanto ela acontece.
    std::unique_ptr<ChegadaDaSubstitutiva> mChegada;
    /// O quadro da prova final; nulo sem ela por fazer.
    std::unique_ptr<AberturaDaProvaFinal> mAbertura;
    /// Os cartoes que a abertura vai quebrar.
    std::vector<AberturaDaProvaFinal::Cartao> mParaQuebrar;
    AberturaDaProvaFinal::Comeco mComeco = AberturaDaProvaFinal::Comeco::Pronta;
    /// Os segundos que faltam para o segundo aperto pular a abertura; zero sem o primeiro.
    float mPulando = 0.0f;
    EntradaEmFila mEntrada;
    /// O pisca do cartao da vez quando o aluno vai para a prova, e os pixels que saltam dele.
    Confirmacao mConfirmacao;
    DrawCursorDeMenuComponent* mEstouro = nullptr;
    class DrawRodapeComponent* mRodape = nullptr;
    DrawTextComponent* mAviso = nullptr;
    /// Os botoes e o que cada um faz; vazios quando so ha a prova.
    std::vector<BotaoDasHoras> mOpcoes;
    std::vector<Opcao> mQuais;
    std::size_t mOpcao = 0;
    float mTempo = 0.0f;
    /// Os segundos que faltam para o segundo aperto trancar; zero sem o primeiro.
    float mTrancando = 0.0f;
    /// A simulacao ja pediu a prova da vez.
    bool mSeguiu = false;

    /// Comecam em true: o botao que trouxe ate aqui nao vale nesta tela.
    Borda mBordaConfirmar{true};
    Borda mBordaVoltar{true};
    /// Entre as provas, o Botao 3 abre os poderes; no fim, o ranking de semestres (S9).
    Borda mBordaTres{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
};
