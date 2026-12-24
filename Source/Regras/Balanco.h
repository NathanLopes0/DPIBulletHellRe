//
// O balanco do corpo: a inclinacao de quem anda, o recuo de quem atira e a respiracao de quem para.
//

#pragma once

/// Da vida ao desenho do aluno e do professor entre um quadro da folha e o outro. E so o enfeite: o ator, o
/// colisor e os tiros ficam onde estao, e a linha de base nao muda com ele. Nao conhece SDL, ator nem cena.
class Balanco {
public:
    struct Medidas {
        float inclinacao = 0.0f;     ///< graus, na rapidez cheia
        float rapidezCheia = 1.0f;   ///< px/s
        float demora = 0.05f;        ///< segundos para chegar perto da inclinacao nova
        float recuo = 0.0f;          ///< px, no golpe
        float volta = 0.05f;         ///< segundos para o recuo quase sumir
        float respiro = 0.0f;        ///< px que o corpo cresce ao respirar, parado (0 = nao respira)
    };

    /// O aluno anda e vira depressa: o corpo o segue quase junto.
    static constexpr Medidas kDoAluno{6.0f, 300.0f, 0.045f, 2.0f, 0.04f, 2.0f};
    /// O professor e maior e mais pesado. Ele ja respira na folha dele (PoseDoProfessor.h).
    static constexpr Medidas kDoProfessor{5.0f, 260.0f, 0.12f, 6.0f, 0.10f, 0.0f};

    explicit Balanco(const Medidas& medidas) : mMedidas(medidas) {}

    /// Atirou, ou atacou.
    void Golpear() { mRecuo = mMedidas.recuo; }
    /// 'dt' segundos, em que o desenho andou 'paraOLado' px para a direita dele e 'andou' px ao todo. Um
    /// passo maior que kSalto e um salto, e nao inclina ninguem.
    void Passar(float dt, float paraOLado, float andou);

    /// Graus, positivos para a direita.
    [[nodiscard]] float Inclinacao() const { return mInclinacao; }
    /// Px para os pes.
    [[nodiscard]] float Recuo() const { return mRecuo; }
    /// Px a mais de altura.
    [[nodiscard]] float Respiro() const;

    static constexpr float kSalto = 40.0f;
    /// Parado por este tempo, comeca a respirar: um ciclo a cada kCiclo segundos, cheio na segunda metade.
    static constexpr float kEsperaDoRespiro = 0.25f;
    static constexpr float kCiclo = 1.4f;

private:
    Medidas mMedidas;
    float mInclinacao = 0.0f;
    float mRecuo = 0.0f;
    float mParado = 0.0f;
};
