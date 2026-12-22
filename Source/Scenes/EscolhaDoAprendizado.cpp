//
// Entre as provas do semestre: o que o aluno leva da que passou.
//

#include "EscolhaDoAprendizado.h"
#include "TextoDeCena.h"

#include <algorithm>
#include <cmath>

#include <SDL_scancode.h>

#include "FundoDeCena.h"
#include "../Motor/Game.h"
#include "../Motor/Font.h"
#include "../Motor/Fontes.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/CaminhosArquivo.h"
#include "../Entrada/Painel.h"
#include "../Interface/Destaque.h"
#include "../Interface/Hud.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Curso/Aprendizados/Combos.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Curso/MateriasArquivo.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawFaiscasComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawSimboloDaClasseComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/SimboloDaClasse.h"

namespace {
    // As cores das cartas do orientador, para as duas escolhas parecerem da mesma familia.
    const DrawCartaoComponent::Cores kCarta{{96, 118, 170, 220}, {12, 16, 34, 240}};
    const SDL_Color kFundoEmFoco{22, 28, 54, 250};
    const SDL_Color kMolduraDaPrevia{70, 86, 130, 230};
    const SDL_Color kFundoDaPrevia{6, 8, 18, 235};
    /// O brilho dos tracos da previa, como o dos poderes na luta (AprendizadosEmCampo), na escala dela.
    constexpr float kBrilhoDaPrevia = 4.0f;
    constexpr float kForcaDoBrilho = 0.4f;
    const SDL_Color kNada{0, 0, 0, 0};
    const SDL_Color kDourado{255, 214, 0, 255};
    const SDL_Color kBranco{255, 255, 255, 255};
    /// O ciano das conexoes: outro que o dourado do combo, para as duas nao se confundirem.
    const SDL_Color kCiano{110, 225, 235, 255};

    const Vector3 kCinza(0.62f, 0.65f, 0.72f);

    /// Quanto a carta sem o cursor escurece, e o clarao da escolhida no instante da escolha.
    constexpr float kForcaDoVeu = 74.0f;
    constexpr float kForcaDoClarao = 190.0f;
    constexpr float kDuracaoDoClarao = 0.24f;
    /// O carimbo cresce ate o tamanho dele neste tempo (s).
    constexpr float kDuracaoDoCarimbo = 0.2f;
    constexpr int kLarguraDoCarimbo = 270;
    constexpr int kAlturaDoCarimbo = 48;
    /// O tanto que a tela escurece atras de quem fecha um combo, e quando ela volta a clarear, antes de a
    /// carta voar para o caderno (s, contando do fim do anuncio).
    constexpr float kForcaDoVeuDaTela = 165.0f;
    constexpr float kClareia = 0.8f;
    /// O giro da carta no voo (graus), e quanto ela sai para o lado no meio dele (px).
    constexpr float kGiroNoVoo = -14.0f;
    constexpr float kCurvaDoVoo = 46.0f;
    /// As faiscas da carta que fecha um combo, e quanto delas se ve com o cursor noutra.
    constexpr int kFaiscasDaCarta = 18;
    constexpr float kFaiscasSemFoco = 0.6f;

    Vector3 ParaVector3(const SDL_Color& c) {
        return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f,
                       static_cast<float>(c.b) / 255.0f);
    }

    /// As marcas da previa, nas cores da batalha: o aluno branco, o professor lilas, o tiro dele
    /// vermelho, a Duvida branca e o efeito na cor do aluno - a dos efeitos na batalha.
    SDL_Color CorDaMarca(const Aprendizados::Marca marca) {
        switch (marca) {
            case Aprendizados::Marca::Aluno:           return kBranco;
            case Aprendizados::Marca::Professor:       return SDL_Color{178, 150, 250, 255};
            case Aprendizados::Marca::TiroDoProfessor: return SDL_Color{240, 96, 96, 255};
            case Aprendizados::Marca::Duvida:          return SDL_Color{235, 240, 255, 255};
            case Aprendizados::Marca::Apagado:         return SDL_Color{120, 128, 150, 255};
            case Aprendizados::Marca::Efeito: {
                const Hud::Rgb c = Hud::CorDoAluno(0);
                return SDL_Color{c.r, c.g, c.b, 255};
            }
        }
        return kBranco;
    }
}

