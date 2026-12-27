//
// O que um aluno tem no semestre, na tela dos poderes.
//

#include "PainelDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "Scene.h"
#include "SonsDeMenu.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawIconeDoPoderComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawSimboloDaClasseComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/SimboloDaClasse.h"
#include "../Curso/MateriasArquivo.h"
#include "../Entrada/Painel.h"
#include "../Interface/Destaque.h"
#include "../Interface/Hud.h"
#include "../Interface/QuadroDoSemestre.h"
#include "../Motor/Game.h"

namespace {
    using QuadroDosPoderes::Grupo;

    constexpr int kOrdem = 100;
    constexpr int kOrdemDoTexto = 120;
    /// De cima a baixo, os dois quadros: acima do rodape (Rodape::kAltura), que comeca em y = 752.
    constexpr float kTopo = 116.0f;
    constexpr float kAltura = 624.0f;
    /// Do lado de fora dos quadros, e entre um e outro (px).
    constexpr float kEntre = 10.0f;
    constexpr float kLista = 380.0f;
    constexpr float kListaDaMetade = 214.0f;

    // ---- A lista ----
    constexpr float kAlturaDaLinha = 32.0f;
    constexpr int kCabem = 18;
    constexpr float kPrimeiraLinha = 40.0f;
    constexpr float kRaioDaLista = 9.0f;

    // ---- O detalhe, em px a partir do topo dele ----
    constexpr float kEtiquetaEm = 24.0f;
    constexpr float kNomeEm = 58.0f;
    constexpr float kDeOndeEm = 92.0f;
    constexpr float kPreviaEm = 204.0f;        ///< o meio do campo em miniatura
    constexpr float kNomeDaPreviaAbaixo = 18.0f;
    constexpr float kFraseEm = 374.0f;
    constexpr float kAlturaDaFrase = 84.0f;
    constexpr float kContaEm = 456.0f;
    constexpr float kIconesEm = 438.0f;
    constexpr float kNumerosEm = 466.0f;
    constexpr float kNotasEm = 508.0f;
    constexpr float kEntreNotas = 24.0f;
    constexpr float kRaioDoSimbolo = 13.0f;
    constexpr float kDoSimboloAEtiqueta = 9.0f;

    const SDL_Color kMoldura{96, 118, 170, 170};
    const SDL_Color kFundo{12, 16, 34, 225};
    const SDL_Color kMolduraDaPrevia{70, 86, 130, 230};
    const SDL_Color kFundoDaPrevia{6, 8, 18, 235};
    const DrawCartaoComponent::Cores kDoCursor{{255, 214, 90, 255}, {58, 52, 34, 225}};
    /// O ciano das conexoes, o da escolha da carta.
    const SDL_Color kCiano{110, 225, 235, 255};
    const SDL_Color kSeta{255, 214, 90, 255};
    const Vector3 kCinza(0.62f, 0.65f, 0.72f);
}

PainelDosPoderes::PainelDosPoderes(Scene& cena, const Letras& letras, const std::size_t quem, const Lugar& lugar,
                                   const Quais quais)
    : mCena(cena), mGame(cena.GetGame()), mLetras(letras), mQuem(quem), mLugar(lugar), mQuais(quais),
      mLarguraDaLista(lugar.metade ? kListaDaMetade : kLista),
      mMeioDoDetalhe(lugar.x + (mLarguraDaLista + kEntre + lugar.largura) / 2.0f),
      mLarguraDoDetalhe(lugar.largura - mLarguraDaLista - kEntre)
{
    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (a) mItens = quais == Quais::Livres ? QuadroDosPoderes::Livres(*a, mQuem) : QuadroDosPoderes::Itens(*a, mQuem);
    const Vector2 meio(mLugar.x + mLugar.largura / 2.0f, kTopo + kAltura / 2.0f);
    if (mItens.empty()) {
        CriarQuadro(meio, mLugar.largura);
        DrawTextComponent* vazio = Texto(mLugar.metade ? QuadroDoSemestre::NomeDoAluno(mQuem) + " ainda não tem poderes." : "Você ainda não tem poderes.",
              meio, 22, mLugar.largura - 40.0f, kCinza);
        mFixos.push_back(vazio->GetOwner());
        return;
    }
    mLinhas = QuadroDosPoderes::Linhas(mItens);
    CriarLista();
    CriarQuadro(Vector2(mMeioDoDetalhe, meio.y), mLarguraDoDetalhe);
    ArrumarLista();
    CriarDetalhe();
}

