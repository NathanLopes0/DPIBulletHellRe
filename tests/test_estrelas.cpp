//
// O Ponto Extra no Modo Semestre (requisitos-semestre.md, D16 e 4.8): quem o libera, o bolso, a conta da
// proxima estrela e as regras de cada poder da classe.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Andares.h"
#include "../Source/Curso/Aprendizados/Aprendizados.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Regras/PontoExtra.h"

namespace E = Aprendizados::Estrelas;
using Aprendizados::Id;
using Aprendizados::LerChaves;

namespace {
    /// Os treze da classe, um por materia que da carta.
    std::vector<Id> DaClasse() {
        std::vector<Id> ids;
        for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
            if (d.tipo == Aprendizados::Tipo::PontoExtra && !Aprendizados::Combos::E(d.id)) ids.push_back(d.id);
        }
        return ids;
    }

    std::vector<Semestre::Prova> Provas(const std::size_t quantas) {
        std::vector<Semestre::Prova> provas(quantas);
        for (std::size_t k = 0; k < quantas; ++k) provas[k].materia = static_cast<int>(k);
        return provas;
    }
}

TEST_CASE("Estrelas: sem a classe o bolso e fechado; o primeiro dela, de qualquer materia, o libera") {
    // Nem os quatro de outras classes, nem um combo delas, abrem o bolso.
    const Aprendizados::Caderno semEla = LerChaves("select,indice,rollback,distinct,compilacao");
    for (const Aprendizados::Caderno& c : {Aprendizados::Caderno{}, semEla}) {
        CHECK_FALSE(E::Liberadas(c));
        const PontoExtra::Bolso fechado = E::BolsoDe(c, 3);
        CHECK(fechado.comeca == 0);
        CHECK(fechado.cabem == 0);
        CHECK(fechado.menor == 0);
        CHECK(PontoExtra::MaisUm(fechado, 0) == 0);
    }

    const std::vector<Id> daClasse = DaClasse();
    CHECK(daClasse.size() == 13u);
    for (const Id id : daClasse) {
        CAPTURE(Aprendizados::Da(id).chave);
        CHECK(E::Libera({}, id));
        CHECK(E::Libera(semEla, id));
        Aprendizados::Caderno c = semEla;
        c.Aprender(id);
        CHECK(E::Liberadas(c));
        CHECK(E::BolsoDe(c, 0).comeca >= 1);
        CHECK(E::BolsoDe(c, 0).cabem >= 3);
        // So a primeira libera: a segunda da classe, nao.
        for (const Id outra : daClasse) CHECK_FALSE(E::Libera(c, outra));
    }
    CHECK_FALSE(E::Libera({}, Id::Select));
}

TEST_CASE("Estrelas: o bolso liberado e o de sempre, menos para quem o muda") {
    const PontoExtra::Bolso deSempre;
    const PontoExtra::Bolso dma = E::BolsoDe(LerChaves("dma"), 3);
    CHECK(dma.comeca == deSempre.comeca);
    CHECK(dma.cabem == deSempre.cabem);
    CHECK(dma.menor == deSempre.menor);

    // O vetor dinamico: comeca com duas, e cabem seis.
    CHECK(E::BolsoDe(LerChaves("realloc"), 0).comeca == 2);
    CHECK(E::BolsoDe(LerChaves("realloc"), 0).cabem == 6);
    // O localStorage: as que sobraram, e mais a de sempre, ate encher; dever nao se salva.
    CHECK(E::BolsoDe(LerChaves("localstorage"), 0).comeca == 1);
    CHECK(E::BolsoDe(LerChaves("localstorage"), 1).comeca == 2);
    CHECK(E::BolsoDe(LerChaves("localstorage"), 3).comeca == 3);
    CHECK(E::BolsoDe(LerChaves("localstorage"), -1).comeca == 1);
    // Os dois juntos: seis casas para guardar, e as duas do vetor no comeco.
    CHECK(E::BolsoDe(LerChaves("localstorage,realloc"), 3).comeca == 5);
    CHECK(E::BolsoDe(LerChaves("localstorage,realloc"), 6).comeca == 6);
    // O overcommit deixa dever uma.
    CHECK(E::BolsoDe(LerChaves("overcommit"), 0).menor == -1);
}