EscolhaDoAprendizado::EscolhaDoAprendizado(Game* game)
    : Scene(game, SceneType::Aprendizado),
      mFonte(std::make_unique<Font>())
{
    mFonte->Load(Caminhos::Asset(Fontes::kJogo));
}

DrawTextComponent* EscolhaDoAprendizado::Texto(const std::string& conteudo, const Vector2& onde, const int tamanho,
                                               const int largura, const Vector3& cor, const int linhas,
                                               const int ordem) {
    DrawTextComponent* t = CriarTexto(*this, mFonte.get(), conteudo, onde, tamanho, largura, (tamanho + 8) * linhas, ordem);
    t->SetColor(cor);
    return t;
}

DrawTextComponent* EscolhaDoAprendizado::TextoDaCarta(const size_t indice, const std::string& conteudo,
                                                      const Vector2& onde, const int tamanho, const int largura,
                                                      const Vector3& cor, const int linhas, const int ordem) {
    DrawTextComponent* t = Texto(conteudo, onde, tamanho, largura, cor, linhas, OrdemDaCarta(indice, ordem));
    mCartas[indice].pecas.emplace_back(t->GetOwner(), onde);
    return t;
}

DrawTextComponent* EscolhaDoAprendizado::Etiqueta(const size_t indice, const std::string& conteudo,
                                                  const Vector2& centro, const int largura, const SDL_Color cor) {
    auto caixa = std::make_unique<Actor>(this);
    caixa->SetPosition(centro);
    caixa->AddComponent<DrawCaixaComponent>(largura, 22, cor, kFundoDaPrevia, 1, OrdemDaCarta(indice, kDaCartaAPrevia + 2));
    mCartas[indice].pecas.emplace_back(AddActor(std::move(caixa)), centro);
    return TextoDaCarta(indice, conteudo, centro, 14, largura - 6, ParaVector3(cor), 1, kDaCartaAPrevia + 3);
}

void EscolhaDoAprendizado::Load() {

    CriarFundoDoCorredor(*this);

    for (const Aprendizados::Id id : mGame->CartasDoSemestre()) {
        CartaNaTela carta;
        carta.id = id;
        mCartas.push_back(carta);
    }

    // As cartas centradas, quantas vierem (ate tres).
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    const float primeira = -0.5f * static_cast<float>(mCartas.size() - (mCartas.empty() ? 0 : 1));
    for (size_t i = 0; i < mCartas.size(); ++i) {
        mCartas[i].centro = Vector2(meio + (primeira + static_cast<float>(i)) * kEntreCartas, kCartaY);
    }

    CriarCabecalho();
    auto veu = std::make_unique<Actor>(this);
    veu->SetPosition(Vector2(meio, static_cast<float>(mGame->GetWindowHeight()) / 2.0f));
    mVeuDaTela = veu->AddComponent<DrawCaixaComponent>(mGame->GetWindowWidth(), mGame->GetWindowHeight(), kNada, kNada, 0,
                                                       kOrdemDoVeuDaTela);
    AddActor(std::move(veu));
    for (size_t i = 0; i < mCartas.size(); ++i) CriarCarta(i);
    mEstado = Texto(" ", Vector2(meio, 712.0f), 18, 1240, kCinza, 1, kOrdemDasFaiscas);

    CriarRodape();
    Atualizar();
    if (!mCartas.empty()) mCartas[static_cast<size_t>(mCursor)].foco = 1.0f;
    Animar(0.0f);
}

