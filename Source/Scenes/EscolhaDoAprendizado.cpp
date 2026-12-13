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
#include "../Interface/Hud.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Curso/Aprendizados/Combos.h"
#include "../Curso/Aprendizados/Conexoes.h"
#include "../Curso/MateriasArquivo.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"

namespace {
    // As cores das cartas do orientador, para as duas escolhas parecerem da mesma familia.
    const SDL_Color kMolduraDaCarta{96, 118, 170, 220};
    const SDL_Color kMolduraApagada{60, 66, 90, 120};
    const SDL_Color kFundoDaCarta{10, 14, 30, 215};
    const SDL_Color kMolduraDaPrevia{70, 86, 130, 230};
    const SDL_Color kFundoDaPrevia{6, 8, 18, 235};
    const SDL_Color kSemFundo{0, 0, 0, 0};
    const SDL_Color kDourado{255, 214, 0, 255};
    const SDL_Color kBranco{255, 255, 255, 255};
    /// O ciano das conexoes: outro que o dourado do combo, para as duas nao se confundirem.
    const SDL_Color kCiano{110, 225, 235, 255};

    const Vector3 kApagado(0.42f, 0.45f, 0.52f);
    const Vector3 kCinza(0.62f, 0.65f, 0.72f);

    SDL_Color CorDoTipo(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:      return SDL_Color{120, 200, 255, 255};
            case Aprendizados::Tipo::Movimento: return SDL_Color{255, 190, 100, 255};
            case Aprendizados::Tipo::Defesa:    return SDL_Color{130, 215, 150, 255};
            case Aprendizados::Tipo::Campo:     return SDL_Color{200, 160, 255, 255};
        }
        return kBranco;
    }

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

void EscolhaDoAprendizado::Etiqueta(CartaNaTela& carta, const std::string& conteudo, const Vector2& centro,
                                    const int largura, const SDL_Color cor) {
    auto caixa = std::make_unique<Actor>(this);
    caixa->SetPosition(centro);
    carta.etiquetas.push_back(
        caixa->AddComponent<DrawCaixaComponent>(largura, 22, cor, kFundoDaPrevia, 1, kOrdemDaPrevia + 2));
    AddActor(std::move(caixa));
    carta.textos.push_back(Texto(conteudo, centro, 14, largura - 6, ParaVector3(cor), 1, kOrdemDaPrevia + 3));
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
    for (size_t i = 0; i < mCartas.size(); ++i) CriarCarta(i);

    auto cursor = std::make_unique<Actor>(this);
    mMolduraDoCursor = cursor->AddComponent<DrawCaixaComponent>(
        static_cast<int>(kLargura + 2.0f * kFolgaDoCursor), static_cast<int>(kAltura + 2.0f * kFolgaDoCursor),
        kDourado, kSemFundo, 4, kOrdemDoCursor);
    AddActor(std::move(cursor));

    mCarimbo = Texto(" ", Vector2::Zero, 32, static_cast<int>(kLargura) - 20, ParaVector3(kDourado), 1, kOrdemDoCursor + 2);
    mCarimbo->SetIsVisible(false);
    mEstado = Texto(" ", Vector2(meio, 712.0f), 18, 1240, kCinza);

    CriarRodape();
    Atualizar();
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
    if (a) Texto(QuadroDoSemestre::Caderno(a->Caderno()), Vector2(meio, 102.0f), 18, 1100, Color::LightYellow);
    // As conexoes que ele ja tem, logo embaixo.
    const std::string conexoes = a ? QuadroDoSemestre::Conexoes(a->Caderno()) : "";
    if (!conexoes.empty()) Texto(conexoes, Vector2(meio, 126.0f), 16, 1100, ParaVector3(kCiano));
}

