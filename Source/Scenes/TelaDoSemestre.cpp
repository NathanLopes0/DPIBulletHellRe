//
// O Modo Semestre entre as provas, e o fim dele.
//

#include "TelaDoSemestre.h"
#include "TextoDeCena.h"

#include <algorithm>
#include <optional>
#include <utility>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "SonsDeMenu.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Entrada/Painel.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawCursorDeMenuComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Aluno/Boletim.h"
#include "../Curso/MateriasArquivo.h"
#include "../Curso/SemestreArquivo.h"
#include "../Interface/Destaque.h"
#include "../Interface/ProvaGamerAbre.h"
#include "../Interface/QuadroDasMelhorias.h"
#include "../Interface/QuadroDosPoderes.h"
#include "../Regras/Dificuldade.h"

namespace {
    /// Quanto o segundo aperto tem para pular a abertura da prova final: um so, de quem vinha apertando, nao a perde.
    constexpr float kJanelaDePular = 2.5f;

    /// Oito cartoes lado a lado, com um respiro para o da vez crescer (Destaque::kCresce).
    constexpr int kLarguraDoCartao = 130;
    constexpr int kAlturaDoCartao = 250;
    constexpr float kEntreCartoes = 143.0f;   ///< de um meio de cartao ao outro
    /// Com a prova final feita, nove.
    constexpr int kOitoCartoes = 8;
    constexpr int kLarguraDeNove = 118;
    constexpr float kEntreNove = 129.0f;
    /// A regra do modo - e, no fim, o recorde -, embaixo dos cartoes (da altura).
    constexpr float kRegraEm = 0.735f;
    /// Embaixo dela: o aviso do trancar e, no fim, as horas que o semestre rendeu.
    constexpr float kAvisoEm = 0.790f;
    /// As opcoes, entre o aviso e o rodape (px).
    constexpr float kOpcoesEm = 710.0f;
    constexpr float kLarguraDaOpcao = 300.0f;
    constexpr float kFolgaDaOpcao = 30.0f;
    /// As quatro juntas, na largura dos cartoes.
    constexpr float kLarguraDeQuatro = 268.0f;
    constexpr float kFolgaDeQuatro = 20.0f;
    constexpr float kAlturaDaOpcao = 46.0f;

    /// Quanto o START da prova final segura a tela: o som dele, menos o fim.
    constexpr float kEsperaDoStart = 0.9f;

    /// As camadas dos cartoes; os da substitutiva chegando tem as dela (ChegadaDaSubstitutiva).
    constexpr int kOrdemDaCaixa = 100;
    constexpr int kOrdemDoTexto = 255;

    // As cores da escolha da dificuldade: a da vez no mesmo dourado do cursor de la.
    const SDL_Color kFundo{34, 38, 48, 170};
    const DrawCartaoComponent::Cores kDaVez{{255, 214, 90, 255}, {58, 52, 34, 210}};
    const DrawCartaoComponent::Cores kAprovada{{130, 215, 150, 200}, kFundo};
    const DrawCartaoComponent::Cores kAprovadaAcesa{{150, 245, 172, 255}, {30, 62, 44, 215}};
    const DrawCartaoComponent::Cores kReprovada{{235, 100, 90, 220}, kFundo};
    const DrawCartaoComponent::Cores kReprovadaAcesa{{255, 112, 100, 255}, {66, 32, 34, 215}};
    const DrawCartaoComponent::Cores kApagada{{235, 235, 235, 40}, {34, 38, 48, 110}};
    // A prova final: o magenta do bug, que nenhuma outra prova usa.
    const DrawCartaoComponent::Cores kDaFinal{{200, 60, 190, 220}, {44, 16, 52, 220}};
    const DrawCartaoComponent::Cores kDaFinalAcesa{{255, 92, 236, 255}, {78, 22, 88, 235}};

    const Vector3 kApagado(0.55f, 0.57f, 0.62f);
    const Vector3 kVerde(0.55f, 0.86f, 0.6f);
    const Vector3 kVermelho(1.0f, 0.45f, 0.42f);
    const Vector3 kMagenta(1.0f, 0.55f, 0.94f);
}

