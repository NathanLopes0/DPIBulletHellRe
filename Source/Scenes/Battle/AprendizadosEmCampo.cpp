//
// Os aprendizados do Modo Semestre valendo na luta (AprendizadosEmCampo.h).
//

#include "AprendizadosEmCampo.h"

#include <algorithm>
#include <optional>

#include "Battle.h"
#include "MedidaDoSemestre.h"
#include "PoderesDoAluno/Campo.h"
#include "PoderesDoAluno/ConferenciaDosDesenhos.h"
#include "PoderesDoAluno/FocoEmCampo.h"
#include "PoderesDoAluno/RaspaoEmCampo.h"
#include "PoderesDoAluno/SinaisEmCampo.h"
#include "PoderesDoAluno/TirosDoProfessor.h"
#include "../../Actors/Player/Player.h"
#include "../../Actors/Teachers/Boss.h"
#include "../../Curso/Aprendizados/Combos.h"
#include "../../Curso/Aprendizados/Estrelas.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Motor/Game.h"
#include "../../Regras/Variacao.h"

namespace {
    /// O pixel dos tracos dos poderes (px), e quanto da opacidade do traco tem o brilho em volta.
    constexpr int kPixelDosPoderes = 3;
    constexpr float kForcaDoBrilho = 0.3f;
}

AprendizadosEmCampo::AprendizadosEmCampo(Battle& batalha, Player& aluno, const Aprendizados::Caderno& caderno,
                                         const Aprendizados::Caderno* doParceiro)
    : mAluno(aluno), mCaderno(caderno), mCampo(std::make_unique<PoderesDoAluno::Campo>(batalha, aluno, kOrdem)),
      mSinais(std::make_unique<PoderesDoAluno::SinaisEmCampo>()) {
    mCampo->Linhas().DefinirPixels(kPixelDosPoderes, kForcaDoBrilho);
    if (Aprendizados::Estrelas::Liberadas(caderno)) {
        // Cada aluno com a folga dele, presa na semente da prova: a mesma luta, as mesmas estrelas.
        const std::string rotulo = "semestre, estrelas " + std::to_string(aluno.Quem());
        mCampo->estrelas.emplace(Variacao::Misturar(batalha.GetGame()->SementeDaProvaDoSemestre(), Variacao::Rotulo(rotulo)));
    }
    if (batalha.GetGame()->ConfiguracaoDaSimulacao().conferirDesenhos) {
        mConferencia = std::make_unique<PoderesDoAluno::ConferenciaDosDesenhos>();
    }
    for (const Aprendizados::Id id : caderno.Itens()) {
        if (auto poder = PoderesDoAluno::Criar(id, *mCampo, caderno)) {
            const Aprendizados::Ritmo* ritmo = poder->SeuRitmo();
            if (ritmo && doParceiro && doParceiro->Tem(id)) poder->Relogio().Partir(ritmo->ComecoDoSegundo());
            mSinais->Vigiar(*poder, {Aprendizados::Da(id).tipo}, Aprendizados::Combos::E(id), mCampo->Cor());
            if (Aprendizados::Da(id).tipo == Aprendizados::Tipo::Raspao && !mFaixa) {
                mFaixa = std::make_unique<PoderesDoAluno::FaixaDoRaspao>();
            }
            if (Aprendizados::Da(id).tipo == Aprendizados::Tipo::Foco && !mVisor) {
                mVisor = std::make_unique<PoderesDoAluno::VisorDoFoco>();
            }
            mPoderes.push_back(std::move(poder));
            mIds.push_back(id);
            mChaves.push_back(Aprendizados::Da(id).chave);
            if (mConferencia) mConferencia->Acrescentar(mChaves.back(), *mCampo);
        }
    }
    // Os combos (S12): cada um rege os poderes de materia da classe dele, para puxar as alavancas.
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        if (!Aprendizados::Combos::E(mIds[k])) continue;
        const Aprendizados::Tipo tipo = Aprendizados::Da(mIds[k]).tipo;
        std::vector<PoderesDoAluno::Poder*> classe;
        for (size_t j = 0; j < mPoderes.size(); ++j) {
            if (!Aprendizados::Combos::E(mIds[j]) && Aprendizados::Da(mIds[j]).tipo == tipo) {
                classe.push_back(mPoderes[j].get());
            }
        }
        mPoderes[k]->Reger(*mCampo, classe);
    }
    // As conexoes: saem do caderno, sem estar nele.
    for (const Aprendizados::Conexao c : Aprendizados::Conexoes::Ativas(caderno)) {
        const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(c);
        PoderesDoAluno::Poder* a = Peca(d.a);
        PoderesDoAluno::Poder* b = Peca(d.b);
        if (a && b) Conectar(d, *a, *b, false);
    }
}

PoderesDoAluno::Poder* AprendizadosEmCampo::Peca(const Aprendizados::Id id) const {
    const auto it = std::find(mIds.begin(), mIds.end(), id);
    return it == mIds.end() ? nullptr : mPoderes[static_cast<size_t>(it - mIds.begin())].get();
}

