// A ficha do aluno em texto.

#include "doctest.h"
#include "../Source/Regras/Dificuldade.h"

#include <string>

#include "../Source/Aluno/Ficha.h"
#include "../Source/Curso/Materias.h"
#include "../Source/Motor/Relogio.h"
#include "../Source/Aluno/Progresso.h"
#include "Ajudantes.h"

namespace {

    /// Um curso pequeno so para estes testes. Os codigos sao o que vai para o
    /// arquivo; os indices (0, 1, 2, ...) sao internos e seguem esta ordem.
    const Materias::Lista& Curso() {
        static const Materias::Lista l = Materias::LerMaterias(R"({
          "materias": [
            { "codigo": "AAA", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "BBB", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "CCC", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "DDD", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "EEE", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "FFF", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
          ]
        })");
        return l;
    }

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        for (const auto& p : problemas) {
            if (p.find(trecho) != std::string::npos) return true;
        }
        return false;
    }

    /// Uma ficha com progresso em tres materias, incluindo o caso que separa
    /// recorde de retomada.
    Ficha::Dados FichaDeExemplo() {
        Ficha::Dados d;
        d.matricula = "89384";
        d.progresso.RegistrarNota(0, 85.0f, Dificuldade::Nivel::Normal);   // depois cai
        d.progresso.RegistrarNota(0, 45.0f, Dificuldade::Nivel::Normal);   // recorde 85, retomada 45
        d.progresso.RegistrarNota(2, 100.0f, Dificuldade::Nivel::Normal);
        d.progresso.RegistrarNota(5, 40.0f, Dificuldade::Nivel::Normal);
        return d;
    }
}

// Ida e volta.

TEST_CASE("Ficha: gravar e ler de volta devolve o mesmo estado") {
    const auto original = FichaDeExemplo();
    const auto lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());

    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.matricula == "89384");

    const auto a = original.progresso.Entradas();
    const auto b = lida.dados.progresso.Entradas();
    REQUIRE(a.size() == b.size());
    for (size_t i = 0; i < a.size(); ++i) {
        CAPTURE(i);
        CHECK(a[i].materia == b[i].materia);
        CHECK(a[i].De(Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(b[i].De(Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota));
        CHECK(a[i].retomada == doctest::Approx(b[i].retomada));
    }
}

TEST_CASE("Ficha: a ida e volta preserva recorde DIFERENTE da retomada") {
    // O caso que um save ingenuo perde.
    const auto lida = Ficha::Desserializar(Ficha::Serializar(FichaDeExemplo(), Curso()), Curso());
    REQUIRE(lida.ok);
    CHECK(lida.dados.progresso.MelhorNota(0) == doctest::Approx(85.0f));
    CHECK(Ajudantes::UltimaNota(lida.dados.progresso, 0) == doctest::Approx(45.0f));
    CHECK(lida.dados.progresso.Aprovado(0));
}

TEST_CASE("Ficha: aluno sem nenhuma nota tambem fecha a ida e volta") {
    Ficha::Dados novo;
    novo.matricula = "1";
    const auto lida = Ficha::Desserializar(Ficha::Serializar(novo, Curso()), Curso());
    REQUIRE(lida.ok);
    CHECK(lida.dados.matricula == "1");
    CHECK(lida.dados.progresso.QuantasRegistradas() == 0);
}

TEST_CASE("Ficha: o mesmo estado produz sempre o MESMO texto") {
    // Para dar para comparar dois saves num diff quando algo parecer errado.
    CHECK(Ficha::Serializar(FichaDeExemplo(), Curso()) == Ficha::Serializar(FichaDeExemplo(), Curso()));
}

TEST_CASE("Ficha: o texto gravado traz a versao do formato") {
    const auto texto = Ficha::Serializar(FichaDeExemplo(), Curso());
    CHECK(texto.find("\"versao\"") != std::string::npos);
    CHECK(texto.find("\"matricula\"") != std::string::npos);
}

// Texto que nao serve.

TEST_CASE("Ficha: texto que nao e JSON e relatado, nao lancado") {
    const auto r = Ficha::Desserializar("{ isto nao fecha", Curso());
    CHECK_FALSE(r.ok);
    CHECK_FALSE(r.problemas.empty());
}

TEST_CASE("Ficha: arquivo vazio nao quebra") {
    CHECK_FALSE(Ficha::Desserializar("", Curso()).ok);
    CHECK_FALSE(Ficha::Desserializar("{}", Curso()).ok);
}

TEST_CASE("Ficha: sem matricula a ficha nao serve") {
    // Sem matricula nao da para saber de quem e o progresso.
    const auto r = Ficha::Desserializar(R"({ "versao": 2, "materias": [] })", Curso());
    CHECK_FALSE(r.ok);
    CHECK(Menciona(r.problemas, "matricula"));
}

TEST_CASE("Ficha: sem versao a ficha nao serve") {
    // Todo arquivo gravado por este jogo tem versao; um sem ela nao veio daqui.
    const auto r = Ficha::Desserializar(R"({ "matricula": "89384", "materias": [] })", Curso());
    CHECK_FALSE(r.ok);
    CHECK(Menciona(r.problemas, "versao"));
}

TEST_CASE("Ficha: versao do futuro e recusada com uma frase que explica") {
    // Melhor recusar do que ler errado.
    const auto r = Ficha::Desserializar(R"({ "versao": 99, "matricula": "1", "materias": [] })", Curso());
    CHECK_FALSE(r.ok);
    CHECK(Menciona(r.problemas, "versao"));
}

// Materias com problema: descartadas uma a uma.

TEST_CASE("Ficha: uma materia estragada nao leva as outras") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [
        { "materia": "AAA", "recorde": 70, "retomada": 70 },
        { "recorde": 50, "retomada": 50 },
        { "materia": "DDD", "recorde": 90, "retomada": 90 }
      ]
    })", Curso());
    CHECK(r.ok);
    CHECK_FALSE(r.problemas.empty());
    CHECK(r.dados.progresso.QuantasRegistradas() == 2);
    CHECK(r.dados.progresso.MelhorNota(0) == doctest::Approx(70.0f));
    CHECK(r.dados.progresso.MelhorNota(3) == doctest::Approx(90.0f));
}

TEST_CASE("Ficha: nota fora de 0 a 100 e recusada") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [
        { "materia": "AAA", "recorde": 101, "retomada": 50 },
        { "materia": "BBB", "recorde": 50, "retomada": -1 },
        { "materia": "CCC", "recorde": 80, "retomada": 80 }
      ]
    })", Curso());
    CHECK(r.ok);
    CHECK(r.dados.progresso.QuantasRegistradas() == 1);
    CHECK(r.dados.progresso.MelhorNota(2) == doctest::Approx(80.0f));
}

