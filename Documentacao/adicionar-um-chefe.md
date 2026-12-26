# Adicionar um professor

A receita completa, na ordem em que funciona. O exemplo é o Thiago, de INF 220,
que foi feito exatamente assim.

A maior parte do trabalho é em JSON. O C++ entra em dois lugares só: a classe do
professor e uma linha de registro.

---

## 1. A arte

Duas imagens com um JSON de quadro ao lado de cada uma:

```
Assets/Teachers/DPIBH<Nome>.png              128x128, o professor
Assets/Teachers/DPIBH<Nome>.json             descreve os quadros do PNG
Assets/Teachers/Projectiles/DPIBH<algo>.png  o projétil
Assets/Teachers/Projectiles/DPIBH<algo>.json
```

O JSON é o formato do Aseprite, mas um arquivo escrito à mão serve. Com um
quadro só ele fica assim:

```json
{
  "frames": [{
    "filename": "DPIBHThiago.png 0.aseprite",
    "frame": { "x": 0, "y": 0, "w": 128, "h": 128 },
    "rotated": false, "trimmed": false,
    "spriteSourceSize": { "x": 0, "y": 0, "w": 128, "h": 128 },
    "sourceSize": { "w": 128, "h": 128 },
    "duration": 120
  }],
  "meta": { "image": "DPIBHThiago.png", "format": "RGBA8888",
            "size": { "w": 128, "h": 128 }, "scale": "1" }
}
```

Para arte provisória há `Ferramentas/gerar_thiago.py`, que desenha um cartão e
grava o PNG e o JSON juntos. Copiar e adaptar é mais rápido que escrever o JSON
na mão.

### As animações do professor na batalha

O professor de **arte final**, aquele que tem corpo inteiro no molde dos outros
(cabeça, tronco, os dois braços abertos para baixo e as pernas com o vão no meio),
ganha quatro animações:

| Animação | O que mexe | Quando toca |
|---|---|---|
| `Idle` | a respiração, com a cabeça um pouco atrasada; pisca, olha para os lados e, de óculos, a lente brilha | parado |
| `Andando` | o passo: as pernas se revezam, o corpo balança e os braços vão ao contrário | quando anda |
| `Atacando` | prepara, ergue o objeto da matéria e o arremessa | a cada disparo que faz barulho, uma vez, com folga entre um e outro |
| `Perguntado` | acena com uma das mãos levantada e responde: a boca fala | quando a pergunta do aluno chega e ele ouve |

`Perguntado` não pisca, não treme e não muda de cor, para não parecer que o
professor se machucou.

Elas **não são desenhadas à mão**. `Ferramentas/animar_professores.py` recorta
as partes do retrato parado e as desloca, de 2 em 2 px, para manter a grade
do desenho; os olhos e a boca ele acha no próprio desenho, pelo branco e pela cor
dos lábios. A saída é uma folha de 50 quadros, 8 por linha:

```
Assets/Teachers/DPIBH<Nome>Animado.png   1024x896: Idle 0-23, Andando 24-31, Atacando 32-41, Perguntado 42-49
Assets/Teachers/DPIBH<Nome>Animado.json
```

```bash
python3 Ferramentas/animar_professores.py            # todos os da lista do script
python3 Ferramentas/animar_professores.py Goulart    # só um
```

- **Quando rodar:** ao desenhar um professor novo de arte final, ponha o nome
  dele na lista `PROFESSORES` do script e rode. Ao mexer no retrato de alguém,
  rode de novo, senão a batalha mostra o desenho antigo.
- **O objeto do ataque:** um por professor, desenhado em texto em
  `Ferramentas/objetos_das_materias.py`. Quem não está lá ataca de mãos vazias.
- **Quantos quadros:** o jogo lê nas `frameTags` do `.json`
  (`Source/Actors/Teachers/PosesDaFolha.h`). Uma folha de 4 quadros por animação,
  como a do Ferreira, continua valendo, com o ritmo de antes.
- **O quadro 0 é sempre o retrato:** a folha começa igual ao `DPIBH<Nome>.png`.
- **Quem fica de fora:** cartões e arte provisória não têm corpo para mexer.
  Sem a folha `Animado`, `IBossFactory` usa o retrato parado, como sempre.