void EscolhaDoAprendizado::CriarCabecalho() {

    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    Texto("ESCOLHA UM APRENDIZADO", Vector2(meio, 36.0f), 30, 700, Color::White);

    // A materia que acabou de passar: a prova da escolha (Semestre::Andamento::ProvaDaEscolha).
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const Semestre::Prova* prova = a ? a->ProvaDaEscolha() : nullptr;
    const Materias::Materia* m = prova ? Materias::Carregadas().Por(prova->materia) : nullptr;
    std::string subtitulo = "O que você leva para as próximas provas?";
    if (m) {
        const std::string qual = m->nomeCompleto.empty() ? m->nome : m->nome + " (" + m->nomeCompleto + ")";
        subtitulo = "Aprovado em " + qual + ": o que você leva para as próximas provas?";
    }
    Texto(subtitulo, Vector2(meio, 72.0f), 20, 1100, Color::LightBlue);
    if (a) mCaderno = Texto(QuadroDoSemestre::Caderno(a->Caderno()), Vector2(meio, kCadernoY), 18, 1100, Color::LightYellow);
    // As conexoes que ele ja tem, logo embaixo.
    const std::string conexoes = a ? QuadroDoSemestre::Conexoes(a->Caderno()) : "";
    mConexoes = Texto(conexoes.empty() ? " " : conexoes, Vector2(meio, 126.0f), 16, 1100, ParaVector3(kCiano));
}

