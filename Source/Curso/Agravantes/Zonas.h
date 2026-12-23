//
// As zonas da arena (requisitos-semestre.md, secao 5.4): o pedaco do campo que avisa e, depois, machuca.
// E a pressao das ultimas provas que nenhum poder apaga: nao e projetil, e quem fica dentro leva. Aqui
// so a geometria e os tempos, sem SDL; o lado da luta e o ZonasEmCampo.
//

#pragma once

#include <string>
#include <vector>

#include "Agravantes.h"
#include "../../Motor/Math.h"

namespace Agravantes {

    /// Um pedaco do campo, em fracoes dele: 0 a 1 nos dois eixos, com o y para baixo.
    struct Caixa {
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
        [[nodiscard]] bool Contem(Vector2 p) const { return p.x >= x0 && p.x <= x1 && p.y >= y0 && p.y <= y1; }
    };

    /// Os pedacos que avisam e machucam juntos. Os tempos (s) contam do comeco da vez: de 'avisa' a 'vale'
    /// ela so se mostra; de 'vale' a 'some', machuca.
    struct Zona {
        std::vector<Caixa> caixas;
        float avisa = 0.0f;
        float vale = 0.0f;
        float some = 0.0f;

        [[nodiscard]] bool Contem(Vector2 p) const;
        [[nodiscard]] bool Avisando(const float t) const { return t >= avisa && t < vale; }
        [[nodiscard]] bool Valendo(const float t) const { return t >= vale && t < some; }
    };

    namespace Zonas {
        /// O que toda zona cumpre, em qualquer materia e nivel (test_zonas.cpp): avisa por pelo menos kAviso
        /// (s); as que valem juntas deixam livre pelo menos kLivre do campo; e de qualquer lugar dele, quem
        /// reage ao aviso em 0,4 s e anda a dois tercos da velocidade do aluno escapa de todas da vez.
        constexpr float kAviso = 1.2f;
        constexpr float kLivre = 0.35f;
        /// A primeira vez comeca aos tantos (s) de luta; depois de uma troca de fase, tantos depois dela.
        constexpr float kComeco = 5.0f;
        constexpr float kDepoisDaFase = 2.5f;

        /// De quanto em quanto tempo (s) o agravante 'id' abre uma vez de zonas. Zero: a materia nao tem zona.
        float Periodo(Id id);
        /// O nome que aparece na zona e na devolutiva ("page fault").
        std::string Nome(Id id);
        /// As zonas da vez 'vez' (0, 1, 2...), na ordem em que valem. So da vez e do nivel: nem o caderno do
        /// aluno nem o que ele faz as muda.
        std::vector<Zona> DaVez(Id id, int nivel, int vez);
    }

    // ---- A paginacao (INF 451): a pagina que sai da memoria nao pode ser acessada ----
    namespace Paginacao {
        /// As zonas de uma vez: uma pagina no nivel 1, e duas em sequencia do 2 em diante - a segunda avisa
        /// quando a primeira comeca a valer, e as duas voltam juntas: a memoria encolhe duas vezes. No 3,
        /// demoram mais a voltar.
        std::vector<Zona> PaginasFora(int nivel, int vez);
    }
}