TEST_CASE("Estrelas: a conta fecha uma estrela a cada tantos acertos, e o acerto que vale mais a adianta") {
    constexpr int kMenos = PontoExtra::kAcertosParaCair - PontoExtra::kFolgaDaQueda;
    constexpr int kMais = PontoExtra::kAcertosParaCair + PontoExtra::kFolgaDaQueda;
    const auto cairam = [](E::Conta conta, const float porAcerto, const int acertos) {
        int n = 0;
        for (int k = 0; k < acertos; ++k) n += conta.Somar(porAcerto);
        return n;
    };
    for (const std::uint32_t semente : {1u, 7u, 4242u}) {
        CAPTURE(semente);
        // A distancia entre duas estrelas fica na folga sorteada, e a barra vai de 0 a 1 sem passar.
        E::Conta conta(semente);
        int desde = 0;
        int estrelas = 0;
        for (int k = 0; k < 2000; ++k) {
            ++desde;
            if (conta.Somar(1.0f) > 0) {
                CHECK(desde >= kMenos);
                CHECK(desde <= kMais);
                desde = 0;
                ++estrelas;
            }
            CHECK(conta.Fracao() >= 0.0f);
            CHECK(conta.Fracao() < 1.0f);
        }
        CHECK(estrelas >= 2000 / kMais);
        // A mesma semente, a mesma conta.
        CHECK(cairam(E::Conta(semente), 1.0f, 1000) == cairam(E::Conta(semente), 1.0f, 1000));
        // Com o overflow, o dobro de estrelas para os mesmos acertos.
        const int normal = cairam(E::Conta(semente), 1.0f, 8000);
        const int comCombo = cairam(E::Conta(semente), Aprendizados::Overflow::kVezes, 8000);
        CHECK(static_cast<float>(comCombo) ==
              doctest::Approx(Aprendizados::Overflow::kVezes * static_cast<float>(normal)).epsilon(0.05));
    }
    // De uma vez so, o tanto de varias: fecha todas (a recompensa grande do reforco).
    CHECK(E::Conta(1u).Somar(static_cast<float>(3 * kMais)) >= 3);
    // Menos que nada nao tira da conta.
    E::Conta conta(1u);
    conta.Somar(10.0f);
    const float antes = conta.Fracao();
    CHECK(conta.Somar(-50.0f) == 0);
    CHECK(conta.Fracao() == antes);
}

TEST_CASE("Estrelas: a INF 213, a INF 321 e a INF 425 - o realloc, o getItem e a reposicao") {
    // O vetor nasce com tres casas, dobra na quarta estrela, e nao encolhe mais.
    namespace V = Aprendizados::VetorDinamico;
    CHECK(V::Casas(0, 0) == 3);
    CHECK(V::Casas(3, 3) == 3);
    CHECK(V::Casas(3, 4) == 6);
    CHECK(V::Casas(6, 0) == 6);
    CHECK(V::Casas(6, 9) == V::kMaximo);

    namespace L = Aprendizados::LocalStorage;
    CHECK(L::Ler(2, 1, 6) == 3);
    CHECK(L::Ler(9, 1, 6) == 6);
    CHECK(L::Ler(-2, 1, 3) == 1);

    // O primeiro gasto volta, e depois um a cada quatro.
    namespace B = Aprendizados::Bootstrap;
    std::vector<int> voltam;
    for (int n = 0; n < 8; ++n) {
        if (B::Volta(n)) voltam.push_back(n);
    }
    CHECK(voltam == std::vector<int>{0, 4});
    CHECK_FALSE(B::Volta(-3));
}

