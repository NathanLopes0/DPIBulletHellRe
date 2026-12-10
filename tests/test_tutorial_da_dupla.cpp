//
// O tutorial da dupla: as etapas, o relogio e quem ja sabe passa mais rapido.
//

#include "doctest.h"

#include <string>

#include "../Source/Attacks/TutorialDaDupla.h"

using TutorialDaDupla::Desempenho;
using TutorialDaDupla::Etapa;

TEST_CASE("TutorialDaDupla: as etapas vem na ordem, e o fim vem depois de todas") {
    CHECK(TutorialDaDupla::EtapaEm(0.0f) == Etapa::Chegada);
    float t = 0.0f;
    for (std::size_t k = 0; k < TutorialDaDupla::kEtapas; ++k) {
        CHECK(TutorialDaDupla::EtapaEm(t + 0.01f) == static_cast<Etapa>(k));
        CHECK(TutorialDaDupla::ComecoDa(static_cast<Etapa>(k)) == doctest::Approx(t));
        t += TutorialDaDupla::kDuracoes[k];
    }
    CHECK(TutorialDaDupla::EtapaEm(t + 100.0f) == Etapa::Fim);
    CHECK(TutorialDaDupla::Duracao() == doctest::Approx(t));
    CHECK(TutorialDaDupla::NaEtapa(TutorialDaDupla::ComecoDa(Etapa::Branco) + 2.0f) == doctest::Approx(2.0f));
    // O professor encerra a prova antes de o fim acabar, com os aplausos.
    const float fim = TutorialDaDupla::ComecoDa(Etapa::Fim);
    CHECK_FALSE(TutorialDaDupla::Acabou(fim));
    CHECK(TutorialDaDupla::Acabou(fim + TutorialDaDupla::kAplausos));
    CHECK(TutorialDaDupla::kAplausos < TutorialDaDupla::kDuracoes[static_cast<std::size_t>(Etapa::Fim)]);
}

TEST_CASE("TutorialDaDupla: cada etapa passa quando a dupla mostra o que ela ensina, nunca antes do minimo") {
    Desempenho d;
    d.naEtapa = TutorialDaDupla::kMinimoNaEtapa + 0.1f;
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Presente, d));
    d.presentes = 1;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Presente, d));
    // O presente nao passa a resposta: ela pede a sincronia.
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Resposta, d));
    d.sincronias = 1;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Resposta, d));
    // A sincronia nao passa o branco: ele pede a explicacao.
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Branco, d));
    d.explicacoes = 1;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Branco, d));
    d.cortes = TutorialDaDupla::kCortesParaPassar - 1;
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Juntos, d));
    d.cortes = TutorialDaDupla::kCortesParaPassar;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Juntos, d));
    d.cadeadosAbertos = 1;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Trabalho, d));
    d.tocaAqui = 1;
    CHECK(TutorialDaDupla::PodeAvancar(Etapa::Festa, d));
    // A chegada e o fim tem o tempo deles; e nada passa antes do minimo.
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Chegada, d));
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Fim, d));
    d.naEtapa = TutorialDaDupla::kMinimoNaEtapa - 0.1f;
    CHECK_FALSE(TutorialDaDupla::PodeAvancar(Etapa::Presente, d));
}

TEST_CASE("TutorialDaDupla: o fio tem a chuva dele; a chegada, a festa e o fim nao chovem") {
    CHECK(std::string(TutorialDaDupla::GatilhoDe(Etapa::Juntos)) == "fio");
    CHECK(TutorialDaDupla::GatilhoDe(Etapa::Chegada) == nullptr);
    CHECK(TutorialDaDupla::GatilhoDe(Etapa::Festa) == nullptr);
    CHECK(TutorialDaDupla::GatilhoDe(Etapa::Fim) == nullptr);
    CHECK(TutorialDaDupla::CadenciaDe(Etapa::Juntos) < TutorialDaDupla::CadenciaDe(Etapa::Branco));
    // O momento de cada etapa espera o desenho dela, mas comeca bem antes de a etapa acabar.
    CHECK(TutorialDaDupla::kComecoDoMomento < TutorialDaDupla::kMinimoNaEtapa);
}