void EscolhaDoAprendizado::CriarCarta(const size_t indice) {

    CartaNaTela& carta = mCartas[indice];
    const Aprendizados::Descricao& d = Aprendizados::Da(carta.id);
    const Vector2 topo = carta.centro + Vector2(0.0f, -kAltura / 2.0f);
    const int largura = static_cast<int>(kLargura) - 30;
    const int w = static_cast<int>(kLargura), h = static_cast<int>(kAltura);
    const SDL_Color cor = SimboloDaClasse::Cor(d.tipo);

    // Um ator no lugar 'onde' da carta, que anda com ela.
    const auto peca = [&](const Vector2& onde) {
        auto ator = std::make_unique<Actor>(this);
        ator->SetPosition(onde);
        carta.pecas.emplace_back(ator.get(), onde);
        return AddActor(std::move(ator));
    };

    // A folha abre antes de tudo o que e da carta, e fecha depois (DrawFolhaComponent).
    Actor* fundo = peca(carta.centro);
    carta.folha = fundo->AddComponent<DrawFolhaComponent>(SDL_FRect{}, mTexturaDasFolhas, OrdemDaCarta(indice, kDaCartaAFolha));
    carta.caixa = fundo->AddComponent<DrawCartaoComponent>(w, h, kCarta, DrawCartaoComponent::Cores{cor, kFundoEmFoco},
                                                           OrdemDaCarta(indice, kDaCartaACaixa));
    const DrawCartaoComponent::Cores semCor{kNada, kNada};
    carta.veu = fundo->AddComponent<DrawCartaoComponent>(w, h, semCor, semCor, OrdemDaCarta(indice, kDaCartaOVeu));
    fundo->AddComponent<DrawFimDaFolhaComponent>(carta.folha, OrdemDaCarta(indice, kDaCartaOFimDaFolha));
    carta.verso = fundo->AddComponent<DrawVersoDaCartaComponent>(d.tipo, w, h, OrdemDaCarta(indice, kDaCartaOVerso));

    // Em cima, a classe, com o simbolo dela, e quantos dela o aluno ja tem (S12): tres da mesma dao o
    // combo dela.
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const std::string classe = a ? Aprendizados::Combos::Etiqueta(a->Caderno(), d.tipo) : Aprendizados::NomeDoTipo(d.tipo);
    carta.classe = Etiqueta(indice, classe, topo + Vector2(0.0f, kEtiquetasEm), kLarguraDaEtiqueta, cor);
    peca(topo + Vector2(kSimboloEm, kEtiquetasEm))
        ->AddComponent<DrawSimboloDaClasseComponent>(d.tipo, kRaioDoSimbolo, OrdemDaCarta(indice, kDaCartaAPrevia + 3));
    // A carta que fecha a classe diz qual combo vem junto.
    const std::optional<Aprendizados::Id> combo = a ? Aprendizados::Combos::Fecha(a->Caderno(), carta.id) : std::nullopt;
    if (combo) {
        Etiqueta(indice, "+ COMBO: " + Aprendizados::Da(*combo).nome, topo + Vector2(0.0f, kComboEm), kLarguraDoCombo,
                 kDourado);
    }

    TextoDaCarta(indice, d.nome, topo + Vector2(0.0f, kNomeEm), 28, largura, Color::White);

    // A materia de onde ele vem, e quem a da.
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(materias.IndiceDe(d.materia));
    std::string deOnde = m ? m->nome : d.materia;
    if (m && !m->professor.empty()) deOnde += " · Prof. " + m->professor;
    TextoDaCarta(indice, deOnde, topo + Vector2(0.0f, kMateriaEm), 17, largura, Color::LightYellow);

    // O campo em miniatura, e o poder funcionando dentro dele.
    const Vector2 meio = topo + Vector2(0.0f, kPreviaEm);
    Actor* campo = peca(meio);
    campo->AddComponent<DrawCaixaComponent>(static_cast<int>(kPreviaLargura) + 8, static_cast<int>(kPreviaAltura) + 8,
                                            kMolduraDaPrevia, kFundoDaPrevia, 1, OrdemDaCarta(indice, kDaCartaAPrevia));
    carta.previa = campo->AddComponent<DrawLinhasComponent>(OrdemDaCarta(indice, kDaCartaAPrevia + 1));
    carta.previa->DefinirBrilho(kBrilhoDaPrevia, kForcaDoBrilho);
    carta.canto = meio - Vector2(kPreviaLargura / 2.0f, kPreviaAltura / 2.0f);
    // Os rotulos andam com a previa, e nao com as pecas (DesenharPrevias).
    for (DrawTextComponent*& r : carta.rotulos) {
        r = Texto(" ", meio, 13, 150, Color::White, 1, OrdemDaCarta(indice, kDaCartaAPrevia + 3));
        r->SetIsVisible(false);
    }

    carta.legenda = TextoDaCarta(indice, " ", topo + Vector2(0.0f, kLegendaEm), 15, largura, Color::White);
    TextoDaCarta(indice, d.linha, topo + Vector2(0.0f, kLinhaEm), 16, largura, Color::LightYellow, 2);

    // As contas: de quanto em quanto tempo, por quanto, quantos.
    TextoDaCarta(indice, d.conta, topo + Vector2(0.0f, kContaEm), 15, largura, Color::LightBlue, 3);

    // A carta que fecha uma conexao com o que o aluno ja tem diz qual, no pe dela.
    const std::vector<Aprendizados::Conexao> conexoes =
        a ? Aprendizados::Conexoes::Fecha(a->Caderno(), carta.id) : std::vector<Aprendizados::Conexao>{};
    if (!conexoes.empty()) {
        Etiqueta(indice, "ATIVA CONEXÃO: " + Aprendizados::Conexoes::Da(conexoes.front()).nome,
                 topo + Vector2(0.0f, kConexaoEm), kLarguraDaConexao, kCiano);
    }

    // A que fecha um dos dois se destaca antes da escolha: as faiscas em volta, na cor da etiqueta.
    const SDL_Color festa = conexoes.empty() ? kDourado : kCiano;
    if (combo || !conexoes.empty()) {
        carta.faiscas = peca(carta.centro)->AddComponent<DrawFaiscasComponent>(w, h, festa, kFaiscasDaCarta, kOrdemDasFaiscas);
    }

    // O carimbo da escolhida, no campo em miniatura, com a fita atras dele.
    const DrawCartaoComponent::Cores fita{festa, {14, 16, 30, 255}};
    carta.fita = peca(meio)->AddComponent<DrawCartaoComponent>(kLarguraDoCarimbo, kAlturaDoCarimbo, fita, fita,
                                                               OrdemDaCarta(indice, kDaCartaOCarimbo));
    carta.fita->SetIsVisible(false);
    carta.carimbo = TextoDaCarta(indice, " ", meio, 34, kLarguraDoCarimbo - 16, ParaVector3(festa), 1, kDaCartaOCarimbo + 1);
    carta.carimbo->SetIsVisible(false);
}

