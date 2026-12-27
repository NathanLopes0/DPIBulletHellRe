//
// O semestre guardado entre as provas, para quem sai do jogo continuar depois.
//

#include "SemestreGuardado.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../Aluno/Matricula.h"
#include "../Aluno/Progresso.h"
#include "../Motor/JsonDeDados.h"
#include "../Regras/Ajuste.h"

namespace {

    using nlohmann::json;
    using Dificuldade::Nivel;

    constexpr int kVersao = 1;

    int Inteiro(const json& j, const char* nome, const int menor, const int maior) {
        return std::clamp(LeituraDeJson::Inteiro(j, nome, menor), menor, maior);
    }

    json DaProva(const Semestre::Prova& p, const Materias::Lista& materias) {
        json j = {{"materia", materias.CodigoDe(p.materia)}, {"nivel", Dificuldade::Chave(p.nivel)},
                  {"agravante", p.agravante}, {"fasesExtras", p.fasesExtras}, {"aperto", p.aperto},
                  {"apertoDaDupla", p.apertoDaDupla}};
        if (p.aFinal) j["final"] = true;
        return j;
    }

    Semestre::Prova LerProva(const json& j, const Materias::Lista& materias) {
        Semestre::Prova p;
        p.materia = materias.IndiceDe(LeituraDeJson::Texto(j, "materia"));
        p.nivel = LeituraDeJson::Texto(j, "nivel") == Dificuldade::Chave(Nivel::Dificil) ? Nivel::Dificil : Nivel::Normal;
        p.agravante = Inteiro(j, "agravante", 0, Semestre::kMaiorAgravante);
        p.fasesExtras = Inteiro(j, "fasesExtras", 0, Semestre::kMaximoDeFasesExtras);
        p.aperto = Inteiro(j, "aperto", 0, Ajuste::kMaiorAperto);
        p.apertoDaDupla = Inteiro(j, "apertoDaDupla", 0, Ajuste::kMaiorApertoDaDupla);
        p.aFinal = LeituraDeJson::Booleano(j, "final", false);
        return p;
    }

    json DoAluno(const std::string& matricula, const Semestre::Retrato::Aluno& a) {
        // As melhorias vao pelo que valem, e nao pelo nivel: valem as de quando o semestre comecou, mesmo que ele
        // compre outra antes de voltar.
        const HorasDoSemestre::Efeitos& e = a.melhorias;
        return {{"matricula", matricula},
                {"aprendizados", Aprendizados::Chaves(a.caderno)},
                {"melhorias", {{"trocas", e.trocas}, {"substitutivaAte", e.substitutivaAte}, {"bolsa", e.bolsa},
                               {"perdoados", e.perdoados}, {"poderes", e.poderes}, {"cartas", e.cartas}}},
                {"escolhas", a.escolhas},
                {"poderes", a.poderes},
                {"trocas", a.trocas},
                {"trocasDaMonitoria", a.trocasDaMonitoria},
                {"sobrouTroca", a.sobrouTroca},
                {"estrelas", a.estrelas}};
    }

    Semestre::Retrato::Aluno LerAluno(const json& j, const int feitas) {
        constexpr int kMuito = 1000;
        Semestre::Retrato::Aluno a;
        a.caderno = Aprendizados::LerChaves(LeituraDeJson::Texto(j, "aprendizados"));
        if (const auto m = j.find("melhorias"); m != j.end() && m->is_object()) {
            a.melhorias.trocas = Inteiro(*m, "trocas", 0, kMuito);
            a.melhorias.substitutivaAte = Inteiro(*m, "substitutivaAte", 0, kMuito);
            a.melhorias.bolsa = Inteiro(*m, "bolsa", 0, kMuito);
            a.melhorias.perdoados = Inteiro(*m, "perdoados", 0, kMuito);
            a.melhorias.poderes = Inteiro(*m, "poderes", 0, kMuito);
            a.melhorias.cartas = Inteiro(*m, "cartas", 0, kMuito);
        }
        a.escolhas = Inteiro(j, "escolhas", 0, feitas);
        a.poderes = Inteiro(j, "poderes", 0, a.melhorias.poderes);
        a.trocas = Inteiro(j, "trocas", 0, Semestre::kTrocas);
        a.trocasDaMonitoria = Inteiro(j, "trocasDaMonitoria", 0, a.melhorias.trocas);
        a.sobrouTroca = LeituraDeJson::Booleano(j, "sobrouTroca", false);
        a.estrelas = Inteiro(j, "estrelas", 0, kMuito);
        return a;
    }

    bool SaoObjetos(const json& j, const char* nome) {
        return j.contains(nome) && j[nome].is_array() && !j[nome].empty() &&
               std::all_of(j[nome].begin(), j[nome].end(), [](const json& x) { return x.is_object(); });
    }
}