TelaDoSemestre::TelaDoSemestre(Game* game)
    : Scene(game, SceneType::Semestre),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

DrawTextComponent* TelaDoSemestre::Texto(const std::string& conteudo, const float x, const float y,
                                         const int tamanho, const int larguraMaxima, const int linhas, const int ordem) {
    return CriarTexto(*this, mFonte.get(), conteudo, Vector2(x, y), tamanho, larguraMaxima, (tamanho + 8) * linhas,
                      ordem);
}

void TelaDoSemestre::Load() {

    CriarFundoDoCorredor(*this);

    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    const float meio = largura / 2.0f;

    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) {
        // Sem semestre nao ha o que mostrar: so a volta.
        Texto("SEMESTRE", meio, altura * 0.15f, 52, 760);
        mRodape = CriarRodape(*this, mFonte.get(), {});
        MostrarRodape();
        return;
    }

    // Antes de tudo: fechar o jogo nesta tela nao perde o semestre.
    if (!a->Acabou()) mGame->GuardarSemestre();

    auto* titulo = Texto(QuadroDoSemestre::Titulo(*a), meio, altura * 0.12f, 52, 900);
    if (a->Concluido()) titulo->SetColor(Color::Gold);
    else if (a->PerdeuNaFinal()) titulo->SetColor(kVermelho);
    auto* subtitulo = Texto(QuadroDoSemestre::Subtitulo(*a, Materias::Carregadas()), meio, altura * 0.21f, 24, 1100, 2);

    // Com a prova final por fazer, os cartoes das outras so estao aqui para quebrar.
    const bool aFinal = PerguntaDaFinal();
    if (aFinal) mComeco = a->NaSubstitutiva()              ? AberturaDaProvaFinal::Comeco::Substitutiva
                          : mGame->TirarAberturaDaFinal() ? AberturaDaProvaFinal::Comeco::Inteira
                                                          : AberturaDaProvaFinal::Comeco::Pronta;
    const int quantas = !aFinal                                               ? static_cast<int>(a->Provas().size())
                        : mComeco == AberturaDaProvaFinal::Comeco::Inteira ? a->Regulares()
                                                                           : 0;
    const float yDosCartoes = altura * 0.50f;
    mLarguraDoCartao = quantas > kOitoCartoes ? kLarguraDeNove : kLarguraDoCartao;
    const float entre = quantas > kOitoCartoes ? kEntreNove : kEntreCartoes;
    for (int k = 0; k < quantas; ++k) {
        const float x = meio + (static_cast<float>(k) - static_cast<float>(quantas - 1) / 2.0f) * entre;
        CriarCartao(k, x, yDosCartoes);
    }

    // A pergunta da prova final (D21), no lugar da regra do modo.
    if (aFinal) {
        AbrirAFinal(titulo, subtitulo);
    } else if (!a->Acabou()) {
        // A regra do modo, enquanto ele anda (requisitos-semestre.md, D5).
        if (const std::string regra = QuadroDoSemestre::Regra(*a); !regra.empty()) {
            Texto(regra, meio, altura * kRegraEm, 22, 900)->SetColor(a->NaSubstitutiva() ? Color::LightBlue : kApagado);
        }
        mAviso = Texto(" ", meio, altura * kAvisoEm, 24, 1000);
        CriarOpcoes();
    } else {
        CriarFrasesDoFim(altura * kRegraEm);
        std::vector<int> saldos;
        for (std::size_t quem = 0; quem < a->Alunos(); ++quem) saldos.push_back(mGame->HorasDe(quem).horas);
        const std::string horas = QuadroDasMelhorias::DoSemestre(mGame->HorasDoFimDoSemestre(), saldos, mGame->HorasPerdidasNoSemestre());
        if (!horas.empty()) Texto(horas, meio, altura * kAvisoEm, 22, 1100)->SetColor(a->PerdeuNaFinal() ? kVermelho : Color::Gold);
    }

    mRodape = CriarRodape(*this, mFonte.get(), {});
    MostrarRodape();
    mEntrada.Atualizar(0.0f);
    Brilhar();
}