void EscolhaDoAprendizado::CriarCarta(const size_t indice) {

    CartaNaTela& carta = mCartas[indice];
    const Aprendizados::Descricao& d = Aprendizados::Da(carta.id);
    const Vector2 topo = carta.centro + Vector2(0.0f, -kAltura / 2.0f);
    const int largura = static_cast<int>(kLargura) - 30;

    auto fundo = std::make_unique<Actor>(this);
    fundo->SetPosition(carta.centro);
    carta.caixa = fundo->AddComponent<DrawCaixaComponent>(
        static_cast<int>(kLargura), static_cast<int>(kAltura),
        kMolduraDaCarta, kFundoDaCarta, 2, kOrdemDaCarta);
    AddActor(std::move(fundo));

    // Em cima, a classe, e quantos dela o aluno ja tem (S12): tres da mesma dao o combo dela.
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    const std::string classe = a ? Aprendizados::Combos::Etiqueta(a->Caderno(), d.tipo) : Aprendizados::NomeDoTipo(d.tipo);
    Etiqueta(carta, classe, topo + Vector2(0.0f, kEtiquetasEm), kLarguraDaEtiqueta, CorDoTipo(d.tipo));
    // A carta que fecha a classe diz qual combo vem junto.
    if (const auto combo = a ? Aprendizados::Combos::Fecha(a->Caderno(), carta.id) : std::nullopt) {
        Etiqueta(carta, "+ COMBO: " + Aprendizados::Da(*combo).nome, topo + Vector2(0.0f, kComboEm), kLarguraDoCombo,
                 kDourado);
    }

    carta.textos.push_back(Texto(d.nome, topo + Vector2(0.0f, kNomeEm), 28, largura, Color::White));

    // A materia de onde ele vem, e quem a da.
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* m = materias.Por(materias.IndiceDe(d.materia));
    std::string deOnde = m ? m->nome : d.materia;
    if (m && !m->professor.empty()) deOnde += " · Prof. " + m->professor;
    carta.textos.push_back(Texto(deOnde, topo + Vector2(0.0f, kMateriaEm), 17, largura, Color::LightYellow));

    // O campo em miniatura, e o poder funcionando dentro dele.
    const Vector2 meio = topo + Vector2(0.0f, kPreviaEm);
    auto campo = std::make_unique<Actor>(this);
    campo->SetPosition(meio);
    campo->AddComponent<DrawCaixaComponent>(static_cast<int>(kPreviaLargura) + 8, static_cast<int>(kPreviaAltura) + 8,
                                            kMolduraDaPrevia, kFundoDaPrevia, 1, kOrdemDaPrevia);
    carta.previa = campo->AddComponent<DrawLinhasComponent>(kOrdemDaPrevia + 1);
    AddActor(std::move(campo));
    carta.canto = meio - Vector2(kPreviaLargura / 2.0f, kPreviaAltura / 2.0f);
    for (DrawTextComponent*& r : carta.rotulos) {
        r = Texto(" ", meio, 13, 150, Color::White, 1, kOrdemDaPrevia + 3);
        r->SetIsVisible(false);
    }

    carta.legenda = Texto(" ", topo + Vector2(0.0f, kLegendaEm), 15, largura, Color::White);
    carta.textos.push_back(carta.legenda);
    carta.textos.push_back(Texto(d.linha, topo + Vector2(0.0f, kLinhaEm), 16, largura, Color::LightYellow, 2));

    // As contas: de quanto em quanto tempo, por quanto, quantos.
    carta.textos.push_back(Texto(d.conta, topo + Vector2(0.0f, kContaEm), 15, largura, Color::LightBlue, 3));

    // A carta que fecha uma conexao com o que o aluno ja tem diz qual, no pe dela.
    const std::vector<Aprendizados::Conexao> conexoes =
        a ? Aprendizados::Conexoes::Fecha(a->Caderno(), carta.id) : std::vector<Aprendizados::Conexao>{};
    if (!conexoes.empty()) {
        Etiqueta(carta, "ATIVA CONEXÃO: " + Aprendizados::Conexoes::Da(conexoes.front()).nome,
                 topo + Vector2(0.0f, kConexaoEm), kLarguraDaConexao, kCiano);
    }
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
        // Escolhida outra, esta para: so a escolhida segue andando.
        const bool parada = mEscolhida >= 0 && static_cast<int>(i) != mEscolhida;
        if (parada) {
            for (DrawTextComponent* r : carta.rotulos) r->SetIsVisible(false);
            continue;
        }

        const float tempo = std::max(0.0f, mTempo - kAtrasoEntrePrevias * static_cast<float>(i));
        const Aprendizados::Quadro quadro = Aprendizados::Previa(carta.id, tempo);
        const auto noCampo = [&carta](const float x, const float y) {
            return carta.canto + Vector2(x * kPreviaLargura, y * kPreviaAltura);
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
    const CartaNaTela& carta = mCartas[static_cast<size_t>(mEscolhida)];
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

    // As outras apagam; a escolhida ganha o carimbo, no meio do campo dela.
    for (size_t i = 0; i < mCartas.size(); ++i) {
        if (static_cast<int>(i) == mEscolhida) continue;
        mCartas[i].caixa->SetMoldura(kMolduraApagada);
        for (DrawCaixaComponent* e : mCartas[i].etiquetas) e->SetMoldura(kMolduraApagada);
        for (DrawTextComponent* t : mCartas[i].textos) t->SetColor(kApagado);
    }
    mCarimbo->SetText(!conexoes.empty() ? "CONEXÃO!" : combo ? "COMBO!" : "APRENDIDO!");
    mCarimbo->GetOwner()->SetPosition(carta.centro + Vector2(0.0f, -kAltura / 2.0f + kPreviaEm));
    mCarimbo->SetIsVisible(true);
    std::string feito = "Você aprendeu " + Aprendizados::Da(carta.id).nome;
    if (combo) feito += (conexoes.empty() ? " e fechou o combo " : ", fechou o combo ") + Aprendizados::Da(*combo).nome;
    if (!conexoes.empty()) feito += " e ativou a conexão " + Aprendizados::Conexoes::Da(conexoes.front()).nome;
    mEstado->SetText(feito + ".");
    mEstado->SetColor(ParaVector3(kDourado));
    Atualizar();
}

void EscolhaDoAprendizado::Atualizar() {
    if (mCartas.empty()) {
        if (mMolduraDoCursor) mMolduraDoCursor->SetIsVisible(false);
        return;
    }
    mCursor = std::clamp(mCursor, 0, static_cast<int>(mCartas.size()) - 1);
    mMolduraDoCursor->GetOwner()->SetPosition(mCartas[static_cast<size_t>(mCursor)].centro);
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
    if (mSaindo || mEscolhida >= 0) return;
    const bool esquerda = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Esquerda);
    const bool direita = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Direcao::Direita);
    const bool confirmar = Painel::Apertado(keyState, Painel::Jogador::Um, Painel::Botao::Um)
                        || keyState[SDL_SCANCODE_RETURN] || keyState[SDL_SCANCODE_KP_ENTER];

    if (mBordaEsquerda.Bateu(esquerda) && mCursor > 0) {
        --mCursor;
        Atualizar();
    }
    if (mBordaDireita.Bateu(direita) && mCursor + 1 < static_cast<int>(mCartas.size())) {
        ++mCursor;
        Atualizar();
    }
    if (mBordaConfirmar.Bateu(confirmar)) Aprender();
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

    DesenharPrevias();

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

    if (mEscolhida < 0) return;
    // A escolhida pisca entre o dourado e o branco enquanto o anuncio dura.
    mAnunciando += deltaTime;
    const bool claro = std::fmod(mAnunciando * 8.0f, 2.0f) < 1.0f;
    mMolduraDoCursor->SetMoldura(claro ? kBranco : kDourado);
    mCartas[static_cast<size_t>(mEscolhida)].caixa->SetMoldura(claro ? kDourado : kBranco);
    if (mAnunciando < kAnuncio) return;

    mSaindo = true;
    mGame->RequestSceneChange(SceneType::Semestre);
}