std::string EscolhaDoAprendizado::ExplicacaoDaCarta(const CartaNaTela& carta) const {
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return "";
    const std::vector<Aprendizados::Conexao> conexoes = Aprendizados::Conexoes::Fecha(a->Caderno(), carta.id);
    const std::optional<Aprendizados::Id> combo = Aprendizados::Combos::Fecha(a->Caderno(), carta.id);
    if (!conexoes.empty() && combo) {
        return "Ativa a conexão " + Aprendizados::Conexoes::Da(conexoes.front()).nome + " e fecha o combo " +
               Aprendizados::Da(*combo).nome + ".";
    }
    if (!conexoes.empty()) {
        const Aprendizados::Conexoes::Descricao& c = Aprendizados::Conexoes::Da(conexoes.front());
        return "ATIVA CONEXÃO " + c.nome + ": " + c.linha;
    }
    if (combo) return "FECHA O COMBO " + Aprendizados::Da(*combo).nome + ": " + Aprendizados::Da(*combo).linha;
    return "";
}

void EscolhaDoAprendizado::CriarRodape() {
    const float meio = static_cast<float>(mGame->GetWindowWidth()) / 2.0f;
    const float base = static_cast<float>(mGame->GetWindowHeight()) - 34.0f;
    Texto(Painel::Rodape({Painel::Manche(Painel::Jogador::Um, "escolher"),
                          {Painel::Jogador::Um, Painel::Botao::Um, "aprender"}},
                         mGame->JeitoDoRodape()),
          Vector2(meio, base), 22, 1100, Color::White);
}

void EscolhaDoAprendizado::DesenharPrevias() {

    for (size_t i = 0; i < mCartas.size(); ++i) {
        CartaNaTela& carta = mCartas[i];
        carta.previa->Limpar();

        const float tempo = std::max(0.0f, mTempo - kAtrasoEntrePrevias * static_cast<float>(i));
        const Aprendizados::Quadro quadro = Aprendizados::Previa(carta.id, tempo);
        const auto noCampo = [&carta](const float x, const float y) {
            return carta.canto + Vector2(x * kPreviaLargura, y * kPreviaAltura - carta.sobe);
        };
        DrawLinhasComponent& l = *carta.previa;

        for (const Aprendizados::Traco& t : quadro.tracos) {
            l.Acrescentar(noCampo(t.x0, t.y0), noCampo(t.x1, t.y1), CorDaMarca(t.cor));
        }
        for (const Aprendizados::Ponto& p : quadro.pontos) {
            const Vector2 c = noCampo(p.x, p.y);
            const SDL_Color cor = CorDaMarca(p.marca);
            const auto poligono = [&](const std::vector<Vector2>& cantos) {
                for (size_t k = 0; k < cantos.size(); ++k) l.Acrescentar(c + cantos[k], c + cantos[(k + 1) % cantos.size()], cor);
            };
            switch (p.marca) {
                case Aprendizados::Marca::Aluno:       // um triangulo, de ponta para cima
                case Aprendizados::Marca::Apagado:     // o mesmo, apagado: a copia, o contorno
                    poligono({Vector2(0.0f, -7.0f), Vector2(6.0f, 5.0f), Vector2(-6.0f, 5.0f)});
                    break;
                case Aprendizados::Marca::Professor:   // o cartao do professor
                    poligono({Vector2(-9.0f, -7.0f), Vector2(9.0f, -7.0f), Vector2(9.0f, 7.0f), Vector2(-9.0f, 7.0f)});
                    poligono({Vector2(-5.0f, -3.0f), Vector2(5.0f, -3.0f), Vector2(5.0f, 3.0f), Vector2(-5.0f, 3.0f)});
                    break;
                case Aprendizados::Marca::Duvida:      // o balao, com a ponta embaixo
                    poligono({Vector2(-4.0f, -3.5f), Vector2(4.0f, -3.5f), Vector2(4.0f, 2.5f), Vector2(-1.0f, 2.5f),
                              Vector2(-3.0f, 5.0f), Vector2(-3.0f, 2.5f), Vector2(-4.0f, 2.5f)});
                    break;
                case Aprendizados::Marca::TiroDoProfessor:
                case Aprendizados::Marca::Efeito:
                    poligono({Vector2(0.0f, -3.0f), Vector2(3.0f, 0.0f), Vector2(0.0f, 3.0f), Vector2(-3.0f, 0.0f)});
                    poligono({Vector2(0.0f, -1.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), Vector2(-1.0f, 0.0f)});
                    break;
            }
        }

        // Os rotulos e a legenda so sao reescritos quando mudam.
        for (size_t k = 0; k < carta.rotulos.size(); ++k) {
            DrawTextComponent* r = carta.rotulos[k];
            if (k >= quadro.rotulos.size()) {
                r->SetIsVisible(false);
                continue;
            }
            const Aprendizados::Rotulo& rotulo = quadro.rotulos[k];
            if (rotulo.texto != carta.rotulosEscritos[k]) {
                carta.rotulosEscritos[k] = rotulo.texto;
                r->SetText(rotulo.texto);
            }
            r->GetOwner()->SetPosition(noCampo(rotulo.x, rotulo.y));
            r->SetIsVisible(true);
        }
        if (quadro.legenda != carta.escrita) {
            carta.escrita = quadro.legenda;
            carta.legenda->SetText(quadro.legenda.empty() ? std::string(" ") : quadro.legenda);
        }
    }
}