void TelaDoSemestre::AbrirAFinal(DrawTextComponent* titulo, DrawTextComponent* subtitulo) {
    const Semestre::Andamento& a = *mGame->SemestreEmCurso();
    AberturaDaProvaFinal::Pedido pedido;
    pedido.comeco = mComeco;
    pedido.materia = a.Provas().back().materia;
    pedido.horas = Semestre::Carregadas().horas.daFinal;
    pedido.substitutiva = a.NaSubstitutiva();
    pedido.notaDeAntes = mGame->TirarNotaSubstituida();
    // A nota da primeira tentativa so vem na volta da luta: dali em diante, o quadro ja esta la.
    if (pedido.substitutiva && !pedido.notaDeAntes) pedido.comeco = AberturaDaProvaFinal::Comeco::Pronta;
    mAbertura = std::make_unique<AberturaDaProvaFinal>(*this, mFonte.get(), pedido, std::move(mParaQuebrar),
                                                       Vector2(static_cast<float>(mLarguraDoCartao), static_cast<float>(kAlturaDoCartao)),
                                                       titulo, subtitulo);
    if (!mAbertura->Chegando()) ConvidarParaAFinal();
}

void TelaDoSemestre::ConvidarParaAFinal() {
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    // Duas linhas, cada uma no meio da tela.
    const auto [abriu, vale] = QuadroDoSemestre::Convite(*mGame->SemestreEmCurso(), Semestre::Carregadas().horas.daFinal);
    Texto(abriu, meio, altura * kRegraEm - 4.0f, 23, 1120)->SetColor(kMagenta);
    Texto(vale, meio, altura * kRegraEm + 25.0f, 23, 1160)->SetColor(kMagenta);
    mAviso = Texto(" ", meio, altura * kAvisoEm + 18.0f, 24, 1000);
    CriarOpcoes();
    if (mRodape) MostrarRodape();
}

void TelaDoSemestre::CriarOpcoes() {
    const bool aFinal = PerguntaDaFinal();
    std::vector<std::pair<Opcao, const char*>> quais{{Opcao::Prova, aFinal ? "ENFRENTAR A PROVA FINAL" : "PRÓXIMA PROVA"}};
    if (QuadroDosPoderes::TemOQueVer(*mGame->SemestreEmCurso())) quais.emplace_back(Opcao::Poderes, "VER APRENDIZADOS");
    if (!Semestre::Carregadas().horas.Vazia()) quais.emplace_back(Opcao::Horas, "HORAS COMPLEMENTARES");
    // Sem guardar, quem tranca e o Botao 2.
    if (mGame->SemestreEstaGuardado()) {
        quais.emplace_back(Opcao::Trancar, !aFinal                                       ? "TRANCAR O SEMESTRE"
                                           : mGame->SemestreEmCurso()->NaSubstitutiva() ? "DESISTIR DA PROVA"
                                                                                         : "ENCERRAR O SEMESTRE");
    }
    if (quais.size() < 2) return;
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    const bool quatro = quais.size() > 3;
    const Vector2 tamanho(quatro ? kLarguraDeQuatro : kLarguraDaOpcao, kAlturaDaOpcao);
    const float entre = tamanho.x + (quatro ? kFolgaDeQuatro : kFolgaDaOpcao);
    for (std::size_t k = 0; k < quais.size(); ++k) {
        const float x = meio + (static_cast<float>(k) - static_cast<float>(quais.size() - 1) / 2.0f) * entre;
        mOpcoes.emplace_back(*this, mFonte.get(), quais[k].second, Vector2(x, kOpcoesEm), tamanho, quatro ? 20 : 24,
                             quais[k].first == Opcao::Trancar          ? BotaoDasHoras::Tom::Desistir
                             : aFinal && quais[k].first == Opcao::Prova ? BotaoDasHoras::Tom::Gamer
                                                                        : BotaoDasHoras::Tom::Normal);
        mQuais.push_back(quais[k].first);
    }
}

void TelaDoSemestre::Trancar() {
    if (mTrancando <= 0.0f) {
        mTrancando = kJanelaDeTrancar;
        MostrarRodape();
        return;
    }
    if (PerguntaDaFinal()) mGame->RecusarAFinal();
    else mGame->TrancarSemestre();
    mGame->RequestSceneChange(SceneType::Semestre);
}

