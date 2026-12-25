//
// O leitor da musica: de que ponto dela sai cada pedaco que vai para a placa de som.
//

#pragma once

#include <atomic>
#include <cstdint>

/// Le uma musica inteira, que esta na memoria, em laco. Alem de tocar, ele sabe onde ela esta, a leva a outro
/// ponto sem estalo e a segura, como a mao que para um disco. Quem le e a thread do som; quem pergunta e pede e
/// a do jogo.
class LeitorDaMusica {
public:
    /// 'som': a musica, 'quadros' instantes com uma amostra para cada um dos 'lados'. Ela dura mais que o leitor.
    LeitorDaMusica(const std::int16_t* som, std::int64_t quadros, int lados);

    /// Escreve em 'saida' os proximos 'quadros' instantes. So a thread do som o chama.
    void Ler(std::int16_t* saida, std::int64_t quadros);

    [[nodiscard]] int Lados() const { return mLados; }

    /// O proximo instante que vai sair.
    [[nodiscard]] std::int64_t Onde() const { return mOnde; }

    /// Vai para outro instante, no proximo pedaco: um lugar some enquanto o outro aparece.
    void IrPara(std::int64_t quadro);

    /// Segura a musica, ou a solta. Ela desacelera ate parar, e na volta acelera: o que andou a mais numa ponta,
    /// anda a menos na outra, e no fim ela so perdeu o tempo em que ficou segura.
    void Segurar(bool segura) { mSegura = segura; }

    /// Em instantes: quanto o lugar velho leva para sumir, quanto o novo leva para aparecer, e quanto ela leva para
    /// parar.
    static constexpr int kPassagem = 1500;
    static constexpr int kEntrada = 250;
    static constexpr int kFreio = 8000;

private:
    /// Uma amostra, entre dois instantes se for preciso.
    [[nodiscard]] double Amostra(double ponto, int lado) const;
    [[nodiscard]] double NaMusica(double ponto) const;

    const std::int16_t* mSom;
    std::int64_t mQuadros;
    int mLados;

    // ---- Da thread do som ----
    double mPonto = 0.0;
    double mRitmo = 1.0;       ///< quantos instantes da musica por instante que sai
    double mPontoAntes = 0.0;  ///< o lugar que some, na passagem
    int mFaltaPassar = 0;

    // ---- Das duas ----
    static constexpr std::int64_t kNenhum = -1;
    std::atomic<std::int64_t> mOnde{0};
    std::atomic<std::int64_t> mPedido{kNenhum};
    std::atomic<bool> mSegura{false};
};