TEST_CASE("Ficha: zero e cem sao notas validas, nao extremos recusados") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [
        { "materia": "AAA", "recorde": 0, "retomada": 0 },
        { "materia": "BBB", "recorde": 100, "retomada": 100 }
      ]
    })", Curso());
    CHECK(r.ok);
    CHECK(r.problemas.empty());
    CHECK(r.dados.progresso.QuantasRegistradas() == 2);
}

TEST_CASE("Ficha: retomada acima do recorde e recusada") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [ { "materia": "AAA", "recorde": 50, "retomada": 80 } ]
    })", Curso());
    CHECK(r.dados.progresso.QuantasRegistradas() == 0);
    CHECK_FALSE(r.problemas.empty());
}

TEST_CASE("Ficha: materia repetida fica com a ultima e avisa") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [
        { "materia": "AAA", "recorde": 70, "retomada": 70 },
        { "materia": "AAA", "recorde": 90, "retomada": 90 }
      ]
    })", Curso());
    CHECK(r.dados.progresso.QuantasRegistradas() == 1);
    CHECK(Menciona(r.problemas, "repetida"));
}

TEST_CASE("Ficha: materia negativa e recusada") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [ { "materia": "NAOEXISTE", "recorde": 70, "retomada": 70 } ]
    })", Curso());
    CHECK(r.dados.progresso.QuantasRegistradas() == 0);
}

TEST_CASE("Ficha: lista de materias ausente e um aluno sem nota, nao um erro") {
    // Aluno que se identificou e ainda nao jogou.
    const auto r = Ficha::Desserializar(R"({ "versao": 2, "matricula": "89384" })", Curso());
    CHECK(r.ok);
    CHECK(r.dados.progresso.QuantasRegistradas() == 0);
}

TEST_CASE("Ficha: a matricula gravada e lida de volta igual") {
    for (const char* m : {"1", "89384", "115849", "999999"}) {
        CAPTURE(m);
        Ficha::Dados d;
        d.matricula = m;
        const auto r = Ficha::Desserializar(Ficha::Serializar(d, Curso()), Curso());
        REQUIRE(r.ok);
        CHECK(r.dados.matricula == m);
    }
}

// Migracao da versao 1 para a 2. A versao 1 gravava a posicao da materia na lista; a 2 grava o
// codigo.

TEST_CASE("Ficha: save da versao 1 e lido, convertendo posicao em codigo") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 1, "matricula": "89384",
      "materias": [
        { "materia": 0, "recorde": 85, "retomada": 45 },
        { "materia": 2, "recorde": 100, "retomada": 100 }
      ]
    })", Curso());

    REQUIRE(r.ok);
    CHECK(r.dados.progresso.MelhorNota(Curso().IndiceDe("AAA")) == doctest::Approx(85.0f));
    CHECK(Ajudantes::UltimaNota(r.dados.progresso, Curso().IndiceDe("AAA")) == doctest::Approx(45.0f));
    CHECK(r.dados.progresso.MelhorNota(Curso().IndiceDe("CCC")) == doctest::Approx(100.0f));
}

TEST_CASE("Ficha: regravar um save antigo o deixa na versao atual") {
    const auto lido = Ficha::Desserializar(R"({
      "versao": 1, "matricula": "89384",
      "materias": [ { "materia": 1, "recorde": 70, "retomada": 70 } ]
    })", Curso());
    REQUIRE(lido.ok);

    const std::string regravado = Ficha::Serializar(lido.dados, Curso());
    // Compara com kVersaoAtual, e nao com um numero escrito aqui.
    CHECK(regravado.find("\"versao\": " + std::to_string(Ficha::kVersaoAtual)) != std::string::npos);
    CHECK(regravado.find("\"materia\": \"BBB\"") != std::string::npos);
    CHECK(regravado.find("\"materia\": 1") == std::string::npos);
}

TEST_CASE("Ficha: posicao que nao existe mais num save antigo e descartada") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 1, "matricula": "89384",
      "materias": [
        { "materia": 0, "recorde": 70, "retomada": 70 },
        { "materia": 99, "recorde": 80, "retomada": 80 }
      ]
    })", Curso());
    CHECK(r.ok);
    CHECK(r.dados.progresso.QuantasRegistradas() == 1);
    CHECK(Menciona(r.problemas, "nao existe mais"));
}

TEST_CASE("Ficha: na versao 2, materia que saiu do curso perde a nota") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [
        { "materia": "AAA", "recorde": 70, "retomada": 70 },
        { "materia": "APOSENTADA", "recorde": 90, "retomada": 90 }
      ]
    })", Curso());
    CHECK(r.ok);
    CHECK(r.dados.progresso.QuantasRegistradas() == 1);
    CHECK(Menciona(r.problemas, "APOSENTADA"));
}

TEST_CASE("Ficha: a NOTA sobrevive a uma reordenacao das materias") {
    // A propriedade que motivou esta versao inteira.
    const auto antes = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "AAA", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "BBB", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    const auto depois = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "NOVA", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "BBB", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "AAA", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");

    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(antes.IndiceDe("AAA"), 85.0f, Dificuldade::Nivel::Normal);

    const auto r = Ficha::Desserializar(Ficha::Serializar(d, antes), depois);
    REQUIRE(r.ok);
    CHECK(r.dados.progresso.MelhorNota(depois.IndiceDe("AAA")) == doctest::Approx(85.0f));
    CHECK(r.dados.progresso.MelhorNota(depois.IndiceDe("NOVA")) == doctest::Approx(0.0f));
    CHECK(r.dados.progresso.MelhorNota(depois.IndiceDe("BBB")) == doctest::Approx(0.0f));
}

// A data da ultima partida.

TEST_CASE("Ficha: a data da ultima partida sobrevive a ida e volta") {
    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(0, 70.0f, Dificuldade::Nivel::Normal, "2026-10-02 14:30:00");

    const auto r = Ficha::Desserializar(Ficha::Serializar(d, Curso()), Curso());
    REQUIRE(r.ok);
    REQUIRE(r.dados.progresso.Entradas().size() == 1);
    CHECK(r.dados.progresso.Entradas()[0].quando == "2026-10-02 14:30:00");
}