bool TelaDoSemestre::PerguntaDaFinal() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    return a && a->NaFinal();
}

void TelaDoSemestre::VerOsPoderes() {
    SonsDeMenu::Confirmar(mGame);
    mGame->RequestSceneChange(SceneType::Poderes);
}

void TelaDoSemestre::AbrirALoja() {
    SonsDeMenu::Confirmar(mGame);
    mGame->RequestSceneChange(SceneType::Melhorias);
}

void TelaDoSemestre::CriarFrasesDoFim(const float y) {
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const std::string deUm = mGame->FraseDoFimDoSemestre(0);
    const std::string deDois = mGame->FraseDoFimDoSemestre(1);
    if (mGame->QuantosJogadores() == 1 || deUm == deDois) {
        if (!deUm.empty()) Texto(deUm, largura / 2.0f, y, 24, 1100)->SetColor(Color::Gold);
        return;
    }
    // Um dos dois ja tinha o recorde ou a mencao: cada frase na metade da tela e na cor de quem a ganhou.
    const float metade = largura / 2.0f;
    if (!deUm.empty()) Texto("J1: " + deUm, metade * 0.5f, y, 18, 570)->SetColor(CorDoTextoDoAluno(0));
    if (!deDois.empty()) Texto("J2: " + deDois, metade * 1.5f, y, 18, 570)->SetColor(CorDoTextoDoAluno(1));
}

void TelaDoSemestre::CriarCartao(const int prova, const float x, const float y) {
    using Estado = QuadroDoSemestre::Estado;
    const Semestre::Andamento& a = *mGame->SemestreEmCurso();
    const Estado estado = QuadroDoSemestre::EstadoDa(a, prova);
    const std::string fim = QuadroDoSemestre::FimDoCartao(a, prova);
    const Vector2 onde(x, y);
    // De volta da reprovacao: o cartao dela, e a substitutiva que chega por cima (ChegadaDaSubstitutiva).
    const std::optional<float> reprovada = estado == Estado::DaVez ? mGame->TirarNotaSubstituida() : std::nullopt;
    if (reprovada && a.NaSubstitutiva()) {
        using Chegada = ChegadaDaSubstitutiva;
        Chegada::Cartao velho = MontarCartao(prova, onde, Estado::Reprovada, Boletim::Nota(*reprovada), Chegada::kOrdemDoVelho,
                                             Chegada::kOrdemDoVelho + 5);
        Chegada::Cartao novo = MontarCartao(prova, onde, estado, fim, Chegada::kOrdemDoNovo, Chegada::kOrdemDoNovo + 5);
        mCartoes.push_back(novo.caixa);
        mChegada = std::make_unique<Chegada>(*this, onde, mLarguraDoCartao, kAlturaDoCartao, std::move(velho), std::move(novo));
        return;
    }
    const ChegadaDaSubstitutiva::Cartao cartao = MontarCartao(prova, onde, estado, fim, kOrdemDaCaixa, kOrdemDoTexto);
    mCartoes.push_back(cartao.caixa);
    if (a.NaFinal()) mParaQuebrar.push_back({onde, cartao.atores, kAprovadaAcesa.moldura, kAprovadaAcesa.fundo});
    // Entre duas provas os cartoes ja estavam na tela: so no comeco e no fim eles entram em fila.
    if (a.Acabou() || a.NaFinal() || (a.Feitas() == 0 && !a.NaSubstitutiva())) {
        for (Actor* ator : cartao.atores) mEntrada.Acrescentar(ator, prova);
    }
}

