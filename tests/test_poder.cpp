//
// O poder do orientador no TCC: o "especial" da materia que ele da.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

#include "../Source/Interface/Hud.h"
#include "../Source/Regras/Poder.h"

using namespace Poder;

TEST_CASE("Poder: cada orientador tem um poder dele, e quem nao e professor nao tem") {
    const Golpe::Materia todas[] = {Golpe::Materia::Andre, Golpe::Materia::Salles, Golpe::Materia::Ricardo,
                                    Golpe::Materia::Thiago, Golpe::Materia::Luizinho, Golpe::Materia::Vladimir,
                                    Golpe::Materia::Julio, Golpe::Materia::MariaLucia, Golpe::Materia::Lucas,
                                    Golpe::Materia::Vitor, Golpe::Materia::Arroyo, Golpe::Materia::Goulart,
                                    Golpe::Materia::Daniel, Golpe::Materia::Michel, Golpe::Materia::Sabrina,
                                    Golpe::Materia::Ferreira, Golpe::Materia::Mauro};
    std::set<int> tipos;
    std::set<std::string> nomes;
    std::set<int> quadros;
    int atacam = 0;
    for (const Golpe::Materia m : todas) {
        const Descricao d = Da(m);
        CAPTURE(d.nome);
        CHECK(d.tipo != Tipo::Nenhum);
        CHECK_FALSE(d.nome.empty());
        CHECK_FALSE(d.efeito.empty());
        CHECK(d.duracao >= 0.0f);
        tipos.insert(static_cast<int>(d.tipo));
        nomes.insert(d.nome);
        quadros.insert(QuadroDaMateria(m));
        if (Ataca(d.tipo)) ++atacam;
    }
    CHECK(tipos.size() == 17u);    // dezessete orientadores, dezessete poderes diferentes
    CHECK(nomes.size() == 17u);
    CHECK(quadros.size() == 17u);
    // Ha dos dois jeitos: os que atacam e os que defendem.
    CHECK(atacam >= 3);
    CHECK(atacam <= 7);
    CHECK(Da(Golpe::Materia::Generico).tipo == Tipo::Nenhum);
    CHECK(QuadroDaMateria(Golpe::Materia::Generico) == -1);
    CHECK(QuadroDaMateria(Golpe::Materia::Andre) == 3);
    CHECK(QuadroDaMateria(Golpe::Materia::Vitor) == 12);
    CHECK(QuadroDaMateria(Golpe::Materia::Arroyo) == kQuadroDoArroyo);   // no fim da folha
    CHECK(QuadroDaMateria(Golpe::Materia::Goulart) == kQuadroDoGoulart);
    CHECK(QuadroDaMateria(Golpe::Materia::Daniel) == kQuadroDoDaniel);
    CHECK(QuadroDaMateria(Golpe::Materia::Michel) == kQuadroDoMichel);
    CHECK(QuadroDaMateria(Golpe::Materia::Sabrina) == kQuadroDaSabrina);
    CHECK(QuadroDaMateria(Golpe::Materia::Ferreira) == kQuadroDoFerreira);
    CHECK(QuadroDaMateria(Golpe::Materia::Mauro) == kQuadroDoMauro);
}