TEST_CASE("Ficha: a data e a da ULTIMA partida, nao a do recorde") {
    // E a pergunta que ela responde: "quem jogou esta semana".
    Progresso p;
    p.RegistrarNota(0, 90.0f, Dificuldade::Nivel::Normal, "2026-01-01 10:00:00");
    p.RegistrarNota(0, 40.0f, Dificuldade::Nivel::Normal, "2026-10-02 14:30:00");

    REQUIRE(p.Entradas().size() == 1);
    CHECK(p.Entradas()[0].De(Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(90.0f));
    CHECK(p.Entradas()[0].quando == "2026-10-02 14:30:00");
}

TEST_CASE("Ficha: save sem data abre normal, e nao inventa uma") {
    const auto r = Ficha::Desserializar(R"({
      "versao": 2, "matricula": "89384",
      "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70 } ]
    })", Curso());
    REQUIRE(r.ok);
    CHECK(r.problemas.empty());
    REQUIRE(r.dados.progresso.Entradas().size() == 1);
    CHECK(r.dados.progresso.Entradas()[0].quando.empty());
}

TEST_CASE("Ficha: uma nota sem data nao APAGA a data que ja havia") {
    Progresso p;
    p.RegistrarNota(0, 70.0f, Dificuldade::Nivel::Normal, "2026-10-02 14:30:00");
    p.RegistrarNota(0, 80.0f, Dificuldade::Nivel::Normal, "");
    CHECK(p.Entradas()[0].quando == "2026-10-02 14:30:00");
}

TEST_CASE("Ficha: entrada sem data nao escreve o campo vazio no arquivo") {
    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(0, 70.0f, Dificuldade::Nivel::Normal);
    CHECK(Ficha::Serializar(d, Curso()).find("quando") == std::string::npos);
}

TEST_CASE("Relogio: o formato ordena alfabeticamente na ordem cronologica") {
    // E o que permite ao ranking do professor ordenar por data sem converter nada.
    const std::string jan = Relogio::Formatar(1767225600);   // 2026-01-01, aproximado
    const std::string out = Relogio::Formatar(1790000000);   // bem depois
    REQUIRE_FALSE(jan.empty());
    REQUIRE_FALSE(out.empty());
    CHECK(jan < out);
}

TEST_CASE("Relogio: o formato tem o tamanho e os separadores esperados") {
    const std::string s = Relogio::Formatar(1790000000);
    REQUIRE(s.size() == 19);          // Aaaa-mm-dd hh:mm:ss.
    CHECK(s[4] == '-');
    CHECK(s[7] == '-');
    CHECK(s[10] == ' ');
    CHECK(s[13] == ':');
    CHECK(s[16] == ':');
}

TEST_CASE("Relogio: Agora devolve algo no mesmo formato") {
    const std::string s = Relogio::Agora();
    CHECK(s.size() == 19);
}

// Aparencia (versao 4 do formato)

namespace {

    Personagens::Aparencia AparenciaDeExemplo() {
        Personagens::Aparencia a;
        a.Definir("pele",   Personagens::Escolha{"corpo", "tom4"});
        a.Definir("cabelo", Personagens::Escolha{"longo", "ruivo"});
        a.Definir("camisa", Personagens::Escolha{"moletom", "cinza"});
        a.Definir("calca",  Personagens::Escolha{"bermuda", "jeans"});
        return a;
    }
}

TEST_CASE("Ficha: a aparencia sobrevive a ida e volta") {

    Ficha::Dados original = FichaDeExemplo();
    original.aparencia = AparenciaDeExemplo();

    const auto lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());

    REQUIRE(lida.ok);
    REQUIRE(lida.dados.aparencia.escolhas.size() == 4);
    CHECK(lida.dados.aparencia.Por("cabelo")->peca == "longo");
    CHECK(lida.dados.aparencia.Por("cabelo")->cor == "ruivo");
    CHECK(lida.dados.aparencia.Por("calca")->peca == "bermuda");
    CHECK(lida.dados.aparencia.Por("pele")->cor == "tom4");
}

TEST_CASE("Ficha: a ficha gravada hoje carrega a versao ATUAL") {

    // O numero sai de Ficha::kVersaoAtual, e nao escrito a mao aqui.
    Ficha::Dados d = FichaDeExemplo();
    d.aparencia = AparenciaDeExemplo();

    const std::string esperado = "\"versao\": " + std::to_string(Ficha::kVersaoAtual);
    CHECK(Ficha::Serializar(d, Curso()).find(esperado) != std::string::npos);
}

TEST_CASE("Ficha: um save da versao 3 abre sem aparencia, e isso nao e erro") {

    // A migracao.
    const auto r = Ficha::Desserializar(R"({
      "versao": 3,
      "matricula": "89384",
      "materias": [ { "materia": "AAA", "recorde": 72.5, "retomada": 60 } ]
    })", Curso());

    REQUIRE(r.ok);
    CHECK(r.problemas.empty());
    CHECK(r.dados.aparencia.Vazia());
    CHECK(r.dados.progresso.MelhorNota(0) == doctest::Approx(72.5f));
}

TEST_CASE("Ficha: aparencia vazia nao escreve o campo no arquivo") {

    const Ficha::Dados d = FichaDeExemplo();   // sem aparencia

    CHECK(Ficha::Serializar(d, Curso()).find("aparencia") == std::string::npos);
}

TEST_CASE("Ficha: a aparencia sai sempre na mesma ordem") {

    Ficha::Dados a = FichaDeExemplo();
    Ficha::Dados b = FichaDeExemplo();

    a.aparencia.Definir("pele",   Personagens::Escolha{"corpo", "tom1"});
    a.aparencia.Definir("cabelo", Personagens::Escolha{"curto", "preto"});

    // A mesma aparencia, inserida na ordem inversa.
    b.aparencia.Definir("cabelo", Personagens::Escolha{"curto", "preto"});
    b.aparencia.Definir("pele",   Personagens::Escolha{"corpo", "tom1"});

    CHECK(Ficha::Serializar(a, Curso()) == Ficha::Serializar(b, Curso()));
}

TEST_CASE("Ficha: escolha de aparencia malformada e descartada, e as outras ficam") {

    const auto r = Ficha::Desserializar(R"({
      "versao": 4,
      "matricula": "89384",
      "aparencia": {
        "pele":   { "peca": "corpo", "cor": "tom2" },
        "cabelo": { "peca": 123, "cor": "preto" },
        "camisa": { "peca": "regata" },
        "calca":  "nao sou objeto"
      },
      "materias": []
    })", Curso());

    REQUIRE(r.ok);
    CHECK(r.dados.aparencia.escolhas.size() == 1);
    CHECK(r.dados.aparencia.Por("pele")->cor == "tom2");
    CHECK(Menciona(r.problemas, "cabelo"));
    CHECK(Menciona(r.problemas, "camisa"));
    CHECK(Menciona(r.problemas, "calca"));
}