ChegadaDaSubstitutiva::Cartao TelaDoSemestre::MontarCartao(const int prova, const Vector2 onde,
                                                           const QuadroDoSemestre::Estado estado, const std::string& conteudoDoFim,
                                                           const int ordemDaCaixa, const int ordemDoTexto) {
    const Semestre::Andamento& a = *mGame->SemestreEmCurso();
    const Semestre::Prova& p = a.Provas()[static_cast<size_t>(prova)];
    const Materias::Materia* m = Materias::Carregadas().Por(p.materia);
    const bool apagado = estado == QuadroDoSemestre::Estado::Futura || estado == QuadroDoSemestre::Estado::Fora;

    DrawCartaoComponent::Cores parado = kApagada, aceso = kDaVez;
    if (p.aFinal && estado == QuadroDoSemestre::Estado::Aprovada) {
        parado = kDaFinal;
        aceso = kDaFinalAcesa;
    } else if (estado == QuadroDoSemestre::Estado::Aprovada) {
        parado = kAprovada;
        aceso = a.Concluido() ? kDaVez : kAprovadaAcesa;
    } else if (estado == QuadroDoSemestre::Estado::Reprovada) {
        parado = kReprovada;
        aceso = kReprovadaAcesa;
    }
    ChegadaDaSubstitutiva::Cartao cartao;
    auto caixa = std::make_unique<Actor>(this);
    caixa->SetPosition(onde);
    cartao.caixa = caixa->AddComponent<DrawCartaoComponent>(mLarguraDoCartao, kAlturaDoCartao, parado, aceso, ordemDaCaixa);
    cartao.caixa->SetCantoneiras(false);   // um cartao encosta no outro
    if (estado == QuadroDoSemestre::Estado::DaVez) {
        mEstouro = caixa->AddComponent<DrawCursorDeMenuComponent>(DrawCursorDeMenuComponent::Forma::Nenhuma, mLarguraDoCartao,
                                                                  kAlturaDoCartao, aceso.moldura, ordemDoTexto + 5);
    }
    cartao.atores.push_back(AddActor(std::move(caixa)));

    const int largura = mLarguraDoCartao - 12;
    auto texto = [&](const std::string& conteudo, const float dy, const int tamanho) {
        DrawTextComponent* t = Texto(conteudo, onde.x, onde.y + dy, tamanho, largura, 1, ordemDoTexto);
        cartao.atores.push_back(t->GetOwner());
        return t;
    };
    auto apagar = [&](DrawTextComponent* t) {
        if (apagado) t->SetColor(kApagado);
        return t;
    };
    const bool substitutiva = estado == QuadroDoSemestre::Estado::DaVez && a.NaSubstitutiva();
    texto(substitutiva ? "SUBSTITUTIVA" : p.aFinal ? "PROVA FINAL" : "PROVA " + std::to_string(prova + 1), -98.0f, 18)
        ->SetColor(substitutiva ? Color::Gold : p.aFinal ? kMagenta : kApagado);
    apagar(texto(m ? m->nome : "?", -62.0f, 30));
    // Com nove cartoes, mais estreitos, o nome do professor vai em duas linhas.
    const bool estreito = mLarguraDoCartao < kLarguraDoCartao;
    if (estreito) {
        DrawTextComponent* quem = Texto(m ? m->professor : "", onde.x, onde.y - 26.0f, 18, largura, 2, ordemDoTexto);
        cartao.atores.push_back(quem->GetOwner());
        apagar(quem);
    } else {
        apagar(texto(m ? m->professor : "", -28.0f, 22));
    }
    auto* nivel = texto(Dificuldade::Nome(p.nivel), 8.0f, 20);
    if (p.nivel == Dificuldade::Nivel::Dificil && !apagado) {
        const float* c = Dificuldade::kCorDoDificil;
        nivel->SetColor(Vector3(c[0], c[1], c[2]));
    } else {
        apagar(nivel);
    }

    auto* fim = texto(conteudoDoFim, 62.0f, estreito ? 22 : 28);
    switch (estado) {
        case QuadroDoSemestre::Estado::DaVez:     fim->SetColor(p.aFinal ? kMagenta : Color::Gold); break;
        case QuadroDoSemestre::Estado::Aprovada:  fim->SetColor(kVerde); break;
        case QuadroDoSemestre::Estado::Reprovada: fim->SetColor(kVermelho); break;
        default:                                  fim->SetColor(kApagado); break;
    }
    // A nota nao depende so da cor: a palavra vai embaixo (o modo daltonico).
    if (estado == QuadroDoSemestre::Estado::Aprovada || estado == QuadroDoSemestre::Estado::Reprovada) {
        const bool passou = estado == QuadroDoSemestre::Estado::Aprovada;
        texto(passou ? "aprovada" : "reprovada", 96.0f, 18)->SetColor(passou ? kVerde : kVermelho);
    }
    return cartao;
}