- **Qual animação toca:** quem escolhe é `Source/Regras/PoseDoProfessor.h`.
  É só enfeite: não muda colisão, tiro nem sorteio, e a linha de base continua
  a mesma.
- **Menus:** mostram o retrato de um quadro só, e não a folha animada.

### Animações a mais: o Ferreira

O Ferreira (INF 216) não é recortado do retrato. `Ferramentas/desenhar_ferreira.py`
monta um boneco em camadas (cabeça, tronco, pernas, braços) e desenha cada pose
com o objeto na mão e os efeitos em volta. A folha dele tem as quatro animações
de todo professor e, depois delas, **uma por comando**: cada etapa das provas
(a barra da nota, a câmera, os lados da gravidade, o fogo amigo, o FPS, o
disquete, os créditos). São 16 animações de 4 quadros. Os poderes não têm
animação própria: valem as poses de sempre.

- **Como entram no jogo:** `PosesDaFolha` registra toda `frameTag` da folha
  `Animado.json`, com o nome dela.
- **Qual toca:** `Source/Regras/PoseDoFerreira.h` dá o nome do comando pela
  prova e a etapa; o chefe o devolve em `Boss::AnimacaoPropria()`. Ela vale no
  lugar de parado, andando e atacando; quando o aluno pergunta, volta a pose
  `Perguntado`. Fora das provas, valem as poses de sempre.
- **Um outro chefe** pode fazer o mesmo: ponha as `frameTags` novas na folha e
  sobrescreva `AnimacaoPropria()` e `RitmoProprio()`.
- **Gorro de Natal:** nada de efeito acima da cabeça nas linhas de cima do
  quadro. O gorro procura a primeira linha opaca do desenho.

### Retratos feitos a partir de foto

| Professores | Script | Molde |
|---|---|---|
| Goulart | `Ferramentas/desenhar_goulart.py` | Luizinho |
| Thiago, Michel, Hugo, Sabrina, Vladimir, Vitor, Daniel e Mauro | `Ferramentas/desenhar_retratos.py` | Arroyo |
| Maria Lúcia (só a roupa) | `Ferramentas/desenhar_maria_lucia.py` | o próprio desenho dela |
| Julio (só o cabelo) | `Ferramentas/desenhar_julio.py` | o próprio desenho dele |

Esses retratos são arte final. Em cima do molde vem o que é de cada um:
cabelo, barba, boca e as cores da roupa.

- **Como é escrito:** em `desenhar_retratos.py` cada rosto é um desenho de
  texto na grade de 2×2 do molde. Cada letra é uma cor, `.` mantém o pixel do
  molde e espaço apaga o pixel.
- **Os `gerar_*.py`:** o `gerar_<nome>.py` de cada um chama esses scripts para
  o retrato, então rodar um ou o outro dá o mesmo resultado. Os projéteis desses
  professores continuam provisórios.
- **Cabelo comprido:** o que desce ao lado dos braços (o da Maria Lúcia, o da
  Sabrina) fica parado com a cabeça. O script o separa do braço pelas cores. O
  rabo de cavalo do Hugo é uma camada à parte, que passa por trás da cabeça e
  balança.
- **Depois de mexer num retrato:** rode `animar_professores.py` de novo, como
  explicado acima.

> **O quadro é o quadro, não a textura.** `GetSpriteWidth()` devolve a largura de
> **um quadro** (64 numa folha de 128 com dois quadros), e é esse número que o
> raio do colisor usa. Já custou uma hitbox do dobro do tamanho.

## 2. O projétil, em `Assets/Attacks/<professor>/projeteis.json`

**Crie a pasta do professor** — `Assets/Attacks/thiago/` — e dentro dela um
`projeteis.json`. A raiz do arquivo já é o mapa de projéteis: o nome de cada um
é como `fases.json` vai pedi-lo.

