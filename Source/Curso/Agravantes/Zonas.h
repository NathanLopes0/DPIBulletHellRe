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
        /// O que ela traz escrito; vazio, o nome da materia (Zonas::Nome).
        std::string rotulo;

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
        /// A primeira vez comeca aos tantos (s) de luta; depois de uma troca de fase, ou de um descanso
        /// (Boss::ZonasDescansam), tantos depois dele.
        constexpr float kComeco = 5.0f;
        constexpr float kDepoisDaFase = 2.5f;

        /// De quanto em quanto tempo (s) o agravante 'id' abre uma vez de zonas. Zero: a materia nao tem zona.
        float Periodo(Id id);
        /// O nome que aparece na zona e na devolutiva ("page fault").
        std::string Nome(Id id);
        /// As zonas da vez 'vez' (0, 1, 2...), na ordem em que valem. So da vez e do nivel, e nunca do caderno
        /// do aluno. O mapa de calor e o vazamento as escolhem pela luta (Agravante::ZonasDaVez): aqui, um
        /// exemplo das deles.
        std::vector<Zona> DaVez(Id id, int nivel, int vez);
    }

    // ---- A paginacao (INF 451): a pagina que sai da memoria nao pode ser acessada ----
    namespace Paginacao {
        /// As zonas de uma vez: uma pagina no nivel 1, e duas em sequencia do 2 em diante - a segunda avisa
        /// quando a primeira comeca a valer, e as duas voltam juntas: a memoria encolhe duas vezes. No 3,
        /// demoram mais a voltar.
        std::vector<Zona> PaginasFora(int nivel, int vez);
    }

    // ---- O vazamento (INF 340): o coletor libera os blocos do heap com mais lixo ----
    namespace Vazamento {
        /// O heap e o campo em kBlocos blocos de largura e kAndares de altura. Cada coleta libera 2, 3 ou 4
        /// deles (por nivel), nunca dois lado a lado: sempre ha um vizinho livre. Quem fica dentro leva, e os
        /// tiros vazados que estao la sao recolhidos.
        constexpr int kBlocos = 4;
        constexpr int kAndares = 2;
        /// Os jeitos de coletar: 'qual' de 0 a kColetas - 1.
        constexpr int kColetas = 5;
        std::vector<Zona> Coleta(int nivel, int qual);
        /// A coleta que recolhe mais dos 'vazados' (em fracoes do campo); no empate, a da vez, em rodizio.
        int MaisLixo(int nivel, const std::vector<Vector2>& vazados, int vez);
    }

    // ---- O laco infinito (INF 110): o elemento m[i][j] que os dois lacos visitam ----
    namespace LacoInfinito {
        /// O campo e uma matriz de kLinhas por kColunas. A cada vez o i e o j andam, e a linha i e a coluna j
        /// inteiras fecham juntas: quem esta numa das duas sai na diagonal.
        constexpr int kLinhas = 4;
        constexpr int kColunas = 5;
        int LinhaDaVez(int vez);
        int ColunaDaVez(int vez);
        std::vector<Zona> Elemento(int nivel, int vez);
    }

    // ---- O deadlock (INF 310): a exclusao mutua, uma thread de cada vez ----
    namespace Deadlock {
        /// O campo sao kRegioes regioes criticas lado a lado, de duas threads: as pares e as impares. Uma entra,
        /// e as duas dela fecham; quando ela sai, kTroca (s) depois, entra a outra. Quem espera na divisa troca
        /// de lugar a tempo. No nivel 1, entra uma so.
        constexpr int kRegioes = 4;
        constexpr float kTroca = 0.8f;
        std::vector<Zona> Regioes(int nivel, int vez);
    }

    // ---- O mapa de calor (INF 420): fecha onde o aluno fica ----
    namespace MapaDeCalor {
        /// As celulas mais quentes do 'mapa' (Celulas, kMorna), da mais quente para a menos. Sem nenhuma, nada.
        std::vector<Zona> OndeFica(int nivel, const Mapa& mapa);
        /// O mapa de quem fica num canto so do campo, um a cada vez: o exemplo do Zonas::DaVez.
        Mapa Exemplo(int vez);
    }

    // ---- O overfitting (INF 425): a validacao cruzada, uma dobra de teste por vez ----
    namespace Overfitting {
        /// O campo sao kDobras dobras. Numa vez, 3, 4 ou 5 delas (por nivel) sao o teste, uma depois da outra e
        /// nunca a vizinha da anterior: quem decorou um lugar sai dele, e ninguem sai duas vezes do mesmo.
        constexpr int kDobras = 5;
        int DobraDeTeste(int vez, int rodada);
        std::vector<Zona> Dobras(int nivel, int vez);
    }

    // ---- O scope creep (INF 221): o escopo cresce pelas bordas, em passos, e nao volta ----
    namespace ScopeCreep {
        /// Cada passo fecha mais um pedaco, e o que fechou continua fechado ate o prazo: ai, volta tudo. Numa vez
        /// ele cresce dos dois lados; nas outras, de um lado so. Sobram sempre dois quintos da largura.
        std::vector<Zona> Escopo(int nivel, int vez);
    }

    // ---- A convolucao (INF 429): a janela do kernel varre a imagem, com passo (stride) ----
    namespace Convolucao {
        /// A imagem sao duas linhas de kJanelas janelas. O kernel as varre em ordem, uma de cada vez, com as
        /// seguintes ja avisando: quem esta na linha dele muda de linha, ou passa por tras dele. No nivel 1, uma
        /// linha so; o lado e a linha por onde ele comeca mudam a cada vez.
        constexpr int kJanelas = 4;
        std::vector<Zona> Varredura(int nivel, int vez);
    }

    // ---- A mutacao (INF 491): a selecao, so sobrevive quem esta num nicho ----
    namespace Mutacao {
        /// Numa vez passam kGeracoes geracoes, em pulsos curtos: fecha o campo todo, menos os kNichos nichos. De
        /// uma para a outra eles andam - menos que a largura deles - e estreitam: quem acompanha o seu se adapta.
        constexpr int kGeracoes = 3;
        constexpr int kNichos = 3;
        /// O meio e a largura (fracoes do campo) do nicho 'nicho' na geracao 'geracao' da vez 'vez'.
        float MeioDoNicho(int vez, int geracao, int nicho);
        float LarguraDoNicho(int geracao);
        std::vector<Zona> Selecao(int nivel, int vez);
    }
}
