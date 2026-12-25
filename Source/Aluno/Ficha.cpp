//
// A ficha do aluno: a matricula mais o progresso dele, em texto.
//

#include "Ficha.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <sstream>

#include "../Motor/JsonDeDados.h"

namespace {

    /// A faixa que a batalha permite (Math::Clamp em Battle.cpp). Uma nota fora
    /// disto nao pode ter sido produzida jogando.
    constexpr float kNotaMinima = 0.0f;
    constexpr float kNotaMaxima = 100.0f;

    bool NotaServe(const float n) {
        return std::isfinite(n) && n >= kNotaMinima && n <= kNotaMaxima;
    }

    /// Escreve o numero sem notacao cientifica e sem zeros a toa, para que o
    /// arquivo continue legivel por quem abrir no editor.
    std::string Numero(const float v) {
        std::ostringstream s;
        s.precision(6);
        s << std::noshowpoint << v;
        return s.str();
    }

    using Modo = Progresso::Modo;
    using Dificuldade::Nivel;

    /// O recorde de solo no normal e obrigatorio no arquivo, ao lado da retomada.
    constexpr const char* kRecorde = "recorde";

    /// Os outros tres, numa tabela so: gravar e ler percorrem a mesma lista, entao nao ha como um
    /// recorde ser gravado e esquecido na leitura.
    struct Campos {
        Modo modo;
        Nivel nivel;
        const char* nota;
        const char* parceiro;   ///< nullptr no solo
        const char* quando;     ///< nullptr no solo
        const char* extra;      ///< a nota extra do recorde 100 (versao 12)
    };
    constexpr Campos kOpcionais[] = {
        {Modo::Dupla, Nivel::Normal,  "recordeDupla",        "parceiro",        "quandoDupla",        "extraDupla"},
        {Modo::Solo,  Nivel::Dificil, "recordeDificil",      nullptr,           nullptr,              "extraDificil"},
        {Modo::Dupla, Nivel::Dificil, "recordeDuplaDificil", "parceiroDificil", "quandoDuplaDificil", "extraDuplaDificil"},
    };
    /// A nota extra do recorde de solo no normal (versao 12).
    constexpr const char* kExtra = "extra";

    /// O melhor semestre de cada modo (versao 13), com a mesma lista para gravar e para ler.
    struct CampoDoSemestre {
        Modo modo;
        const char* chave;
    };
    constexpr CampoDoSemestre kSemestres[] = {{Modo::Solo, "semestre"}, {Modo::Dupla, "semestreDupla"}};

    /// A nota extra so existe num recorde 100, e nao e negativa: o resto e descartado em silencio.
    float LerExtra(const nlohmann::json& m, const char* chave, const float nota) {
        if (!Nota::ECheia(nota) || !m.contains(chave) || !m[chave].is_number()) return 0.0f;
        const float extra = m[chave].get<float>();
        return std::isfinite(extra) && extra > 0.0f ? extra : 0.0f;
    }
}

