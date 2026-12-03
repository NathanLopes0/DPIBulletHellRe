//
// A INF 216, fase 1: a musica - as notas de pixel do tamanho do volume, o menu dele que sobe para 10,
// e a pausa de verdade, por onde o aluno desfaz o que ele mexeu (a musica e as opcoes da camera).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Entrada/Painel.h"
#include "../../../Interface/Pausa.h"
#include "../../../Motor/Game.h"
#include "../../../Scenes/Battle/BarraDoVolume.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/PainelDeMenu.h"
#include "../../../Scenes/TextoDeCena.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    /// O quadro do pixel das notas (DPIBHFerreiraNotas): a escala de cada bloco e o lado / isto.
    constexpr float kQuadroDaNota = 16.0f;
}

// ---- A etapa ----

void Ferreira::AtualizarMusica(const float te, const float deltaTime) {
    using namespace HudHostil;
    const Degrau& g = mDegrauDoHud;
    mTeDaMusica = te;
    if (!mMusicaComecou) {
        mMusicaComecou = true;
        mRelogioDaMusica = 0.0f;
        mProximaFileira = kPrimeiraFileira;
    }
    // O menu dele pausa o jogo: as notas param, e o relogio da musica tambem.
    AtualizarOMenuDaMusica(te, deltaTime);
    if (mMenuDaMusica < 0) {
        mRelogioDaMusica += deltaTime;
        mDesdeOMenuDaMusica += deltaTime;
        mDesdeQueOAlunoMexeu += deltaTime;
        // Fechado o menu, as notas andam ate o tamanho do volume que vale.
        const float alvo = static_cast<float>(mVolume), passo = kRapidezDoVolume * deltaTime;
        mVolumeVisto = mVolumeVisto < alvo ? std::min(alvo, mVolumeVisto + passo) : std::max(alvo, mVolumeVisto - passo);
        while (mRelogioDaMusica >= mProximaFileira && te < kDuracoes[kEtapaDaMusica] - kSemFileirasNoFim) {
            MontarAFileira();
            mProximaFileira += g.entreFileiras;
        }
        AplicarOVolume(FatorDaMusicaAgora(mVolume));
    }
    PorAsNotasNoLugar(te);
    MostrarADica();
}

float Ferreira::FatorDaMusicaAgora(const int volume) const {
    using namespace HudHostil;
    // No fim da etapa a musica dele acaba: o volume da batalha volta ao de sempre junto com as notas.
    return 1.0f + (FatorDaMusica(static_cast<float>(volume)) - 1.0f) * FimDaMusica(mTeDaMusica);
}

void Ferreira::AplicarOVolume(const float fator) {
    if (mVolumeTocando >= 0.0f && std::fabs(fator - mVolumeTocando) < 0.005f) return;
    mVolumeTocando = fator;
    if (Battle* b = Batalha()) b->DefinirVolumeDaMusica(fator);
}

void Ferreira::MontarAFileira() {
    using namespace HudHostil;
    const JogosDigitais::Campo c = CampoPuro();
    FileiraViva f;
    f.nasceu = mProximaFileira;
    const float lado = LadoDoBloco(mVolumeVisto);
    // No alto, fora do campo mesmo no tamanho maximo; PorAsNotasNoLugar a desce no mesmo quadro.
    const float y = c.y - 0.5f * static_cast<float>(kAlturaDaNota) * kLadoNoMaximo - 8.0f;
    int k = 0;
    for (const float x : NotasDaFileira(c, mFileirasFeitas)) {
        NotaViva n;
        n.x = x;
        // As duas notas se alternam na fileira, e cada fileira comeca pela outra; a cor anda a roda.
        n.forma = (mFileirasFeitas + k++) % 2;
        const char* cor = kCoresDasNotas[static_cast<size_t>(mNotasFeitas++) % kCoresDasNotas.size()];
        for (const Vector2& onde : BlocosDaNota(n.forma, Vector2(x, y), lado)) {
            BossProjectile* p = Peca(kGatilhoDaNota, onde, cor);
            if (p) {
                // A nota no 10 nao tem desvio: cada bloco pesa menos que um tiro (Degrau::pesoDaNota).
                p->DefinirAcorrentamento(0.0f, 1.0f, mDegrauDoHud.pesoDaNota);
                p->SetScale(lado / kQuadroDaNota);
            }
            // Mesmo o que nao nasceu guarda o lugar: o bloco k e o k-esimo de BlocosDaNota.
            n.blocos.push_back(p);
        }
        f.notas.push_back(std::move(n));
    }
    mFileiras.push_back(std::move(f));
    ++mFileirasFeitas;
    SomDoDisparo();
}