void TelaDoSemestre::Brilhar() {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return;
    const float pulso = Destaque::Pulso(mTempo);
    const float passou = Destaque::Suave(mTempo / kPassagem);
    if (mEstouro) mEstouro->SetEscolha(mConfirmacao.Tempo());
    for (size_t k = 0; k < mCartoes.size(); ++k) {
        const int prova = static_cast<int>(k);
        float foco = 0.0f;
        if (a->Provas()[k].aFinal) {
            foco = a->PassouNaFinal() || QuadroDoSemestre::EstadoDa(*a, prova) == QuadroDoSemestre::Estado::Reprovada ? 1.0f : 0.0f;
        } else if (a->Concluido()) {
            // A onda da vitoria: cada prova acende um pouco depois da anterior.
            foco = Destaque::Pulso(mTempo - kOndaEntreProvas * static_cast<float>(k));
        } else {
            switch (QuadroDoSemestre::EstadoDa(*a, prova)) {
                case QuadroDoSemestre::Estado::DaVez:     foco = prova == 0 || a->NaSubstitutiva() ? 1.0f : passou; break;
                case QuadroDoSemestre::Estado::Reprovada: foco = 1.0f; break;
                case QuadroDoSemestre::Estado::Aprovada:
                    foco = prova + 1 == a->Feitas() && !a->Acabou() && !a->NaSubstitutiva() ? 1.0f - passou : 0.0f;
                    break;
                default: break;
            }
        }
        mCartoes[k]->SetFoco(foco, a->Concluido() && !a->Provas()[k].aFinal ? 1.0f : pulso);
        mCartoes[k]->SetClarao(mConfirmacao.Clarao() && QuadroDoSemestre::EstadoDa(*a, prova) == QuadroDoSemestre::Estado::DaVez);
    }
}

void TelaDoSemestre::MostrarRodape() {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    std::vector<Painel::Acao> acoes;
    if (mAbertura && mAbertura->Chegando()) {
        // O primeiro aperto so mostra que da para pular.
        if (mPulando > 0.0f) acoes = {{Painel::Jogador::Um, Painel::Botao::Um, "apertar de novo para pular"}};
    } else if (a && !a->Acabou()) {
        if (mOpcoes.empty()) {
            acoes = {{Painel::Jogador::Um, Painel::Botao::Um, "fazer a prova"}};
        } else {
            acoes = {Painel::Manche(Painel::Jogador::Um, "escolher", Painel::kParaOsLados),
                     {Painel::Jogador::Um, Painel::Botao::Um, "confirmar"}};
            if (QuadroDosPoderes::TemOQueVer(*a)) acoes.push_back({Painel::Jogador::Um, Painel::Botao::Tres, "ver aprendizados"});
        }
        acoes.push_back({Painel::Jogador::Um, Painel::Botao::Dois,
                         mGame->SemestreEstaGuardado() ? "sair e continuar depois"
                         : !PerguntaDaFinal()    ? "trancar o semestre"
                         : a->NaSubstitutiva()   ? "desistir da prova" : "encerrar o semestre"});
    } else {
        if (TemOQueGastar()) {
            bool compra = false;
            for (std::size_t quem = 0; quem < a->Alunos(); ++quem) {
                compra = compra || HorasDoSemestre::PodeComprarAlguma(Semestre::Carregadas().horas, mGame->HorasDe(quem));
            }
            acoes = {{Painel::Jogador::Um, Painel::Botao::Um, compra ? "gastar as horas" : "ver as melhorias"},
                     {Painel::Jogador::Um, Painel::Botao::Dois, "voltar"}};
        } else {
            acoes = {{Painel::Jogador::Um, Painel::Botao::Um, "voltar"}};
        }
        if (a) acoes.push_back({Painel::Jogador::Um, Painel::Botao::Tres, "ver o ranking"});
    }
    if (mRodape) mRodape->SetAcoes(acoes);
    if (mAviso) {
        const bool guardado = mGame->SemestreEstaGuardado();
        const std::string qual = Painel::NoTexto(Painel::Jogador::Um, guardado ? Painel::Botao::Um : Painel::Botao::Dois,
                                                 mGame->JeitoDosBotoes(Painel::Jogador::Um));
        const std::string oQue = !PerguntaDaFinal()    ? " de novo para trancar o semestre."
                                 : a->NaSubstitutiva() ? " de novo para desistir: o semestre acaba em derrota."
                                                       : " de novo para encerrar sem a prova final.";
        mAviso->SetText(mTrancando > 0.0f ? "Aperte o " + qual + oQue : " ");
        mAviso->SetColor(kVermelho);
    }
}