TEST_CASE("Poder: as balas de caramelo do Mauro - os tiros perto viram balas, e elas vem para o aluno") {
    const Descricao d = Da(Golpe::Materia::Mauro);
    CHECK(d.tipo == Tipo::Caramelos);
    CHECK_FALSE(Ataca(Tipo::Caramelos));   // sai assim que fica pronto: limpa o que esta em volta
    CHECK(d.raio == doctest::Approx(kAlcanceDosCaramelos));
    // So os de perto, do mais perto ao mais longe.
    const Vector2 aluno(500.0f, 600.0f);
    CHECK(ViramCaramelos({}, aluno).empty());
    const std::vector<Vector2> tiros = {Vector2(500.0f, 400.0f), Vector2(500.0f, 100.0f), Vector2(510.0f, 600.0f)};
    CHECK(ViramCaramelos(tiros, aluno) == std::vector<int>{2, 0});
    // E no maximo kCaramelos.
    const std::vector<Vector2> muitos(static_cast<size_t>(kCaramelos) + 20, Vector2(500.0f, 550.0f));
    CHECK(ViramCaramelos(muitos, aluno).size() == static_cast<size_t>(kCaramelos));
    // Longe, a bala so cai; perto, vem para o aluno e nao passa dele.
    const Vector2 longe(500.0f, 300.0f);
    CHECK(AndaOCaramelo(longe, aluno, 1.0f).y == doctest::Approx(300.0f + kQuedaDosCaramelos));
    CHECK(AndaOCaramelo(longe, aluno, 1.0f).x == doctest::Approx(500.0f));
    Vector2 bala(500.0f + kPuxaoDosCaramelos - 1.0f, 600.0f);
    for (int k = 0; k < 60; ++k) bala = AndaOCaramelo(bala, aluno, 1.0f / 60.0f);
    CHECK((bala - aluno).Length() == doctest::Approx(0.0f));
}

TEST_CASE("Poder: o modo deus do Lucas Ferreira - invencivel, e raios que apagam o tiro mais perto") {
    const Descricao d = Da(Golpe::Materia::Ferreira);
    CHECK(d.tipo == Tipo::ModoDeus);
    CHECK_FALSE(Ataca(Tipo::ModoDeus));   // sai assim que fica pronto: nao espera o escudo do Hugo
    CHECK(d.duracao == doctest::Approx(kDuracaoDoModoDeus));
    CHECK(d.intervalo == doctest::Approx(kEntreRaios));
    CHECK(d.tiros == RaiosDoModoDeus());
    // Ele trivializa o TCC: dura mais que qualquer outro poder.
    for (const Golpe::Materia m : {Golpe::Materia::Andre, Golpe::Materia::Salles, Golpe::Materia::Thiago,
                                   Golpe::Materia::Julio, Golpe::Materia::Vitor, Golpe::Materia::Goulart,
                                   Golpe::Materia::Michel, Golpe::Materia::Sabrina}) {
        CHECK(Da(m).duracao < d.duracao);
    }
    // Os raios: o primeiro na hora, um a cada kEntreRaios, e nenhum depois do fim - muitos, e a nota
    // que eles pagam juntos vai bem longe.
    CHECK(RaiosAte(-0.1f) == 0);
    CHECK(RaiosAte(0.0f) == 1);
    CHECK(RaiosAte(kEntreRaios * 0.99f) == 1);
    CHECK(RaiosAte(kEntreRaios * 1.01f) == 2);
    CHECK(RaiosAte(kDuracaoDoModoDeus + 5.0f) == RaiosDoModoDeus());
    CHECK(RaiosDoModoDeus() >= 250);
    CHECK(static_cast<float>(RaiosDoModoDeus()) * kNotaPorRaio >= 60.0f);
    CHECK(kVidaDoRaio > kEntreRaios);   // sempre ha raio aceso: o efeito nao pisca
    // O mais perto, de verdade, e -1 sem nenhum.
    const Vector2 aluno(600.0f, 700.0f);
    CHECK(MaisPerto({}, aluno) == -1);
    CHECK(MaisPerto({Vector2(600.0f, 100.0f), Vector2(640.0f, 690.0f), Vector2(100.0f, 700.0f)}, aluno) == 1);
    // O acerto nao carrega o modo deus em curso; os outros poderes continuam como eram.
    CHECK_FALSE(CarregaDuranteOPoder(Tipo::ModoDeus));
    CHECK(CarregaDuranteOPoder(Tipo::Helice));
    CHECK(CarregaDuranteOPoder(Tipo::Pilha));
    // A previa: a borda acende, e o raio sai do aluno ate uma gota, que se apaga.
    const Quadro antes = Previa(Tipo::ModoDeus, 0.2f);
    CHECK(antes.tracos.empty());
    const Quadro q = Previa(Tipo::ModoDeus, 2.0f);
    CHECK(q.tracos.size() >= 4);
    bool raio = false;
    for (const Traco& tr : q.tracos) raio = raio || (tr.x0 == doctest::Approx(0.5f) && tr.y0 > 0.8f);
    CHECK(raio);
    bool apagada = false;
    for (const Ponto& p : q.pontos) apagada = apagada || p.marca == Marca::Apagado;
    CHECK(apagada);
}