TEST_CASE("Ficha: \"aparencia\" que nao e objeto e ignorada, e o resto vale") {

    const auto r = Ficha::Desserializar(R"({
      "versao": 4,
      "matricula": "89384",
      "aparencia": "cabelo bonito",
      "materias": [ { "materia": "AAA", "recorde": 50, "retomada": 50 } ]
    })", Curso());

    REQUIRE(r.ok);
    CHECK(r.dados.aparencia.Vazia());
    CHECK(r.dados.progresso.MelhorNota(0) == doctest::Approx(50.0f));
    CHECK(Menciona(r.problemas, "aparencia"));
}

TEST_CASE("Ficha: a aparencia NAO e conferida contra catalogo nenhum") {

    // Esta camada transforma texto em dado e nada mais.
    const auto r = Ficha::Desserializar(R"({
      "versao": 4,
      "matricula": "89384",
      "aparencia": { "cabelo": { "peca": "moicano-que-nunca-existiu", "cor": "neon" } },
      "materias": []
    })", Curso());

    REQUIRE(r.ok);
    CHECK(r.problemas.empty());
    CHECK(r.dados.aparencia.Por("cabelo")->peca == "moicano-que-nunca-existiu");
}

// A versao 5: o registro das batalhas em dupla.

TEST_CASE("Ficha: o registro de dupla vai e volta do arquivo") {

    Ficha::Dados d;
    d.matricula = "89384";

    std::vector<Progresso::Entrada> entradas(1);
    entradas[0].materia = 0;
    entradas[0].De(Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota = 55.0f;
    entradas[0].retomada = 88.0f;
    entradas[0].quando = "2026-10-14 15:00:00";
    entradas[0].De(Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).nota = 88.0f;
    entradas[0].De(Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).parceiro = "90112";
    entradas[0].De(Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).quando = "2026-10-14 15:00:00";
    d.progresso.Restaurar(entradas);

    const Ficha::Lida lida = Ficha::Desserializar(Ficha::Serializar(d, Curso()), Curso());

    REQUIRE(lida.ok);
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(55.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).nota == doctest::Approx(88.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).parceiro == "90112");
}

TEST_CASE("Ficha: quem nunca jogou em dupla nao ganha campos de dupla no arquivo") {

    Ficha::Dados d;
    d.matricula = "89384";

    std::vector<Progresso::Entrada> entradas(1);
    entradas[0].materia = 0;
    entradas[0].De(Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota = 70.0f;
    entradas[0].retomada = 70.0f;
    d.progresso.Restaurar(entradas);

    const std::string texto = Ficha::Serializar(d, Curso());

    CHECK(texto.find("recordeDupla") == std::string::npos);
    CHECK(texto.find("parceiro") == std::string::npos);
    CHECK(texto.find("quandoDupla") == std::string::npos);
}

TEST_CASE("Ficha: um save da versao 4 abre sem registro de dupla, e isso nao e erro") {

    // A migracao.
    const std::string daVersao4 = R"({
        "versao": 4,
        "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 72.5, "retomada": 68 } ]
    })";

    const Ficha::Lida lida = Ficha::Desserializar(daVersao4, Curso());

    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(72.5f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).nota == doctest::Approx(0.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).parceiro.empty());
}

TEST_CASE("Ficha: retomada acima do recorde de SOLO deixou de ser impossivel") {

    const std::string comDupla = R"({
        "versao": 5,
        "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 50, "retomada": 80,
                        "recordeDupla": 80, "parceiro": "90112" } ]
    })";

    const Ficha::Lida lida = Ficha::Desserializar(comDupla, Curso());

    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(Ajudantes::UltimaNota(lida.dados.progresso, 0) == doctest::Approx(80.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(50.0f));
}

TEST_CASE("Ficha: retomada acima dos DOIS recordes continua sendo descartada") {

    const std::string impossivel = R"({
        "versao": 5,
        "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 50, "retomada": 95,
                        "recordeDupla": 80 } ]
    })";

    const Ficha::Lida lida = Ficha::Desserializar(impossivel, Curso());

    CHECK(lida.ok);
    CHECK_FALSE(lida.problemas.empty());
    CHECK(lida.dados.progresso.QuantasRegistradas() == 0);
}

TEST_CASE("Ficha: nota de dupla fora da faixa derruba so o registro de dupla") {

    // A materia inteira nao se perde por causa de um campo opcional estragado.
    const std::string estragado = R"({
        "versao": 5,
        "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70,
                        "recordeDupla": 450 } ]
    })";

    const Ficha::Lida lida = Ficha::Desserializar(estragado, Curso());

    REQUIRE(lida.ok);
    CHECK_FALSE(lida.problemas.empty());
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota == doctest::Approx(70.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).nota == doctest::Approx(0.0f));
}

TEST_CASE("Ficha: parceiro sem recorde de dupla e ignorado") {

    // Sem recorde, o nome seria o de alguem com quem nunca se jogou aquilo.
    const std::string solto = R"({
        "versao": 5,
        "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70,
                        "parceiro": "90112", "quandoDupla": "2026-10-14 15:00:00" } ]
    })";

    const Ficha::Lida lida = Ficha::Desserializar(solto, Curso());

    REQUIRE(lida.ok);
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).parceiro.empty());
}

// Versao 6: os recordes do Dificil.

TEST_CASE("Ficha: os quatro recordes vao e voltam do arquivo") {
    using Dificuldade::Nivel;
    using Modo = Progresso::Modo;

    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(0, 61.0f, Nivel::Normal);
    d.progresso.RegistrarNota(0, 47.5f, Nivel::Dificil);
    d.progresso.RegistrarNotaDeDupla(0, 70.0f, Nivel::Normal, "11111", "2026-11-01 10:00:00");
    d.progresso.RegistrarNotaDeDupla(0, 66.0f, Nivel::Dificil, "22222", "2026-11-02 10:00:00");

    const std::string texto = Ficha::Serializar(d, Curso());
    CHECK(texto.find("\"recordeDificil\": 47.5") != std::string::npos);
    CHECK(texto.find("\"parceiroDificil\": \"22222\"") != std::string::npos);

    const Ficha::Lida lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    const Progresso& p = lida.dados.progresso;
    CHECK(p.Recorde(0, Modo::Solo, Nivel::Normal).nota == doctest::Approx(61.0f));
    CHECK(p.Recorde(0, Modo::Solo, Nivel::Dificil).nota == doctest::Approx(47.5f));
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Normal).parceiro == "11111");
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Dificil).nota == doctest::Approx(66.0f));
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Dificil).parceiro == "22222");
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Dificil).quando == "2026-11-02 10:00:00");

    // E o mesmo texto de novo: gravar o que foi lido nao muda nada.
    CHECK(Ficha::Serializar(lida.dados, Curso()) == texto);
}