namespace Ficha {

std::string Serializar(const Dados& dados, const Materias::Lista& materias) {

    std::ostringstream s;
    s << "{\n";
    s << "  \"versao\": " << kVersaoAtual << ",\n";
    s << "  \"matricula\": \"" << dados.matricula << "\",\n";

    // So escreve a aparencia quando ha uma.
    if (!dados.aparencia.Vazia()) {
        s << "  \"aparencia\": {";
        bool primeiraEscolha = true;
        for (const auto& par : dados.aparencia.escolhas) {
            s << (primeiraEscolha ? "\n" : ",\n");
            primeiraEscolha = false;
            s << "    \"" << par.first << "\": { \"peca\": \"" << par.second.peca
              << "\", \"cor\": \"" << par.second.cor << "\" }";
        }
        s << "\n  },\n";
    }

    // As atividades complementares cumpridas (versao 10): so quando ha.
    if (!dados.progresso.Atividades().empty()) {
        s << "  \"atividades\": [";
        bool primeiraAtividade = true;
        for (const std::string& chave : dados.progresso.Atividades()) {
            s << (primeiraAtividade ? "" : ", ") << "\"" << chave << "\"";
            primeiraAtividade = false;
        }
        s << "],\n";
    }

    // O melhor semestre de cada modo e as mencoes dele (versao 13): so quando ha.
    for (const auto& [modo, chave] : kSemestres) {
        const auto& sem = dados.progresso.MelhorSemestre(modo);
        if (!sem) continue;
        s << "  \"" << chave << "\": { \"provas\": " << sem->provas << ", \"aprovadas\": " << sem->aprovadas
          << ", \"cr\": " << Numero(sem->cr) << ", \"concluido\": " << (sem->concluido ? "true" : "false");
        if (!sem->parceiro.empty()) s << ", \"parceiro\": \"" << sem->parceiro << "\"";
        if (!sem->quando.empty()) s << ", \"quando\": \"" << sem->quando << "\"";
        if (!sem->aprendizados.empty()) s << ", \"aprendizados\": \"" << sem->aprendizados << "\"";
        s << ", \"sequencia\": " << sem->sequencia << " },\n";
    }
    if (!dados.progresso.MencoesDoSemestre().empty()) {
        s << "  \"mencoesDoSemestre\": [";
        bool primeiraMencao = true;
        for (const std::string& chave : dados.progresso.MencoesDoSemestre()) {
            s << (primeiraMencao ? "" : ", ") << "\"" << chave << "\"";
            primeiraMencao = false;
        }
        s << "],\n";
    }
    if (!dados.progresso.ClassesFechadas().empty()) {
        s << "  \"classesFechadas\": [";
        bool primeiraClasse = true;
        for (const std::string& chave : dados.progresso.ClassesFechadas()) {
            s << (primeiraClasse ? "" : ", ") << "\"" << chave << "\"";
            primeiraClasse = false;
        }
        s << "],\n";
    }
    if (!dados.progresso.Broche().empty()) s << "  \"broche\": \"" << dados.progresso.Broche() << "\",\n";
    // As horas por gastar e as melhorias compradas: so de quem ja ganhou alguma.
    const HorasDoSemestre::Carteira& carteira = dados.progresso.CarteiraDoSemestre();
    if (carteira.horas > 0 || carteira.niveis.Soma() > 0) {
        s << "  \"horasDoSemestre\": { \"saldo\": " << carteira.horas << ", \"melhorias\": \""
          << HorasDoSemestre::Chaves(carteira.niveis) << "\" },\n";
    }
    // Os cosmeticos: tudo o que ele tem, e o que usa em cada lugar.
    if (const Cosmeticos::Armario& armario = dados.progresso.ArmarioDeCosmeticos(); !armario.Vazio()) {
        s << "  \"cosmeticos\": { \"tem\": [";
        bool primeiro = true;
        for (const std::string& chave : armario.Tudo()) {
            s << (primeiro ? "" : ", ") << "\"" << chave << "\"";
            primeiro = false;
        }
        s << "]";
        for (const Cosmeticos::Lugar lugar : Cosmeticos::kLugares) {
            const std::string& usa = armario.Usando(lugar);
            if (!usa.empty()) s << ", \"" << Cosmeticos::Chave(lugar) << "\": \"" << usa << "\"";
        }
        s << " },\n";
    }

    s << "  \"materias\": [";

    // Entradas() ja devolve em ordem de materia, entao o mesmo estado produz sempre o mesmo texto.
    const auto entradas = dados.progresso.Entradas();
    bool primeira = true;
    for (const auto& e : entradas) {

        const std::string codigo = materias.CodigoDe(e.materia);
        if (codigo.empty()) continue;

        s << (primeira ? "\n" : ",\n");
        primeira = false;
        s << "    { \"materia\": \"" << codigo
          << "\", \"" << kRecorde << "\": " << Numero(e.De(Modo::Solo, Nivel::Normal).nota)
          << ", \"retomada\": " << Numero(e.retomada);
        if (e.De(Modo::Solo, Nivel::Normal).extra > 0.0f) {
            s << ", \"" << kExtra << "\": " << Numero(e.De(Modo::Solo, Nivel::Normal).extra);
        }

        // Um recorde opcional so aparece se existir.
        for (const Campos& c : kOpcionais) {
            const Progresso::Marca& m = e.De(c.modo, c.nivel);
            if (m.nota <= 0.0f) continue;
            s << ", \"" << c.nota << "\": " << Numero(m.nota);

            // O parceiro pode faltar mesmo havendo recorde: visitante nao tem matricula.
            if (c.parceiro && !m.parceiro.empty()) s << ", \"" << c.parceiro << "\": \"" << m.parceiro << "\"";
            if (c.quando && !m.quando.empty()) s << ", \"" << c.quando << "\": \"" << m.quando << "\"";
            if (m.extra > 0.0f) s << ", \"" << c.extra << "\": " << Numero(m.extra);
        }

        // So escreve a data quando ha uma.
        if (!e.quando.empty()) s << ", \"quando\": \"" << e.quando << "\"";
        // E a da primeira aprovacao (versao 8), tambem so quando ha.
        if (!e.aprovadaEm.empty()) s << ", \"aprovadaEm\": \"" << e.aprovadaEm << "\"";

        // A contagem do boletim (versao 7): so quando ha.
        if (e.tentativas > 0) s << ", \"tentativas\": " << e.tentativas;
        if (e.reprovacoes > 0) s << ", \"reprovacoes\": " << e.reprovacoes;
        // O curriculo de orientacoes (versao 9): so de quem ja orientou um TCC aprovado do aluno.
        if (e.orientacoes > 0) s << ", \"orientacoes\": " << e.orientacoes;
        // As reprovacoes seguidas (versao 11), o ajuste de dificuldade: so quando ha.
        if (e.seguidas > 0) s << ", \"seguidas\": " << e.seguidas;

        s << " }";
    }
    if (!primeira) s << "\n  ";
    s << "]\n";
    s << "}\n";

    return s.str();
}

namespace {