TEST_CASE("Hud: o arco-iris do modo deus da a volta e repete") {
    const Hud::Rgb vermelho = Hud::ArcoIris(0.0f);
    CHECK(vermelho.r == 255);
    CHECK(vermelho.g < 100);
    CHECK(vermelho.b < 100);
    const Hud::Rgb verde = Hud::ArcoIris(1.0f / 3.0f);
    CHECK(verde.g == 255);
    CHECK(verde.r < 100);
    const Hud::Rgb azul = Hud::ArcoIris(2.0f / 3.0f);
    CHECK(azul.b == 255);
    CHECK(azul.g < 100);
    const Hud::Rgb deNovo = Hud::ArcoIris(1.0f);
    CHECK(deNovo.r == vermelho.r);
    CHECK(deNovo.g == vermelho.g);
    CHECK(Hud::ArcoIris(-0.25f).b == Hud::ArcoIris(0.75f).b);
}

TEST_CASE("Poder: a dupla helice da Sabrina sobe girando, as fitas em lados opostos, A-T e C-G") {
    const Descricao d = Da(Golpe::Materia::Sabrina);
    CHECK(d.tipo == Tipo::Helice);
    CHECK(Ataca(Tipo::Helice));
    CHECK(d.duracao == doctest::Approx(kDuracaoDaHelice));
    CHECK(d.intervalo == doctest::Approx(kEntrePares));
    CHECK(d.tiros >= 2 * static_cast<int>(kDuracaoDaHelice / kEntrePares));
    for (float idade = 0.0f; idade < 2.0f; idade += 0.07f) {
        const NaHelice a = Base(0, idade), b = Base(1, idade);
        // As duas fitas sempre em lados opostos: uma na frente, a outra atras.
        CHECK(a.dx + b.dx == doctest::Approx(0.0f).epsilon(1e-3));
        CHECK(a.frente + b.frente == doctest::Approx(0.0f).epsilon(1e-3));
        CHECK(std::fabs(a.dx) <= kRaioDaHelice + 1e-3f);
        CHECK(std::fabs(a.frente) <= 1.0f + 1e-4f);
        // Uma volta inteira depois, no mesmo lugar.
        CHECK(Base(0, idade + kVoltaDaHelice).dx == doctest::Approx(a.dx).epsilon(1e-3));
    }
    CHECK(Base(0, 0.0f).frente == doctest::Approx(1.0f));   // a fita 0 sai na frente
    CHECK(Base(0, kVoltaDaHelice / 4.0f).dx == doctest::Approx(kRaioDaHelice));
    // Os pares: A-T e C-G, e o par do par e a base.
    CHECK(LetraDaBase(Par(0)) == 'T');
    CHECK(LetraDaBase(Par(2)) == 'G');
    for (int b = 0; b < 4; ++b) CHECK(Par(Par(b)) == b);
    CHECK(Par(7) == -1);
    std::string gene;
    for (int k = 0; k < 10; ++k) gene += LetraDaBase(BaseDoGene(k));
    CHECK(gene == "ATGGATTACA");
    CHECK(BaseDoGene(-1) >= 0);
    // A previa: a helice cresce, com a ligacao de cada par, e varre a chuva do Hugo.
    const Quadro cedo = Previa(Tipo::Helice, 0.5f), tarde = Previa(Tipo::Helice, 2.2f);
    auto seus = [](const Quadro& q) {
        size_t n = 0;
        for (const Ponto& p : q.pontos) n += p.marca == Marca::TiroSeu ? 1 : 0;
        return n;
    };
    CHECK(seus(tarde) > seus(cedo));
    CHECK(seus(tarde) % 2 == 0);
    CHECK(tarde.tracos.size() * 2 == seus(tarde));
}

