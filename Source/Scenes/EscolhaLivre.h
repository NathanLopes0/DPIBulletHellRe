//
// A escolha livre: antes da prova final do semestre, um aprendizado qualquer.
//

#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "PainelDosPoderes.h"
#include "Scene.h"
#include "../Curso/Aprendizados/Catalogo.h"
#include "../Entrada/Borda.h"
#include "../Entrada/Painel.h"
#include "../Interface/Confirmacao.h"

class DrawLinhasComponent;
class DrawRodapeComponent;
class DrawTextComponent;
class Font;

/// Quem aceita a prova final (requisitos-semestre.md, D21) escolhe antes um aprendizado entre todos os que ainda nao tem,
/// de qualquer materia, para fechar o combo ou a conexao que ficou faltando: a lista e o detalhe do PainelDosPoderes, com
/// o que cada um fecha na frente. Dali, direto para a prova. O Botao 2 volta para a tela do semestre, sem perder nada, e
/// o 3, apertado duas vezes, vai sem levar nenhum.
/// Em dupla, metade da tela para cada um: quem ja escolheu espera, e pode mudar de ideia com o Botao 2. As escolhas so
/// valem quando os dois acabam. No gabinete ha a contagem da escolha da carta (QuadroDoSemestre::EscolheSozinha): no fim
/// dela, vale o do cursor.
class EscolhaLivre : public Scene {
public:
    explicit EscolhaLivre(Game* game);
    ~EscolhaLivre() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Quanto o segundo aperto do Botao 3 tem para ir sem nenhum (s).
    static constexpr float kJanelaDeIrSem = 3.0f;
    /// Na simulacao com piloto, ele escolhe o primeiro da lista depois disto.
    static constexpr float kEsperaNaSimulacao = 1.0f;

private:
    enum class Estado { Olhando, Escolheu, VaiSem };
    struct Aluno {
        std::unique_ptr<PainelDosPoderes> painel;
        DrawRodapeComponent* rodape = nullptr;
        DrawTextComponent* recado = nullptr;
        Estado estado = Estado::Olhando;
        /// Os segundos que faltam para o segundo aperto do Botao 3; zero sem o primeiro.
        float indoSem = 0.0f;
        Borda um{true};
        Borda dois{true};
        Borda tres{true};
    };

    void CriarAluno(std::size_t quem, std::size_t alunos);
    void CriarRelogio();
    void AtualizarRelogio();
    void LerAluno(std::size_t quem, const Uint8* keyState, bool enter, bool esc);
    void Mudar(std::size_t quem, Estado estado);
    /// O recado em cima do painel e os botoes do rodape dele.
    void Escrever(std::size_t quem);
    /// "Você leva heap. Fecha o combo de tiro: linkagem."
    [[nodiscard]] std::string OQueLeva(std::size_t quem) const;
    [[nodiscard]] bool TodosEscolheram() const;
    /// O que cada um escolheu vai para o caderno dele, e a prova comeca.
    void IrParaAProva();

    std::unique_ptr<Font> mFonte;
    std::unique_ptr<Font> mFonteDosRotulos;
    std::vector<Aluno> mAlunos;
    /// O neon em volta do titulo.
    DrawLinhasComponent* mNeon = nullptr;
    /// A linha escolhida pisca, e a tela sai para a prova.
    Confirmacao mSaindo;
    DrawTextComponent* mRelogio = nullptr;
    std::string mRelogioEscrito;
    float mTempo = 0.0f;
};