    /// O JSON, a versao e a matricula. Devolve false quando a ficha nao serve.
    bool LerCabecalho(const std::string& texto, nlohmann::json& raiz, int& versao,
                      std::vector<std::string>& problemas) {
        try {
            raiz = LerJsonDeDados(texto);
        }
        catch (const std::exception& e) {
            problemas.emplace_back(std::string("a ficha nao e um JSON valido: ") + e.what());
            return false;
        }

        if (!raiz.is_object()) {
            problemas.emplace_back("a ficha deveria ser um objeto");
            return false;
        }

        if (!raiz.contains("versao") || !raiz["versao"].is_number_integer()) {
            problemas.emplace_back("falta \"versao\": todo save gravado por este jogo tem uma,"
                                   " entao um arquivo sem ela nao veio daqui");
            return false;
        }

        versao = raiz["versao"].get<int>();
        if (versao > kVersaoAtual) {
            // Recusar e melhor do que ler errado.
            problemas.emplace_back("esta ficha e da versao " + std::to_string(versao) + " e este jogo le ate a " +
                                   std::to_string(kVersaoAtual) + ". Atualize o jogo para abrir este save.");
            return false;
        }

        if (!raiz.contains("matricula") || !raiz["matricula"].is_string() ||
            raiz["matricula"].get<std::string>().empty()) {
            problemas.emplace_back("falta \"matricula\": sem ela nao da para saber de quem"
                                   " e este progresso");
            return false;
        }
        return true;
    }

    /// As escolhas de aparencia; as malformadas sao descartadas, com o motivo.
    void LerAparencia(const nlohmann::json& raiz, Personagens::Aparencia& aparencia,
                      std::vector<std::string>& problemas) {
        if (raiz.contains("aparencia")) {
            if (!raiz["aparencia"].is_object()) {
                problemas.emplace_back("\"aparencia\" deveria ser um objeto; foi ignorada");
            }
            else {
                for (auto it = raiz["aparencia"].begin(); it != raiz["aparencia"].end(); ++it) {

                    if (!it.value().is_object()) {
                        problemas.emplace_back("a aparencia de \"" + it.key() + "\" nao e um objeto; descartada");
                        continue;
                    }
                    if (!it.value().contains("peca") || !it.value()["peca"].is_string() ||
                        !it.value().contains("cor") || !it.value()["cor"].is_string()) {
                        problemas.emplace_back("a aparencia de \"" + it.key() +
                                               "\" precisa de \"peca\" e \"cor\" em texto;"
                                               " descartada");
                        continue;
                    }

                    aparencia.Definir(it.key(), Personagens::Escolha{it.value()["peca"].get<std::string>(),
                                                                     it.value()["cor"].get<std::string>()});
                }
            }
        }
    }