TEST_CASE("Ficha: quem nunca jogou no Dificil nao ganha campos do Dificil no arquivo") {
    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(0, 61.0f, Dificuldade::Nivel::Normal);
    CHECK(Ficha::Serializar(d, Curso()).find("Dificil") == std::string::npos);
}

TEST_CASE("Ficha: um save da versao 5 abre com tudo no Normal") {
    using Dificuldade::Nivel;
    using Modo = Progresso::Modo;

    const Ficha::Lida lida = Ficha::Desserializar(R"({
        "versao": 5,
        "matricula": "89384",
        "materias": [
          { "materia": "AAA", "recorde": 72, "retomada": 72,
            "recordeDupla": 80, "parceiro": "90112", "quandoDupla": "2026-10-14 15:00:00" }
        ]
    })", Curso());

    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    const Progresso& p = lida.dados.progresso;
    CHECK(p.Recorde(0, Modo::Solo, Nivel::Normal).nota == doctest::Approx(72.0f));
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Normal).parceiro == "90112");
    CHECK(p.Recorde(0, Modo::Solo, Nivel::Dificil).nota == 0.0f);
    CHECK(p.Recorde(0, Modo::Dupla, Nivel::Dificil).nota == 0.0f);
}

TEST_CASE("Ficha: retomada abaixo so do recorde do Dificil e legitima") {
    const Ficha::Lida lida = Ficha::Desserializar(R"({
        "versao": 6, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 0, "retomada": 58, "recordeDificil": 58 } ]
    })", Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.MelhorNota(0) == doctest::Approx(58.0f));
}

TEST_CASE("Ficha: recorde do Dificil fora da faixa derruba so ele") {
    const Ficha::Lida lida = Ficha::Desserializar(R"({
        "versao": 6, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70, "recordeDificil": 140 } ]
    })", Curso());
    REQUIRE(lida.ok);
    CHECK(Menciona(lida.problemas, "recordeDificil"));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).nota
          == doctest::Approx(70.0f));
    CHECK(lida.dados.progresso.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Dificil).nota == 0.0f);
}

TEST_CASE("Ficha: a contagem do boletim vai e volta, e o save de antes dela le zero") {
    Ficha::Dados original;
    original.matricula = "89384";
    original.progresso.RegistrarNota(0, 40.0f, Dificuldade::Nivel::Normal);
    original.progresso.RegistrarNota(0, 70.0f, Dificuldade::Nivel::Normal);
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"tentativas\": 2") != std::string::npos);
    CHECK(texto.find("\"reprovacoes\": 1") != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.Tentativas(0) == 2);
    CHECK(lida.dados.progresso.Reprovacoes(0) == 1);

    // A versao 6 nao tinha a contagem: le zero, sem reclamar.
    const auto antiga = Ficha::Desserializar(R"({
        "versao": 6, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70 } ]
    })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.problemas.empty());
    CHECK(antiga.dados.progresso.Tentativas(0) == 0);
    CHECK(antiga.dados.progresso.MelhorNota(0) == doctest::Approx(70.0f));
}

TEST_CASE("Ficha: contagem que nao serve vira zero, e a materia fica") {
    const auto negativa = Ficha::Desserializar(R"({
        "versao": 7, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70, "tentativas": -2 } ]
    })", Curso());
    REQUIRE(negativa.ok);
    CHECK(Menciona(negativa.problemas, "tentativas"));
    CHECK(negativa.dados.progresso.Tentativas(0) == 0);
    CHECK(negativa.dados.progresso.MelhorNota(0) == doctest::Approx(70.0f));

    const auto demais = Ficha::Desserializar(R"({
        "versao": 7, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70, "tentativas": 1, "reprovacoes": 3 } ]
    })", Curso());
    REQUIRE(demais.ok);
    CHECK(Menciona(demais.problemas, "reprovacoes"));
    CHECK(demais.dados.progresso.Tentativas(0) == 0);
    CHECK(demais.dados.progresso.Reprovacoes(0) == 0);
}

TEST_CASE("Ficha: a data da primeira aprovacao vai e volta, e o save de antes dela le vazio") {
    Ficha::Dados original;
    original.matricula = "89384";
    original.progresso.RegistrarNota(0, 40.0f, Dificuldade::Nivel::Normal, "2026-09-01 10:00:00");
    original.progresso.RegistrarNota(0, 75.0f, Dificuldade::Nivel::Normal, "2026-09-02 11:00:00");
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"aprovadaEm\": \"2026-09-02 11:00:00\"") != std::string::npos);
    CHECK(texto.find("\"versao\": " + std::to_string(Ficha::kVersaoAtual)) != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.AprovadaEm(0) == "2026-09-02 11:00:00");

    // A versao 7 nao tinha a data: a materia continua aprovada, so sem quando.
    const auto antiga = Ficha::Desserializar(R"({
        "versao": 7, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70 } ]
    })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.problemas.empty());
    CHECK(antiga.dados.progresso.Aprovado(0));
    CHECK(antiga.dados.progresso.AprovadaEm(0).empty());
}

TEST_CASE("Ficha: data de aprovacao numa materia nao aprovada e descartada") {
    const auto lida = Ficha::Desserializar(R"({
        "versao": 8, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 40, "retomada": 40, "aprovadaEm": "2026-09-02 11:00:00" } ]
    })", Curso());
    REQUIRE(lida.ok);
    CHECK(Menciona(lida.problemas, "aprovadaEm"));
    CHECK(lida.dados.progresso.AprovadaEm(0).empty());
    CHECK(lida.dados.progresso.MelhorNota(0) == doctest::Approx(40.0f));
}

TEST_CASE("Ficha: o curriculo de orientacoes vai e volta (versao 9), e a ficha de antes dele le zero") {
    Ficha::Dados original;
    original.matricula = "89384";
    original.progresso.RegistrarNota(0, 75.0f, Dificuldade::Nivel::Normal, "2026-09-02 11:00:00");
    original.progresso.RegistrarOrientacao(0);
    original.progresso.RegistrarOrientacao(0);
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"orientacoes\": 2") != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.Orientacoes(0) == 2);

    // Quem nunca foi orientado nao ganha o campo, e a versao 8 le sem ele.
    Ficha::Dados sem;
    sem.matricula = "89384";
    sem.progresso.RegistrarNota(0, 75.0f, Dificuldade::Nivel::Normal);
    CHECK(Ficha::Serializar(sem, Curso()).find("orientacoes") == std::string::npos);
    const auto antiga = Ficha::Desserializar(R"({
        "versao": 8, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 70, "retomada": 70 } ]
    })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.problemas.empty());
    CHECK(antiga.dados.progresso.Orientacoes(0) == 0);

    // Orientar sem ter passado na materia nao existe: zerado, com aviso.
    const auto errada = Ficha::Desserializar(R"({
        "versao": 9, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 40, "retomada": 40, "orientacoes": 3 } ]
    })", Curso());
    REQUIRE(errada.ok);
    CHECK(Menciona(errada.problemas, "orientacoes"));
    CHECK(errada.dados.progresso.Orientacoes(0) == 0);
}