TEST_CASE("Poder: a camera escura do Michel devolve, de cabeca para baixo, o tiro que cruza a parede") {
    CHECK(Da(Golpe::Materia::Michel).tipo == Tipo::CameraEscura);
    CHECK_FALSE(Ataca(Tipo::CameraEscura));
    CHECK(Da(Golpe::Materia::Michel).raio == doctest::Approx(kDistanciaDaParede));
    // So o que desce e acabou de passar da parede.
    CHECK(CruzouAParede(505.0f, 200.0f, 500.0f));
    CHECK_FALSE(CruzouAParede(495.0f, 200.0f, 500.0f));                     // ainda acima
    CHECK_FALSE(CruzouAParede(505.0f, -200.0f, 500.0f));                    // subindo
    CHECK_FALSE(CruzouAParede(500.0f + kFaixaDaParede + 1.0f, 200.0f, 500.0f));  // ja passou faz tempo
    // O espelho no furo: o da esquerda sai a direita, e o de baixo sai em cima.
    const Vector2 furo(300.0f, 500.0f);
    const Vector2 p = PeloFuro(Vector2(280.0f, 510.0f), furo);
    CHECK(p.x == doctest::Approx(320.0f));
    CHECK(p.y == doctest::Approx(490.0f));
    CHECK((PeloFuro(PeloFuro(Vector2(17.0f, 42.0f), furo), furo) - Vector2(17.0f, 42.0f)).Length() < 1e-3f);
}

TEST_CASE("Poder: as k-medias do Daniel juntam os tiros em quatro grupos, um tiro por centroide") {
    // Quatro nuvens de tiros: cada uma vira um grupo, e o centroide fica no meio dela.
    std::vector<Vector2> tiros;
    for (const Vector2 c : {Vector2(100.0f, 100.0f), Vector2(500.0f, 100.0f), Vector2(100.0f, 400.0f), Vector2(500.0f, 400.0f)}) {
        for (const Vector2 d : {Vector2(-8.0f, 0.0f), Vector2(8.0f, 0.0f), Vector2(0.0f, -8.0f), Vector2(0.0f, 8.0f)}) {
            tiros.push_back(c + d);
        }
    }
    std::vector<int> grupos;
    const std::vector<Vector2> centros = KMedias(tiros, kGruposDasKMedias, grupos);
    REQUIRE(centros.size() == 4u);
    REQUIRE(grupos.size() == tiros.size());
    for (size_t k = 0; k < tiros.size(); ++k) {
        // Os quatro de cada nuvem caem no mesmo grupo, e o centroide dele e o meio da nuvem.
        CHECK(grupos[k] == grupos[k - k % 4]);
        CHECK((centros[static_cast<size_t>(grupos[k])] - tiros[k]).Length() <= 8.0f + 1e-3f);
    }
    // Menos tiros que grupos: um grupo por tiro; nenhum tiro, nenhum grupo.
    CHECK(KMedias({Vector2(1.0f, 1.0f), Vector2(9.0f, 9.0f)}, 4, grupos).size() == 2u);
    CHECK(KMedias({}, 4, grupos).empty());
    CHECK(Da(Golpe::Materia::Daniel).tipo == Tipo::KMedias);
    CHECK_FALSE(Ataca(Tipo::KMedias));
    // Na hora e a cada 2 s, quatro vezes: o poder dura ate a ultima juntar.
    CHECK(kRodadasDasKMedias == 4);
    CHECK(Da(Golpe::Materia::Daniel).intervalo == doctest::Approx(kEntreRodadasDasKMedias));
    CHECK(Da(Golpe::Materia::Daniel).duracao ==
          doctest::Approx(static_cast<float>(kRodadasDasKMedias - 1) * kEntreRodadasDasKMedias + kJuntaDasKMedias));
}