TEST_CASE("Estrelas: a INF 250 - a estrela do DMA faz a curva, chega no aluno e nao da voltas nele") {
    namespace D = Aprendizados::Dma;
    const Vector2 aluno(400.0f, 600.0f);
    constexpr float kQuadro = 0.016f;
    // Do alto, dos lados e de baixo dele, saindo com o pulo de quando nasce.
    for (const Vector2 comeco : {Vector2(400.0f, 100.0f), Vector2(60.0f, 200.0f), Vector2(780.0f, 580.0f),
                                 Vector2(420.0f, 700.0f), Vector2(410.0f, 480.0f)}) {
        CAPTURE(comeco.x);
        CAPTURE(comeco.y);
        Vector2 onde = comeco;
        Vector2 v(0.0f, -PontoExtra::kPuloDaEstrela);
        const float reto = (aluno - comeco).Length() / D::kRapidez;
        float t = 0.0f;
        while ((aluno - onde).Length() > 12.0f && t < 5.0f) {
            const Vector2 antes = v;
            v = D::Transferir(onde, v, aluno, kQuadro);
            CHECK(v.Length() <= D::kRapidez * 1.001f);
            // Longe, vira aos poucos.
            if ((aluno - onde).Length() > D::kPerto) CHECK((v - antes).Length() <= D::kVira * kQuadro * 1.001f);
            onde = onde + v * kQuadro;
            t += kQuadro;
        }
        // Chega, e pouco depois do que levaria em linha reta.
        CHECK((aluno - onde).Length() <= 12.0f);
        CHECK(t <= reto + 0.6f);
    }
    CHECK(D::Transferir(aluno, Vector2(100.0f, 0.0f), aluno, kQuadro).Length() == 0.0f);
    // De perto, vai reto, mesmo passando de lado por ele.
    const Vector2 reta = D::Transferir(Vector2(500.0f, 600.0f), Vector2(0.0f, D::kRapidez), aluno, kQuadro);
    CHECK(reta.x == doctest::Approx(-D::kRapidez));
    CHECK(reta.y == doctest::Approx(0.0f));
}

TEST_CASE("Estrelas: a INF 331, a INF 332 e a INF 340 - a palavra bombeada, a mochila e o leque") {
    namespace P = Aprendizados::Bombeamento;
    CHECK(P::Palavra(1) == "uvwxy");
    CHECK(P::Palavra(2) == "uvvwxxy");
    CHECK(P::Palavra(3) == "uvvvwxxxy");
    CHECK(P::Palavra(0) == "uwy");
    CHECK(P::Sairam(0.0f) == 0);
    CHECK(P::Sairam(P::kEntre - 0.01f) == 0);
    CHECK(P::Sairam(P::kEntre) == 1);
    CHECK(P::Sairam(10.0f * P::kEntre) == P::kVezes);

    namespace M = Aprendizados::Mochila;
    const Vector2 aluno(400.0f, 600.0f);
    // Do mais perto ao mais longe, e so os que cabem.
    CHECK(M::Encher(aluno, {Vector2(400.0f, 100.0f), Vector2(410.0f, 600.0f), Vector2(400.0f, 500.0f)}) ==
          std::vector<std::size_t>{1, 2, 0});
    std::vector<Vector2> muitos;
    for (int k = 0; k < 40; ++k) muitos.push_back(Vector2(400.0f, 600.0f - 10.0f * static_cast<float>(40 - k)));
    const std::vector<std::size_t> dentro = M::Encher(aluno, muitos);
    CHECK(dentro.size() == static_cast<std::size_t>(M::kCabem));
    CHECK(dentro.front() == 39u);
    CHECK(std::is_sorted(dentro.rbegin(), dentro.rend()));
    CHECK(M::Encher(aluno, {}).empty());

    // As duas a mais abrem do mesmo tanto para cada lado, sem mudar de rapidez.
    namespace S = Aprendizados::Sobrecarga;
    const auto [a, b] = S::Leque(Vector2(0.0f, -1.0f));
    CHECK(a.Length() == doctest::Approx(1.0f));
    CHECK(b.Length() == doctest::Approx(1.0f));
    CHECK(a.x == doctest::Approx(-b.x));
    CHECK(std::fabs(a.x) == doctest::Approx(std::sin(S::kGraus * Math::Pi / 180.0f)));
    CHECK(a.y < -0.9f);
    // O leque dura pelo menos o tempo em que o tiro ficaria travado.
    CHECK(S::kDuracao >= PontoExtra::kSobrecarga);
}