```json
{
  "Celula": {
    "sprite": "Teachers/Projectiles/DPIBHThiagoCelula.png",
    "dados":  "Teachers/Projectiles/DPIBHThiagoCelula.json",
    "animacoes": { "Linha": [0] },
    "animacaoInicial": "Linha",
    "escala": 2,
    "ordemDeDesenho": 90,
    "posicionarNoDono": false
  }
}
```

`posicionarNoDono` decide se o projétil nasce em cima do professor. Falso para
ataques que nascem em outro lugar — a `ConsultaAttack` nasce na borda da tabela,
e deixar verdadeiro faria tudo aparecer amontoado no meio da tela.

> **Cada tipo registrado custa 300 instâncias no pré-aquecimento.** Dois tipos
> parecidos que só mudam de cor devem ser duas animações do mesmo tipo, não dois
> tipos.

## 3. As regras dos projéteis, em `Assets/Attacks/regras.json`

Um conjunto por fase, ou um só reaproveitado. Cada regra se aplica a cada
projétil da rajada:

```json
"varredura": [
  { "animacao": "Linha", "escala": 2 }
]
```

Os detalhes de cada campo estão em `arquivos-de-dados.md`. O que importa aqui é
a divisão: **uma** `motion` por projétil (ela decide a direção) e quantos
`modifiers` quiser (eles mudam o módulo ou agendam coisas).

> **Motion captura a direção no instante em que ativa.** Se o projétil estiver
> parado nesse momento, não há direção para capturar e ele sai para a direita.
> Por isso os ataques que esperam antes de disparar não levam `motion` nenhuma.

## 4. As fases, em `Assets/Attacks/<professor>/fases.json`

Na mesma pasta do passo 2, um `fases.json` com **quatro** fases, com estes nomes
exatos:

```json
{
  "StateOne":   { "duracao": 20, "proximo": "StateTwo",   "movimento": {...}, "ataques": [...] },
  "StateTwo":   { "duracao": 20, "proximo": "StateThree", "movimento": {...}, "ataques": [...] },
  "StateThree": { "duracao": 20, "proximo": "",           "movimento": {...}, "ataques": [...] },
  "StateFinal": { "duracao": 20, "proximo": "StateOne",   "movimento": {...}, "ataques": [...] }
}
```

`"proximo": ""` na terceira significa "a batalha é decidida aqui", e não "fim do
arquivo".

> **`StateFinal` é obrigatório**, mesmo num chefe que você pensa como de três
> fases. Duas notas chegam nela: entre 40 e 59 é o exame, e 100 é o teste final.
> Sem o estado, a máquina registra um erro no log e **o professor congela** — sem
> travar o jogo e sem avisar em tela.

## 5. A classe do professor

`Source/Actors/Teachers/Bosses/<Nome>.h` e `.cpp`. O mínimo é herdar de `Boss`.
O que justifica existir a classe é `CustomizeAttackParams`: é ali que mora o que
**não é dado**, isto é, o que depende de onde o jogador está no instante do
disparo.

```cpp
void Thiago::CustomizeAttackParams(AttackParams& params, const std::string& stateName) {
    Boss::CustomizeAttackParams(params, stateName);

    auto* consulta = dynamic_cast<ConsultaAttackParams*>(&params);
    if (!consulta) return;          // fases que não usam esta estratégia passam reto

    if (stateName == "StateTwo") {
        consulta->indice = FaixaDoJogador(*consulta);
    }
}
```

Se a mira do professor não depende do jogador, a classe pode ficar vazia — mas
ela tem de existir, porque a fábrica instancia um tipo concreto.

> **Estado que conta disparos mora aqui, não na estratégia.** As estratégias são
> sem memória de propósito: duas fases podem usar a mesma ao mesmo tempo, e um
> contador dentro dela seria compartilhado entre as duas.

## 6. Registrar o chefe

**Não há fábrica para escrever.** A montagem é a mesma para todo professor — o
desenho e o colisor a partir do retrato, os projéteis de
`Assets/Attacks/<pasta>/projeteis.json` e as fases de `fases.json` — e mora em
`IBossFactory` (`Source/Actors/Teachers/BossFactory/IBossFactory.cpp`). O que é
de cada chefe são dados, e eles cabem numa linha em
`Source/Actors/Teachers/BossFactory/Chefes.cpp`:

```cpp
#include "../Bosses/Thiago.h"
// ...
Registrar<Thiago>(f, game, "thiago", "Thiago");
```

São a classe do passo 5, a **pasta** em `Assets/Attacks/` (que é também o nome
do chefe) e o nome do **retrato** em `Assets/Teachers/DPIBH<nome>.png`, com o
`.json` de quadros ao lado. O jogo começa o chefe na `StateOne`.

> Eram onze fábricas, uma por professor, com o mesmo código letra por letra:
> mudavam só o nome da pasta e as mensagens de log. Um chefe que um dia precise
> de uma montagem diferente herda de `IBossFactory` e sobrescreve só o passo
> que muda (`ConfigureComponents` ou `ConfigureAttacksAndFSM`).

O nome é o que `materias.json` vai citar. **Ele é procurado por texto**, e um
nome escrito errado não dá erro de compilação: a matéria abre, não acha chefe e
volta sozinha para a seleção.

## 7. Ligar à matéria, em `Assets/materias.json`

```json
{ "codigo": "INF220", "nome": "INF 220",
  "nomeCompleto": "Banco de Dados", "professor": "Thiago", "chefe": "thiago",
  "desbloqueio": { "tipo": "aprovadoEm", "materias": ["INF213"] } }
```

Ponha a matéria no **fim da lista** (o índice de cada uma é o número da batalha na
simulação e na linha de base) e escreva só os pré-requisitos. **Não há posição para
escolher:** a seleção de fases a põe na coluna depois da mais adiantada das que ela
pede, e o resto da grade se ajeita. As regras e os limites estão em
`arquivos-de-dados.md`, "A grade se monta sozinha".

Uma matéria sem `chefe` é válida: aparece na grade e espera um.

O fundo da batalha também é da matéria: o tom, as duas cores e o desenho sem foco que
aparece nas trocas de fase são uma linha da tabela em
`Source/Components/DrawComponents/CenasDoFundo.cpp`, pelo `codigo`. Sem a linha, a
batalha fica só com o caderno quadriculado. O desenho não pode parecer com os ataques do
professor.

## 8. Avisar os testes

Dois guardas em `tests/test_arquivos_de_dados.cpp` espelham o C++ e **vão
falhar** até serem atualizados — de propósito, para que ninguém acrescente um
professor pela metade:

```cpp
CHECK(comChefe == 5);   // quantas matérias têm professor
const std::set<std::string> kFabricasRegistradas = {"salles", "ricardo", "andre", "julio", "thiago"};
```

Outro guarda ("a grade sai dos pre-requisitos") conta as matérias de cada coluna:
com a matéria nova, um dos números sobe. Confira a tela e atualize-o.

Se você esqueceu o passo 6, o segundo guarda falha dizendo o nome que ficou sem
fábrica. É esse o trabalho dele.

## 9. Conferir

```bash
cmake --build build && ./build/dpi_tests
```

A suíte lê os `Assets/` de verdade: um nome de fase inválido, um projétil que não
existe no conjunto, um índice de consulta fora da tabela ou uma transição
quebrada derrubam a suíte com a frase e o lugar. Se ela passa, o professor está
montado.

Para ver em tela sem jogar até a matéria, `build-e-testes.md` descreve os arneses
que entram direto numa fase e fotografam.

---

## Os erros que aparecem

| Sintoma | Causa provável |
|---|---|
| A matéria abre e volta sozinha para a seleção | o nome em `materias.json` não bate com o registrado em `Chefes.cpp` |
| O professor aparece e não ataca | `ConfigurarFasesDeArquivo` devolveu falso; o log começa com `FASES:` e diz por quê |
| O professor congela no fim da terceira fase | falta `StateFinal` no conjunto |
| Os projéteis nascem todos em cima do professor | `posicionarNoDono` verdadeiro num ataque que nasce em outro lugar |
| Os projéteis saem todos para a direita | uma `motion` ativou enquanto o projétil estava parado |
| A hitbox do professor está do dobro do tamanho | `GetSpriteWidth()` é a largura do quadro, não da folha |