void Ferreira::PorAsNotasNoLugar(const float te) {
    using namespace HudHostil;
    const Degrau& g = mDegrauDoHud;
    const JogosDigitais::Campo c = CampoPuro();
    const float lado = LadoDoBloco(mVolumeVisto) * FimDaMusica(te);
    const float escala = lado / kQuadroDaNota;
    const float topo = c.y - 0.5f * static_cast<float>(kAlturaDaNota) * kLadoNoMaximo - 8.0f;
    for (FileiraViva& f : mFileiras) {
        const float y = topo + g.quedaDasNotas * (mRelogioDaMusica - f.nasceu);
        for (NotaViva& n : f.notas) {
            const std::vector<Vector2> lugares = BlocosDaNota(n.forma, Vector2(n.x, y), lado);
            for (size_t k = 0; k < n.blocos.size() && k < lugares.size(); ++k) {
                BossProjectile* p = n.blocos[k];
                if (!Vivo(p)) continue;
                p->SetPosition(lugares[k]);
                p->SetScale(escala);
                // Parada, ela nao sai do campo sozinha, e nem envelhece: quem a leva e a fileira.
                p->RenovarTempoDeVida();
            }
        }
    }
    // A fileira que passou inteira do pe do campo sai.
    const float fundo = c.y + c.h + 0.5f * static_cast<float>(kAlturaDaNota) * std::max(lado, 1.0f) + 8.0f;
    mFileiras.erase(std::remove_if(mFileiras.begin(), mFileiras.end(),
                                   [&](FileiraViva& f) {
                                       if (topo + g.quedaDasNotas * (mRelogioDaMusica - f.nasceu) < fundo) return false;
                                       for (NotaViva& n : f.notas) MatarTodos(n.blocos);
                                       return true;
                                   }),
                    mFileiras.end());
}

// ---- O menu dele ----