    /// O indice da materia, pelo codigo (ou pela posicao, num save da versao 1); -1 se ela nao
    /// serve. 'codigo' sai preenchido.
    int IndiceDaMateria(const nlohmann::json& m, const int versao, const Materias::Lista& materias, std::string& codigo,
                        std::vector<std::string>& problemas) {
        // O campo mudou de tipo entre as versoes, e e aqui que a migracao acontece.
        int materia = -1;

        if (versao <= 1) {
            if (!m["materia"].is_number_integer()) {
                problemas.emplace_back("ha uma materia que nao e um numero num save da"
                                       " versao 1; foi descartada");
                return -1;
            }
            materia = m["materia"].get<int>();
            codigo = materias.CodigoDe(materia);
            if (codigo.empty()) {
                problemas.emplace_back("materia " + std::to_string(materia) +
                                       " do save antigo nao existe mais na lista de"
                                       " materias; descartada");
                return -1;
            }
        }
        else {
            if (!m["materia"].is_string()) {
                problemas.emplace_back("ha uma materia que nao e um codigo de texto;"
                                       " foi descartada");
                return -1;
            }
            codigo = m["materia"].get<std::string>();
            materia = materias.IndiceDe(codigo);
            if (materia < 0) {
                // A materia saiu do curso.
                problemas.emplace_back("a materia \"" + codigo +
                                       "\" nao esta na lista"
                                       " de materias; a nota dela foi descartada");
                return -1;
            }
        }
        return materia;
    }

