//
// O Modo Semestre entre as provas, e o fim dele.
//

#pragma once

#include <array>
#include <memory>
#include <string>

#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;
class Actor;
class DrawTextComponent;

/// As seis provas do semestre (Curso/Semestre.h) lado a lado: as feitas com a nota, a da vez em
/// destaque e as que faltam apagadas. O Botao 1 leva a prova da vez; o Botao 2, apertado duas
/// vezes, tranca o semestre. Acabado, a mesma tela e o fim dele: como acabou, as notas e o CR, e o
/// Botao 1 volta para a escolha da dificuldade.
class TelaDoSemestre : public Scene {
public:
    explicit TelaDoSemestre(Game* game);
    ~TelaDoSemestre() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Quanto o segundo aperto do Botao 2 tem para trancar o semestre.
    static constexpr float kJanelaDeTrancar = 3.0f;
    /// Na simulacao com piloto, a tela segue sozinha para a prova da vez depois disto.
    static constexpr float kEsperaNaSimulacao = 1.5f;

private:
    /// Um texto centrado em (x, y), no molde da escolha da dificuldade.
    DrawTextComponent* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima,
                             int linhas = 1);
    void CriarCartao(int prova, float x, float y);
    /// O rodape e o aviso do trancar.
    void MostrarRodape();
    void Seguir();
    void Sair();

    std::unique_ptr<Font> mFonte;
    DrawTextComponent* mRodape = nullptr;
    DrawTextComponent* mAviso = nullptr;
    float mTempo = 0.0f;
    /// Os segundos que faltam para o segundo aperto do Botao 2 trancar; zero sem o primeiro.
    float mTrancando = 0.0f;
    /// A simulacao ja pediu a prova da vez.
    bool mSeguiu = false;

    /// Comecam em true: o botao que trouxe ate aqui nao vale nesta tela.
    Borda mBordaConfirmar{true};
    Borda mBordaVoltar{true};
    /// No fim, o Botao 3 abre o ranking de semestres (S9).
    Borda mBordaRanking{true};
};