void EscolhaDoAprendizado::Aprender() {

    if (mEscolhida >= 0 || mCartas.empty()) return;
    mEscolhida = mCursor;
    mAnunciando = 0.0f;
    CartaNaTela& carta = mCartas[static_cast<size_t>(mEscolhida)];
    // A carta que fecha a classe traz o combo junto (S12): o andamento o poe no caderno.
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const std::optional<Aprendizados::Id> combo = a ? Aprendizados::Combos::Fecha(a->Caderno(), carta.id) : std::nullopt;
    const std::vector<Aprendizados::Conexao> conexoes =
        a ? Aprendizados::Conexoes::Fecha(a->Caderno(), carta.id) : std::vector<Aprendizados::Conexao>{};
    mGame->AprenderNoSemestre(carta.id);
    if (auto* audio = mGame->GetAudio()) {
        audio->PlaySound("powerup.wav", false);
        // A conexao tem o som dela, por cima.
        if (!conexoes.empty()) audio->PlaySound("destrancou.wav", false);
    }

    // As outras se desfazem (AnimarCarta); a escolhida ganha o carimbo, no meio do campo dela.
    mGrande = combo.has_value() || !conexoes.empty();
    if (a) carta.classe->SetText(Aprendizados::Combos::Etiqueta(a->Caderno(), Aprendizados::Da(carta.id).tipo));
    carta.carimbo->SetText(!conexoes.empty() ? "CONEXÃO!" : combo ? "COMBO!" : "APRENDIDO!");
    carta.carimbo->SetIsVisible(true);
    carta.fita->SetIsVisible(true);
    std::string feito = "Você aprendeu " + Aprendizados::Da(carta.id).nome;
    if (combo) feito += (conexoes.empty() ? " e fechou o combo " : ", fechou o combo ") + Aprendizados::Da(*combo).nome;
    if (!conexoes.empty()) feito += " e ativou a conexão " + Aprendizados::Conexoes::Da(conexoes.front()).nome;
    mEstado->SetText(feito + ".");
    mEstado->SetColor(ParaVector3(kDourado));
    Atualizar();
}

void EscolhaDoAprendizado::Animar(const float deltaTime) {
    for (size_t i = 0; i < mCartas.size(); ++i) AnimarCarta(i, deltaTime);

    // Atras de quem fechou um combo a tela escurece, e volta a clarear antes do voo para o caderno.
    if (mGrande) {
        const float clareia = Destaque::Suave((mAnunciando - (DuracaoDoAnuncio() - kClareia)) / 0.2f);
        const float veu = Destaque::Suave(mAnunciando / 0.18f) * (1.0f - clareia);
        mVeuDaTela->SetFundo({0, 0, 0, static_cast<Uint8>(kForcaDoVeuDaTela * veu)});
    }
    if (mEscolhida >= 0 && !mPousou && Destaque::Voo(mAnunciando, DuracaoDoAnuncio()) >= 1.0f) Pousar();
}