TEST_CASE("Estrelas: a INF 110, a INF 310 e a INF 420 - o acumulador, o produtor e a recompensa") {
    // O primeiro gasto vale o de sempre; cada um depois, mais, ate o dobro.
    namespace A = Aprendizados::Acumulador;
    CHECK(A::AMais(0) == 0);
    CHECK(A::AMais(1) == A::kPasso);
    for (int n = 0; n < 20; ++n) CHECK(A::AMais(n + 1) >= A::AMais(n));
    CHECK(A::AMais(100) == A::kTeto);
    CHECK(PontoExtra::TirosNaSobrecarga() + A::kTeto == 2 * PontoExtra::TirosNaSobrecarga());

    // O produtor corre com o bolso vazio - e devendo -, e com ele cheio segura uma so.
    namespace P = Aprendizados::Produtor;
    CHECK(P::AMais(0) == P::kAMais);
    CHECK(P::AMais(-1) == P::kAMais);
    CHECK(P::AMais(1) == 0.0f);
    CHECK(P::Segura(3, 3, 0));
    CHECK_FALSE(P::Segura(3, 3, 1));
    CHECK_FALSE(P::Segura(2, 3, 0));

    namespace R = Aprendizados::Reforco;
    CHECK(R::Recompensa(0) == 0);
    CHECK(R::Recompensa(21) == 10);
    CHECK(R::Recompensa(500) == R::kTeto);
}

TEST_CASE("Estrelas: um gasto nao paga o seguinte - a sobrecarga nao conta, e a recompensa e a reposicao sao pouco") {
    // Enquanto dura a sobrecarga do gasto, os acertos no professor nao contam.
    E::Conta conta(1u);
    CHECK(conta.Contando());
    conta.Gastou();
    CHECK_FALSE(conta.Contando());
    conta.Andar(PontoExtra::kSobrecarga - 0.01f);
    CHECK_FALSE(conta.Contando());
    // Outro gasto no meio dela recomeca a espera.
    conta.Gastou();
    conta.Andar(PontoExtra::kSobrecarga - 0.01f);
    CHECK_FALSE(conta.Contando());
    conta.Andar(0.02f);
    CHECK(conta.Contando());
    conta.Andar(1.0f);
    CHECK(conta.Contando());
    // Com o leque, a espera e a dele, e a de sempre, que vem depois no mesmo gasto, nao a encurta.
    conta.Gastou(Aprendizados::Sobrecarga::kDuracao);
    conta.Gastou();
    conta.Andar(Aprendizados::Sobrecarga::kDuracao - 0.01f);
    CHECK_FALSE(conta.Contando());
    conta.Andar(0.02f);
    CHECK(conta.Contando());
    // O que os poderes devolvem de cada gasto, juntos: pouco mais de meia estrela, na conta mais curta. O resto
    // tem de sair do professor, acerto a acerto.
    const float recompensa = static_cast<float>(Aprendizados::Reforco::kTeto) /
                             static_cast<float>(PontoExtra::kAcertosParaCair - PontoExtra::kFolgaDaQueda);
    const float reposicao = 1.0f / static_cast<float>(Aprendizados::Bootstrap::kACada);
    CHECK(recompensa + reposicao < 0.6f);
}