void PainelDosPoderes::CriarQuadro(const Vector2& meio, const float largura) {
    mFixos.push_back(CriarCaixa(mCena, meio, largura, kAltura, kMoldura, kFundo, 2, Ordem(kOrdem))->GetOwner());
}

void PainelDosPoderes::Fechar() {
    // A cena os leva no fim do quadro, antes de desenhar.
    for (const std::vector<Actor*>* atores : {&mFixos, &mDetalhe}) {
        for (Actor* ator : *atores) ator->SetState(ActorState::Destroy);
    }
    mFixos.clear();
    mDetalhe.clear();
    mPrevias.clear();
}

SDL_Color PainelDosPoderes::CorDo(const QuadroDosPoderes::Item& item) const {
    if (item.grupo != Grupo::Conexao) return SimboloDaClasse::Cor(Aprendizados::Da(item.id).tipo);
    if (item.nota.empty()) return kCiano;
    // A da dupla, na cor do parceiro, como na escolha da carta.
    const Hud::Rgb c = Hud::CorDoAluno(1 - mQuem);
    return SDL_Color{c.r, c.g, c.b, 255};
}

DrawTextComponent* PainelDosPoderes::Texto(const std::string& conteudo, const Vector2& onde, const int letra, const float largura,
                                           const Vector3& cor) {
    DrawTextComponent* t = CriarTexto(mCena, mLetras.texto, conteudo, onde, letra, static_cast<int>(largura), letra + 8, Ordem(kOrdemDoTexto));
    t->SetColor(cor);
    t->SetLarguraDeQuebra(static_cast<unsigned>(largura) * 3);
    return t;
}

Actor* PainelDosPoderes::NovoAtor(const Vector2& onde) {
    auto ator = std::make_unique<Actor>(&mCena);
    ator->SetPosition(onde);
    return mCena.AddActor(std::move(ator));
}

void PainelDosPoderes::CriarLista() {
    const Vector2 meio(mLugar.x + mLarguraDaLista / 2.0f, kTopo + kAltura / 2.0f);
    CriarQuadro(meio, mLarguraDaLista);
    Actor* foco = NovoAtor(meio);
    mFoco = foco->AddComponent<DrawCartaoComponent>(static_cast<int>(mLarguraDaLista) - 24, static_cast<int>(kAlturaDaLinha) - 4,
                                                             kDoCursor, kDoCursor, Ordem(kOrdem + 5));
    mFoco->SetCantoneiras(false);
    Actor* setas = NovoAtor(meio);
    mSetas = setas->AddComponent<DrawLinhasComponent>(Ordem(kOrdemDoTexto));
    mFixos.insert(mFixos.end(), {foco, setas});
    for (const QuadroDosPoderes::Linha& linha : mLinhas) CriarLinha(linha);
    for (const LinhaNaTela& linha : mNaTela) {
        for (const auto& [ator, onde] : linha.atores) mFixos.push_back(ator);
    }
}