TEST_CASE("Poder: o Round Robin do Goulart da a vez a um grupo de cada vez") {
    CHECK(GrupoDaVez(0.0f) == 0);
    CHECK(GrupoDaVez(kQuantumDoRodizio * 1.5f) == 1);
    CHECK(GrupoDaVez(kQuantumDoRodizio * (kGruposDoRodizio + 0.5f)) == 0);   // deu a volta
    const Descricao d = Da(Golpe::Materia::Goulart);
    CHECK(d.tipo == Tipo::Rodizio);
    CHECK(d.duracao > kQuantumDoRodizio * kGruposDoRodizio);   // cada grupo anda mais de uma vez
    CHECK_FALSE(Ataca(d.tipo));
    // A previa: antes do rodizio todos caem juntos; depois, so um quarto anda.
    const auto doHugo = [](const Quadro& q) {
        std::vector<float> y;
        for (const Ponto& p : q.pontos) if (p.marca == Marca::TiroDoHugo) y.push_back(p.y);
        return y;
    };
    const auto a = doHugo(Previa(Tipo::Rodizio, 1.0f));
    const auto b = doHugo(Previa(Tipo::Rodizio, 1.1f));
    REQUIRE(a.size() == 12u);
    REQUIRE(b.size() == 12u);
    int andaram = 0;
    for (size_t k = 0; k < a.size(); ++k) if (std::fabs(b[k] - a[k]) > 1e-4f) ++andaram;
    CHECK(andaram == 12 / kGruposDoRodizio);
    CHECK(Previa(Tipo::Rodizio, 1.2f).legenda.find("quantum") != std::string::npos);
}

TEST_CASE("Poder: a busca binaria do Arroyo leva a metade de cima, passo a passo") {
    CHECK(LevaNoPasso(16) == 8);
    CHECK(LevaNoPasso(5) == 3);
    CHECK(LevaNoPasso(1) == 1);
    CHECK(LevaNoPasso(0) == 0);
    int n = 32, passos = 0;
    while (n > 0) { n -= LevaNoPasso(n); ++passos; }
    CHECK(passos == 6);   // log2(32) + 1: o ultimo leva o que sobrou
    const Descricao d = Da(Golpe::Materia::Arroyo);
    CHECK(d.tipo == Tipo::BuscaBinaria);
    CHECK(d.tiros == kPassosDaBusca);
    CHECK_FALSE(Ataca(d.tipo));
    // A previa: comeca com 16 tiros do Hugo, e no fim sobra um.
    auto doHugo = [](const Quadro& q) {
        return std::count_if(q.pontos.begin(), q.pontos.end(), [](const Ponto& p) { return p.marca == Marca::TiroDoHugo; });
    };
    CHECK(doHugo(Previa(Tipo::BuscaBinaria, 0.2f)) == 16);
    CHECK(doHugo(Previa(Tipo::BuscaBinaria, 3.5f)) == 1);
    CHECK(Previa(Tipo::BuscaBinaria, 3.5f).legenda.find("log") != std::string::npos);
}