void Ferreira::AtualizarOMenuDaMusica(const float te, const float deltaTime) {
    using namespace HudHostil;
    const float fimDasFileiras = kDuracoes[kEtapaDaMusica] - kSemFileirasNoFim;
    if (mMenuDaMusica < 0) {
        // O primeiro, logo no comeco; o segundo, so se o aluno abaixou - e jogou um pouco assim.
        const bool primeiro = mMenusDaMusica == 0 && te >= kMenuDaMusica;
        const bool segundo = mMenusDaMusica == 1 && te >= kSegundoMenuDaMusica && mVolume < kVolumeMaximo &&
                             mDesdeQueOAlunoMexeu >= kReacaoDoProfessor &&
                             te + DuracaoDoMenuDaMusica(1, mVolume) < fimDasFileiras;
        if (!primeiro && !segundo) return;
        mMenuDaMusica = mMenusDaMusica++;
        mMenuDaMusicaAbriu = te;
        mVolumeQuandoAbriu = mVolume;
        mCliquesOuvidos = 0;
        PausarOCampo();
        mPonteiro = GetPosition() + Vector2(30.0f, 20.0f);
        mAlunosNoMenu.clear();
        for (const Player* a : Jogadores()) mAlunosNoMenu.push_back(a->GetPosition());
    }
    Battle* b = Batalha();
    if (!mPausaDaMusica && b && mScene) {
        // A pausa da batalha, a de verdade (PausaDaBatalha), com a linha da musica no fim. Por baixo
        // da pausa de verdade, se o aluno a abrir junto.
        PainelDeMenu::Medidas medidas;
        medidas.ordem = kOrdemDoMenu;
        medidas.alturaDaPlaca = PainelDeMenu::AlturaParaOpcoes(Pausa::kQuantas + 1);
        std::vector<std::string> pausa;
        for (const Pausa::Opcao o : Pausa::kOpcoes) pausa.emplace_back(Pausa::Texto(o));
        pausa.emplace_back(kLinhaDaMusica);
        mPausaDaMusica = std::make_unique<PainelDeMenu>(*mScene, b->FonteDaNota(), "PAUSA", pausa,
                                                        "o professor está com o controle", 0, medidas);
        const Vector2 linha = mPausaDaMusica->OndeDaOpcao(kLinhaDoProfessor);
        mPausaDaMusica->DeslocarOpcao(kLinhaDoProfessor,
                                      BarraDoVolume::Arrumar(linha, PainelDeMenu::MeiaLarguraDaSelecao()).dxDoTexto);
        mNumeroDaMusica = CriarTexto(*mScene, b->FonteDaNota(), " ", linha, 34, 60, 42, kOrdemDoMenu + 4)->GetOwner();
    }

    // Pausado: nada anda (as notas, o professor), e o aluno fica onde estava.
    for (const Congelado& c : mCongelados) {
        Parar(c.p);
        c.p->RenovarTempoDeVida();
    }
    mAlvo = GetPosition();
    const std::vector<Player*> alunos = Jogadores();
    for (size_t i = 0; i < alunos.size() && i < mAlunosNoMenu.size(); ++i) alunos[i]->SegurarNaCamera(mAlunosNoMenu[i]);

    const float s = te - mMenuDaMusicaAbriu;
    if (s >= DuracaoDoMenuDaMusica(mMenuDaMusica, mVolumeQuandoAbriu)) {
        // Despausou: o que ele pos vale - e as notas crescem ate la.
        FecharOMenuDaMusica();
        mVolumeDoProfessor = kVolumeMaximo;
        mVolume = kVolumeMaximo;
        mDesdeOMenuDaMusica = 0.0f;
        mDesdeQueOAlunoMexeu = 0.0f;
        return;
    }
    const QuadroDaMusica q = MenuDaMusica(mMenuDaMusica, s, mVolumeQuandoAbriu);
    // Cada clique sobe a musica de verdade: ela fica mais alta antes de as notas crescerem.
    AplicarOVolume(FatorDaMusicaAgora(q.volume));
    if (q.cliques > mCliquesOuvidos) {
        mCliquesOuvidos = q.cliques;
        mClique = 0.16f;
        TocarSom("toque.wav");
    }
    mClique = std::max(0.0f, mClique - deltaTime);
    PainelDeMenu* painel = mPausaDaMusica.get();
    if (painel) painel->Mostrar(q.aberto);
    auto* numero = mNumeroDaMusica ? mNumeroDaMusica->GetComponent<DrawTextComponent>() : nullptr;
    if (numero) numero->SetIsVisible(q.aberto);
    if (!painel || !q.aberto || !mLinhasDoMenu) return;
    painel->Selecionar(q.foco);

    // A linha dele: a barra, cheia ate o volume que ele vai subindo, e o numero.
    const BarraDoVolume::NaLinha onde = BarraDoVolume::Arrumar(painel->OndeDaOpcao(kLinhaDoProfessor),
                                                               PainelDeMenu::MeiaLarguraDaSelecao());
    BarraDoVolume::Desenhar(*mLinhasDoMenu, onde.barra, q.volume, kVolumeMaximo, 0, false, mRelogio, 0.0f);
    if (numero) {
        mNumeroDaMusica->SetPosition(onde.numero);
        numero->SetText(std::to_string(q.volume));
        numero->SetColor(q.volume >= kVolumeMaximo ? Vector3(1.0f, 0.45f, 0.4f) : Vector3(1.0f, 1.0f, 1.0f));
    }
    const bool naLinha = q.foco == kLinhaDoProfessor;
    if (naLinha) {
        BarraDoVolume::Setas(*mLinhasDoMenu, onde.setaEsquerda, onde.setaDireita, SDL_Color{235, 240, 255, 255}, false,
                             q.volume >= kVolumeMaximo);
    }
    // O ponteiro: na seta da direita, quando sobe o volume; senao, ao lado da linha em foco.
    const Vector2 alvo = naLinha ? onde.setaDireita + Vector2(-6.0f, 2.0f)
                                 : painel->OndeDaOpcao(q.foco) + Vector2(PainelDeMenu::MeiaLarguraDaSelecao() - 34.0f, 4.0f);
    mPonteiro = mPonteiro + (alvo - mPonteiro) * std::clamp(deltaTime * 16.0f, 0.0f, 1.0f);
    DesenharOPonteiro(mPonteiro, mClique > 0.0f);
}

