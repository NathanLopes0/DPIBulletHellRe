//
// O numero da nota ganha de perto.
//

#include "NumeroDePerto.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../Scene.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Motor/AudioSystem.h"
#include "../../Regras/Nota.h"

namespace {
    constexpr int kLetra = 46;
    constexpr int kLetraDoRotulo = 18;
    constexpr int kLargura = 220;
    /// Por cima do fundo, e por baixo do professor e dos tiros (100): o numero nao esconde o que acerta.
    constexpr int kOrdem = 98;
    /// Da borda do professor ao meio do numero.
    constexpr float kFolga = 78.0f;
    /// A direita dele fica a ampulheta: desse lado o numero passa dela.
    constexpr float kAmpulheta = 46.0f;
    /// Da borda do campo ao meio do numero, para ele caber.
    constexpr float kMargem = 72.0f;
    /// Quanto do caminho ate o lugar dele o numero anda por segundo.
    constexpr float kPerseguicao = 10.0f;
    constexpr float kDescidaDoRotulo = 30.0f;

    /// Baixo, e com um intervalo: ele se repete, e nao pode cobrir a musica nem o aviso do dano.
    constexpr int kVolume = 40;
    constexpr LimiteDeSom::Regra kRegraDoSom{1, 250};

    const Vector3 kOuro(1.0f, 0.84f, 0.30f);
    const Vector3 kEscuro(0.06f, 0.05f, 0.03f);
}

NumeroDePerto::NumeroDePerto(Scene& cena, Font* fonte, AudioSystem* som, const std::size_t quantos)
    : mCena(cena), mSom(som), mQuantos(std::min<std::size_t>(quantos, mNumeros.size())) {
    for (std::size_t k = 0; k < mQuantos; ++k) {
        Numero& n = mNumeros[k];
        const auto texto = [&](const std::string& conteudo, const int letra, const Vector3& cor, const int ordem) {
            DrawTextComponent* t = CriarTexto(cena, fonte, conteudo, Vector2::Zero, letra, kLargura, letra + 8, ordem);
            t->SetColor(cor);
            t->SetIsVisible(false);
            return t;
        };
        n.sombra = texto("", kLetra, kEscuro, kOrdem);
        n.valor = texto("", kLetra, kOuro, kOrdem + 1);
        n.rotuloSombra = texto("DE PERTO", kLetraDoRotulo, kEscuro, kOrdem);
        // Em dupla, na cor de quem perguntou.
        n.rotulo = texto("DE PERTO", kLetraDoRotulo, mQuantos > 1 ? CorDoTextoDoAluno(k) : kOuro, kOrdem + 1);
    }
}

void NumeroDePerto::Acertou(const std::size_t quem, const float ganho, const Vector2& centro, const float raio) {
    if (quem >= mQuantos) return;
    Numero& n = mNumeros[quem];
    const bool comecou = !SomaDePerto::Visivel(n.soma);
    const int tom = SomaDePerto::Somar(n.soma, ganho);
    if (!SomaDePerto::Visivel(n.soma)) return;
    if (tom > 0 && mSom) {
        mSom->SetSoundVolume(mSom->PlaySound("perto" + std::to_string(tom) + ".wav", false, "perto", kRegraDoSom), kVolume);
    }

    const SDL_FRect campo = mCena.GetPlayfieldBounds();
    // O lado vale pela sequencia inteira: em dupla, um de cada lado; sozinho, a esquerda, se couber.
    if (comecou) {
        const bool cabe = centro.x - raio - kFolga >= campo.x + kMargem;
        n.lado = (mQuantos > 1 ? quem == 0 : cabe) ? -1.0f : 1.0f;
    }
    const float afastado = raio + kFolga + (n.lado > 0.0f ? kAmpulheta : 0.0f);
    n.destino = Vector2(std::clamp(centro.x + n.lado * afastado, campo.x + kMargem, campo.x + campo.w - kMargem),
                        std::clamp(centro.y, campo.y + kMargem, campo.y + campo.h - kMargem));
    if (comecou) n.onde = n.destino;
}

void NumeroDePerto::Atualizar(const float deltaTime) {
    for (std::size_t k = 0; k < mQuantos; ++k) {
        Numero& n = mNumeros[k];
        if (!SomaDePerto::Visivel(n.soma)) continue;
        SomaDePerto::Avancar(n.soma, deltaTime);
        n.onde += (n.destino - n.onde) * std::min(1.0f, kPerseguicao * deltaTime);
        Mostrar(n);
    }
}

void NumeroDePerto::Errou(const std::size_t quem) {
    if (quem >= mQuantos) return;
    mNumeros[quem].soma = SomaDePerto::Estado{};
    Mostrar(mNumeros[quem]);
}

void NumeroDePerto::Esconder() {
    for (std::size_t k = 0; k < mQuantos; ++k) Errou(k);
}

void NumeroDePerto::Mostrar(const Numero& n) const {
    const bool visivel = SomaDePerto::Visivel(n.soma);
    for (DrawTextComponent* t : {n.sombra, n.valor, n.rotuloSombra, n.rotulo}) t->SetIsVisible(visivel);
    if (!visivel) return;

    // A caixa menor que o texto o encolhe: e assim que o numero salta e some.
    const float escala = SomaDePerto::Escala(n.soma);
    const auto por = [escala](DrawTextComponent* t, const int letra, const Vector2& onde, const float deslocado) {
        t->SetTamanho(kLargura, std::max(1, static_cast<int>(std::lround(static_cast<float>(letra + 8) * escala))));
        t->GetOwner()->SetPosition(onde + Vector2(deslocado, deslocado));
    };
    const std::string valor = Nota::TextoDaExtra(n.soma.total);
    n.sombra->SetText(valor);
    n.valor->SetText(valor);
    por(n.sombra, kLetra, n.onde, 3.0f);
    por(n.valor, kLetra, n.onde, 0.0f);
    const Vector2 embaixo = n.onde + Vector2(0.0f, kDescidaDoRotulo);
    por(n.rotuloSombra, kLetraDoRotulo, embaixo, 2.0f);
    por(n.rotulo, kLetraDoRotulo, embaixo, 0.0f);
}
