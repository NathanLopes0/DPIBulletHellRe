//
// A prova oral: o cerco que fecha em volta de um aluno, e que so o parceiro quebra.
//

#pragma once

#include <array>

#include "../Motor/Math.h"

/// Na dupla (requisitos-coop-2.md, D23), o professor as vezes chama o aluno visado para a prova oral:
/// kPecas pecas em roda, fechando de kRaioInicial a kRaioFinal. O cerco e parede: o visado nao sai por
/// onde ha peca, e as questoes do professor nao entram. As Duvidas do visado passam sem quebra-lo; as
/// do parceiro quebram a peca que tocam, e o setor da peca quebrada e a brecha por onde o visado sai.
/// Fechou com ele dentro: kErros questoes erradas. Antes de valer, kAviso de aviso, em que o cerco
/// acompanha o visado (ele nao foge antes de comecar). Nao conhece aluno, cena nem SDL.
namespace Cerco {

    constexpr int kPecas = 16;
    constexpr float kRaioInicial = 120.0f;
    constexpr float kRaioFinal = 30.0f;
    constexpr float kTempo = 5.0f;
    constexpr float kTempoNoDificil = 4.0f;
    constexpr float kAviso = 0.5f;
    /// Cada peca, no desenho e no toque.
    constexpr float kRaioDaPeca = 9.0f;
    /// O corpo do visado contra a parede (o desenho do aluno tem 64 px; a parede deixa ele encostar).
    constexpr float kRaioDoCorpo = 12.0f;
    /// O cerco fechado custa o mesmo que tantas questoes erradas.
    constexpr float kErros = 2.0f;

    /// Como o cerco acabou num quadro. Desfeito: o visado foi parar fora sem brecha nenhuma (a troca
    /// de lugar do intercambio) - sem premio nem castigo.
    enum class Fim { Nao, Saiu, Fechou, Desfeito };

    /// O campo em que a roda inteira tem de caber: o aluno vive no fundo dele, e as pecas de baixo
    /// ficariam embaixo da faixa da nota, onde ninguem as alcanca. Vazio (direita <= esquerda): sem
    /// limite.
    struct Campo {
        float esquerda = 0.0f;
        float topo = 0.0f;
        float direita = 0.0f;
        float baixo = 0.0f;
    };

    /// O centro da roda em volta de 'visado': o dele, mas preso para a roda caber em 'campo'.
    Vector2 CentroNoCampo(Vector2 visado, const Campo& campo);

    class Estado {
    public:
        /// Comeca em volta de 'visado' (CentroNoCampo), fechando em 'tempo' segundos depois do aviso.
        void Comecar(Vector2 visado, float tempo, Campo campo = {});
        /// Some sem premio nem castigo: a fase acabou, ou a luta.
        void Cancelar();

        [[nodiscard]] bool Ativo() const { return mTempo > 0.0f; }
        [[nodiscard]] bool EmAviso() const { return Ativo() && mAviso > 0.0f; }
        [[nodiscard]] bool Valendo() const { return Ativo() && mAviso <= 0.0f; }

        [[nodiscard]] Vector2 Centro() const { return mCentro; }
        /// O raio de agora: kRaioInicial no aviso, e depois fechando ate kRaioFinal.
        [[nodiscard]] float Raio() const;
        /// O que falta para fechar, de 1 a 0.
        [[nodiscard]] float Resto() const;
        /// O centro da peca 'peca' (0 a direita, girando no sentido da tela: 4 embaixo, 12 em cima).
        [[nodiscard]] Vector2 Peca(int peca) const;
        [[nodiscard]] bool Inteira(int peca) const;
        [[nodiscard]] int Quebradas() const;

        /// A peca 'peca' foi quebrada pelo parceiro. Devolve se estava inteira, valendo.
        bool Quebrar(int peca);

        /// Se 'ponto' esta no setor de uma peca quebrada: a brecha.
        [[nodiscard]] bool NaBrecha(Vector2 ponto) const;

        /// O visado por dentro: 'ponto' e o centro dele e 'raio' o do corpo. Fora da brecha, ele nao
        /// passa da parede. Devolve o ponto corrigido.
        [[nodiscard]] Vector2 Prender(Vector2 ponto, float raio) const;

        /// Se a questao do professor em 'ponto', de raio 'raio', bate no cerco: encosta na roda ou
        /// esta dentro dela, fora da brecha.
        [[nodiscard]] bool Barra(Vector2 ponto, float raio) const;

        /// Um quadro de 'dt' segundos, com o visado em 'visado'. No aviso, o cerco o acompanha.
        Fim Avancar(float dt, Vector2 visado);

    private:
        /// A peca de cujo setor 'ponto' esta mais perto.
        [[nodiscard]] int Setor(Vector2 ponto) const;

        Vector2 mCentro;
        Campo mCampo;
        float mTempo = 0.0f;
        float mDecorrido = 0.0f;
        float mAviso = 0.0f;
        std::array<bool, kPecas> mQuebrada{};
    };
}