void PainelDosPoderes::CriarLinha(const QuadroDosPoderes::Linha& linha) {
    LinhaNaTela naTela;
    const float meio = mLugar.x + mLarguraDaLista / 2.0f;
    // Um texto encostado a esquerda, de 'de' a 'ate' px a partir da beira da lista.
    const auto texto = [&](const std::string& conteudo, const int letra, const float de, const float ate, const Vector3& cor) {
        const float dx = (de + ate - mLarguraDaLista) / 2.0f;
        DrawTextComponent* t = Texto(conteudo, Vector2(meio + dx, kTopo), letra, ate - de, cor);
        t->SetAEsquerda(true);
        naTela.desenhos.push_back(t);
        naTela.atores.emplace_back(t->GetOwner(), Vector2(dx, 0.0f));
    };
    const float fim = mLarguraDaLista - 18.0f;
    if (linha.item < 0) {
        texto(linha.titulo, 16, 18.0f, fim, Color::LightBlue);
        mNaTela.push_back(std::move(naTela));
        return;
    }
    const QuadroDosPoderes::Item& item = mItens[static_cast<std::size_t>(linha.item)];
    const float nota = item.nota.empty() ? 0.0f : 34.0f;
    if (item.grupo != Grupo::Conexao) {
        const float dx = 32.0f - mLarguraDaLista / 2.0f;
        Actor* simbolo = NovoAtor(Vector2(meio + dx, kTopo));
        naTela.desenhos.push_back(simbolo->AddComponent<DrawSimboloDaClasseComponent>(Aprendizados::Da(item.id).tipo, kRaioDaLista, Ordem(kOrdemDoTexto)));
        naTela.atores.emplace_back(simbolo, Vector2(dx, 0.0f));
    }
    const Vector3 cor = !item.ativo ? kCinza : item.grupo == Grupo::Conexao ? ParaVector3(CorDo(item)) : Color::White;
    texto(mLugar.metade ? item.curto : item.nome, mLugar.metade ? 17 : 20, item.grupo == Grupo::Conexao ? 24.0f : 50.0f, fim - nota, cor);
    if (nota > 0.0f) texto(item.nota, 16, fim - nota + 6.0f, fim, item.ativo ? cor : kCinza);
    mNaTela.push_back(std::move(naTela));
}

void PainelDosPoderes::ArrumarLista() {
    mTopo = QuadroDosPoderes::Topo(mLinhas, mCursor, mTopo, kCabem);
    const float meio = mLugar.x + mLarguraDaLista / 2.0f;
    for (std::size_t k = 0; k < mNaTela.size(); ++k) {
        const int naTela = static_cast<int>(k) - mTopo;
        const bool visivel = naTela >= 0 && naTela < kCabem;
        const Vector2 onde(meio, kTopo + kPrimeiraLinha + kAlturaDaLinha * static_cast<float>(naTela));
        for (DrawComponent* d : mNaTela[k].desenhos) d->SetIsVisible(visivel);
        for (const auto& [ator, lugar] : mNaTela[k].atores) ator->SetPosition(onde + lugar);
        if (mLinhas[k].item == mCursor) mFoco->GetOwner()->SetPosition(onde);
    }
    mSetas->Limpar();
    const auto seta = [&](const float y, const float ponta) {
        mSetas->Triangulo(Vector2(meio - 8.0f, y), Vector2(meio + 8.0f, y), Vector2(meio, y + ponta), kSeta);
    };
    if (mTopo > 0) seta(kTopo + 18.0f, -9.0f);
    if (mTopo + kCabem < static_cast<int>(mLinhas.size())) seta(kTopo + kAltura - 18.0f, 9.0f);
}

QuadroDosPoderes::Detalhe PainelDosPoderes::DetalheDo(const Semestre::Andamento& a, const QuadroDosPoderes::Item& item) const {
    const Materias::Lista& materias = Materias::Carregadas();
    if (mQuais == Quais::Livres) return QuadroDosPoderes::DetalharLivre(a, mQuem, item, materias, mLugar.metade);
    return QuadroDosPoderes::Detalhar(a, mQuem, item, mGame->DaEscolhaDoSemestre(mQuem).aFrente, materias);
}

