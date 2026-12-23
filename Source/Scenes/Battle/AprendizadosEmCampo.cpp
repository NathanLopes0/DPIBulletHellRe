//
// Os aprendizados do Modo Semestre valendo na luta (AprendizadosEmCampo.h).
//

#include "AprendizadosEmCampo.h"

#include <algorithm>

#include "Battle.h"
#include "MedidaDoSemestre.h"
#include "PoderesDoAluno/Campo.h"
#include "PoderesDoAluno/SinaisEmCampo.h"
#include "../../Actors/Player/Player.h"
#include "../../Curso/Aprendizados/Combos.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"

namespace {
    /// O brilho em volta dos tracos dos poderes (px para cada lado, e quanto da opacidade do traco).
    constexpr float kLarguraDoBrilho = 7.0f;
    constexpr float kForcaDoBrilho = 0.45f;
}

AprendizadosEmCampo::AprendizadosEmCampo(Battle& batalha, Player& aluno, const Aprendizados::Caderno& caderno,
                                         const Aprendizados::Caderno* doParceiro)
    : mAluno(aluno), mCampo(std::make_unique<PoderesDoAluno::Campo>(batalha, aluno, kOrdem)),
      mSinais(std::make_unique<PoderesDoAluno::SinaisEmCampo>()) {
    mCampo->Linhas().DefinirBrilho(kLarguraDoBrilho, kForcaDoBrilho);
    std::vector<Aprendizados::Id> ids;
    for (const Aprendizados::Id id : caderno.Itens()) {
        if (auto poder = PoderesDoAluno::Criar(id, *mCampo, caderno)) {
            const Aprendizados::Ritmo* ritmo = poder->SeuRitmo();
            if (ritmo && doParceiro && doParceiro->Tem(id)) poder->Relogio().Partir(ritmo->ComecoDoSegundo());
            mSinais->Vigiar(*poder, {Aprendizados::Da(id).tipo}, Aprendizados::Combos::E(id), mCampo->Cor());
            mPoderes.push_back(std::move(poder));
            ids.push_back(id);
            mChaves.push_back(Aprendizados::Da(id).chave);
        }
    }
    // Os combos (S12): cada um rege os poderes de materia da classe dele, para puxar as alavancas.
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        if (!Aprendizados::Combos::E(ids[k])) continue;
        const Aprendizados::Tipo tipo = Aprendizados::Da(ids[k]).tipo;
        std::vector<PoderesDoAluno::Poder*> classe;
        for (size_t j = 0; j < mPoderes.size(); ++j) {
            if (!Aprendizados::Combos::E(ids[j]) && Aprendizados::Da(ids[j]).tipo == tipo) {
                classe.push_back(mPoderes[j].get());
            }
        }
        mPoderes[k]->Reger(*mCampo, classe);
    }
    // As conexoes: saem do caderno, sem estar nele.
    for (const Aprendizados::Conexao c : Aprendizados::Conexoes::Ativas(caderno)) {
        if (auto conexao = PoderesDoAluno::CriarConexao(c, *mCampo, static_cast<int>(mConexoes.size()))) {
            const Aprendizados::Conexoes::Descricao& d = Aprendizados::Conexoes::Da(c);
            mSinais->Vigiar(*conexao, {Aprendizados::Da(d.a).tipo, Aprendizados::Da(d.b).tipo}, true,
                            PoderesDoAluno::kDouradoDaConexao);
            mConexoes.push_back(std::move(conexao));
            mNomesDasConexoes.push_back(d.nome);
            std::replace(mNomesDasConexoes.back().begin(), mNomesDasConexoes.back().end(), ' ', '-');
        }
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
    // Primeiro os de ritmo (o try aberto, o nao-determinismo), que voltam sozinhos na proxima vez; so
    // depois os de uso unico (o snapshot, o ECC, os combos), que guardam a vez para o acerto que os de
    // ritmo nao pegariam. Em cada grupo, na ordem do caderno (os combos depois da carta que os
    // fechou): o primeiro que desfaz gasta a vez dele.
    for (const bool deRitmo : {true, false}) {
        for (size_t k = 0; k < mPoderes.size(); ++k) {
            const auto& poder = mPoderes[k];
            if ((poder->SeuRitmo() != nullptr) != deRitmo) continue;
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
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        const auto& poder = mPoderes[k];
        // O relogio de cada poder anda com o da luta: com combo, mais depressa fora da vez ou mais
        // devagar nela (S12). A vez e o que a Recarga diz que age - na pilha, devolvendo tambem. Sem
        // alavanca, o agindo nem e perguntado.
        Aprendizados::RelogioDoPoder& relogio = poder->Relogio();
        const bool comAlavanca = relogio.naEspera != 1.0f || relogio.naVez != 1.0f;
        relogio.Andar(deltaTime, comAlavanca && poder->Recarga(*mCampo).agindo);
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
}

void AprendizadosEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mCampo->Linhas().Limpar();
    mSinais->Desenhar(*mCampo);
    for (const auto& poder : mPoderes) poder->Desenhar(*mCampo);
    for (const auto& conexao : mConexoes) conexao->Desenhar(*mCampo);
}

void AprendizadosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (&aluno != &mAluno) return;
    for (const auto& poder : mPoderes) poder->AoSerAcertado(*mCampo);
}

void AprendizadosEmCampo::AoDerrubar(Battle& /*b*/, const Actor* quemAtirou, const Vector2& onde) {
    if (quemAtirou != &mAluno) return;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoDerrubar(*mCampo, onde); });
    }
}

void AprendizadosEmCampo::AoAcertarOProfessor(Battle& /*b*/, const Actor* quemAtirou, const bool ouviu) {
    if (quemAtirou != &mAluno || !ouviu) return;
    for (size_t k = 0; k < mPoderes.size(); ++k) {
        Medindo(mChaves[k], *mPoderes[k], [&] { mPoderes[k]->AoAcertarOProfessor(*mCampo); });
    }
}
