//
// O que a tela das horas complementares diz: o saldo e a linha de cada melhoria.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../Aluno/HorasDoSemestre.h"

/// Os textos da tela em que o aluno gasta as horas complementares do Modo Semestre (TelaDasMelhorias), e o
/// cursor dela, sem SDL: o que a cena desenha sai daqui, e os testes leem o mesmo.
namespace QuadroDasMelhorias {

    enum class Estado {
        Compravel,     ///< as horas pagam o proximo nivel
        FaltamHoras,   ///< ha proximo nivel, e elas nao pagam
        Completa,      ///< ja no ultimo
    };

    /// A linha de uma melhoria.
    struct Linha {
        HorasDoSemestre::Melhoria melhoria = HorasDoSemestre::Melhoria::Monitoria;
        std::string nome;
        int nivel = 0;             ///< o que o aluno tem, de 0 a HorasDoSemestre::kNiveis
        Estado estado = Estado::FaltamHoras;
        std::string oQueFaz;       ///< o que o proximo nivel faz; na completa, o que ela faz
        std::string preco;         ///< "10 h", ou "completa"
    };
    /// Uma por melhoria, na ordem de HorasDoSemestre::kTodas.
    std::vector<Linha> Linhas(const HorasDoSemestre::Tabela& tabela, const HorasDoSemestre::Carteira& carteira);

    /// O recado embaixo da lista, sobre a melhoria do cursor: quanto falta para o proximo nivel e o que o
    /// aluno ja tem dela. "Faltam 3 h para o nível 2. Hoje: mais 1 troca de carta por semestre." Nunca vazio:
    /// a que ele nao tem e ja pode comprar diz de quando em diante vale.
    std::string Recado(const HorasDoSemestre::Tabela& tabela, const HorasDoSemestre::Carteira& carteira,
                       HorasDoSemestre::Melhoria m);
    /// O recado de quem acabou de comprar: "Monitoria no nível 2!".
    std::string Comprou(HorasDoSemestre::Melhoria m, int nivel);

    /// Depois da ultima melhoria, o cursor para no botao da vitrine dos cosmeticos.
    inline constexpr int kNaVitrine = static_cast<int>(HorasDoSemestre::kTodas.size());
    /// A linha 'passo' casas depois de 'atual', com o botao da vitrine no fim, dando a volta.
    int Mover(int atual, int passo);

    /// "20 h para gastar".
    std::string Saldo(int horas);
    /// O botao que leva a tela, com o saldo de cada aluno: "HORAS COMPLEMENTARES: 20 h", e na dupla
    /// "HORAS COMPLEMENTARES: J1 20 h, J2 5 h".
    std::string Botao(const std::vector<int>& saldos);

    // ---- No semestre ----

    /// O resultado de uma prova: "+3 h complementares.", e com uma faixa de nota acima, o que ela daria:
    /// "+2 h complementares (com nota 70, seriam 3 h).". Vazio sem nenhuma.
    std::string DaProva(int horas, const std::optional<HorasDoSemestre::Proxima>& proxima = std::nullopt);
    /// O da prova reprovada que a Prova Substitutiva refaz: "Prova Substitutiva: você faz esta prova de
    /// novo.", ou "vocês fazem", na dupla.
    std::string Substitutiva(bool dupla);
    /// O fim do semestre: "O semestre rendeu 12 h complementares: agora você tem 20 h.", e na dupla o saldo
    /// de cada um. Vazio se nao rendeu.
    std::string DoSemestre(int horas, const std::vector<int>& saldos);
}
