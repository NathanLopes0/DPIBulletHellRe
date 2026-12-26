//
// Os dados gerais do Modo Semestre (DadosDoSemestre.h): o que se anota, o arquivo e o resumo.
//

#include "doctest.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Combos.h"
#include "../Source/Pesquisa/DadosDoSemestre.h"

using namespace DadosDoSemestre;

namespace {

    using Aprendizados::Id;

    Materias::Lista Curso() {
        const auto materia = [](const std::string& codigo) {
            return R"({ "codigo": ")" + codigo + R"(", "nome": "Nome de )" + codigo +
                   R"(", "professor": "P", "chefe": "c", "coluna": 0, "desbloqueio": { "tipo": "sempre" } })";
        };
        return Materias::LerMaterias("{ \"materias\": [" + materia("A") + "," + materia("B") + "," + materia("C") + "] }");
    }

    std::vector<Semestre::Prova> Provas() {
        std::vector<Semestre::Prova> provas(3);
        for (int k = 0; k < 3; ++k) provas[static_cast<std::size_t>(k)].materia = k;
        provas[1].nivel = provas[2].nivel = Dificuldade::Nivel::Dificil;
        return provas;
    }

    Semestre::Andamento Novo(const std::string& caderno = "") {
        return Semestre::Andamento(Provas(), Aprendizados::LerChaves(caderno));
    }

    /// Joga como o Game joga, e guarda o que saiu.
    struct Mesa {
        Materias::Lista curso = Curso();
        std::vector<Linha> linhas;
        Diario diario;

        Mesa() { diario.Ligar([this](const std::vector<Linha>& novas) { linhas.insert(linhas.end(), novas.begin(), novas.end()); }); }

        void Prova(Semestre::Andamento& a, const float nota) {
            diario.EntrouNaProva(a, curso);
            const Semestre::Prova feita = *a.Atual();
            const int numero = a.Feitas() + 1;
            const bool entrou = a.Registrar(nota);
            diario.TirouNota(feita, numero, nota, entrou, entrou ? 5 : 0, curso);
            if (a.Acabou()) diario.Acabou(a);
        }
        void Aprende(Semestre::Andamento& a, const Id id, const std::vector<Id>& naMesa, const std::size_t quem = 0) {
            diario.VaiAprender(a, quem, naMesa, id);
            a.Escolher(id, quem);
        }
        void Tranca(Semestre::Andamento& a) {
            a.Trancar();
            diario.Acabou(a);
        }
        [[nodiscard]] std::vector<Linha> De(const Evento e) const {
            std::vector<Linha> v;
            std::copy_if(linhas.begin(), linhas.end(), std::back_inserter(v), [&](const Linha& l) { return l.evento == e; });
            return v;
        }
        /// Pelo arquivo, como no jogo.
        [[nodiscard]] std::string Csv() const {
            std::string csv = Cabecalho() + "\n";
            for (const Linha& l : linhas) csv += Escrever(l) + "\n";
            return csv;
        }
        [[nodiscard]] std::string DoResumo() const { return Resumo(Ler(Csv())); }
    };

    bool Tem(const std::string& texto, const std::string& parte) { return texto.find(parte) != std::string::npos; }

    /// Uma linha da tabela: a primeira celula e as de numero.
    std::string Fileira(const std::string& primeira, const std::vector<std::string>& numeros) {
        std::string s = "<tr><td>" + primeira + "</td>";
        for (const std::string& n : numeros) s += "<td class=\"n\">" + n + "</td>";
        return s + "</tr>";
    }
}