TEST_CASE("Poder: a carga enche acertando, e as contas dos efeitos") {
    CHECK(Fracao(0) == doctest::Approx(0.0f));
    CHECK(Fracao(kCarga / 2) == doctest::Approx(0.5f).epsilon(0.02));
    CHECK(Fracao(kCarga) == doctest::Approx(1.0f));
    CHECK(Fracao(kCarga * 3) == doctest::Approx(1.0f));
    // Sozinho, o tempo enche em kEncheSozinhoEm segundos - menos que uma fase do TCC (30 s).
    CHECK(CargaDoTempo(kEncheSozinhoEm) == doctest::Approx(kCarga));
    CHECK(CargaDoTempo(0.0f) == doctest::Approx(0.0f));
    CHECK(CargaDoTempo(-3.0f) == doctest::Approx(0.0f));
    CHECK(kEncheSozinhoEm < 30.0f);

    const Vector2 v(0.0f, -900.0f);
    const Vector2 virado = Guiar(v, Vector2(0.0f, 0.0f), Vector2(500.0f, 0.0f), kGiroDosAgentes, 0.016f);
    CHECK(virado.Length() == doctest::Approx(900.0f));
    CHECK(virado.x > 0.0f);
    const float angulo = std::acos((virado.x * v.x + virado.y * v.y) / (900.0f * 900.0f));
    CHECK(angulo == doctest::Approx(kGiroDosAgentes * 0.016f).epsilon(0.01));
    // Com tempo, ele aponta para o alvo.
    Vector2 w = v;
    for (int i = 0; i < 60; ++i) w = Guiar(w, Vector2(0.0f, 0.0f), Vector2(500.0f, 0.0f), kGiroDosAgentes, 0.016f);
    CHECK(w.x == doctest::Approx(900.0f).epsilon(0.01));
    // Em cima do alvo, nao gira.
    CHECK(Guiar(v, Vector2(5.0f, 5.0f), Vector2(5.0f, 5.0f), kGiroDosAgentes, 0.016f).y == doctest::Approx(-900.0f));

    // Os agentes: no anel, e girando.
    const Vector2 c(500.0f, 500.0f);
    for (int k = 0; k < 3; ++k) {
        CHECK((Agente(c, k, 3, 0.7f, 70.0f) - c).Length() == doctest::Approx(70.0f));
    }
    CHECK((Agente(c, 0, 3, 0.0f, 70.0f) - Agente(c, 0, 3, 0.3f, 70.0f)).Length() > 10.0f);
    CHECK((Agente(c, 0, 3, 0.0f, 70.0f) - Agente(c, 1, 3, 0.0f, 70.0f)).Length() > 50.0f);

    CHECK(NoAlcance(c, c + Vector2(100.0f, 0.0f), 100.0f));
    CHECK_FALSE(NoAlcance(c, c + Vector2(100.1f, 0.0f), 100.0f));
}

TEST_CASE("Poder: os lacos aninhados do Andre - a matriz sai linha por linha, centrada no aluno") {
    const Descricao d = Da(Golpe::Materia::Andre);
    REQUIRE(d.tipo == Tipo::Matriz);
    CHECK(d.tiros == kLinhasDaMatriz * kColunasDaMatriz);
    float antes = -1.0f;
    float soma = 0.0f;
    for (int k = 0; k < d.tiros; ++k) {
        const Celula c = CelulaDaMatriz(k);
        CHECK(c.i == k / kColunasDaMatriz);              // o laco de fora
        CHECK(c.j == k % kColunasDaMatriz);              // o de dentro
        CHECK(c.quando > antes);                         // um depois do outro
        CHECK(c.quando < d.duracao);                     // a matriz inteira sai enquanto o poder dura
        antes = c.quando;
        soma += c.dx;
    }
    CHECK(soma == doctest::Approx(0.0f).epsilon(0.001));  // centrada
    // A linha inteira sai antes de a seguinte comecar.
    CHECK(static_cast<float>(kColunasDaMatriz - 1) * kEntreCelulas < kEntreLinhas);
    CHECK(CelulaDaMatriz(kColunasDaMatriz).dx == doctest::Approx(CelulaDaMatriz(0).dx));
    CHECK(CelulaDaMatriz(1).dx - CelulaDaMatriz(0).dx == doctest::Approx(kEntreColunas));
}