void AprendizadosEmCampo::Conectar(const Aprendizados::Conexoes::Descricao& d, PoderesDoAluno::Poder& a,
                                   PoderesDoAluno::Poder& b, const bool daDupla) {
    auto conexao = PoderesDoAluno::CriarConexao(d.id, *mCampo, static_cast<int>(mConexoes.size()), a, b, daDupla);
    if (!conexao) return;
    mSinais->Vigiar(*conexao, {Aprendizados::Da(d.a).tipo, Aprendizados::Da(d.b).tipo}, true, PoderesDoAluno::kDouradoDaConexao);
    mConexoes.push_back(std::move(conexao));
    mNomesDasConexoes.push_back(daDupla ? d.nome + " (dupla)" : d.nome);
    if (mConferencia) mConferencia->Acrescentar(mNomesDasConexoes.back(), *mCampo);
}

void AprendizadosEmCampo::Ligar(AprendizadosEmCampo& um, AprendizadosEmCampo& outro) {
    const std::vector<Aprendizados::Conexao> juntos = Aprendizados::Conexoes::EntreOsDois(um.mCaderno, outro.mCaderno);
    if (juntos.empty()) return;
    um.mCampo->Ligar(*outro.mCampo);
    outro.mCampo->Ligar(*um.mCampo);
    for (const Aprendizados::Conexao c : juntos) {
        const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(c);
        AprendizadosEmCampo& responde = um.mCaderno.Tem(d.Alvo()) ? um : outro;
        const AprendizadosEmCampo& dispara = &responde == &um ? outro : um;
        PoderesDoAluno::Poder* alvo = responde.Peca(d.Alvo());
        PoderesDoAluno::Poder* gatilho = dispara.Peca(d.regra.gatilho);
        if (!alvo || !gatilho) continue;
        const bool primeira = d.Alvo() == d.a;
        responde.Conectar(d, primeira ? *alvo : *gatilho, primeira ? *gatilho : *alvo, true);
    }
}

AprendizadosEmCampo::~AprendizadosEmCampo() = default;

template <typename F>
void AprendizadosEmCampo::Medindo(const std::string& quem, const PoderesDoAluno::Poder& poder, F&& agir) {
    if (!mMedida) {
        agir();
        return;
    }
    const MedidaDoSemestre::Contagem antes = MedidaDoSemestre::Contar(mCampo->batalha);
    const int uteis = poder.Uteis();
    agir();
    mMedida->Agiu(mCampo->batalha, quem, antes);
    mMedida->Serviu(quem, poder.Uteis() - uteis);
}

bool AprendizadosEmCampo::DesfazerOAcerto(const Player& aluno) {
    if (&aluno != &mAluno) return false;
    // Primeiro os que voltam (o try aberto, o nao-determinismo, o mutex trancado); so depois os que
    // demoram ou tem uma vez so (o snapshot, o ECC, os combos), que guardam a vez para o acerto que os
    // primeiros nao pegariam. Em cada grupo, na ordem do caderno (os combos depois da carta que os
    // fechou): o primeiro que desfaz gasta a vez dele.
    for (const bool volta : {true, false}) {
        for (size_t k = 0; k < mPoderes.size(); ++k) {
            const auto& poder = mPoderes[k];
            if (poder->VoltaLogo() != volta) continue;
            bool desfez = false;
            Medindo(mChaves[k], *poder, [&] { desfez = poder->DesfazerOAcerto(*mCampo); });
            if (!desfez) continue;
            if (mMedida) mMedida->Desfez(mChaves[k]);
            return true;
        }
    }
    return false;
}

std::vector<Aprendizados::Recarga> AprendizadosEmCampo::Recargas() const {
    std::vector<Aprendizados::Recarga> recargas;
    recargas.reserve(mPoderes.size());
    for (const auto& poder : mPoderes) {
        recargas.push_back(poder->Relogio().NaGrade(poder->Recarga(*mCampo), poder->SeuRitmo()));
    }
    return recargas;
}

void AprendizadosEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    // So na luta valendo: a batalha nao avisa sem pausa no carregamento nem no fim.
    if (emPausa) return;
    mCampo->Andar(deltaTime);
    if (mCampo->estrelas) mCampo->estrelas->Andar(deltaTime);
    SoltarAsEstrelas();
    if (mFaixa) mFaixa->Atualizar(deltaTime);
    if (mVisor) mVisor->Atualizar(*mCampo, deltaTime);
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        const auto& poder = mPoderes[k];
        // O relogio de cada poder anda com o da luta: com combo, mais devagar na vez (S12). A vez e o que a
        // Recarga diz que age - na pilha, devolvendo tambem. Sem alavanca, o agindo nem e perguntado.
        Aprendizados::RelogioDoPoder& relogio = poder->Relogio();
        if (const Aprendizados::Ritmo* ritmo = poder->SeuRitmo()) relogio.Puxar(*ritmo);
        const bool segura = mCampo->clockParado && poder->EsperaOClock();
        relogio.Andar(deltaTime, (segura || relogio.naVez != 1.0f) && poder->Recarga(*mCampo).agindo, segura);
        Medindo(mChaves[k], *poder, [&] { poder->Atualizar(*mCampo, deltaTime); });
    }
    // As conexoes leem o que os poderes avisaram no quadro - e o que o acerto do quadro anterior
    // avisou -, e os avisos lidos se esquecem.
    for (size_t k = 0; k < mConexoes.size(); ++k) {
        mConexoes[k]->Relogio().Andar(deltaTime, false);
        Medindo(mNomesDasConexoes[k], *mConexoes[k], [&] { mConexoes[k]->Atualizar(*mCampo, deltaTime); });
    }
    mCampo->EsquecerAvisos();
    mSinais->Atualizar(*mCampo, deltaTime);
}

void AprendizadosEmCampo::AoAntesDasColisoes(Battle& /*b*/) {
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AntesDasColisoes(*mCampo); });
    }
    for (size_t k = 0; k < mConexoes.size(); ++k) {
        Medindo(mNomesDasConexoes[k], *mConexoes[k], [&] { mConexoes[k]->AntesDasColisoes(*mCampo); });
    }
    mCampo->EsquecerAvisos();
    mCampo->EsquecerEmpurroes();
}

void AprendizadosEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mCampo->Linhas().Limpar();
    mSinais->Desenhar(*mCampo);
    if (mFaixa) mFaixa->Desenhar(*mCampo);
    if (mVisor) mVisor->Desenhar(*mCampo);
    size_t quantos = 0;
    for (const auto* todos : {&mPoderes, &mConexoes}) {
        for (const auto& poder : *todos) {
            const DrawLinhasComponent::Marca marca = mCampo->Linhas().Marcar();
            poder->Desenhar(*mCampo);
            if (mConferencia) mConferencia->Desenhou(quantos++, *mCampo, marca);
        }
    }
}

void AprendizadosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (&aluno != &mAluno) return;
    for (const auto& poder : mPoderes) poder->AoSerAcertado(*mCampo);
}

void AprendizadosEmCampo::AoRaspar(Battle& /*b*/, const Player& aluno, const BossProjectile& projetil) {
    if (!mFaixa || &aluno != &mAluno) return;
    const Aprendizados::Raspoes::TiroRente rente{mCampo->Centro(), PoderesDoAluno::CentroDoTiro(projetil),
                                                 PoderesDoAluno::VelocidadeDoTiro(projetil)};
    mFaixa->Raspou(rente);
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoRaspar(*mCampo, projetil, rente); });
    }
}

void AprendizadosEmCampo::AoDerrubar(Battle& /*b*/, const Actor* quemAtirou, const Vector2& onde) {
    if (quemAtirou != &mAluno) return;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoDerrubar(*mCampo, onde); });
    }
}

void AprendizadosEmCampo::AoAcertarOProfessor(Battle& /*b*/, const Actor* quemAtirou, const bool ouviu) {
    if (quemAtirou != &mAluno || !ouviu) return;
    float conta = 1.0f;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        conta += mPoderes[k]->AMaisPorAcerto(*mCampo);
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoAcertarOProfessor(*mCampo); });
    }
    if (mCampo->estrelas && mCampo->estrelas->Contando()) mCampo->ContarAcertos(conta);
}

void AprendizadosEmCampo::AoPegarPontoExtra(Battle& /*b*/, const Player& aluno, const bool coube) {
    if (&aluno != &mAluno) return;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoPegarPontoExtra(*mCampo, coube); });
    }
}

void AprendizadosEmCampo::AoUsarPontoExtra(Battle& /*b*/, const Player& aluno) {
    if (&aluno != &mAluno) return;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoGastarPontoExtra(*mCampo); });
    }
    if (const std::optional<float> alcance = mCampo->OndaDoGasto()) mCampo->batalha.SoltarOnda(mCampo->Centro(), *alcance);
    if (mCampo->estrelas) mCampo->estrelas->Gastou();
    // As conexoes o leem no quadro seguinte.
    mCampo->Avisar(PoderesDoAluno::Campo::Feito::Gastou, mCampo->Centro());
}

void AprendizadosEmCampo::SoltarAsEstrelas() {
    const float acertos = mCampo->AcertosAContar();
    if (!mCampo->estrelas) return;
    for (int resta = mCampo->estrelas->Somar(acertos); resta > 0; --resta) {
        if (mMedida) mMedida->Estrela("fechou");
        const bool guardada = std::any_of(mPoderes.begin(), mPoderes.end(),
                                          [this](const auto& poder) { return poder->GuardarEstrela(*mCampo); });
        const Boss* professor = guardada ? nullptr : mCampo->ProfessorMaisPerto(mCampo->Centro());
        if (professor) mCampo->batalha.SoltarPontoExtra(professor->GetPosition());
    }
}