void TelaDoSemestre::Seguir() {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (PerguntaDaFinal()) {
        // O START de fliperama: o botao dela pisca enquanto ele toca.
        if (auto* audio = mGame->GetAudio()) audio->PlaySound("gamer_start.wav", false);
        mConfirmacao.Comecar([this] { IrParaAProva(); }, kEsperaDoStart);
        return;
    }
    if (a && !a->Acabou()) {
        SonsDeMenu::Confirmar(mGame);
        mConfirmacao.Comecar([this] { IrParaAProva(); });
        return;
    }
    SonsDeMenu::Confirmar(mGame);
    if (TemOQueGastar()) {
        mGame->SairDoSemestre();
        mGame->RequestSceneChange(SceneType::Melhorias);
        return;
    }
    Sair();
}

void TelaDoSemestre::IrParaAProva() {
    if (PerguntaDaFinal()) mGame->AceitarAFinal();
    else mGame->IrParaAProvaDoSemestre();
}

bool TelaDoSemestre::TemOQueGastar() const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a || !a->Acabou() || mGame->HorasDoFimDoSemestre() <= 0) return false;
    for (std::size_t quem = 0; quem < a->Alunos(); ++quem) {
        if (!HorasDoSemestre::TemTodas(mGame->HorasDe(quem).niveis)) return true;
    }
    return false;
}

void TelaDoSemestre::Sair() {
    mGame->SairDoSemestre();
    mGame->VoltarAoModoSemestre();
}

void TelaDoSemestre::OnUpdate(const float deltaTime) {
    mTempo += deltaTime;
    // Quando a abertura falha, os cartoes sao dela.
    if (!mAbertura || mTempo < ProvaGamerAbre::kFalha) mEntrada.Atualizar(mTempo);
    mConfirmacao.Atualizar(deltaTime);
    Brilhar();
    if (mAbertura) {
        const bool chegando = mAbertura->Chegando();
        mAbertura->Atualizar(deltaTime);
        if (chegando && !mAbertura->Chegando()) ConvidarParaAFinal();
    }
    if (mPulando > 0.0f) {
        mPulando = std::max(0.0f, mPulando - deltaTime);
        if (mPulando <= 0.0f) MostrarRodape();
    }
    if (mChegada) {
        mChegada->Atualizar(deltaTime);
        if (mChegada->Terminou()) mChegada.reset();
    }
    for (std::size_t k = 0; k < mOpcoes.size(); ++k) {
        mOpcoes[k].Atualizar(deltaTime, k == mOpcao, Destaque::Pulso(mTempo));
        mOpcoes[k].Piscar(k == mOpcao && mConfirmacao.Andando() &&
                          static_cast<int>(mConfirmacao.Tempo() / Confirmacao::kPiscada) % 2 == 0);
    }
    if (mTrancando > 0.0f) {
        mTrancando -= deltaTime;
        if (mTrancando <= 0.0f) {
            mTrancando = 0.0f;
            MostrarRodape();
        }
    }
    // A simulacao com piloto joga o semestre inteiro sozinha (--semestre --piloto segue).
    const auto& sim = mGame->ConfiguracaoDaSimulacao();
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!mSeguiu && !mChegada && !(mAbertura && mAbertura->Chegando()) && sim.piloto != Simulacao::Piloto::Nenhum && a && !a->Acabou() && mTempo >= kEsperaNaSimulacao) {
        mSeguiu = true;
        IrParaAProva();
    }
}