TEST_CASE("Poder: o leque do finally, a porta do semaforo e a pilha") {
    // O tiro do meio do leque vai no alvo, e as pontas abrem por igual.
    CHECK(DesvioNoLeque(2, 5, kAberturaDoFinally) == doctest::Approx(0.0f));
    CHECK(DesvioNoLeque(0, 5, kAberturaDoFinally) == doctest::Approx(-kAberturaDoFinally / 2.0f));
    CHECK(DesvioNoLeque(4, 5, kAberturaDoFinally) == doctest::Approx(kAberturaDoFinally / 2.0f));
    CHECK(DesvioNoLeque(0, 1, kAberturaDoFinally) == doctest::Approx(0.0f));
    CHECK(Da(Golpe::Materia::Luizinho).tiros % 2 == 1);

    // Na porta para quem chega descendo - nem quem sobe, nem quem ja passou.
    CHECK(NaPorta(495.0f, 200.0f, 500.0f));
    CHECK(NaPorta(500.0f, 200.0f, 500.0f));
    CHECK_FALSE(NaPorta(495.0f, -200.0f, 500.0f));
    CHECK_FALSE(NaPorta(495.0f, 0.0f, 500.0f));
    CHECK_FALSE(NaPorta(400.0f, 200.0f, 500.0f));
    CHECK_FALSE(NaPorta(540.0f, 200.0f, 500.0f));
    // O tiro mais rapido do jogo nao pula a porta num quadro.
    CHECK(650.0f * 0.016f < kFolgaDaPorta * 1.5f);
    // Passa mais de um enquanto a trava dura, e a pilha devolve tudo depressa.
    CHECK(Da(Golpe::Materia::Vitor).duracao / kEntrePassagens > 5.0f);
    CHECK(static_cast<float>(kMaiorPilha) * kEntrePops < 1.5f);
}

TEST_CASE("Poder: a previa de cada poder cabe no campo, mexe, tem legenda e volta ao comeco") {
    const Tipo tipos[] = {Tipo::Matriz, Tipo::Pilha, Tipo::Congelar, Tipo::Transacao, Tipo::TryCatch,
                          Tipo::Converter, Tipo::Agentes, Tipo::BalaDePrata, Tipo::PromiseAll, Tipo::Mutex};
    for (const Tipo t : tipos) {
        CAPTURE(static_cast<int>(t));
        std::set<std::string> legendas;
        std::set<int> desenhos;
        bool temSeu = false, temDoHugo = false;
        for (float s = 0.0f; s < kCicloDaPrevia; s += 0.05f) {
            const Quadro q = Previa(t, s);
            CHECK_FALSE(q.legenda.empty());
            CHECK(q.legenda.size() <= 40u);              // cabe numa linha do cartao
            legendas.insert(q.legenda);
            int aluno = 0, hugo = 0;
            float soma = 0.0f;
            for (const Ponto& p : q.pontos) {
                CHECK(p.x >= -0.02f);
                CHECK(p.x <= 1.02f);
                CHECK(p.y >= -0.02f);
                CHECK(p.y <= 1.02f);
                aluno += p.marca == Marca::Aluno ? 1 : 0;
                hugo += p.marca == Marca::Hugo ? 1 : 0;
                temSeu = temSeu || p.marca == Marca::TiroSeu;
                temDoHugo = temDoHugo || p.marca == Marca::TiroDoHugo;
                soma += p.x * 31.0f + p.y * 17.0f;
            }
            for (const Traco& r : q.tracos) {
                CHECK(std::min(r.x0, r.x1) >= -0.02f);
                CHECK(std::max(r.x0, r.x1) <= 1.02f);
                CHECK(std::min(r.y0, r.y1) >= -0.02f);
                CHECK(std::max(r.y0, r.y1) <= 1.02f);
            }
            CHECK(aluno == 1);
            CHECK(hugo == 1);
            desenhos.insert(static_cast<int>(soma * 100.0f));
        }
        CHECK(legendas.size() >= (t == Tipo::Agentes ? 1u : 2u));   // a legenda acompanha os passos
        CHECK(desenhos.size() > 20u);                                // e um desenho animado
        CHECK((temSeu || temDoHugo));
        // Volta ao comeco.
        CHECK(Previa(t, 0.3f).legenda == Previa(t, 0.3f + kCicloDaPrevia).legenda);
        CHECK(Previa(t, 0.3f).pontos.size() == Previa(t, 0.3f + kCicloDaPrevia).pontos.size());
    }
    // Sem poder: so o Hugo e o aluno.
    CHECK(Previa(Tipo::Nenhum, 1.0f).pontos.size() == 2u);
}
