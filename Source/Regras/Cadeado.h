//
// O trabalho em grupo: o cadeado duplo, que cada aluno abre pela sua metade.
//

#pragma once

#include <array>
#include <cstddef>

/// Na dupla (requisitos-coop-2.md, D22), o professor as vezes fecha um cadeado em volta de si: a
/// metade esquerda e do aluno 1, a direita do aluno 2, com kMarcas cada (kMarcasNoDificil no Dificil).
/// Enquanto ele vale, o professor nao ouve ninguem: cada Duvida que bate na metade do dono acende uma
/// marca, e a que bate na do outro nao conta. Com as duas metades acesas antes de kTempo, o cadeado
/// estoura e o professor fica sem resposta (D24); se o tempo acaba, ele se desfaz sem premio. Antes
/// de valer, kAviso de aviso: o contorno pisca. Nao conhece aluno, cena nem SDL.
namespace Cadeado {

    constexpr int kMarcas = 8;
    constexpr int kMarcasNoDificil = 12;
    constexpr float kTempo = 8.0f;
    constexpr float kAviso = 0.5f;
    /// O cadeado em volta do professor: o raio do corpo dele mais isto.
    constexpr float kFolga = 36.0f;

    /// Como o cadeado acabou num quadro.
    enum class Fim { Nao, Aberto, Desfeito };

    /// A metade que uma Duvida em 'x' acerta, com o professor em 'centroX': 0 a esquerda (a do aluno
    /// 1), 1 a direita (a do aluno 2).
    std::size_t Metade(float x, float centroX);

    class Estado {
    public:
        /// Fecha o cadeado, com 'marcas' em cada metade: primeiro o aviso, depois vale.
        void Fechar(int marcas);

        /// A Duvida do aluno 'quem' bateu na metade 'metade'. Devolve se acendeu uma marca: so na
        /// metade do dono, so valendo, e so enquanto ela nao esta toda acesa.
        bool Acertar(std::size_t quem, std::size_t metade);

        /// Um quadro de 'dt' segundos. As duas metades acesas: Aberto, mesmo no ultimo quadro. O
        /// tempo acabou: Desfeito. Nos dois, o cadeado some.
        Fim Avancar(float dt);

        /// Some sem premio nem castigo: a fase acabou, ou a luta.
        void Cancelar();

        /// No aviso ou valendo.
        [[nodiscard]] bool Fechado() const { return mMarcas > 0; }
        [[nodiscard]] bool EmAviso() const { return Fechado() && mAviso > 0.0f; }
        [[nodiscard]] bool Valendo() const { return Fechado() && mAviso <= 0.0f; }
        [[nodiscard]] int Marcas() const { return mMarcas; }
        [[nodiscard]] int Acesas(std::size_t metade) const { return metade < 2 ? mAcesas[metade] : 0; }
        [[nodiscard]] bool Cheia(std::size_t metade) const { return Fechado() && Acesas(metade) >= mMarcas; }
        /// O que falta do tempo para abrir, de 1 (acabou de valer) a 0.
        [[nodiscard]] float Resto() const { return mResto / kTempo; }

    private:
        int mMarcas = 0;
        std::array<int, 2> mAcesas{};
        float mAviso = 0.0f;
        float mResto = 0.0f;
    };
}