void EscolhaDoAprendizado::AnimarCarta(const size_t indice, const float deltaTime) {
    CartaNaTela& carta = mCartas[indice];
    const int i = static_cast<int>(indice);
    const bool escolhida = i == mEscolhida;
    carta.foco = Destaque::Andar(carta.foco, i == (mEscolhida >= 0 ? mEscolhida : mCursor), deltaTime);
    const float foco = Destaque::Suave(carta.foco);

    // Em foco a carta inteira sobe; entrando, ela ainda vem de baixo. Quem escolhe antes de ela chegar
    // nao espera: a carta ja esta no lugar.
    const float andamento = mEscolhida >= 0 ? 1.0f : Destaque::AndamentoDaVirada(mTempo, i);
    const Destaque::Virada virada = Destaque::ViradaEm(andamento);
    carta.sobe = kSobe * foco - virada.descida;
    const Vector2 desvio(0.0f, -carta.sobe);
    for (const auto& [ator, lugar] : carta.pecas) ator->SetPosition(lugar + desvio);
    const Vector2 centro = carta.centro + desvio;
    carta.caixa->SetFoco(carta.foco, Destaque::Pulso(mTempo));

    // O veu de quem nao esta com o cursor; na escolhida, o clarao da escolha.
    const float clarao = escolhida ? 1.0f - Destaque::Suave(mAnunciando / kDuracaoDoClarao) : 0.0f;
    const SDL_Color veu = clarao > 0.0f ? SDL_Color{255, 255, 255, static_cast<Uint8>(kForcaDoClarao * clarao)}
                                        : SDL_Color{0, 0, 0, static_cast<Uint8>(kForcaDoVeu * (1.0f - foco))};
    carta.veu->SetCores({kNada, veu}, {kNada, veu});
    if (escolhida) {
        const float cresce = std::min(1.0f, Destaque::Estalo(mAnunciando / kDuracaoDoCarimbo));
        carta.carimbo->SetTamanho(std::max(1, static_cast<int>(static_cast<float>(kLarguraDoCarimbo - 16) * cresce)),
                                  std::max(1, static_cast<int>(static_cast<float>(kAlturaDoCarimbo - 4) * cresce)));
    }

    // A folha: virando na entrada, voando para o caderno a escolhida, e se desfazendo as outras.
    carta.folha->SetArea({centro.x - kLargura / 2.0f - kFolgaDaFolha, centro.y - kAltura / 2.0f - kFolgaDaFolha,
                          kLargura + 2.0f * kFolgaDaFolha, kAltura + 2.0f * kFolgaDaFolha});
    DrawFolhaComponent::Pose pose;
    pose.centro = centro;
    bool naFolha = andamento < 1.0f;
    if (naFolha) {
        pose.escalaX = virada.largura;
        pose.opacidade = virada.frente ? 1.0f : 0.0f;
    }
    const bool deCostas = andamento > 0.0f && !virada.frente;
    carta.verso->SetLargura(deCostas ? virada.largura : 0.0f);

    const float voo = escolhida ? Destaque::Voo(mAnunciando, DuracaoDoAnuncio()) : 0.0f;
    if (mEscolhida >= 0 && !escolhida) {
        naFolha = true;
        pose.desfeita = Destaque::Desfeita(mAnunciando);
    } else if (voo > 0.0f) {
        naFolha = true;
        const Vector2 caderno(static_cast<float>(mGame->GetWindowWidth()) / 2.0f, kCadernoY);
        pose.centro = Vector2::Lerp(centro, caderno, voo) + Vector2(kCurvaDoVoo * std::sin(Math::Pi * voo), 0.0f);
        pose.escalaX = pose.escalaY = Destaque::EscalaNoVoo(voo);
        pose.angulo = kGiroNoVoo * voo;
        pose.opacidade = voo >= 1.0f ? 0.0f : 1.0f;
    }
    if (naFolha) carta.folha->SetPose(pose);
    else carta.folha->SemPose();

    if (!carta.faiscas) return;
    carta.faiscas->SetTempo(mTempo);
    // Elas aparecem com a carta ja de frente; escolhida uma, so as dela seguem, e ate o voo.
    float vistas = andamento >= 1.0f ? kFaiscasSemFoco + (1.0f - kFaiscasSemFoco) * foco : 0.0f;
    if (mEscolhida >= 0) vistas = escolhida && voo <= 0.0f ? 1.0f : 0.0f;
    carta.faiscas->SetForca(vistas);
    carta.faiscas->SetOndas(escolhida ? mAnunciando : -1.0f);
}