TEST_CASE("Estrelas: o que o gasto limpa cresce com o que cada poder conta") {
    // O trigger: quanto mais estrelas no bolso, mais longe - e devendo, o minimo. O bolso inteiro do vetor
    // dinamico conta, e o de sempre para na metade.
    namespace T = Aprendizados::Trigger;
    CHECK(T::Onda(-1) == T::kOnda);
    CHECK(T::Onda(1) == doctest::Approx(150.0f));
    CHECK(T::Onda(Aprendizados::VetorDinamico::kMaximo) == doctest::Approx(400.0f));
    CHECK(T::Onda(99) == T::Onda(Aprendizados::VetorDinamico::kMaximo));
    CHECK(T::Onda(Aprendizados::VetorDinamico::kMaximo) > T::Onda(PontoExtra::Bolso{}.cabem));

    // O acumulador para de crescer junto com a nota.
    namespace A = Aprendizados::Acumulador;
    CHECK(A::Onda(0) == A::kOnda);
    CHECK(A::Onda(1) == doctest::Approx(180.0f));
    CHECK(A::Onda(50) == doctest::Approx(380.0f));

    namespace R = Aprendizados::Reforco;
    CHECK(R::Onda(R::Recompensa(0)) == R::kOnda);
    CHECK(R::Onda(R::kTeto) == doctest::Approx(320.0f));

    // O DMA: a faixa entre os dois, e nada alem das pontas.
    namespace D = Aprendizados::Dma;
    const Vector2 aluno(400.0f, 600.0f);
    const Vector2 professor(400.0f, 100.0f);
    CHECK(D::NoBarramento(Vector2(400.0f + D::kMeiaFaixa - 1.0f, 350.0f), aluno, professor));
    CHECK_FALSE(D::NoBarramento(Vector2(400.0f + D::kMeiaFaixa + 1.0f, 350.0f), aluno, professor));
    CHECK_FALSE(D::NoBarramento(Vector2(400.0f, 600.0f + D::kMeiaFaixa + 1.0f), aluno, professor));
    CHECK(D::NoBarramento(aluno, aluno, aluno));

    // A amostra do bootstrap e metade; o OOM killer leva mais que a mochila.
    int naAmostra = 0;
    for (std::size_t i = 0; i < 40; ++i) naAmostra += Aprendizados::Bootstrap::NaAmostra(i) ? 1 : 0;
    CHECK(naAmostra == 20);
    CHECK(Aprendizados::Mochila::Encher(aluno, std::vector<Vector2>(40, professor), Aprendizados::Overcommit::kMata).size() == 16u);
}

TEST_CASE("Estrelas: a INF 221 - as etapas da entrega, e a estrela nasce dentro do campo") {
    namespace N = Aprendizados::EntregaContinua;
    CHECK(N::EtapaEm(0.0f) == 0);
    CHECK(N::EtapaEm(N::kEntre * 0.34f) == 1);
    CHECK(N::EtapaEm(N::kEntre * 0.99f) == 2);
    CHECK(N::EtapaEm(N::kEntre * 3.0f) == N::kEtapas - 1);
    CHECK(std::string(N::Etapa(0)) == "build");
    CHECK(std::string(N::Etapa(N::kEtapas - 1)) == "deploy");
    for (const float x : {60.0f, 300.0f, 440.0f, 460.0f, 700.0f, 840.0f}) {
        CAPTURE(x);
        const Vector2 lugar = N::Lugar(Vector2(x, 600.0f), 50.0f, 850.0f);
        CHECK(lugar.x > 50.0f);
        CHECK(lugar.x < 850.0f);
        CHECK(std::fabs(lugar.x - x) == doctest::Approx(N::kAoLado));
        CHECK(lugar.y < 600.0f);
    }
}

