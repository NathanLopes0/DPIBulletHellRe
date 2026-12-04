//
// O fio da explicacao e a turma.
//

#include "Juntos.h"

#include <algorithm>

namespace Juntos {

    bool FioLigado(const bool focoDeUm, const bool focoDoOutro, const Vector2 um, const Vector2 outro) {
        const float distancia = (um - outro).Length();
        return focoDeUm && focoDoOutro && distancia <= kAlcanceDoFio && distancia > 2.0f * kPontaDoFio;
    }

    Trecho Aparado(const Vector2 um, const Vector2 outro) {
        const Vector2 d = outro - um;
        const float comprimento = d.Length();
        if (comprimento <= 2.0f * kPontaDoFio) {
            const Vector2 meio = (um + outro) * 0.5f;
            return Trecho{meio, meio};
        }
        const Vector2 rumo = d * (1.0f / comprimento);
        return Trecho{um + rumo * kPontaDoFio, outro - rumo * kPontaDoFio};
    }

    bool Cruza(const Vector2 de, const Vector2 ate, const Vector2 centro, const float raio) {
        const Vector2 d = ate - de;
        const float comprimento2 = d.LengthSq();
        // O ponto do segmento mais perto do centro: a projecao, presa entre as duas pontas.
        const float u = comprimento2 > 0.0f ? std::clamp(Vector2::Dot(centro - de, d) / comprimento2, 0.0f, 1.0f) : 0.0f;
        const Vector2 maisPerto = de + d * u;
        return (centro - maisPerto).Length() <= raio;
    }

    bool DeTurma(const Vector2 um, const Vector2 outro) {
        return (um - outro).Length() <= kAlcanceDaTurma;
    }

    bool TurmaValendo(const bool deTurma, const float desdeOAcerto) {
        return deTurma && desdeOAcerto >= kTurmaDesfeita;
    }
}