void EscolhaDoAprendizado::Pousar() {
    mPousou = true;
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return;
    if (mCaderno) {
        mCaderno->SetText(QuadroDoSemestre::Caderno(a->Caderno()));
        mCaderno->SetColor(ParaVector3(kDourado));
    }
    const std::string conexoes = QuadroDoSemestre::Conexoes(a->Caderno());
    if (mConexoes && !conexoes.empty()) mConexoes->SetText(conexoes);
}

void EscolhaDoAprendizado::Atualizar() {
    if (mCartas.empty()) return;
    mCursor = std::clamp(mCursor, 0, static_cast<int>(mCartas.size()) - 1);
    if (mEscolhida >= 0) return;
    // A carta no cursor que fecha conexao ou combo explica o que vem, antes da confirmacao.
    const std::string explicacao = ExplicacaoDaCarta(mCartas[static_cast<size_t>(mCursor)]);
    mEstado->SetText(explicacao.empty() ? "Os aprendizados agem sozinhos na luta, de tempos em tempos." : explicacao);
    // Na cor da etiqueta: ciano a conexao, dourado o combo.
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const bool conexao = a && !Aprendizados::Conexoes::Fecha(a->Caderno(), mCartas[static_cast<size_t>(mCursor)].id).empty();
    mEstado->SetColor(explicacao.empty() ? kCinza : ParaVector3(conexao ? kCiano : kDourado));
}

void EscolhaDoAprendizado::OnProcessInput(const Uint8* keyState) {
    if (mSaindo) return;
    const bool esquerda = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Esquerda);
    const bool direita = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Direita);
    const bool confirmar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um)
                        || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];
    const bool confirmou = mBordaConfirmar.Bateu(confirmar);
    if (mEscolhida >= 0) {
        // Quem ja viu o anuncio segue na hora.
        if (confirmou) mAnunciando = DuracaoDoAnuncio();
        return;
    }

    if (mBordaEsquerda.Bateu(esquerda) && mCursor > 0) {
        --mCursor;
        Atualizar();
    }
    if (mBordaDireita.Bateu(direita) && mCursor + 1 < static_cast<int>(mCartas.size())) {
        ++mCursor;
        Atualizar();
    }
    if (confirmou) Aprender();
}

void EscolhaDoAprendizado::OnUpdate(const float deltaTime) {

    if (mSaindo) return;
    mTempo += deltaTime;

    // Sem carta nao ha o que escolher: o semestre segue (Game::SeguirNoSemestre pula a escolha).
    if (mCartas.empty()) {
        mSaindo = true;
        mGame->SeguirNoSemestre();
        return;
    }

    // A simulacao com piloto joga o semestre inteiro sozinha: fica com a carta do rodizio (S10), ou,
    // com --aprendizados montador, com a da classe que ele mais tem (S12).
    const bool piloto = mGame->ConfiguracaoDaSimulacao().piloto != Simulacao::Piloto::Nenhum;
    if (piloto && mEscolhida < 0 && mTempo >= kEsperaNaSimulacao) {
        const Semestre::Andamento* a = mGame->SemestreEmCurso();
        if (a && mGame->ConfiguracaoDaSimulacao().aprendizados == "montador") {
            std::vector<Aprendizados::Id> ids;
            for (const CartaNaTela& c : mCartas) ids.push_back(c.id);
            mCursor = std::max(0, Semestre::CartaDoMontador(a->Caderno(), ids));
        } else {
            mCursor = std::max(0, Semestre::CartaDoPiloto(a ? a->Feitas() - 1 : 0, static_cast<int>(mCartas.size())));
        }
        Aprender();
    }

    if (mEscolhida >= 0) mAnunciando += deltaTime;
    Animar(deltaTime);
    DesenharPrevias();
    if (mEscolhida < 0 || mAnunciando < DuracaoDoAnuncio()) return;

    mSaindo = true;
    mGame->RequestSceneChange(SceneType::Semestre);
}
