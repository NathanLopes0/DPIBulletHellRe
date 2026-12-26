//
// As melhorias das horas complementares valendo na luta.
//

#pragma once

#include <vector>

#include "OuvinteDaBatalha.h"
#include "PoderesDoAluno/Campo.h"
#include "../../Aluno/HorasDoSemestre.h"

/// O que as horas complementares do Modo Semestre mudam na prova (HorasDoSemestre.h): a Bolsa de Pesquisa,
/// que faz cada Duvida respondida valer um pouco mais, e o Atestado, com que os primeiros acertos sofridos
/// nao tiram nota. So nasce no semestre, e so com alguem que tenha uma das duas; quem paga e cobra
/// continua sendo a Battle, que pergunta aqui.
class MelhoriasEmCampo : public OuvinteDaBatalha {
public:
    /// 'deCadaUm': o que as melhorias de cada aluno valem, na ordem de Battle::Jogadores.
    MelhoriasEmCampo(Battle& batalha, std::vector<HorasDoSemestre::Efeitos> deCadaUm);

    /// O fator do que a Duvida respondida do aluno 'quem' vale. O orientador (-1) nao tem bolsa.
    [[nodiscard]] float Ganho(int quem) const;

    /// O aluno 'quem', em 'onde', foi acertado: se o atestado dele perdoa este, gasta um e carimba.
    bool Perdoar(int quem, const Vector2& onde);

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;

private:
    struct DoAluno {
        HorasDoSemestre::Efeitos efeitos;
        int perdoados = 0;   ///< nesta prova
        PoderesDoAluno::Carimbo carimbo;
    };
    [[nodiscard]] bool Existe(const int quem) const { return quem >= 0 && quem < static_cast<int>(mAlunos.size()); }

    Battle& mBatalha;
    std::vector<DoAluno> mAlunos;
};
