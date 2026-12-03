//
// O que o chefe acrescenta a pausa da batalha.
//

#pragma once

#include <string>
#include <vector>

/// As linhas que o chefe poe na pausa de verdade (PausaDaBatalha), depois das de sempre
/// (Pausa::kOpcoes). O Lucas Ferreira (INF 216) mexe no jogo pelo menu da pausa - a musica, as
/// opcoes da camera -, e por esta mesma pausa o aluno desfaz o que ele fez: ate onde ele deixa.
class ExtrasDaPausa {
public:
    struct Linha {
        std::string texto;
        /// A barra do volume ao lado do texto, de 0 a 'maximo' (-1: sem barra).
        int volume = -1;
        int maximo = 10;
        /// O cadeado: a linha nao desce dali (0: sem cadeado).
        int piso = 0;
        /// O manche (esquerda, direita) a muda, e o confirmar a abaixa um passo.
        bool ajustavel = false;
        /// No piso: o cadeado acende.
        bool travada = false;
        /// Para que lados o manche ainda a muda: a seta de um lado que nao anda vem apagada (no piso,
        /// no zero, ou no teto - o que o professor pos).
        bool desce = true;
        bool sobe = true;
        /// O confirmar abre as opcoes dela (OpcoesDe), num painel por cima.
        bool abre = false;
    };

    /// O que um ajuste deu: o clique, e o cadeado (o aluno tentou descer do piso).
    struct Resposta {
        bool mudou = false;
        bool travou = false;
    };

    virtual ~ExtrasDaPausa() = default;

    /// As linhas de agora (vazio: a pausa de sempre). Lidas quando a pausa abre e a cada ajuste.
    [[nodiscard]] virtual std::vector<Linha> LinhasDaPausa() const = 0;
    /// O titulo e as linhas do submenu da linha 'linha' (uma que 'abre'). O "Voltar" a pausa poe.
    [[nodiscard]] virtual std::string TituloDe(int linha) const = 0;
    [[nodiscard]] virtual std::vector<Linha> OpcoesDe(int linha) const = 0;
    /// O aluno mexeu ('passo': -1 ou +1) na linha 'linha' da pausa - ou, com 'sub' >= 0, na linha
    /// 'sub' do submenu dela.
    virtual Resposta Ajustar(int linha, int sub, int passo) = 0;
    /// A pausa abriu. A luta parou, e o chefe nao se redesenha ate ela voltar: o que ele mostra por
    /// cima dela e so vale com ela andando (a dica do Lucas Ferreira) sai da frente aqui.
    virtual void AoAbrir() {}
};