TEST_CASE("Ficha: as atividades complementares vao e voltam (versao 10), e a ficha de antes delas le vazio") {
    Ficha::Dados original;
    original.matricula = "89384";
    original.progresso.RegistrarNota(0, 75.0f, Dificuldade::Nivel::Normal);
    original.progresso.RegistrarAtividade("virada");
    original.progresso.RegistrarAtividade("fase-limpa@AAA");
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"atividades\": [\"fase-limpa@AAA\", \"virada\"]") != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.Atividades() == original.progresso.Atividades());
    CHECK(lida.dados.progresso.Aprovado(0));

    // Sem atividade o campo nao e escrito, e a versao 9 le sem ele.
    Ficha::Dados sem;
    sem.matricula = "89384";
    CHECK(Ficha::Serializar(sem, Curso()).find("atividades") == std::string::npos);
    const auto antiga = Ficha::Desserializar(R"({ "versao": 9, "matricula": "89384" })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.dados.progresso.Atividades().empty());

    // So o aluno identificado, sem materia nenhuma, ja pode ter atividade; o que nao e texto sai.
    const auto mista = Ficha::Desserializar(
        R"({ "versao": 10, "matricula": "89384", "atividades": ["virada", 7, ""] })", Curso());
    REQUIRE(mista.ok);
    CHECK(Menciona(mista.problemas, "atividade"));
    CHECK(mista.dados.progresso.Atividades() == std::set<std::string>{"virada"});
}

TEST_CASE("Ficha: as reprovacoes seguidas vao e voltam (versao 11), e a ficha de antes delas le zero") {
    Ficha::Dados original;
    original.matricula = "89384";
    original.progresso.RegistrarNota(0, 30.0f, Dificuldade::Nivel::Normal);
    original.progresso.RegistrarNota(0, 45.0f, Dificuldade::Nivel::Normal);
    original.progresso.RegistrarNota(0, 50.0f, Dificuldade::Nivel::Normal);
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"seguidas\": 3") != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.ReprovacoesSeguidas(0) == 3);

    // Aprovar zera, e o campo some.
    original.progresso.RegistrarNota(0, 65.0f, Dificuldade::Nivel::Normal);
    CHECK(Ficha::Serializar(original, Curso()).find("seguidas") == std::string::npos);

    // A versao 10 le sem o campo; e mais seguidas que reprovacoes nao passa.
    const auto antiga = Ficha::Desserializar(R"({
        "versao": 10, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 40, "retomada": 40, "tentativas": 2, "reprovacoes": 2 } ]
    })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.dados.progresso.ReprovacoesSeguidas(0) == 0);
    const auto demais = Ficha::Desserializar(R"({
        "versao": 11, "matricula": "89384",
        "materias": [ { "materia": "AAA", "recorde": 40, "retomada": 40, "tentativas": 2, "reprovacoes": 2, "seguidas": 9 } ]
    })", Curso());
    REQUIRE(demais.ok);
    CHECK(demais.dados.progresso.ReprovacoesSeguidas(0) == 2);
}

TEST_CASE("Ficha: a nota extra dos recordes 100 vai e volta, nos quatro recordes") {
    Ficha::Dados d;
    d.matricula = "89384";
    d.progresso.RegistrarNota(0, 100.0f, Dificuldade::Nivel::Normal, "", 12.5f);
    d.progresso.RegistrarNota(0, 100.0f, Dificuldade::Nivel::Dificil, "", 3.0f);
    d.progresso.RegistrarNotaDeDupla(1, 100.0f, Dificuldade::Nivel::Normal, "12345", "", 7.0f);
    d.progresso.RegistrarNotaDeDupla(1, 100.0f, Dificuldade::Nivel::Dificil, "12345", "", 9.5f);
    const std::string texto = Ficha::Serializar(d, Curso());
    CHECK(texto.find("\"extra\": 12.5") != std::string::npos);
    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    const Progresso& p = lida.dados.progresso;
    CHECK(p.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).extra == doctest::Approx(12.5f));
    CHECK(p.Recorde(0, Progresso::Modo::Solo, Dificuldade::Nivel::Dificil).extra == doctest::Approx(3.0f));
    CHECK(p.Recorde(1, Progresso::Modo::Dupla, Dificuldade::Nivel::Normal).extra == doctest::Approx(7.0f));
    CHECK(p.Recorde(1, Progresso::Modo::Dupla, Dificuldade::Nivel::Dificil).extra == doctest::Approx(9.5f));
}

TEST_CASE("Ficha: a nota extra fora de um 100, ou negativa, e descartada; o save antigo le sem ela") {
    const auto lida = Ficha::Desserializar(R"({ "versao": 12, "matricula": "89384", "materias": [
        { "materia": "AAA", "recorde": 90, "retomada": 90, "extra": 40 },
        { "materia": "BBB", "recorde": 100, "retomada": 100, "extra": -3 },
        { "materia": "CCC", "recorde": 100, "retomada": 100 } ] })", Curso());
    REQUIRE(lida.ok);
    for (const int m : {0, 1, 2}) {
        CAPTURE(m);
        CHECK(lida.dados.progresso.Recorde(m, Progresso::Modo::Solo, Dificuldade::Nivel::Normal).extra == doctest::Approx(0.0f));
    }
}