TEST_CASE("Dados do semestre: a carta sai com todas as que passaram pela mesa, a trocada tambem") {
    Mesa m;
    Semestre::Andamento a = Novo();
    m.diario.Comecou("abc", a, 4);
    m.Prova(a, 80.0f);
    m.diario.Trocou(a, 0, {Id::Overclock, Id::Hlt}, Id::Ecc);
    a.Trocar();
    m.Aprende(a, Id::Ecc, {Id::Overclock, Id::Ecc});

    const auto cartas = m.De(Evento::Carta);
    REQUIRE(cartas.size() == 1);
    CHECK(cartas[0].chave == "ecc");
    CHECK(cartas[0].materia == "INF250");
    CHECK(cartas[0].oferecidas == std::vector<std::string>{"overclock", "hlt", "ecc"});
    CHECK(cartas[0].prova == 1);
    CHECK(cartas[0].aluno == 1);
    CHECK(cartas[0].semestre == "abc");
    CHECK(cartas[0].sequencia == 4);
    CHECK(m.De(Evento::Troca).size() == 1);

    // A escolha seguinte comeca limpa, e a recusa tambem diz o que foi oferecido.
    m.Prova(a, 70.0f);
    m.diario.VaiRecusar(a, 0, {Id::Pilha});
    a.PularEscolha();
    const auto recusas = m.De(Evento::Recusa);
    REQUIRE(recusas.size() == 1);
    CHECK(recusas[0].oferecidas == std::vector<std::string>{"pilha"});
    // Sem escolha pendente, nada se anota.
    m.diario.VaiAprender(a, 0, {Id::Pilha}, Id::Pilha);
    CHECK(m.De(Evento::Carta).size() == 1);
}

TEST_CASE("Dados do semestre: o combo e as conexoes que a carta fecha") {
    Mesa m;
    // Duas de campo, a uma do combo, e a outra peca do desvio 301.
    const std::vector<Id> campos = [] {
        std::vector<Id> v;
        for (const auto& d : Aprendizados::Catalogo()) {
            if (d.tipo == Aprendizados::Tipo::Campo && d.id != Id::Redirecionado && !Aprendizados::Combos::E(d.id)) v.push_back(d.id);
        }
        return v;
    }();
    REQUIRE(campos.size() >= 2);
    Aprendizados::Caderno caderno;
    caderno.Aprender(campos[0]);
    caderno.Aprender(campos[1]);
    caderno.Aprender(Id::Guardrails);
    Semestre::Andamento a(Provas(), caderno);
    m.diario.Comecou("abc", a, 1);
    m.Prova(a, 80.0f);
    m.Aprende(a, Id::Redirecionado, {Id::Redirecionado});

    const auto combos = m.De(Evento::Combo);
    REQUIRE(combos.size() == 1);
    CHECK(combos[0].chave == Aprendizados::Da(Aprendizados::Combos::Do(Aprendizados::Tipo::Campo)).chave);
    const auto conexoes = m.De(Evento::Conexao);
    REQUIRE_FALSE(conexoes.empty());
    CHECK(conexoes[0].nome == "desvio 301");
    CHECK(m.De(Evento::ConexaoDaDupla).empty());

    // Em dupla, com a outra peca no caderno do parceiro.
    Mesa d;
    Aprendizados::Caderno doParceiro;
    doParceiro.Aprender(Id::Guardrails);
    Semestre::Andamento dois(Provas(), std::vector<Aprendizados::Caderno>{{}, doParceiro});
    d.diario.Comecou("def", dois, 1);
    d.Prova(dois, 80.0f);
    d.Aprende(dois, Id::Redirecionado, {Id::Redirecionado}, 0);
    CHECK(d.De(Evento::Conexao).empty());
    REQUIRE(d.De(Evento::ConexaoDaDupla).size() == 1);
    CHECK(d.De(Evento::ConexaoDaDupla)[0].modo == "dupla");
}