void Ferreira::FecharOMenuDaMusica() {
    if (mPausaDaMusica) mPausaDaMusica->Mostrar(false);
    if (mNumeroDaMusica) {
        if (auto* t = mNumeroDaMusica->GetComponent<DrawTextComponent>()) t->SetIsVisible(false);
    }
    if (mMenuDaMusica >= 0) RetomarOCampo();
    mMenuDaMusica = -1;
    mCliquesOuvidos = 0;
    mClique = 0.0f;
    mAlunosNoMenu.clear();
}

void Ferreira::MostrarADica() {
    using namespace HudHostil;
    if (mMenusDaMusica == 0 || !MostraADica(mVolume, mMenuDaMusica >= 0, mDesdeOMenuDaMusica) ||
        mTeDaMusica >= kDuracoes[kEtapaDaMusica] - kSemFileirasNoFim) {
        Esconder(mEtiquetasDaMusica);
        mDicaAcesa = false;
        return;
    }
    mDicaAcesa = true;
    // O simbolo da pausa, piscando no meio do campo (por cima das notas), e o botao embaixo dele. O
    // fundo nao pisca: em cima dos blocos coloridos, so o fundo escuro deixa o simbolo legivel.
    const SDL_FRect c = Campo();
    const Vector2 meio(c.x + c.w / 2.0f, c.y + c.h * 0.42f);
    const bool aceso = Aceso(mRelogio, 0.4f);
    if (mLinhasDoContador) {
        const SDL_Color fundo{10, 12, 24, 235};
        const SDL_Color barra{255, 255, 255, static_cast<Uint8>(aceso ? 255 : 120)};
        const SDL_Color borda{255, 214, 90, static_cast<Uint8>(aceso ? 255 : 120)};
        mLinhasDoContador->Preencher(meio + Vector2(-46.0f, -46.0f), meio + Vector2(46.0f, 46.0f), fundo);
        for (int e = 0; e < 3; ++e) {
            const float o = static_cast<float>(e);
            const Vector2 a = meio + Vector2(-46.0f + o, -46.0f + o), b = meio + Vector2(46.0f - o, 46.0f - o);
            mLinhasDoContador->Acrescentar(Vector2(a.x, a.y), Vector2(b.x, a.y), borda);
            mLinhasDoContador->Acrescentar(Vector2(b.x, a.y), Vector2(b.x, b.y), borda);
            mLinhasDoContador->Acrescentar(Vector2(b.x, b.y), Vector2(a.x, b.y), borda);
            mLinhasDoContador->Acrescentar(Vector2(a.x, b.y), Vector2(a.x, a.y), borda);
        }
        mLinhasDoContador->Preencher(meio + Vector2(-22.0f, -26.0f), meio + Vector2(-7.0f, 26.0f), barra);
        mLinhasDoContador->Preencher(meio + Vector2(7.0f, -26.0f), meio + Vector2(22.0f, 26.0f), barra);
    }
    std::string botao = Painel::Nome(Painel::Sistema::Start);
    if (mScene && mScene->GetGame() && mScene->GetGame()->JeitoDoRodape() == Painel::Jeito::ComATecla) {
        botao += std::string(" (") + Painel::NomeDaTecla(Painel::Jogador::Um, Painel::Sistema::Start) + ")";
    }
    Escrever(Etiqueta(mEtiquetasDaMusica, 0, 320, 30), botao + ": abaixe o volume", meio + Vector2(0.0f, 76.0f));
}

void Ferreira::EsconderADica() {
    if (!mDicaAcesa) return;
    mDicaAcesa = false;
    Esconder(mEtiquetasDaMusica);
    // Na etapa da musica, a camada de cima so tem a dica.
    if (mLinhasDoContador) mLinhasDoContador->Limpar();
}

void Ferreira::DesmontarAMusica() {
    FecharOMenuDaMusica();
    for (FileiraViva& f : mFileiras) {
        for (NotaViva& n : f.notas) MatarTodos(n.blocos);
    }
    mFileiras.clear();
    mFileirasFeitas = 0;
    mNotasFeitas = 0;
    mRelogioDaMusica = 0.0f;
    mProximaFileira = 0.0f;
    mTeDaMusica = 0.0f;
    mMusicaComecou = false;
    mVolume = HudHostil::kVolumeDeSempre;
    mVolumeDoProfessor = HudHostil::kVolumeDeSempre;
    mVolumeVisto = static_cast<float>(HudHostil::kVolumeDeSempre);
    mMenusDaMusica = 0;
    mDesdeOMenuDaMusica = 0.0f;
    mDesdeQueOAlunoMexeu = 0.0f;
    Esconder(mEtiquetasDaMusica);
    mDicaAcesa = false;
    // A musica da batalha volta ao volume de sempre.
    if (mVolumeTocando >= 0.0f) {
        mVolumeTocando = -1.0f;
        if (Battle* b = Batalha()) b->DefinirVolumeDaMusica(1.0f);
    }
}