TEST_CASE("Ficha: o melhor semestre e as mencoes dele vao e voltam (versao 13), e a ficha de antes le sem eles") {
    Ficha::Dados original;
    original.matricula = "89384";
    RecordeDoSemestre::Marca m;
    m.provas = 6;
    m.aprovadas = 6;
    m.cr = 87.5f;
    m.concluido = true;
    m.quando = "2026-12-22 14:30:00";
    m.aprendizados = "arvore,overclock";
    m.sequencia = 2;
    original.progresso.RegistrarSemestre(m);
    original.progresso.RegistrarMencaoDoSemestre("concluido");
    const std::string texto = Ficha::Serializar(original, Curso());
    CHECK(texto.find("\"versao\": 13") != std::string::npos);
    CHECK(texto.find("\"mencoesDoSemestre\": [\"concluido\"]") != std::string::npos);

    const auto lida = Ficha::Desserializar(texto, Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    const auto& sem = lida.dados.progresso.MelhorSemestre();
    REQUIRE(sem.has_value());
    CHECK(sem->provas == 6);
    CHECK(sem->aprovadas == 6);
    CHECK(sem->cr == doctest::Approx(87.5f));
    CHECK(sem->concluido);
    CHECK(sem->quando == "2026-12-22 14:30:00");
    CHECK(sem->aprendizados == "arvore,overclock");
    CHECK(sem->sequencia == 2);
    CHECK(lida.dados.progresso.MencoesDoSemestre() == std::set<std::string>{"concluido"});
    CHECK(texto.find("classesFechadas") == std::string::npos);
    CHECK(texto.find("broche") == std::string::npos);

    // As classes fechadas e o broche ao lado do nome vao e voltam.
    original.progresso.RestaurarClassesFechadas({"raspao", "tiro"});
    original.progresso.AlternarBroche(RecordeDoSemestre::Mencao::Concluido);
    const auto comBroche = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
    REQUIRE(comBroche.ok);
    CHECK(comBroche.problemas.empty());
    CHECK(comBroche.dados.progresso.ClassesFechadas() == std::set<std::string>{"raspao", "tiro"});
    CHECK(comBroche.dados.progresso.Broche() == "concluido");
    // O broche de uma mencao que ele nao tem, e a classe que nao existe, ficam de fora.
    const auto torta = Ficha::Desserializar(
        R"({ "versao": 13, "matricula": "89384", "classesFechadas": ["tiro", "magia", 3], "broche": "estilo" })", Curso());
    REQUIRE(torta.ok);
    CHECK(torta.problemas.size() == 3);
    CHECK(torta.dados.progresso.ClassesFechadas() == std::set<std::string>{"tiro"});
    CHECK(torta.dados.progresso.Broche().empty());

    // Sem semestre os campos nao sao escritos, e a versao 12 le sem eles.
    Ficha::Dados sem12;
    sem12.matricula = "89384";
    CHECK(Ficha::Serializar(sem12, Curso()).find("semestre") == std::string::npos);
    CHECK(Ficha::Serializar(sem12, Curso()).find("Semestre") == std::string::npos);
    const auto antiga = Ficha::Desserializar(R"({ "versao": 12, "matricula": "89384" })", Curso());
    REQUIRE(antiga.ok);
    CHECK(antiga.problemas.empty());
    CHECK_FALSE(antiga.dados.progresso.MelhorSemestre().has_value());
    CHECK(antiga.dados.progresso.MencoesDoSemestre().empty());
}

TEST_CASE("Ficha: as horas complementares e as melhorias vao e voltam, e a ficha de antes le zerada") {
    using HorasDoSemestre::Melhoria;
    Ficha::Dados original;
    original.matricula = "89384";
    HorasDoSemestre::Carteira carteira;
    carteira.horas = 17;
    carteira.niveis.Por(Melhoria::Monitoria, 2);
    carteira.niveis.Por(Melhoria::Veterano, 1);
    original.progresso.RestaurarCarteiraDoSemestre(carteira);

    const auto lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.CarteiraDoSemestre().horas == 17);
    CHECK(HorasDoSemestre::Chaves(lida.dados.progresso.CarteiraDoSemestre().niveis) == "monitoria:2,veterano:1");

    // So horas, sem compra nenhuma, e so compras, sem hora nenhuma, tambem ficam.
    for (const auto& [horas, nivel] : {std::pair{5, 0}, std::pair{0, 3}}) {
        CAPTURE(horas);
        HorasDoSemestre::Carteira uma;
        uma.horas = horas;
        uma.niveis.Por(Melhoria::Bolsa, nivel);
        original.progresso.RestaurarCarteiraDoSemestre(uma);
        const auto volta = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
        CHECK(volta.dados.progresso.CarteiraDoSemestre().horas == horas);
        CHECK(volta.dados.progresso.CarteiraDoSemestre().niveis.De(Melhoria::Bolsa) == nivel);
    }

    const auto antiga = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "semestre": { "provas": 2, "aprovadas": 1, "cr": 51.5 } })", Curso());
    CHECK(antiga.problemas.empty());
    CHECK(antiga.dados.progresso.CarteiraDoSemestre().horas == 0);
    CHECK(antiga.dados.progresso.CarteiraDoSemestre().niveis.Soma() == 0);

    // As fichas de 24/12/2026 diziam com que melhorias o recorde foi feito, para o ranking as marcar: hoje isso
    // nao se le, e o recorde fica.
    const auto marcada = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "semestre": { "provas": 2, "aprovadas": 1, "cr": 51.5, "melhorias": "monitoria:1" } })", Curso());
    CHECK(marcada.problemas.empty());
    REQUIRE(marcada.dados.progresso.MelhorSemestre().has_value());
    CHECK(marcada.dados.progresso.MelhorSemestre()->provas == 2);
}

TEST_CASE("Ficha: o saldo estragado nao leva junto as melhorias, e a que nao existe e descartada") {
    using HorasDoSemestre::Melhoria;
    const auto r = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "horasDoSemestre": { "saldo": -3, "melhorias": "atestado:2,estagio:1,bolsa:7" } })", Curso());
    REQUIRE(r.ok);
    CHECK(Menciona(r.problemas, "\"saldo\""));
    CHECK(Menciona(r.problemas, "estagio:1"));
    CHECK(Menciona(r.problemas, "bolsa:7"));
    CHECK(r.dados.progresso.CarteiraDoSemestre().horas == 0);
    CHECK(HorasDoSemestre::Chaves(r.dados.progresso.CarteiraDoSemestre().niveis) == "atestado:2");

    const auto outra = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384", "horasDoSemestre": 12 })", Curso());
    REQUIRE(outra.ok);
    CHECK(Menciona(outra.problemas, "horasDoSemestre"));
    CHECK(Menciona(Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "horasDoSemestre": { "saldo": 12, "melhorias": 3 } })", Curso()).problemas, "\"melhorias\" deveriam ser um texto"));
    CHECK(outra.dados.progresso.CarteiraDoSemestre().horas == 0);
}

