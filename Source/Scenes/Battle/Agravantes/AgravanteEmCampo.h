//
// O agravante da prova do semestre valendo na luta (requisitos-semestre.md, S7): um ouvinte da batalha que
// cria o agravante da materia, no nivel da etapa, e o chama a cada quadro. Ele poe coisa a mais em campo -
// tiros lentos da fabrica do proprio chefe, parte deles derrubavel - por cima da prova de sempre.
// So existe no semestre, na etapa com agravante e na materia que ja tem o dela: fora disso, a luta e a de
// sempre (P1).
//

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../OuvinteDaBatalha.h"
#include "../../../Curso/Agravantes/Agravantes.h"
#include "../../../Curso/Agravantes/Zonas.h"
#include "../../../Motor/Math.h"

class Battle;
class BossProjectile;
class Player;
class ZonasEmCampo;

namespace PoderesDoAluno {
    class Campo;
}

namespace Agravantes {

    /// Um agravante em campo: anda no relogio da luta valendo e se desenha nas linhas do campo.
    class Agravante {
    public:
        virtual ~Agravante() = default;
        virtual void Atualizar(PoderesDoAluno::Campo& campo, float deltaTime) = 0;
        virtual void Desenhar(PoderesDoAluno::Campo& campo) = 0;
        /// As zonas da vez 'vez' (0, 1, 2...), quando a materia as tem: 'padrao' sao as do Zonas::DaVez. So as
        /// troca quem as tira da luta, e nao so da vez.
        virtual std::vector<Zona> ZonasDaVez(PoderesDoAluno::Campo& /*campo*/, int /*vez*/, std::vector<Zona> padrao) {
            return padrao;
        }
        /// A zona 'z' da vez comecou a machucar.
        virtual void AoValer(PoderesDoAluno::Campo& /*campo*/, const Zona& /*z*/) {}
    };

    /// Solta um tiro lento do chefe em 'onde', a 'velocidade': o projetil que o agravante 'id' pede
    /// (Projetil), derrubavel um em cada kDerrubavelACada. Devolve o tiro; sem chefe ou sem fabrica, nulo.
    BossProjectile* Lancar(Battle& batalha, Vector2 onde, Vector2 velocidade, int& contagem, Id id);

    /// A posicao, em 'alunos', do aluno da vez 'vez': na dupla (S11), o que mira em alguem vai um aluno de
    /// cada vez. Quem nao esta em campo passa a vez.
    std::size_t AlunoDaVez(const std::vector<Player*>& alunos, int vez);

    /// Os tiros que um agravante soltou e ainda segue: pelo endereco e pela idade, porque o pool reusa o
    /// endereco com um tiro mais novo.
    class Seguidos {
    public:
        void Seguir(BossProjectile* tiro);
        /// Quem ainda esta em campo, dos soltos do quadro. A chamar uma vez por quadro, antes de usar um.
        void Conferir(const std::vector<BossProjectile*>& soltos);
        [[nodiscard]] bool Vivo(const BossProjectile* tiro) const { return mIdades.count(tiro) > 0; }

    private:
        std::unordered_map<const BossProjectile*, float> mIdades;
    };

    std::unique_ptr<Agravante> CriarMapaDeCalor(int nivel, std::vector<Player*> alunos);
    std::unique_ptr<Agravante> CriarOverfitting(int nivel, std::vector<Player*> alunos);
    std::unique_ptr<Agravante> CriarDeadlock(int nivel);
    std::unique_ptr<Agravante> CriarPaginacao(int nivel);
    std::unique_ptr<Agravante> CriarConvolucao(int nivel);
    std::unique_ptr<Agravante> CriarLacoInfinito(int nivel);
    std::unique_ptr<Agravante> CriarVazamento(int nivel);
    std::unique_ptr<Agravante> CriarMutacao(int nivel, std::vector<Player*> alunos);
    std::unique_ptr<Agravante> CriarScopeCreep(int nivel);
    std::unique_ptr<Agravante> CriarRecursao(int nivel);
    std::unique_ptr<Agravante> CriarFita(int nivel);
    std::unique_ptr<Agravante> CriarPopUp(int nivel, std::vector<Player*> alunos);
    std::unique_ptr<Agravante> CriarBarramento(int nivel);
    std::unique_ptr<Agravante> CriarPlanoDeCorte(int nivel);
}

class AgravanteEmCampo : public OuvinteDaBatalha {
public:
    /// 'alunos': os da luta, na ordem; ao menos um. O Campo e do primeiro.
    AgravanteEmCampo(Battle& batalha, const std::vector<Player*>& alunos, Agravantes::Id id, int nivel);
    ~AgravanteEmCampo() override;

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoAntesDasColisoes(Battle& b) override;
    void AoTrocarDeFase(Battle& b, const std::string& fase, const std::string& anuncio) override;
    void AoFimDoQuadro(Battle& b) override;

    /// Embaixo dos efeitos dos aprendizados (30) e dos tiros: o agravante e o fundo.
    static constexpr int kOrdem = 25;

private:
    std::unique_ptr<PoderesDoAluno::Campo> mCampo;
    std::unique_ptr<Agravantes::Agravante> mAgravante;
    /// As zonas da arena, se a materia as tem. A batalha as mostra a quem pergunta (Battle::Zonas).
    std::unique_ptr<ZonasEmCampo> mZonas;
};
