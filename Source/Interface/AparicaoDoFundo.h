//
// Quando o desenho do fundo da batalha aparece, e quando ele some.
//

#pragma once

#include <string>

#include "../Attacks/FasesDeAtaque.h"

/// O fundo tem um desenho da materia (CenasDoFundo.h), que nao pode disputar com os ataques: aparece na
/// abertura e na troca de fase, e some quando o professor comeca a atirar. Na prova final o fundo
/// esquenta, e fica assim ate o fim. So enfeite: nada aqui muda um tiro, uma colisao ou um sorteio.
class AparicaoDoFundo {
public:
    /// O desenho entra em kAparece segundos, fica ate um pouco depois do primeiro disparo da fase e
    /// some em kSome.
    static constexpr float kAparece = 0.4f;
    static constexpr float kFica = kPrimeiroDisparoDaFase + 0.8f;
    static constexpr float kSome = 1.6f;
    /// Quanto a cor da prova final leva para chegar.
    static constexpr float kEsquenta = 1.2f;

    /// O professor entrou na fase 'fase' ("StateOne"...); tambem na primeira.
    void TrocarDeFase(const std::string& fase);
    void Passar(float dt);

    /// Quanto o desenho se ve, de 0 (so o caderno) a 1.
    [[nodiscard]] float Desenho() const { return mDesenho; }
    /// Quanto o fundo esta com a cor da prova final, de 0 a 1.
    [[nodiscard]] float Perigo() const { return mPerigo; }

private:
    float mNaFase = kFica;   ///< Desde o comeco da fase; sem fase ainda, nada aparece.
    float mDesenho = 0.0f;
    bool mFinal = false;
    float mPerigo = 0.0f;
};