TEST_CASE("Ficha: o melhor semestre em dupla vai e volta com o parceiro, ao lado do de solo") {
    Ficha::Dados original;
    original.matricula = "12345";
    RecordeDoSemestre::Marca aDois;
    aDois.provas = 5;
    aDois.aprovadas = 4;
    aDois.cr = 71.25f;
    aDois.aprendizados = "hlt,ecc";
    aDois.parceiro = "67890";
    aDois.sequencia = 2;
    original.progresso.RegistrarSemestre(aDois, Progresso::Modo::Dupla);

    // So com o de dupla, o de solo nao aparece no arquivo nem na leitura.
    Ficha::Lida lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK_FALSE(lida.dados.progresso.MelhorSemestre().has_value());
    const auto& dupla = lida.dados.progresso.MelhorSemestre(Progresso::Modo::Dupla);
    REQUIRE(dupla.has_value());
    CHECK(dupla->provas == 5);
    CHECK(dupla->aprovadas == 4);
    CHECK(dupla->cr == doctest::Approx(71.25f));
    CHECK(dupla->aprendizados == "hlt,ecc");
    CHECK(dupla->parceiro == "67890");
    CHECK(dupla->sequencia == 2);

    // Com os dois, cada um no lugar dele.
    RecordeDoSemestre::Marca sozinho;
    sozinho.provas = 2;
    sozinho.aprovadas = 1;
    sozinho.cr = 55.0f;
    original.progresso.RegistrarSemestre(sozinho);
    lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
    REQUIRE(lida.dados.progresso.MelhorSemestre().has_value());
    CHECK(lida.dados.progresso.MelhorSemestre()->provas == 2);
    CHECK(lida.dados.progresso.MelhorSemestre()->parceiro.empty());
    CHECK(lida.dados.progresso.MelhorSemestre(Progresso::Modo::Dupla)->provas == 5);

    // O de dupla que nao fecha e descartado, e o motivo diz qual dos dois.
    const Ficha::Lida r = Ficha::Desserializar(R"({ "versao": 13, "matricula": "12345",
        "semestre": { "provas": 2, "aprovadas": 1, "cr": 51.5 },
        "semestreDupla": { "provas": 3, "aprovadas": 4, "cr": 70, "parceiro": "67890" } })", Curso());
    CHECK(Menciona(r.problemas, "semestreDupla"));
    CHECK(r.dados.progresso.MelhorSemestre().has_value());
    CHECK_FALSE(r.dados.progresso.MelhorSemestre(Progresso::Modo::Dupla).has_value());
}

TEST_CASE("Ficha: o semestre que nao fecha e a mencao que nao existe sao descartados, e a ficha fica") {
    const auto r = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "semestre": { "provas": 3, "aprovadas": 4, "cr": 70 },
        "mencoesDoSemestre": ["concluido", "bronze", 7] })", Curso());
    REQUIRE(r.ok);
    CHECK(Menciona(r.problemas, "semestre"));
    CHECK(Menciona(r.problemas, "mencao do semestre"));
    CHECK_FALSE(r.dados.progresso.MelhorSemestre().has_value());
    CHECK(r.dados.progresso.MencoesDoSemestre() == std::set<std::string>{"concluido"});

    // Concluido com reprovada nao aconteceu; CR fora de 0 a 100 tambem nao.
    CHECK_FALSE(Ficha::Desserializar(R"({ "versao": 13, "matricula": "1",
        "semestre": { "provas": 6, "aprovadas": 5, "cr": 70, "concluido": true } })", Curso())
                    .dados.progresso.MelhorSemestre().has_value());
    CHECK_FALSE(Ficha::Desserializar(R"({ "versao": 13, "matricula": "1",
        "semestre": { "provas": 6, "aprovadas": 5, "cr": 170 } })", Curso())
                    .dados.progresso.MelhorSemestre().has_value());
    CHECK_FALSE(Ficha::Desserializar(R"({ "versao": 13, "matricula": "1",
        "semestre": { "provas": 6, "aprovadas": 5, "cr": 70, "sequencia": 0 } })", Curso())
                    .dados.progresso.MelhorSemestre().has_value());
    // O que fecha, sem os opcionais, entra: sem a sequencia, e da primeira.
    const auto minimo = Ficha::Desserializar(R"({ "versao": 13, "matricula": "1",
        "semestre": { "provas": 2, "aprovadas": 1, "cr": 51.5 } })", Curso());
    REQUIRE(minimo.dados.progresso.MelhorSemestre().has_value());
    CHECK_FALSE(minimo.dados.progresso.MelhorSemestre()->concluido);
    CHECK(minimo.dados.progresso.MelhorSemestre()->aprendizados.empty());
    CHECK(minimo.dados.progresso.MelhorSemestre()->sequencia == 1);
}

TEST_CASE("Ficha: os cosmeticos vao e voltam, e o que nao se entende e descartado com o motivo") {
    using Cosmeticos::Lugar;
    Ficha::Dados original;
    original.matricula = "12345";
    CHECK(Ficha::Serializar(original, Curso()).find("cosmeticos") == std::string::npos);

    Cosmeticos::Armario armario;
    armario.Ganhar("pato");
    armario.Ganhar("tela-azul");
    armario.Ganhar("varal");
    armario.Ganhar("barra-de-ouro");
    armario.Usar(Lugar::Cabeca, "pato");
    armario.Usar(Lugar::Moldura, "varal");
    armario.Usar(Lugar::Barra, "barra-de-ouro");
    original.progresso.RestaurarArmario(armario);
    const auto lida = Ficha::Desserializar(Ficha::Serializar(original, Curso()), Curso());
    REQUIRE(lida.ok);
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.progresso.ArmarioDeCosmeticos().Tudo() == armario.Tudo());
    CHECK(lida.dados.progresso.ArmarioDeCosmeticos().Usando(Lugar::Cabeca) == "pato");
    CHECK(lida.dados.progresso.ArmarioDeCosmeticos().Usando(Lugar::Fala).empty());
    CHECK(lida.dados.progresso.ArmarioDeCosmeticos().Usando(Lugar::Moldura) == "varal");
    CHECK(lida.dados.progresso.ArmarioDeCosmeticos().Usando(Lugar::Barra) == "barra-de-ouro");

    const auto r = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384",
        "cosmeticos": { "tem": ["pato", "a\"b", 3], "cabeca": "cone", "mascote": "pato" } })", Curso());
    REQUIRE(r.ok);
    CHECK(r.problemas.size() == 3);
    CHECK(Menciona(r.problemas, "\"cabeca\""));
    CHECK(r.dados.progresso.ArmarioDeCosmeticos().Tudo() == std::set<std::string>{"pato"});
    CHECK(r.dados.progresso.ArmarioDeCosmeticos().Usando(Lugar::Cabeca).empty());

    const auto outra = Ficha::Desserializar(R"({ "versao": 13, "matricula": "89384", "cosmeticos": "pato" })", Curso());
    REQUIRE(outra.ok);
    CHECK(Menciona(outra.problemas, "\"cosmeticos\""));
}