TEST_CASE("Estrelas: as que sobram numa prova so vao para a proxima com o localStorage") {
    Semestre::Andamento a(Provas(4));
    // Antes da primeira carta da classe, a prova comeca com o bolso fechado.
    CHECK(a.BolsoDe().cabem == 0);
    a.Registrar(75.0f);
    a.Escolher(Id::Trigger);
    CHECK(a.BolsoDe().comeca == 1);
    CHECK(a.BolsoDe().cabem == 3);
    a.GuardarEstrelas(3);
    CHECK(a.BolsoDe().comeca == 1);
    a.Registrar(75.0f);
    a.Escolher(Id::LocalStorage);
    // O que sobrou da prova em que ele foi aprendido ja vale para a seguinte.
    CHECK(a.BolsoDe().comeca == 3);
    a.GuardarEstrelas(-1);
    CHECK(a.BolsoDe().comeca == 1);

    // Na dupla, cada um tem o bolso dele.
    Semestre::Andamento dupla(Provas(4), std::vector<Aprendizados::Caderno>{LerChaves("localstorage"), {}});
    dupla.GuardarEstrelas(1, 0);
    dupla.GuardarEstrelas(2, 1);
    dupla.GuardarEstrelas(2, 5);   // aluno que nao ha: nada
    CHECK(dupla.BolsoDe(0).comeca == 2);
    CHECK(dupla.BolsoDe(1).cabem == 0);
}

TEST_CASE("Estrelas: os desenhos em cima do aluno nao se cobrem, e os carimbos vao acima de todos") {
    Aprendizados::Andares andares(38.0f);
    CHECK(andares.Topo() == doctest::Approx(38.0f));
    const int leque = andares.Reservar(26.0f, false);
    CHECK(andares.Pe(leque) == doctest::Approx(38.0f));
    // O que fica a luta toda mora perto do aluno, mesmo escolhido depois.
    const int urna = andares.Reservar(14.0f, true);
    const int parcelas = andares.Reservar(36.0f, false);
    const int etapas = andares.Reservar(30.0f, true);
    CHECK(andares.Pe(urna) == doctest::Approx(38.0f));
    CHECK(andares.Pe(etapas) == doctest::Approx(52.0f));
    CHECK(andares.Pe(leque) == doctest::Approx(82.0f));
    CHECK(andares.Pe(parcelas) == doctest::Approx(108.0f));
    CHECK(andares.Topo() == doctest::Approx(144.0f));

    // Os carimbos do mesmo gasto, um por linha; a linha de quem ja sumiu fica livre.
    CHECK(andares.Linha(10.0f, 0.8f) == 0);
    CHECK(andares.Linha(10.0f, 0.8f) == 1);
    CHECK(andares.Linha(10.5f, 0.8f) == 2);
    CHECK(andares.Linha(11.0f, 0.8f) == 0);
    CHECK(andares.Linha(11.2f, 0.8f) == 1);

    // O nome da conexao vai acima da linha mais alta que ainda se le, com uma livre no meio ou nao.
    CHECK(andares.Linhas(11.25f) == 3);
    CHECK(andares.Linhas(11.5f) == 2);
    CHECK(andares.Linhas(11.9f) == 2);   // a de baixo ja sumiu, a de cima nao
    CHECK(andares.Linhas(12.1f) == 0);
    CHECK(Aprendizados::Andares(38.0f).Linhas(0.0f) == 0);
}

TEST_CASE("Andares: o que solta Duvidas fica colado no aluno, e ninguem fica por cima do que nao sai do lugar") {
    // O vetor dinamico entrou antes da fita da maquina de Turing: ela vem antes assim mesmo, e os dois nao se tocam.
    Aprendizados::Andares andares(38.0f);
    const int vetor = andares.Reservar(20.0f, true);
    const int leque = andares.Reservar(26.0f, false);
    const int fita = andares.Colar(30.0f);
    CHECK(andares.Pe(fita) == doctest::Approx(38.0f));
    CHECK(andares.Pe(vetor) == doctest::Approx(68.0f));
    CHECK(andares.Pe(leque) == doctest::Approx(88.0f));
    CHECK(andares.Topo() == doctest::Approx(114.0f));

    // Os nos da lista e as estrelas do bolso nao saem do lugar: os andares todos sobem para depois deles.
    andares.Livrar(64.0f);
    CHECK(andares.Pe(fita) == doctest::Approx(64.0f));
    CHECK(andares.Topo() == doctest::Approx(140.0f));
    // O que vai menos longe nao os traz de volta.
    andares.Livrar(50.0f);
    CHECK(andares.Pe(fita) == doctest::Approx(64.0f));
}