    /// Uma materia inteira: a retomada, os quatro recordes e a data; vazio se ela foi descartada.
    std::optional<Progresso::Entrada> LerMateria(const nlohmann::json& m, const int materia, const std::string& codigo,
                                                 std::vector<std::string>& problemas) {
        const std::string onde = "materia " + codigo + ": ";

        if (!m.contains(kRecorde) || !m[kRecorde].is_number() || !m.contains("retomada") ||
            !m["retomada"].is_number()) {
            problemas.emplace_back(onde + "falta \"recorde\" ou \"retomada\"; descartada");
            return std::nullopt;
        }

        const float recorde = m[kRecorde].get<float>();
        const float retomada = m["retomada"].get<float>();

        if (!NotaServe(recorde) || !NotaServe(retomada)) {
            problemas.emplace_back(onde + "nota fora de 0 a 100, que e a faixa que a"
                                          " batalha permite; descartada");
            return std::nullopt;
        }

        Progresso::Entrada e;
        e.materia = materia;
        e.retomada = retomada;
        e.De(Modo::Solo, Nivel::Normal).nota = recorde;
        e.De(Modo::Solo, Nivel::Normal).extra = LerExtra(m, kExtra, recorde);

        // ---- Os outros recordes, opcionais (dupla: versao 5; Dificil: 6) ----
        for (const Campos& c : kOpcionais) {
            if (!m.contains(c.nota) || !m[c.nota].is_number()) continue;

            const float nota = m[c.nota].get<float>();
            if (!NotaServe(nota)) {
                problemas.emplace_back(onde + "\"" + c.nota +
                                       "\" esta fora de 0 a 100;"
                                       " esse recorde foi descartado");
                continue;
            }
            Progresso::Marca& marca = e.De(c.modo, c.nivel);
            marca.nota = nota;
            marca.extra = LerExtra(m, c.extra, nota);

            // O parceiro e a data so fazem sentido havendo recorde.
            if (nota <= 0.0f) continue;
            if (c.parceiro && m.contains(c.parceiro) && m[c.parceiro].is_string()) {
                marca.parceiro = m[c.parceiro].get<std::string>();
            }
            if (c.quando && m.contains(c.quando) && m[c.quando].is_string()) {
                marca.quando = m[c.quando].get<std::string>();
            }
        }

        // A retomada e comparada com o maior dos recordes.
        if (retomada > e.MaiorRecorde()) {
            // Estado impossivel: o recorde e o maximo de todas as notas.
            problemas.emplace_back(onde + "a retomada e maior que todos os recordes, o que"
                                          " nao pode acontecer jogando; descartada");
            return std::nullopt;
        }

        // Opcional: saves anteriores a este campo simplesmente nao tem data, e
        // isso nao e erro.
        if (m.contains("quando") && m["quando"].is_string()) {
            e.quando = m["quando"].get<std::string>();
        }

        // A data da primeira aprovacao (versao 8), tambem opcional. Numa materia nao aprovada ela nao
        // pode ter acontecido.
        if (m.contains("aprovadaEm") && m["aprovadaEm"].is_string()) {
            if (e.MaiorRecorde() >= Progresso::kNotaDeAprovacao) e.aprovadaEm = m["aprovadaEm"].get<std::string>();
            else problemas.emplace_back(onde + "\"aprovadaEm\" numa materia que nao foi aprovada; descartada");
        }

        // A contagem do boletim (versao 7), tambem opcional. Negativa nao existe, e reprovar mais
        // vezes do que jogou tambem nao: o que nao serve vira zero, e a materia fica.
        const auto contagem = [&](const char* campo) {
            if (!m.contains(campo)) return 0;
            if (!m[campo].is_number_integer() || m[campo].get<int>() < 0) {
                problemas.emplace_back(onde + "\"" + campo + "\" nao e um inteiro de 0 para cima; zerado");
                return 0;
            }
            return m[campo].get<int>();
        };
        e.tentativas = contagem("tentativas");
        e.reprovacoes = contagem("reprovacoes");
        if (e.reprovacoes > e.tentativas) {
            problemas.emplace_back(onde + "mais reprovacoes que tentativas; a contagem foi zerada");
            e.tentativas = 0;
            e.reprovacoes = 0;
        }
        // O curriculo de orientacoes (versao 9), opcional: so orienta quem deu uma materia aprovada.
        e.orientacoes = contagem("orientacoes");
        // As reprovacoes seguidas (versao 11): nao passam das reprovacoes.
        e.seguidas = std::min(contagem("seguidas"), e.reprovacoes);
        if (e.orientacoes > 0 && e.MaiorRecorde() < Progresso::kNotaDeAprovacao) {
            problemas.emplace_back(onde + "\"orientacoes\" numa materia que nao foi aprovada; zerada");
            e.orientacoes = 0;
        }
        return e;
    }
    /// As horas complementares do semestre, opcionais: a ficha de antes delas le zerada.
    HorasDoSemestre::Carteira LerCarteira(const nlohmann::json& raiz, std::vector<std::string>& problemas) {
        HorasDoSemestre::Carteira carteira;
        if (!raiz.contains("horasDoSemestre")) return carteira;
        const nlohmann::json& j = raiz["horasDoSemestre"];
        const std::string onde = "\"horasDoSemestre\"";
        if (!j.is_object()) {
            problemas.emplace_back(onde + " deveria ser um objeto; foi descartado");
            return carteira;
        }
        // Um saldo estragado nao leva junto o que ele ja comprou, e a melhoria que nao se entende e descartada.
        if (j.contains("saldo") && j["saldo"].is_number_integer() && j["saldo"].get<int>() >= 0) carteira.horas = j["saldo"].get<int>();
        else problemas.emplace_back(onde + ": o \"saldo\" e um inteiro de 0 para cima; ficou em 0");
        if (j.contains("melhorias") && j["melhorias"].is_string()) {
            std::vector<std::string> desconhecidas;
            carteira.niveis = HorasDoSemestre::LerChaves(j["melhorias"].get<std::string>(), &desconhecidas);
            for (const std::string& d : desconhecidas) problemas.emplace_back(onde + ": nao ha a melhoria \"" + d + "\"; foi descartada");
        } else {
            problemas.emplace_back(onde + ": as \"melhorias\" deveriam ser um texto; ficou sem nenhuma");
        }
        return carteira;
    }

    /// Os cosmeticos, opcionais. Nao sao conferidos contra o catalogo: o que saiu dele fica na ficha.
    Cosmeticos::Armario LerArmario(const nlohmann::json& raiz, std::vector<std::string>& problemas) {
        Cosmeticos::Armario armario;
        if (!raiz.contains("cosmeticos")) return armario;
        const nlohmann::json& j = raiz["cosmeticos"];
        const std::string onde = "\"cosmeticos\"";
        if (!j.is_object() || !j.contains("tem") || !j["tem"].is_array()) {
            problemas.emplace_back(onde + " deveria ser um objeto com a lista \"tem\"; foi descartado");
            return armario;
        }
        for (const auto& c : j["tem"]) {
            if (c.is_string() && Cosmeticos::ChaveServe(c.get<std::string>())) armario.Ganhar(c.get<std::string>());
            else problemas.emplace_back(onde + ": ha um que nao e uma chave; foi descartado");
        }
        for (const Cosmeticos::Lugar lugar : Cosmeticos::kLugares) {
            const char* campo = Cosmeticos::Chave(lugar);
            if (!j.contains(campo)) continue;
            if (j[campo].is_string() && armario.Tem(j[campo].get<std::string>())) {
                armario.Usar(lugar, j[campo].get<std::string>());
            } else {
                problemas.emplace_back(onde + ": o de \"" + campo + "\" nao esta entre os que ele tem; ficou sem");
            }
        }
        return armario;
    }