void PainelDosPoderes::CriarDetalhe() {
    // A cena leva os atores dela no fim do quadro, antes de desenhar.
    for (Actor* ator : mDetalhe) ator->SetState(ActorState::Destroy);
    mDetalhe.clear();
    mPrevias.clear();
    mNoItem = 0.0f;

    const Semestre::Andamento* a = mGame->SemestreEmCurso();
    if (!a) return;
    const QuadroDosPoderes::Item& item = mItens[static_cast<std::size_t>(mCursor)];
    const QuadroDosPoderes::Detalhe d = DetalheDo(*a, item);
    const float largura = mLarguraDoDetalhe - 28.0f;
    const auto texto = [&](const std::string& conteudo, const float x, const float y, const int letra, const float cabe, const Vector3& cor) {
        DrawTextComponent* t = Texto(conteudo, Vector2(mMeioDoDetalhe + x, kTopo + y), letra, cabe, cor);
        mDetalhe.push_back(t->GetOwner());
        return t;
    };

    const SDL_Color cor = CorDo(item);
    // O simbolo da classe e a etiqueta sao um conjunto so, e e ele que fica no meio: com o simbolo, o texto vai para o
    // lado a metade do lugar dele.
    const bool comSimbolo = item.grupo != Grupo::Conexao;
    const float dx = comSimbolo ? kRaioDoSimbolo + kDoSimboloAEtiqueta / 2.0f : 0.0f;
    const DrawTextComponent* etiqueta = texto(d.etiqueta, dx, kEtiquetaEm, 17, largura - 60.0f, ParaVector3(cor));
    if (comSimbolo) {
        const float metade = std::min(etiqueta->LarguraNatural(), largura - 60.0f) / 2.0f;
        const float x = dx - metade - kDoSimboloAEtiqueta - kRaioDoSimbolo;
        Actor* simbolo = NovoAtor(Vector2(mMeioDoDetalhe + x, kTopo + kEtiquetaEm));
        simbolo->AddComponent<DrawSimboloDaClasseComponent>(Aprendizados::Da(item.id).tipo, kRaioDoSimbolo, Ordem(kOrdemDoTexto));
        mDetalhe.push_back(simbolo);
    }
    texto(item.nome, 0.0f, kNomeEm, 30, largura, Color::White);
    texto(d.deOnde, 0.0f, kDeOndeEm, 17, largura, Color::LightYellow);
    CriarPrevias(item);

    DrawTextComponent* frase = CriarTexto(mCena, mLetras.texto, d.frase, Vector2(mMeioDoDetalhe, kTopo + kFraseEm), mLugar.metade ? 18 : 22,
                                          static_cast<int>(largura), static_cast<int>(kAlturaDaFrase), Ordem(kOrdemDoTexto));
    frase->SetLarguraDeQuebra(static_cast<unsigned>(largura));
    frase->SetColor(Color::LightYellow);
    mDetalhe.push_back(frase->GetOwner());

    if (!d.conta.empty()) {
        DrawTextComponent* conta = CriarTexto(mCena, mLetras.texto, d.conta, Vector2(mMeioDoDetalhe, kTopo + kContaEm), 17,
                                              static_cast<int>(largura), 50, Ordem(kOrdemDoTexto));
        conta->SetLarguraDeQuebra(static_cast<unsigned>(largura));
        conta->SetColor(Color::LightBlue);
        mDetalhe.push_back(conta->GetOwner());
    }
    // Os numeros, lado a lado, como na carta.
    const float coluna = std::min(170.0f, largura / static_cast<float>(std::max<std::size_t>(1, d.numeros.size())));
    for (std::size_t k = 0; k < d.numeros.size(); ++k) {
        const float x = (static_cast<float>(k) - 0.5f * static_cast<float>(d.numeros.size() - 1)) * coluna;
        Actor* icone = NovoAtor(Vector2(mMeioDoDetalhe + x, kTopo + kIconesEm));
        icone->AddComponent<DrawIconeDoPoderComponent>(d.numeros[k].icone, Ordem(kOrdemDoTexto));
        mDetalhe.push_back(icone);
        texto(d.numeros[k].texto, x, kNumerosEm, 16, d.numeros.size() > 1 ? coluna - 4.0f : largura, Color::LightBlue);
    }
    for (std::size_t k = 0; k < d.notas.size(); ++k) {
        // Na escolha livre, o que ele fecha e o que mais importa: salta aos olhos.
        const bool fecha = mQuais == Quais::Livres && (mLugar.metade || d.notas[k].rfind("Fecha o combo", 0) == 0 || d.notas[k].rfind("Ativa a conex", 0) == 0);
        texto(d.notas[k], 0.0f, kNotasEm + kEntreNotas * static_cast<float>(k), 16, largura, fecha ? Color::Gold : kCinza);
    }
}