namespace SemestreGuardado {

std::string NomeDoArquivo(const std::vector<std::string>& matriculas) {
    if (matriculas.empty()) return "";
    std::vector<std::string> emOrdem;
    for (const std::string& m : matriculas) {
        const Matricula::Resultado r = Matricula::Validar(m);
        if (!r.valida) return "";
        emOrdem.push_back(r.canonica);
    }
    std::sort(emOrdem.begin(), emOrdem.end());
    std::string nome = "semestre";
    for (const std::string& m : emOrdem) nome += "-" + m;
    return nome + ".json";
}

std::string Serializar(const Dados& dados, const Materias::Lista& materias) {
    json provas = json::array();
    for (const Semestre::Prova& p : dados.retrato.provas) provas.push_back(DaProva(p, materias));
    json alunos = json::array();
    for (std::size_t quem = 0; quem < dados.retrato.alunos.size(); ++quem) {
        alunos.push_back(DoAluno(quem < dados.matriculas.size() ? dados.matriculas[quem] : "", dados.retrato.alunos[quem]));
    }
    json j = {{"versao", kVersao},   {"semente", dados.semente},
                    {"sequencia", dados.sequencia}, {"provas", provas},
                    {"notas", dados.retrato.notas}, {"substituida", dados.retrato.substituida},
                    {"alunos", alunos}};
    if (!dados.registro.empty()) j["registro"] = dados.registro;
    if (dados.naLuta) j["naLuta"] = true;
    return j.dump(2) + "\n";
}

std::optional<Dados> Desserializar(const std::string& texto, const Materias::Lista& materias) {
    try {
        const json j = LerJsonDeDados(texto);
        if (!j.is_object() || LeituraDeJson::Inteiro(j, "versao", 0) != kVersao) return std::nullopt;
        if (!j.contains("semente") || !j["semente"].is_number_unsigned()) return std::nullopt;
        if (!SaoObjetos(j, "provas") || !SaoObjetos(j, "alunos") || j["alunos"].size() > 2) return std::nullopt;
        if (!j.contains("notas") || !j["notas"].is_array() || j["notas"].size() >= j["provas"].size()) return std::nullopt;

        Dados d;
        d.semente = j["semente"].get<std::uint32_t>();
        d.registro = LeituraDeJson::Texto(j, "registro");
        d.sequencia = std::max(1, LeituraDeJson::Inteiro(j, "sequencia", 1));
        for (const json& p : j["provas"]) {
            d.retrato.provas.push_back(LerProva(p, materias));
            if (d.retrato.provas.back().materia < 0) return std::nullopt;   // a materia saiu do curso
            // A prova final e so a ultima.
            if (d.retrato.provas.back().aFinal && d.retrato.provas.size() < j["provas"].size()) return std::nullopt;
        }
        for (const json& n : j["notas"]) {
            // Em curso, so ha aprovadas: a reprovada encerra o semestre.
            const float nota = n.is_number() ? n.get<float>() : -1.0f;
            if (!std::isfinite(nota) || nota < Progresso::kNotaDeAprovacao || nota > 100.0f) return std::nullopt;
            d.retrato.notas.push_back(nota);
        }
        const int feitas = static_cast<int>(d.retrato.notas.size());
        // So a prova final deixa o semestre no disco enquanto se joga.
        d.naLuta = LeituraDeJson::Booleano(j, "naLuta", false) && d.retrato.provas.back().aFinal &&
                   d.retrato.notas.size() + 1 == d.retrato.provas.size();
        d.retrato.substituida = Inteiro(j, "substituida", -1, feitas);
        for (const json& a : j["alunos"]) {
            d.matriculas.push_back(LeituraDeJson::Texto(a, "matricula"));
            d.retrato.alunos.push_back(LerAluno(a, feitas));
        }
        if (NomeDoArquivo(d.matriculas).empty()) return std::nullopt;
        return d;
    } catch (const json::exception&) {
        return std::nullopt;
    }
}

std::optional<Dados> NaOrdemDe(const Dados& dados, const std::vector<std::string>& matriculas) {
    if (matriculas.size() != dados.matriculas.size() || dados.retrato.alunos.size() != matriculas.size()) return std::nullopt;
    Dados emOrdem = dados;
    emOrdem.matriculas = matriculas;
    for (std::size_t quem = 0; quem < matriculas.size(); ++quem) {
        const auto dele = std::find(dados.matriculas.begin(), dados.matriculas.end(), matriculas[quem]);
        if (dele == dados.matriculas.end()) return std::nullopt;
        emOrdem.retrato.alunos[quem] = dados.retrato.alunos[static_cast<std::size_t>(dele - dados.matriculas.begin())];
    }
    return emOrdem;
}

}