TEST_CASE("Dados do semestre: como cada um acabou") {
    Mesa m;
    Semestre::Andamento passou = Novo();
    m.diario.Comecou("a", passou, 1);
    m.Prova(passou, 70.0f);
    m.Prova(passou, 80.0f);
    m.Prova(passou, 90.0f);
    Semestre::Andamento reprovou = Novo();
    m.diario.Comecou("b", reprovou, 1);
    m.Prova(reprovou, 70.0f);
    m.Prova(reprovou, 30.0f);
    Semestre::Andamento largou = Novo();
    m.diario.Comecou("c", largou, 1);
    m.diario.EntrouNaProva(largou, m.curso);
    m.Tranca(largou);
    Semestre::Andamento parou = Novo();
    m.diario.Comecou("d", parou, 1);
    m.Prova(parou, 65.0f);
    m.Tranca(parou);

    const auto fins = m.De(Evento::Fim);
    REQUIRE(fins.size() == 4);
    CHECK(fins[0].resultado == kConcluido);
    CHECK(*fins[0].nota == doctest::Approx(80.0f));
    CHECK(fins[1].resultado == kReprovado);
    CHECK(fins[1].prova == 2);
    CHECK(fins[2].resultado == kTrancadoNaProva);
    CHECK(fins[2].prova == 1);
    CHECK_FALSE(fins[2].nota.has_value());
    CHECK(fins[3].resultado == kTrancadoEntreProvas);
    CHECK(fins[3].prova == 2);

    // E dois que nunca acabaram: um com o jogo fechado no meio da prova 2, outro antes dela.
    Semestre::Andamento caiu = Novo();
    m.diario.Comecou("e", caiu, 1);
    m.Prova(caiu, 65.0f);
    m.diario.EntrouNaProva(caiu, m.curso);
    Semestre::Andamento foi = Novo();
    m.diario.Comecou("f", foi, 1);
    m.Prova(foi, 65.0f);

    const std::string r = m.DoResumo();
    CHECK(Tem(r, Fileira("Todos", {"6", "1", "16,7%", "1", "2", "2", "80,0", "80,0", "80,0"})));
    CHECK(Tem(r, Fileira("80 a 89,9", {"1"})));
    CHECK(Tem(r, Fileira("Prova 1", {"0", "1", "0", "0", "0", "1"})));
    CHECK(Tem(r, Fileira("Prova 2", {"1", "0", "1", "1", "1", "4"})));
    // A materia A, no Normal: 70, 70, 65, 65 e 65.
    CHECK(Tem(r, "<td>A</td><td>Nome de A</td><td>Normal</td><td class=\"n\">5</td><td class=\"n\">5</td>"
                 "<td class=\"n\">100,0%</td><td class=\"n\">67,0</td>"));
}

TEST_CASE("Dados do semestre: a reprovada que a Prova Substitutiva refaz nao acaba o semestre") {
    Mesa m;
    HorasDoSemestre::Efeitos e;
    e.substitutivaAte = 1;
    Semestre::Andamento a(Provas(), std::vector<Aprendizados::Caderno>(1), {e});
    m.diario.Comecou("a", a, 1);
    m.Prova(a, 20.0f);
    m.Prova(a, 75.0f);
    const auto notas = m.De(Evento::Nota);
    REQUIRE(notas.size() == 2);
    CHECK(notas[0].resultado == kSubstitutiva);
    CHECK(notas[0].prova == 1);
    CHECK(notas[1].resultado == kAprovado);
    CHECK(notas[1].prova == 1);
    CHECK(m.De(Evento::Fim).empty());
}