    /// O melhor semestre de um modo (versao 13), opcional: o que nao fecha e descartado, com o motivo.
    std::optional<RecordeDoSemestre::Marca> LerSemestre(const nlohmann::json& raiz, const std::string& chave,
                                                        std::vector<std::string>& problemas) {
        if (!raiz.contains(chave)) return std::nullopt;
        const nlohmann::json& j = raiz[chave];
        const std::string onde = "\"" + chave + "\"";
        const auto inteiro = [&j](const char* campo) {
            return j.contains(campo) && j[campo].is_number_integer() ? j[campo].get<int>() : -1;
        };
        RecordeDoSemestre::Marca m;
        if (!j.is_object()) {
            problemas.emplace_back(onde + " deveria ser um objeto; foi descartado");
            return std::nullopt;
        }
        m.provas = inteiro("provas");
        m.aprovadas = inteiro("aprovadas");
        if (m.provas < 1 || m.aprovadas < 0 || m.aprovadas > m.provas) {
            problemas.emplace_back(onde + ": \"provas\" e \"aprovadas\" nao fecham; foi descartado");
            return std::nullopt;
        }
        if (!j.contains("cr") || !j["cr"].is_number() || !NotaServe(j["cr"].get<float>())) {
            problemas.emplace_back(onde + ": o CR falta ou esta fora de 0 a 100; foi descartado");
            return std::nullopt;
        }
        m.cr = j["cr"].get<float>();
        m.concluido = j.contains("concluido") && j["concluido"].is_boolean() && j["concluido"].get<bool>();
        // Concluir e passar em todas: um concluido com reprovada nao aconteceu.
        if (m.concluido && m.aprovadas != m.provas) {
            problemas.emplace_back(onde + ": concluido sem passar em todas; foi descartado");
            return std::nullopt;
        }
        if (j.contains("parceiro") && j["parceiro"].is_string()) m.parceiro = j["parceiro"].get<std::string>();
        if (j.contains("quando") && j["quando"].is_string()) m.quando = j["quando"].get<std::string>();
        if (j.contains("aprendizados") && j["aprendizados"].is_string()) {
            m.aprendizados = j["aprendizados"].get<std::string>();
        }
        if (j.contains("sequencia")) {
            m.sequencia = inteiro("sequencia");
            if (m.sequencia < 1) {
                problemas.emplace_back(onde + ": a \"sequencia\" e um inteiro de 1 para cima; foi descartado");
                return std::nullopt;
            }
        }
        return m;
    }

    /// As mencoes do semestre (versao 13), opcionais: as chaves que nao existem sao descartadas.
    std::set<std::string> LerMencoesDoSemestre(const nlohmann::json& raiz, std::vector<std::string>& problemas) {
        std::set<std::string> chaves;
        if (!raiz.contains("mencoesDoSemestre")) return chaves;
        if (!raiz["mencoesDoSemestre"].is_array()) {
            problemas.emplace_back("\"mencoesDoSemestre\" deveria ser uma lista; foi descartada");
            return chaves;
        }
        for (const auto& c : raiz["mencoesDoSemestre"]) {
            if (c.is_string() && RecordeDoSemestre::PelaChave(c.get<std::string>())) chaves.insert(c.get<std::string>());
            else problemas.emplace_back("ha uma mencao do semestre que nao existe; foi descartada");
        }
        return chaves;
    }

    /// As classes que ja tiveram o combo, opcionais: as que nao existem sao descartadas.
    std::set<std::string> LerClassesFechadas(const nlohmann::json& raiz, std::vector<std::string>& problemas) {
        std::set<std::string> chaves;
        if (!raiz.contains("classesFechadas")) return chaves;
        if (!raiz["classesFechadas"].is_array()) {
            problemas.emplace_back("\"classesFechadas\" deveria ser uma lista; foi descartada");
            return chaves;
        }
        const auto& todas = RecordeDoSemestre::kClasses;
        for (const auto& c : raiz["classesFechadas"]) {
            const std::string chave = c.is_string() ? c.get<std::string>() : std::string();
            if (std::find(todas.begin(), todas.end(), chave) != todas.end()) chaves.insert(chave);
            else problemas.emplace_back("ha uma classe fechada que nao existe; foi descartada");
        }
        return chaves;
    }