void TelaDoSemestre::OnProcessInput(const Uint8* keyState) {
    // Em dupla qualquer um dos dois segue, como na escolha da dificuldade.
    const auto apertou = [&](const Painel::Botao botao) {
        return Painel::Apertado(keyState, Painel::Jogador::Um, botao) ||
               (mGame->QuantosJogadores() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, botao));
    };
    const bool confirmar = apertou(Painel::Botao::Um) || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool voltar = apertou(Painel::Botao::Dois) || keyState[SDL_SCANCODE_ESCAPE];

    // A substitutiva chegando: qualquer botao pula, e nenhum faz outra coisa antes de ela pousar.
    if (mChegada && mChegada->Segura()) {
        const bool um = mBordaConfirmar.Bateu(confirmar), dois = mBordaVoltar.Bateu(voltar);
        const bool tres = mBordaTres.Bateu(apertou(Painel::Botao::Tres));
        if (um || dois || tres) mChegada->Pular();
        return;
    }

    // A prova final chegando: o primeiro aperto avisa, e o segundo pula.
    if (mAbertura && mAbertura->Chegando()) {
        const bool um = mBordaConfirmar.Bateu(confirmar), dois = mBordaVoltar.Bateu(voltar);
        const bool tres = mBordaTres.Bateu(apertou(Painel::Botao::Tres));
        if (!(um || dois || tres) || !mAbertura->PodePular()) return;
        if (mPulando > 0.0f) {
            mPulando = 0.0f;
            mAbertura->Pular();
            ConvidarParaAFinal();
        } else {
            mPulando = kJanelaDePular;
            MostrarRodape();
        }
        return;
    }

    // Escolhida a prova, o cartao pisca: o mesmo botao pula, e os outros esperam.
    if (mConfirmacao.Andando()) {
        if (mBordaConfirmar.Bateu(confirmar)) mConfirmacao.Pular();
        return;
    }
    const auto empurrou = [&](const Painel::Direcao lado) {
        return Painel::Apertado(keyState, Painel::Jogador::Um, lado) ||
               (mGame->QuantosJogadores() > 1 && Painel::Apertado(keyState, Painel::Jogador::Dois, lado));
    };
    const bool esquerda = mBordaEsquerda.Bateu(empurrou(Painel::Direcao::Esquerda));
    const bool direita = mBordaDireita.Bateu(empurrou(Painel::Direcao::Direita));
    if (esquerda != direita && !mOpcoes.empty()) {
        mOpcao = (mOpcao + (direita ? 1 : mOpcoes.size() - 1)) % mOpcoes.size();
        SonsDeMenu::Mudar(mGame);
        // Sair do botao de trancar desiste do primeiro aperto.
        mTrancando = 0.0f;
        MostrarRodape();
    }
    if (mBordaConfirmar.Bateu(confirmar)) {
        switch (mQuais.empty() ? Opcao::Prova : mQuais[mOpcao]) {
            case Opcao::Prova:   Seguir(); break;
            case Opcao::Poderes: VerOsPoderes(); break;
            case Opcao::Horas:   AbrirALoja(); break;
            case Opcao::Trancar: Trancar(); break;
        }
        return;
    }
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const bool tres = mBordaTres.Bateu(apertou(Painel::Botao::Tres));
    if (tres && std::find(mQuais.begin(), mQuais.end(), Opcao::Poderes) != mQuais.end()) {
        VerOsPoderes();
        return;
    }
    // No fim, o ranking de semestres; ele volta para esta tela, com o semestre ainda aberto.
    if (tres && a && a->Acabou()) {
        mGame->PedirRanking(Game::PedidoDeRanking{true, 0, SceneType::Semestre, true});
        mGame->RequestSceneChange(SceneType::Ranking);
        return;
    }
    if (!mBordaVoltar.Bateu(voltar)) return;

    // Guardado, sair nao o perde: a faixa do modo, na tela de dificuldade, o continua.
    if (!a || a->Acabou() || mGame->SemestreEstaGuardado()) {
        Sair();
        return;
    }
    Trancar();
}