void PainelDosPoderes::CriarPrevias(const QuadroDosPoderes::Item& item) {
    // As duas pecas da conexao lado a lado; o poder, ou os do combo um de cada vez, numa so.
    const std::size_t quantas = item.grupo == Grupo::Conexao ? item.pecas.size() : 1;
    const float cabe = (mLarguraDoDetalhe - 28.0f) / static_cast<float>(quantas) - 14.0f;
    const float escala = std::min(1.0f, cabe / PreviaDoPoder::kLargura);
    const Vector2 tamanho(PreviaDoPoder::kLargura * escala, PreviaDoPoder::kAltura * escala);
    for (std::size_t k = 0; k < quantas; ++k) {
        const float x = (static_cast<float>(k) - 0.5f * static_cast<float>(quantas - 1)) * (tamanho.x + 22.0f);
        const Vector2 meio(mMeioDoDetalhe + x, kTopo + kPreviaEm);
        Actor* campo = NovoAtor(meio);
        campo->AddComponent<DrawCaixaComponent>(static_cast<int>(tamanho.x) + 8, static_cast<int>(tamanho.y) + 8, kMolduraDaPrevia,
                                                kFundoDaPrevia, 1, Ordem(kOrdem + 10));
        PreviaNaTela p;
        p.previa.Criar(mCena, campo, mLetras.rotulo, Ordem(kOrdem + 11));
        p.canto = meio - tamanho * 0.5f;
        p.poderes = quantas == 1 ? item.pecas : std::vector<Aprendizados::Id>{item.pecas[k]};
        mDetalhe.push_back(campo);
        for (Actor* rotulo : p.previa.Rotulos()) mDetalhe.push_back(rotulo);
        if (item.grupo != Grupo::Poder && !p.poderes.empty()) {
            p.nome = Texto(Aprendizados::Da(p.poderes.front()).nome, meio + Vector2(0.0f, tamanho.y / 2.0f + kNomeDaPreviaAbaixo), 16,
                           tamanho.x, Color::White);
            mDetalhe.push_back(p.nome->GetOwner());
        }
        p.tamanho = tamanho;
        mPrevias.push_back(std::move(p));
    }
}

void PainelDosPoderes::ProcessarInput(const Uint8* keyState) {
    const Painel::Jogador eu = mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    const auto bateu = [&](Repeticao& r, const Painel::Direcao lado) { return r.Bateu(Painel::Apertado(keyState, eu, lado), mTempo) ? 1 : 0; };
    const int passo = bateu(mBaixo, Painel::Direcao::Baixo) - bateu(mCima, Painel::Direcao::Cima);
    const int secao = bateu(mDireita, Painel::Direcao::Direita) - bateu(mEsquerda, Painel::Direcao::Esquerda);
    if ((passo == 0 && (secao == 0 || mQuais != Quais::Livres)) || mItens.size() < 2) return;
    mCursor = passo != 0 ? QuadroDosPoderes::Mover(mCursor, passo, static_cast<int>(mItens.size()))
                         : QuadroDosPoderes::MoverSecao(mItens, mCursor, secao);
    SonsDeMenu::Mudar(mGame);
    ArrumarLista();
    CriarDetalhe();
}

void PainelDosPoderes::PiscarNoCursor(const bool claro) {
    if (mFoco) mFoco->SetClarao(claro);
}

void PainelDosPoderes::Atualizar(const float deltaTime) {
    mTempo += deltaTime;
    mNoItem += deltaTime;
    if (mFoco) mFoco->SetFoco(0.0f, Destaque::Pulso(mTempo));
    for (PreviaNaTela& p : mPrevias) {
        if (p.poderes.empty()) continue;
        const std::size_t vez = static_cast<std::size_t>(mNoItem / Aprendizados::kCicloDaPrevia) % p.poderes.size();
        if (vez != p.mostrando) {
            p.mostrando = vez;
            if (p.nome) p.nome->SetText(Aprendizados::Da(p.poderes[vez]).nome);
        }
        p.previa.Desenhar(p.poderes[vez], mNoItem, p.canto, p.tamanho, mQuem);
    }
}