// ---- A pausa de verdade ----

std::vector<ExtrasDaPausa::Linha> Ferreira::LinhasDaPausaDeVerdade() const {
    using namespace HudHostil;
    if (mFase != kFase || mQuebrada >= 0.0f) return {};
    if (mEtapaAnterior == kEtapaDaMusica) {
        // A barra do volume, com o cadeado no piso que ele trancou.
        ExtrasDaPausa::Linha l;
        l.texto = kLinhaDaMusica;
        l.volume = mVolume;
        l.maximo = kVolumeMaximo;
        l.piso = PisoDoVolume(mVolumeDoProfessor);
        l.ajustavel = true;
        l.travada = mVolume <= l.piso;
        l.desce = AjustarOVolume(mVolume, mVolumeDoProfessor, -1).mudou;
        l.sobe = AjustarOVolume(mVolume, mVolumeDoProfessor, +1).mudou;
        return {l};
    }
    if (mEtapaAnterior == kEtapaDaCamera) {
        // As opcoes da camera, depois que ele mexeu nelas: o mesmo caminho do menu dele.
        const GrausDaCamera dele = GrausDe(mOpcoesDaCamera);
        if (dele.inverter == 0 && dele.suavizacao == 0 && dele.tremor == 0) return {};
        ExtrasDaPausa::Linha l;
        l.texto = kOpcaoDoProfessor;
        l.abre = true;
        return {l};
    }
    return {};
}

std::vector<ExtrasDaPausa::Linha> Ferreira::OpcoesDaPausaDeVerdade() const {
    using namespace HudHostil;
    const GrausDaCamera dele = GrausDe(mOpcoesDaCamera);
    const auto linhas = LinhasDoAluno(mGrausDaCamera);
    std::vector<ExtrasDaPausa::Linha> v;
    for (int k = 0; k < kLinhaDeVoltar; ++k) {
        ExtrasDaPausa::Linha l;
        l.texto = linhas[static_cast<size_t>(k)];
        l.ajustavel = true;
        l.travada = Travada(mGrausDaCamera, dele, k);
        l.desce = AjustarACamera(mGrausDaCamera, dele, k, -1).mudou;
        l.sobe = AjustarACamera(mGrausDaCamera, dele, k, +1).mudou;
        v.push_back(l);
    }
    return v;
}

ExtrasDaPausa::Resposta Ferreira::AjustarNaPausaDeVerdade(const int sub, const int passo) {
    using namespace HudHostil;
    ExtrasDaPausa::Resposta r;
    if (mFase != kFase || mQuebrada >= 0.0f) return r;
    if (mEtapaAnterior == kEtapaDaMusica && sub < 0) {
        // Com o menu dele aberto, quem esta com o controle e ele.
        if (mMenuDaMusica >= 0) {
            r.travou = true;
            return r;
        }
        const AjusteDoVolume a = AjustarOVolume(mVolume, mVolumeDoProfessor, passo);
        r.mudou = a.mudou;
        r.travou = a.travou;
        if (a.mudou) {
            // Vale na hora: as notas mudam de tamanho atras da pausa, e a musica junto.
            mVolume = a.volume;
            mVolumeVisto = static_cast<float>(a.volume);
            mDesdeQueOAlunoMexeu = 0.0f;
            PorAsNotasNoLugar(mTeDaMusica);
            AplicarOVolume(FatorDaMusicaAgora(mVolume));
        }
        return r;
    }
    if (mEtapaAnterior == kEtapaDaCamera && sub >= 0) {
        if (mMenuDaCamera >= 0) {
            r.travou = true;
            return r;
        }
        const AjusteDaCamera a = AjustarACamera(mGrausDaCamera, GrausDe(mOpcoesDaCamera), sub, passo);
        mGrausDaCamera = a.graus;
        r.mudou = a.mudou;
        r.travou = a.travou;
    }
    return r;
}
