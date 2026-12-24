//
// A cadencia dos quadros: de quanto em quanto tempo o jogo desenha, e quanto cada quadro anda.
//

#pragma once

/// O jogo desenha num divisor da taxa do monitor, o mais perto de 60 por segundo sem ficar abaixo: 60
/// num de 60 Hz, 75 num de 75, 72 num de 144 (um quadro a cada duas varridas). Assim todo quadro fica
/// na tela o mesmo tempo. Uma espera fixa de 16 ms perdia a varrida seguinte nos outros monitores: 48 por
/// segundo no de 144 Hz, 37 no de 75.
class Cadencia {
public:
    /// A taxa do monitor (0 = nao se sabe) e se o desenho espera a varrida dele. Sem esperar, o jogo
    /// marca 60 por segundo sozinho.
    void DefinirMonitor(int hz, bool esperaAVarrida);

    /// Quantas varridas do monitor dura um quadro do jogo.
    [[nodiscard]] int Varridas() const { return mVarridas; }
    /// Segundos entre dois quadros.
    [[nodiscard]] double Intervalo() const { return mVarrida * mVarridas; }

    /// Quanto esperar, desde o comeco do quadro anterior, para comecar o proximo. Com a varrida, um pouco
    /// menos que o intervalo - quem acerta o resto e ela -, e mais que a varrida anterior a certa.
    [[nodiscard]] double Espera() const;

    /// O passo do quadro (s), do tempo medido: o numero inteiro de varridas mais perto, para o movimento
    /// nao tremer com o ruido do relogio. O que sobra da conta volta aos poucos, e o jogo nao adianta nem
    /// atrasa. O quadro que nao casa com a varrida vale o que mediu; o muito longo, kMaiorPasso.
    float Passo(double medido);

    static constexpr double kMaiorPasso = 0.05;

private:
    double mVarrida = 1.0 / 60.0;   ///< segundos
    int mVarridas = 1;
    bool mEspera = false;
    double mSobra = 0.0;            ///< o medido menos o usado, somado
};
