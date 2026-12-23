//
// As zonas da arena valendo na luta (Curso/Agravantes/Zonas.h): o relogio delas, o acerto em quem fica
// dentro e o desenho. Nao sao projeteis: nenhum poder as apaga, e quem as ve por fora - o piloto e os
// poderes que saltam - pergunta aqui, pela batalha (Battle::Zonas).
//

#pragma once

#include <cstddef>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../../Curso/Agravantes/Zonas.h"
#include "../../../Motor/Math.h"

class Battle;
class DrawTextComponent;
class Player;

namespace Agravantes {
    class Agravante;
}

namespace PoderesDoAluno {
    class Campo;
}

class ZonasEmCampo {
public:
    /// As zonas do agravante 'id', no 'nivel', para os 'alunos' da luta.
    ZonasEmCampo(PoderesDoAluno::Campo& campo, std::vector<Player*> alunos, Agravantes::Id id, int nivel);

    /// Anda o relogio das zonas - que para com o professor parado (o HLT e a interrupcao). O 'dono' da as
    /// zonas de cada vez, e e avisado quando uma comeca a valer.
    void Atualizar(PoderesDoAluno::Campo& campo, Agravantes::Agravante& dono, float deltaTime);
    /// Antes das colisoes: quem esta numa zona que vale leva um acerto, um por zona. O acerto e o de
    /// sempre (Battle::AcertarOAluno): a imunidade passa por ele, e os poderes que desfazem o desfazem.
    void Golpear(Battle& batalha);
    /// A fase acabou: a vez em curso se desfaz, e a proxima espera a fase nova comecar.
    void AoTrocarDeFase();
    void Desenhar(PoderesDoAluno::Campo& campo);

    /// Se 'onde' (px) esta numa zona que vale, ou que vai valer em ate 'em' s.
    [[nodiscard]] bool Perigosa(Vector2 onde, float em) const;

    /// Um pedaco de zona a vista, em px, e daqui a quantos segundos ela comeca e deixa de machucar.
    struct Vista {
        Vector2 de;
        Vector2 ate;
        float vale = 0.0f;
        float some = 0.0f;
    };
    /// As que avisam ha pelo menos 'reacao' s, ou ja valem.
    [[nodiscard]] std::vector<Vista> Vistas(float reacao) const;

private:
    [[nodiscard]] Vector2 EmPx(float x, float y) const;
    [[nodiscard]] Vector2 EmFracao(Vector2 onde) const;
    void DesenharUma(PoderesDoAluno::Campo& campo, const Agravantes::Zona& z) const;

    std::vector<Player*> mAlunos;
    Agravantes::Id mId;
    int mNivel;
    float mPeriodo;
    std::string mNome;
    /// O campo, em px: o canto e o tamanho.
    Vector2 mCanto;
    Vector2 mTamanho;
    /// O relogio das zonas, a proxima vez e quando ela comeca; a vez em curso comecou aos mDesde.
    float mRelogio = 0.0f;
    float mProximaEm = Agravantes::Zonas::kComeco;
    int mVez = 0;
    float mDesde = 0.0f;
    std::vector<Agravantes::Zona> mZonas;
    std::vector<bool> mValeu;
    /// Quem ja levou de qual (a zona, o aluno): um acerto por zona.
    std::set<std::pair<std::size_t, std::size_t>> mLevaram;
    /// Onde cada aluno estava no quadro anterior, e a graca (s) de quem saltou: ninguem cai numa zona que
    /// ja vale sem tempo de sair.
    std::vector<Vector2> mOndeEstavam;
    std::vector<float> mGraca;
    /// O nome em cada zona da vez.
    std::vector<DrawTextComponent*> mRotulos;
};