    /// O broche ao lado do nome, opcional: so uma mencao do semestre que a ficha tem.
    void LerBroche(const nlohmann::json& raiz, Progresso& progresso, std::vector<std::string>& problemas) {
        if (!raiz.contains("broche")) return;
        const std::optional<RecordeDoSemestre::Mencao> m =
            raiz["broche"].is_string() ? RecordeDoSemestre::PelaChave(raiz["broche"].get<std::string>()) : std::nullopt;
        if (!m || !progresso.AlternarBroche(*m)) problemas.emplace_back("o \"broche\" nao e de uma mencao que ele tem; foi descartado");
    }
} // namespace

Lida Desserializar(const std::string& texto, const Materias::Lista& materias) {

    Lida saida;
    nlohmann::json raiz;
    int versao = 0;
    if (!LerCabecalho(texto, raiz, versao, saida.problemas)) return saida;

    saida.dados.matricula = raiz["matricula"].get<std::string>();
    LerAparencia(raiz, saida.dados.aparencia, saida.problemas);

    // As atividades complementares (versao 10), opcionais: o que nao e texto e descartado.
    if (raiz.contains("atividades")) {
        std::set<std::string> atividades;
        if (raiz["atividades"].is_array()) {
            for (const auto& a : raiz["atividades"]) {
                if (a.is_string() && !a.get<std::string>().empty()) atividades.insert(a.get<std::string>());
                else saida.problemas.emplace_back("ha uma atividade que nao e um texto; foi descartada");
            }
        } else {
            saida.problemas.emplace_back("\"atividades\" deveria ser uma lista; foi descartada");
        }
        saida.dados.progresso.RestaurarAtividades(std::move(atividades));
    }

    // O Modo Semestre (versao 13), opcional: a ficha de antes dele le sem semestre.
    for (const auto& [modo, chave] : kSemestres) {
        saida.dados.progresso.RestaurarMelhorSemestre(LerSemestre(raiz, chave, saida.problemas), modo);
    }
    saida.dados.progresso.RestaurarMencoesDoSemestre(LerMencoesDoSemestre(raiz, saida.problemas));
    saida.dados.progresso.RestaurarClassesFechadas(LerClassesFechadas(raiz, saida.problemas));
    LerBroche(raiz, saida.dados.progresso, saida.problemas);
    saida.dados.progresso.RestaurarCarteiraDoSemestre(LerCarteira(raiz, saida.problemas));
    saida.dados.progresso.RestaurarArmario(LerArmario(raiz, saida.problemas));

    // Sem lista de materias e um aluno que se identificou e ainda nao jogou.
    if (!raiz.contains("materias")) {
        saida.ok = true;
        return saida;
    }

    if (!raiz["materias"].is_array()) {
        saida.problemas.emplace_back("\"materias\" deveria ser uma lista");
        return saida;
    }

    std::vector<Progresso::Entrada> entradas;
    std::set<int> vistas;

    for (const auto& m : raiz["materias"]) {

        if (!m.is_object() || !m.contains("materia")) {
            saida.problemas.emplace_back("ha uma materia sem o campo \"materia\"; foi descartada");
            continue;
        }

        std::string codigo;
        const int materia = IndiceDaMateria(m, versao, materias, codigo, saida.problemas);
        if (materia < 0) continue;

        const std::optional<Progresso::Entrada> e = LerMateria(m, materia, codigo, saida.problemas);
        if (!e) continue;
        const std::string onde = "materia " + codigo + ": ";

        // Repetida: fica valendo a ultima, inteira.
        if (!vistas.insert(materia).second) {
            saida.problemas.emplace_back(onde + "aparece repetida; fica valendo a ultima");
            for (auto& anterior : entradas) {
                if (anterior.materia == materia) { anterior = *e; break; }
            }
            continue;
        }

        entradas.push_back(*e);
    }

    saida.dados.progresso.Restaurar(entradas);
    saida.ok = true;
    return saida;
}

}