TEST_CASE("Dados do semestre: o guardado continua o mesmo semestre, e a compra fora de um nao e de nenhum") {
    Mesa m;
    Semestre::Andamento a = Novo();
    m.diario.Comecou("abc", a, 1);
    m.Prova(a, 80.0f);
    m.diario.Saiu();
    m.diario.ComprouMelhoria(0, false, HorasDoSemestre::Melhoria::Bolsa, 2, 30);
    Cosmeticos::Item chapeu;
    chapeu.chave = "chapeu";
    chapeu.nome = "Chapéu <novo>, \"caro\"";
    m.diario.ComprouCosmetico(1, true, chapeu, 10);
    m.diario.Continuou("abc", a, 1);
    m.Prova(a, 20.0f);

    CHECK(m.De(Evento::Comeco).size() == 1);
    CHECK(m.De(Evento::Fim)[0].semestre == "abc");
    CHECK(m.De(Evento::Melhoria)[0].semestre.empty());
    const std::string r = m.DoResumo();
    CHECK(Tem(r, Fileira("Todos", {"1", "0", "0,0%", "1", "0", "0", "-", "-", "-"})));
    CHECK(Tem(r, "Horas gastas: 40. Em melhorias: 30 (75,0%). Em cosméticos: 10 (25,0%)."));
    CHECK(Tem(r, Fileira("Bolsa de Pesquisa, nível 2", {"1", "30"})));
    CHECK(Tem(r, Fileira("Chapéu &lt;novo&gt;, &quot;caro&quot;", {"1", "10"})));
}

TEST_CASE("Dados do semestre: os poderes em ordem, com quantas vezes cada um apareceu") {
    Mesa m;
    for (const Id escolhida : {Id::Ecc, Id::Ecc, Id::Hlt}) {
        Semestre::Andamento a = Novo();
        m.diario.Comecou("s" + std::to_string(m.linhas.size()), a, 1);
        m.Prova(a, 80.0f);
        m.Aprende(a, escolhida, {Id::Ecc, Id::Hlt, Id::Overclock});
    }
    const std::string r = m.DoResumo();
    const auto onde = [&](const Id id) { return r.find("<td>" + Aprendizados::Da(id).nome + "</td>"); };
    REQUIRE(onde(Id::Overclock) != std::string::npos);
    CHECK(onde(Id::Ecc) < onde(Id::Hlt));
    CHECK(onde(Id::Hlt) < onde(Id::Overclock));
    CHECK(Tem(r, "<td class=\"n\">2</td><td class=\"n\">3</td><td class=\"n\">66,7%</td>"));
    // Os seis combos aparecem, mesmo sem ninguem os fechar.
    for (const auto t : Aprendizados::kTipos) {
        CHECK(Tem(r, Fileira(Aprendizados::Da(Aprendizados::Combos::Do(t)).nome, {"0"})));
    }
}

TEST_CASE("Dados do semestre: o arquivo volta igual, e o que se estragou fica de fora") {
    Linha l;
    l.versaoDoJogo = "abc1234";
    l.dia = "2026-10-28";
    l.semestre = "00ff";
    l.sequencia = 3;
    l.modo = "dupla";
    l.evento = Evento::Carta;
    l.aluno = 2;
    l.materia = "INF250";
    l.nota = 72.25f;
    l.chave = "ecc";
    l.nome = "um, \"dois\"";
    l.oferecidas = {"ecc", "hlt"};
    l.horas = 0;
    const std::string linha = Escrever(l);
    const auto lidas = Ler(Cabecalho() + "\n" + linha + "\n" + linha.substr(0, 40) + "\n\n\x01\xff lixo\n" + linha + "\r\n");
    REQUIRE(lidas.size() == 2);
    CHECK(Escrever(lidas[0]) == linha);
    CHECK(Escrever(lidas[1]) == linha);
    CHECK(lidas[0].horas == 0);

    CHECK(Ler("").empty());
    CHECK(Ler("outra,coisa\n1,2\n").empty());
    CHECK(Tem(Resumo({}), "Nada anotado ainda."));
}

TEST_CASE("Dados do semestre: nenhuma coluna diz quem jogou, e desligado nao anota nada") {
    const std::string cabecalho = Cabecalho();
    for (const char* proibida : {"matricula", "parceiro", "visitante", "hora,", "inicio", "semente"}) {
        CHECK_FALSE(Tem(cabecalho, proibida));
    }
    Diario desligado;
    CHECK_FALSE(desligado.Ligado());
    Semestre::Andamento a = Novo();
    desligado.Comecou("", a, 1);
    desligado.EntrouNaProva(a, Curso());
    desligado.Acabou(a);
}
