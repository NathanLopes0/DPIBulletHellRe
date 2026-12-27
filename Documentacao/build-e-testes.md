# Compilar, testar e investigar

---

## Compilar

Precisa de **CMake 3.26+**, um compilador **C++17** e as quatro bibliotecas da
SDL2: `SDL2`, `SDL2_image`, `SDL2_mixer`, `SDL2_ttf`.

```bash
cmake -S . -B build
cmake --build build -j8
```

Dois executáveis saem daí:

| | |
|---|---|
| `build/DPIBulletHellRe` | o jogo |
| `build/dpi_tests` | a suíte |

O jogo acha a pasta `Assets/` **subindo os diretórios** a partir de onde o
executável está, então rodar de dentro de `build/` ou da raiz dá na mesma. Os
saves ficam em `Saves/`, irmão de `Assets/`.

Se o CMake não acha a SDL: em Linux são os pacotes `libsdl2-dev`,
`libsdl2-image-dev`, `libsdl2-mixer-dev` e `libsdl2-ttf-dev`. No Windows, o
[tutorial de instalação](https://github.com/sagedemage/SDL2_windows_setup)
cobre o caminho.

### Executáveis para distribuir

| Script | Sai | Tem dentro |
|---|---|---|
| `Ferramentas/executavel-windows.sh` | `dist/DPIBulletHellRe-windows.zip` | `DPIBulletHellRe.exe`, as DLLs do SDL2 e `Assets/` |
| `Ferramentas/executavel-linux.sh` | `dist/DPIBulletHellRe-linux.tar.gz` | `DPIBulletHellRe`, `lib/` com o SDL2 e `Assets/` |
| `Ferramentas/executavel-mac.sh` | `dist/DPIBulletHellRe-mac.zip` | `DPI Bullet Hell.app`, com o SDL2 e `Assets/` dentro, e o `LEIA-ME.txt` |

Os dois primeiros rodam no **Linux**; o do Mac, só num **Mac**. Compilam em `Release`, em `build-pacotes/` (fora
do `build/` de desenvolvimento). Quem recebe o pacote não instala nada: abre o
executável, que acha o `Assets/` ao lado dele e cria o `Saves/` ali mesmo.

- **Windows**: compilação cruzada com o MinGW-w64 (`apt install mingw-w64`) e o
  arquivo de toolchain `Ferramentas/mingw64.cmake`. Na primeira vez o script
  baixa o SDL2 para MinGW das releases oficiais. O `.exe` sai com
  `DPI_SEM_CONSOLE=ON` (sem a janela preta do console) e com o runtime do C++
  dentro dele; ao lado vão as DLLs do SDL2 e a `libwinpthread-1.dll`.
  O ícone do `.exe`, que a janela e a barra de tarefas também usam, é o
  `Ferramentas/icone/icone.ico`, desenhado por `Ferramentas/gerar_icone.py`.
- **Linux**: o script compila o próprio SDL2 (em `build-pacotes/sdl-linux/`,
  uns minutos na primeira vez) com o mínimo: imagens pelo stb_image, OGG, MP3,
  FLAC e WAV pelos decodificadores embutidos do SDL_mixer, e o freetype e o
  harfbuzz embutidos do SDL_ttf. O SDL2 abre X11, Wayland, ALSA, PulseAudio e
  PipeWire só na hora, com o que a máquina tiver. O executável procura as
  bibliotecas em `lib/` (RPATH `$ORIGIN/lib`). Roda em distribuições com a
  glibc igual ou mais nova que a da máquina que compilou: por isso o workflow
  compila no Ubuntu 22.04 (glibc 2.35).
- **Mac**: um executável universal (chip Apple e Intel, macOS 10.15 ou mais novo), com o
  mesmo SDL2 mínimo do Linux. A assinatura é a local (*ad-hoc*): sem a conta paga de
  desenvolvedor da Apple, o macOS bloqueia a primeira abertura, e quem joga a libera em
  Ajustes do Sistema > Privacidade e Segurança. Os saves ficam em
  `~/Library/Application Support/DPIBulletHellRe/Saves`, porque dentro do aplicativo não se
  grava (`Caminhos::DentroDeUmApp`).

O workflow `.github/workflows/executaveis.yml` roda os dois scripts no GitHub:
numa tag `v*` publica os pacotes numa Release; pela aba Actions (**Run
workflow**) deixa os pacotes nos *Artifacts* da execução.

**A versão do Windows** sai sozinha: a cada push na `master` que mexe no jogo, o `.github/workflows/versao-de-teste.yml`
compila o pacote do Windows e troca o que está na página
[teste-semestre](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/teste-semestre),
sem esperar os Testes. (O nome é do tempo em que ela seguia a `feat/modo-semestre`; ele
fica porque é o endereço que os jogos já instalados procuram.) O pacote leva o que há em `Ferramentas/pacote-de-teste/`:
o `Atualizar.bat` compara o `versao.txt` da pasta com o da página, baixa o zip e
troca só os arquivos do jogo (o `Saves/` fica). O `versao.txt` traz também os
tamanhos, e o atualizador mostra quanto a versão nova cresce em relação à
instalada. O `Ferramentas/testes/atualizador.ps1`
o testa num Windows, no mesmo workflow, antes de publicar.

**O jogo se atualiza ao abrir**, nesse mesmo pacote. Enquanto carrega, ele lê o
`versao.txt` da página (`Source/Motor/Atualizador.cpp`), por no máximo 3 segundos;
sem resposta, abre na versão que tem. Se há outra versão, a `TelaDeAtualizacao`
baixa e prepara tudo na pasta `.atualizacao/`, com o mesmo `atualizar.ps1`. Só então
o jogo se fecha, e o script troca os arquivos e o abre de novo com
`--sem-atualizar`. Uma troca que falha ou é interrompida devolve os arquivos de
antes. Só procura quem abre o jogo sem parâmetros ou com `--semestre`: o gabinete,
as simulações e a pasta de quem desenvolve ficam de fora. O
`Ferramentas/testes/atualizar-ao-abrir.ps1` testa isso com o executável de verdade,
nos pull requests que mexem no atualizador.

**No Linux**, o `.tar.gz` do `executavel-linux.sh` também se atualiza ao abrir,
pela `master`, com o mesmo número do Windows: a cada push nela que mexe no jogo, o
`.github/workflows/versao-linux.yml` gera o pacote, testa a atualização
(`Ferramentas/testes/atualizar-ao-abrir.sh`) e troca o que está na página
[linux-master](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/linux-master).
Quem baixa e troca é o `Ferramentas/pacote-linux/Atualizador/atualizar.sh`, com o
`curl` ou o `wget` da máquina. A linha `ordem:` do `versao.txt` conta os commits: um
pacote feito à mão de um commit que a `master` ainda não tem não volta para trás. O
pacote do gabinete não leva o atualizador.

**No Mac**, o `.github/workflows/versao-mac.yml` compila o aplicativo a cada push na
`master` que mexe no jogo, joga uma batalha com ele num Mac com chip Apple e num com Intel
e troca o que está na página
[mac-master](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/mac-master). Ele
não se atualiza ao abrir (`SistemaDoAtualizadorMac.cpp`).

Cada versão publicada ganha um número, que o `Ferramentas/proxima-versao.py` tira
dos commits que entraram desde a anterior: com um `feat`, sobe o segundo (1.1 →
1.2); sem nenhum, o terceiro (1.1 → 1.1.1). O primeiro só sobe à mão, no `GRANDE`
do script, para marcar uma mudança grande: a 1 é o jogo só com o Normal e
o Difícil, e a 2, o Modo Semestre. O commit de cada versão está na
linha `commit:` do `versao.txt`.

O Windows avisa "o Windows protegeu o computador" em todo programa sem
assinatura digital: "Mais informações" e "Executar assim mesmo". O
`LEIA-ME.txt` do pacote diz isso a quem joga.

Para conferir o `.exe` sem um Windows, o Wine serve (o modo de simulação roda
igual; `SDL_AUDIODRIVER=dummy` se o Wine não tiver som):

```bash
cd dist/DPIBulletHellRe-windows
SDL_AUDIODRIVER=dummy xvfb-run -a wine64 ./DPIBulletHellRe.exe \
    --batalha INF213 --semente 3 --passo 0.016 --piloto segue --atira --sair-no-fim --fim-em 8
```

### Acrescentar um arquivo

`CMakeLists.txt` lista os fontes **à mão**, e um arquivo da camada pura aparece
em **dois** lugares: no alvo do jogo e no alvo dos testes.

```bash
grep -c "Source/Regras/Nota.cpp" CMakeLists.txt     # tem de dar 2
```

Esquecer o segundo dá erro de link só no `dpi_tests`, com uma mensagem que não
menciona o CMake.

### Acentos e fim de linha

Os fontes são **UTF-8**, e os acentos vão direto nos literais (`"Matéria"`,
`" · "`, `"→"`): o CMake passa `/utf-8` ao MSVC, que sem isso lê o arquivo na
página de código do Windows. Os `.cpp`, `.h` e o `CMakeLists.txt` ficam em CRLF
na cópia de trabalho (`.gitattributes`); os dados, a documentação e as
ferramentas, em LF. O `.editorconfig` diz isso ao editor. Só o `Json.h` e o
`doctest.h`, de terceiros, ficam como vieram.

---

## Rodar os testes

```bash
./build/dpi_tests
```

Algumas opções que poupam tempo:

```bash
./build/dpi_tests -tc="*nota*"          # só os casos com "nota" no nome
./build/dpi_tests -sf="*test_fases*"    # só os de um arquivo
./build/dpi_tests -ltc                  # lista os nomes sem rodar
./build/dpi_tests -s                    # mostra também as asserções que passaram
```

### O que a suíte cobre, e o que ela não cobre

Ela cobre **a parte do jogo que não depende de SDL nem de disco**: a aritmética
da nota, as regras de desbloqueio, a navegação da seleção de fases, a montagem
dos personagens, a leitura dos JSON, a planilha.

Isso é possível por causa da divisão em pares. Para cada assunto há um `X.cpp`
puro e um `XArquivo.cpp` que toca disco e SDL; só a metade pura entra no
`dpi_tests`. A metade impura é fina de propósito — quanto mais fina, menos
código fica sem teste.

Além disso, `test_arquivos_de_dados.cpp` **lê os `Assets/` de verdade**. É o que
transforma um erro de digitação num JSON em falha de suíte, em vez de numa
matéria que não abre. Também é onde moram os guardas que espelham o C++ — a
lista de fábricas de professor, por exemplo — e que falham de propósito quando
alguém acrescenta um professor pela metade.

O que **não** é coberto: desenho, áudio, entrada e o laço principal. Para esses
há a instrumentação da última seção.

### Sanitizers e clang-tidy

```bash
bash Ferramentas/qualidade.sh            # os dois
bash Ferramentas/qualidade.sh testes     # só os testes com AddressSanitizer e UBSan
bash Ferramentas/qualidade.sh tidy       # só o clang-tidy
```

`testes` compila a suíte em `build-qualidade/` com `-DDPI_SANITIZE=ON` (a opção
está no `CMakeLists.txt`; fica desligada nos builds normais) e roda inteira. Um
acesso a memória liberada, um estouro de vetor ou uma conta com comportamento
indefinido param a suíte com a pilha de onde aconteceu — coisas que o teste
comum deixa passar, porque o resultado às vezes sai certo por sorte.

`tidy` roda o clang-tidy com as checagens de `.clang-tidy` sobre `Source/` e
`tests/` e grava `build-qualidade/clang-tidy.txt`, com a contagem por checagem.
São as checagens de bug (`bugprone-*`, o analisador estático), as de desempenho
que valem a pena, e `readability-function-size`: **uma função com mais de 150
linhas aparece no relatório**, como pedido para ser quebrada em passos com nome.
O próprio `.clang-tidy` diz, em comentário, o que ficou de fora e por quê.
Leva uns 40 minutos numa máquina de 4 núcleos; vale rodar antes de uma entrega
grande, não a cada commit.

Precisa de `clang-tidy` (e `run-clang-tidy`), além do que o build normal pede.

### No GitHub, a cada push

O workflow `.github/workflows/testes.yml` roda sozinho a cada push, em qualquer
branch, e a cada pull request: não é preciso rodar nada disto à mão para saber
se uma mudança quebrou alguma coisa. São três verificações em paralelo, cada
uma numa máquina Ubuntu 24.04 limpa:

| | |
|---|---|
| **Suíte (dpi_tests)** | a suíte inteira, no build Release |
| **Suíte com AddressSanitizer e UBSan** | `bash Ferramentas/qualidade.sh testes` |
| **Batalhas** | o que a mudança pode ter mexido nas duas linhas de base — a [tradicional](#a-linha-de-base) e a [do semestre](#a-linha-de-base-do-semestre) —, o portão do piloto parado e o semestre inteiro, com o jogo rodando sem tela e compilado uma vez para tudo |

A Suíte também roda os testes da própria escolha (`Ferramentas/testes/`, em
Python): é ela que decide o que o CI deixa de rodar.

O resultado aparece ao lado de cada commit (o ✓ verde ou o ✗ vermelho) e na
aba **Actions**. A página de uma execução das Batalhas tem um resumo: o que foi
escolhido e por quê, as lutas que mudaram, com a linha `FIM` de antes e de
agora, a tabela do piloto parado e o fim do semestre inteiro; quando algo falha
(ou uma luta do semestre muda), as saídas ficam nos *Artifacts*. Pela aba
Actions também dá para rodar de novo à mão (**Run workflow**).

#### Só o que a mudança mexe, nas duas linhas de base

As 89 batalhas levam uns 38 minutos no GitHub (36 medidos em 13/12/2026, quando
eram 84; o trabalho inteiro das Batalhas, com a compilação e o piloto parado,
42). Por isso elas não rodam todas a cada push. O
`Ferramentas/batalhas-afetadas.py` lê os arquivos que mudaram e escolhe, em cada linha de base; as escolhas dos arquivos se somam:

| O que mudou | Tradicional | Semestre |
|---|---|---|
| documentação, `tests/`, os scripts em Python, a configuração do Claude Code | nada | nada |
| o que só o Modo Semestre executa: `Curso/Aprendizados/`, `Curso/Semestre*`, `PoderesDoAluno/`, `AprendizadosEmCampo`, `semestre.json` | a fumaça (`b0_N_1`) | as 47 lutas e o semestre inteiro |
| as telas e o desenho do semestre: `TelaDoSemestre`, `EscolhaDoAprendizado`, `EscolhaLivre`, `AberturaDaProvaFinal`, `QuadroDoSemestre`, `GradeDoSemestre` | a fumaça | uma luta (`s1_e2_com`) e o semestre inteiro, que passa pelas telas |
| a criação de personagem, as telas fora da batalha, a interface, imagens e sons, o próprio workflow | a fumaça | uma luta (`s1_e2_com`) |
| um professor: `Assets/Attacks/<chefe>/`, `Assets/Teachers/DPIBH<Chefe>…`, a classe dele em `Bosses/`, um ataque de `Source/Attacks/` que só ele inclui | as quatro da matéria dele e o TCC com ele (o Hugo: as dele e todo o TCC); o piloto parado, se for um dos dez do portão | as lutas em que a matéria dele cai (a linha `ETAPA` da gravada diz qual) e as sem gravada |
| uma gravada, ou o script de uma linha de base | ela, ou a linha de base toda | idem |
| o `CMakeLists.txt` só na lista de fontes | o que os arquivos que entraram ou saíram escolhem | idem |
| o motor, as regras, o jogador, a cena da batalha, os projéteis, o `materias.json`, o CMake fora da lista — e tudo o que não cai acima | as 89 e o piloto parado | as 47 e o semestre inteiro |

As regras, com o porquê de cada arquivo do semestre, estão no cabeçalho do
script; na dúvida, ele escolhe tudo, porque errar para mais só custa tempo. O
resumo da execução começa pela escolha, arquivo por arquivo. Para ver a escolha
antes do push, e para rodar os testes dela:

```bash
python3 Ferramentas/batalhas-afetadas.py origin/feat/modo-semestre
```
```bash
python3 -B -m unittest discover -s Ferramentas/testes -v
```

**O portão das `PORTAS`.** Um arquivo do semestre só pula as 89 se nada de fora
do semestre o usar sem guarda. A cada execução, o script procura em `Source/`
quem, fora da lista do semestre, cita um nome dele no código (`Semestre`,
`Aprendizad…`, `PoderesDoAluno`; comentário não conta) ou inclui um arquivo
dele, e compara com a lista `PORTAS`: o `Game`, a `Battle`, a `TelaDoResultado`
e os outros que chamam o semestre só sob `EmSemestre()` ou `mAprendizados`,
conferidos à mão. Se aparecer um arquivo que não está lá, o semestre deixa de
ser exclusivo (tudo roda) até alguém conferir a guarda dele e acrescentá-lo,
com o porquê; um teste da Suíte também acusa a diferença.

"Mudou" conta a partir de:

- num push na master, o commit de antes do push;
- num push na `feat/modo-semestre` (a branch de integração, `INTEGRACAO` no
  workflow), o commit de antes do push, se ele existe e é ancestral do `HEAD`:
  só o que aquele push trouxe, inclusive o que o merge de um passo trouxe. Um
  passo já testado num push anterior não roda de novo, e o merge de um passo só
  de semestre roda as lutas do semestre e a fumaça, sem as 89; um merge que
  traz código compartilhado, ou um arquivo desconhecido, continua rodando tudo.
  Se o commit de antes não serve (branch nova, push forçado, história
  reescrita), o ponto em que ela saiu da master: a branch inteira, como antes;
- num push noutra branch, o ponto em que ela saiu da master ou da
  `feat/modo-semestre`, o mais recente: uma branch de passo testa só o passo;
- num pull request, o ponto em que ele sai da branch de destino: o PR inteiro.
  O PR da `feat/modo-semestre` para a master é a validação do conjunto: ele
  classifica tudo o que o semestre mudou desde a master (as 89 inclusive, se
  algo compartilhado mudou).

Quem escolhe esse ponto é o `Ferramentas/base-da-mudanca.py` (as regras estão
no cabeçalho dele, e os testes em `Ferramentas/testes/`); o que rodar a partir
dele continua com o `batalhas-afetadas.py`.

Um push novo numa branch cancela a execução anterior, que ainda rodava (ela já
não interessa: a próxima testa a branch inteira de novo); o mesmo num pull
request. Na master e na `feat/modo-semestre`, não: cada push só testa o que ele
trouxe, então cada execução delas tem um grupo de `concurrency` só seu
(`github.run_id`), e nenhum push fica sem teste. A lista de branches do
`concurrency` tem de ser a mesma do `INTEGRACAO`; um teste confere. **Uma
execução que falhou na `feat/modo-semestre` tem de ser rodada de novo**
(**Re-run** na página dela, que repete o mesmo ponto de partida), e não deixada
para o próximo push, que não a cobre. Tudo roda quando se pede à mão
(**Run workflow**, que já vem com "todas" marcado) e todo domingo de
madrugada, na master.

**A linha de base do semestre reprova como a tradicional** (`SEMESTRE_ESTRITO: sim`
no workflow), desde que foi regravada com a nova sequência das provas: uma luta
diferente da gravada, ou que ainda não tem gravada, deixa a execução vermelha.
Quando vários passos seguidos forem mudar o balanceamento do semestre, `nao` faz
dela só um aviso no resumo, até a próxima gravação; uma luta que não chega ao fim
reprova de qualquer jeito. O semestre inteiro (`Ferramentas/semestre-inteiro.sh`)
reprova sempre que não chega à linha `SEMESTRE`.

**O que fica sem cobertura automática:** o desenho (o CI vê que as telas não
quebram, e não que ficaram certas) e a entrada do semestre no menu
(`EscolhaDaDificuldade`), que a simulação pula, porque `--semestre` começa na
tela do semestre.

As duas Suítes levam uns 3 minutos cada.

> **Uma mudança de fase ou de balanceamento deixa as Batalhas vermelhas de
> propósito.** É o aviso de que as notas mudaram, e não um erro: confira no
> resumo se mudaram as batalhas que você queria mudar, grave a linha de base
> nova com `bash Ferramentas/linha-de-base.sh --atualizar` e mande-a no mesmo
> commit — o próximo push fica verde.

A linha de base só bate byte a byte com o mesmo compilador e a mesma
otimização: o workflow usa o GCC 13 do Ubuntu 24.04 e o build Release. Gravada
noutra máquina (outro GCC, o MSVC, um build Debug), uma conta de ponto
flutuante pode arredondar diferente e mudar uma nota na quarta casa — e então
todas as batalhas acusam diferença sem que nada tenha mudado de verdade. Grave
a linha de base num Linux com o GCC 13, como o do workflow.

---

## A disciplina de teste

> **Um teste verde não prova nada até ter sido visto falhando pelo motivo
> certo.**

Toda guarda deste projeto foi quebrada de propósito uma vez, e só foi aceita
depois de a falha dizer a coisa certa. Sem isso, um teste que nunca falhou pode
estar medindo o nada — comparando um valor consigo mesmo, ou nem chegando à
asserção.

Como fazer: estrague a linha que o teste protege, recompile, rode e **leia a
mensagem**. Ela nomeia o problema de verdade? Então desfaça e siga.

```bash
# exemplo real: baixar o expoente da curva da nota
sed -i 's/kExpoente = 1.5f/kExpoente = 1.0f/' Source/Regras/Nota.h
cmake --build build -j8 && ./build/dpi_tests -tc="*Nota*"
#   ERROR: CHECK( em99 < em90 / 2.0f ) is NOT correct!
#     values: CHECK( 0.22 <  0.2 )
sed -i 's/kExpoente = 1.0f/kExpoente = 1.5f/' Source/Regras/Nota.h
```

A mensagem acima é útil: diz qual propriedade se perdeu e com que números. Uma
que dissesse só `CHECK(false)` seria um teste pior, mesmo passando igual.

> **Quando um teste falha, pergunte primeiro se ele está certo.** Já aconteceu
> aqui de o teste estar errado e o código certo — uma asserção dizia que à
> esquerda do INF 332 estava o VISCCP, quando o INF 332 está noutra coluna. A
> falha foi a resposta, não o problema.

---

## Investigar o que não tem teste

Desenho, movimento e dificuldade não cabem em asserção, mas também não precisam
de chute. O jogo tem um **modo de simulação** (`Source/Simulacao/Simulacao.h`):
parâmetros de linha de comando que prendem a semente, fixam o passo de tempo,
põem um piloto no lugar do aluno, entram direto numa batalha e escrevem a nota.
Sem nenhum deles, o jogo é o de sempre — e o executável que se mede é o mesmo
que se joga.

Antes isto era feito copiando o repositório e remendando a cópia com ganchos de
variável de ambiente. Cada remendo procurava um trecho exato do código, e
qualquer refatoração podia derrubá-lo — uma vez sem avisar, quando a conta do
ganho mudou e o contador de acertos zerou. Morando no jogo, os ganchos passam
pelo compilador como o resto.

### Rodar sem tela

```bash
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
./build/DPIBulletHellRe
```

O jogo roda inteiro, desenha e não abre janela. É o que permite medir num
servidor ou em paralelo. O driver `offscreen` cria o renderizador pelo EGL: numa
máquina Linux sem ele, o jogo sai na hora com `Couldn't find matching render
driver`, e o remédio é instalar o EGL do Mesa (no Ubuntu, `libegl1` e
`libegl-mesa0`).

### Os parâmetros

| Parâmetro | O que faz |
|---|---|
| `--batalha <n ou código>` | entra direto na batalha da matéria `n` de `materias.json` (`0` é INF110), ou de um código (`INF213`) |
| `--jogadores 1\|2` | solo ou dupla; os alunos são visitantes |
| `--orientador <código>` | o orientador do TCC, como se escolhido na tela |
| `--candidatos <códigos>` | abre a **tela que escolhe o orientador**, como se o aluno tivesse passado nessas matérias (`INF110,INF213,INF310`; a primeira com a maior nota). Com `--fotos`, é como se confere a prévia animada dos poderes |
| `--cena selecao\|boletim\|entrada\|personagem\|comojogar\|troca\|comeco\|dificuldade\|melhorias\|cosmeticos` | com `--candidatos`, abre a seleção de fases (com o cursor na matéria de `--batalha`), o boletim, a página das menções que a matrícula nova vê antes da seleção (`entrada`, que leva à seleção) a criação de personagem do aluno 1 (`personagem`) o "Como Jogar" do menu (`comojogar`) a troca de aluno(s) do Botão 4 da seleção (`troca`), a escolha entre personalizar e jogar agora (`comeco`), a escolha da dificuldade (`dificuldade`; com o TCC entre os candidatos, com a faixa do Modo Semestre e o botão das horas complementares) a tela onde elas se gastam (`melhorias`) ou a loja dos cosméticos (`cosmeticos`) no lugar da tela do orientador — a primeira matéria da lista com 100, e cada uma 8 a menos |
| `--atividades "desafio-mira@INF213,aberta@INF425"` | com `--candidatos`, os desafios que o aluno já cumpriu e o que mais a ficha dele marca — para fotografar uma optativa, aberta ou pela metade. Com o `TCC` nos candidatos, `revelado@semestre` pula o Modo Semestre aparecendo na `--cena dificuldade` |
| `--dificil` | o modo Difícil; sem ele, Normal |
| `--natal` / `--sem-natal` | liga ou desliga o enfeite de dezembro (`Regras/Natal.h`: os professores e o D do título de gorro, e neve na seleção de fases) em qualquer mês. Sem nenhum dos dois, ele liga sozinho em dezembro, menos na simulação, para as fotos e as medidas não mudarem com o mês. Não é um parâmetro de simulação: dá para jogar com ele |
| `--estado <fase>` | o chefe começa nesta fase (`StateTwo`, `StateFinal`...) |
| `--tutorial solo\|dupla\|os-dois` | com `--batalha 17` (o tutorial, INF 191), as partes dele: a de sempre, a da dupla (`TutorialDaDupla.h`) ou as duas em seguida. Sem ele, em dupla, as duas; sozinho, a de sempre |
| `--semente <n>` | o sorteador global. Sem `--variacao`, é também a semente da batalha. A simulação nunca é a **prova da semana**: ela mede com a semente pedida, e não grava no ranking |
| `--variacao <n>` | a semente da batalha (`Battle::SementeDaBatalha`), separada da do sorteio |
| `--passo <s>` | segundos por quadro, sem esperar o relógio: `0.016` é igual a 62,5 quadros por segundo, só que na velocidade que a máquina der |
| `--piloto segue\|parado\|vaivem\|esquiva\|caca` | quem joga no lugar do aluno (os vieses de cada um estão em `Ferramentas/medir-dificuldade.sh`; o `esquiva` é o perfil das optativas, abaixo). O `caca` desvia como o `esquiva`, mas antes vai para baixo do contorno vermelho mais perto acima dele (`Simulacao::MiraDaCaca`): o aluno que joga para quebrar o vermelho, e a medida de quanto isso o protege |
| `--piloto preve` | joga vários futuros e fica com o melhor (`PilotoQuePreve`): a cada 12 quadros o processo se duplica (`fork`) uma vez por jogada candidata, cada cópia joga a sua sem desenhar, e o jogo segue a que rendeu mais nota. A cópia leva o sorteio junto, então ele conhece os tiros que ainda vão sair: mostra que uma nota existe, e não mede quem joga. Pede `--relatorio`, `--sair-no-fim` e `--passo`; só no Linux e no macOS (no Windows, joga como o `esquiva`). Com um dispositivo de som aberto a cópia pode travar: use `SDL_AUDIODRIVER=nenhum` |
| `--jogadas N` `--adiante N` `--processos N` | do `preve`: quantos futuros por decisão (48), quantos quadros de cada um (120) e quantos ao mesmo tempo (um por núcleo). Com 48 e 150, uma luta leva cerca de 1 min em 4 núcleos |
| `--atira` | o piloto atira sempre que pode |
| `--em-foco` | o piloto segura o foco (Botão 4). Na dupla, os dois ficam mais longe um do outro (`Simulacao::kLadoNoFio`, ao alcance do fio da explicação) — um de cada lado do professor, ou do lugar exato a que o piloto iria (o objetivo do TCC), sem empilhar —, e a linha `FIO cortes=N` do relatório diz quanto o fio desfez na luta — ela só aparece quando o fio desfez alguma coisa, e por isso a saída de sempre não muda |
| `--poder` | no TCC, o orientador solta o poder sozinho quando ele serve |
| `--relatorio` | escreve a nota a cada 60 quadros de luta e a linha `FIM` |
| `--conferir-desenhos` | com `--semestre`, acusa o poder que desenha preso ao aluno fora do lugar que reservou (`Campo::Reservar`): uma linha `DESENHO fora <poder>`, e `DESENHO visto <poder>` para cada um conferido. Quem o usa é o `Ferramentas/desenhos-no-lugar.sh` |
| `--sair-no-fim` | fecha o jogo assim que a luta se decide, antes de gravar ficha ou tentativa. No semestre, quando o semestre acaba |
| `--semestre` | entra direto no Modo Semestre (`requisitos-semestre.md`), sozinho ou, com `--jogadores 2`, em dupla, na tela de antes da primeira prova; as oito provas saem da `--semente` (sem ela, de uma nova). Com um piloto, as telas entre as provas seguem sozinhas, e a escolha do aprendizado fica com a carta do rodízio entre as três sorteadas (`Semestre::CartaDoPiloto`: a primeira na 1ª prova, a segunda na 2ª, a terceira na 3ª, de novo a primeira na 4ª; com menos cartas, a última que houver); com `--aprendizados montador`, a do piloto que monta *build* (`Semestre::CartaDoMontador`: a da classe de que o caderno mais tem, para fechar um combo, e no empate a primeira). O sorteio das cartas sai da `--semente` (`Semestre::SementeDaEscolha`): a mesma semente, as mesmas cartas. Com `--relatorio`, cada prova escreve a sua linha `FIM`; com `--sair-no-fim`, o jogo fecha quando o semestre acaba, numa nota ou trancado, com a linha `SEMESTRE provas=4 aprovadas=3 cr=71.5900 concluido=0 trancado=0` |
| `--aprendizados overclock,agentes` | com `--semestre`, o caderno já começa com esses aprendizados (`Aprendizados::DaChave`, na ordem do catálogo: `select`, `orderby`, `rollback`, `distinct`, `limit`, `trigger`, `join`, `arvore`, `avl`, `lista`, `heap`, `pilha`, `realloc`, `recursao`, `pipeline`, `predicao`, `overclock`, `ecc`, `hlt`, `dma`, `simd`, `turing`, `kleene`, `naodeterminismo`, `rejeita`, `estadomorto`, `bombeamento`, `vazia`, `divisao`, `guloso`, `fecho`, `nrainhas`, `particao`, `mochila`, `binaria`, `css`, `promise`, `bolha`, `404`, `301`, `localstorage`, `polling`, `preguicosa`, `pato`, `trycatch`, `coletor`, `escopo`, `sobrecarga`, `gerador`, `return`, `ponteiro`, `malloc`, `breakpoint`, `erro`, `acumulador`, `while`, `fork`, `rpc`, `deadlock`, `corrida`, `semaforo`, `produtor`, `mutex`, `agentes`, `retropropagacao`, `neuronio`, `guardrails`, `alucinacao`, `reforco`, `lote`, `regressao`, `correlacao`, `outlier`, `kmedias`, `histograma`, `bootstrap`, `amostragem`, `observer`, `prata`, `borda`, `testes`, `kanban`, `entrega`, `freeze`, `swap`, `chmod`, `snapshot`, `kill9`, `roundrobin`, `overcommit`, `sleep`, e os combos `compilacao`, `offbyone`, `redundancia`, `interrupcao`, `overflow` e `kernel`); uma chave repetida vale uma vez (não há níveis). Aqui o combo só entra pela chave dele: três da mesma classe não o trazem junto, como a escolha traz (`Aprendizados::Combos::Aprender`), e assim dá para medir a mesma *build* com e sem ele (`select,arvore,pipeline` e `select,arvore,pipeline,compilacao`). Para fotografar e medir um poder sem jogar as provas antes dele. `--aprendizados piloto`: o caderno que o piloto teria juntado até a `--etapa`, com as mesmas cartas sorteadas da tela e escolhendo pelo rodízio (`Semestre::CadernoDoPiloto`); `--aprendizados montador`: o mesmo, com o piloto que monta *build* (S12), que também escolhe assim nas telas do semestre. Sem `--aprendizados`, o caderno começa vazio, mesmo com `--etapa`. Em dupla, ponto e vírgula separa o de cada aluno (`"overclock;hlt,ecc"`, entre aspas, por causa do terminal); um só vale para os dois, e o `piloto` de cada um usa o sorteio dele |
| `--melhorias "monitoria:2,atestado:1"` | com `--semestre` ou `--candidatos`, o que as horas complementares do aluno já compraram (`requisitos-semestre.md`, S14): `monitoria`, `substitutiva`, `bolsa`, `atestado` e `veterano`, de 1 a 3, ou `todas`, no último nível. Na dupla, as de cada um separadas por `;`. Sem ele, nenhuma: é assim que a linha de base mede |
| `--cosmeticos "pato,capivara"` | os cosméticos que o aluno tem e usa (`cosmeticos.json`), em qualquer prova; `todos` dá todos, sem pôr nenhum. Na dupla, os de cada um separados por `;`. Sem ele, nenhum: é assim que as linhas de base medem |
| `--mencoes "concluido,emGrupo"` | com `--candidatos`, as menções do semestre que o aluno tem (`RecordeDoSemestre::Chave`), com a primeira ao lado do nome, para fotografar os broches na `--cena boletim` e na `selecao` |
| `--horas N` | com `--semestre` ou `--candidatos`, quantas horas complementares cada aluno tem para gastar, para fotografar a `--cena melhorias` e a `dificuldade` |
| `--etapa K` | com `--semestre`, direto na prova `K` (de 1 a 8): as de antes ficam aprovadas, raspando, e a escolha de cada uma, feita. A `9` é a prova final (`requisitos-semestre.md`, S15), com as oito aprovadas; ela abre mesmo sem as melhorias, que se pedem com `--melhorias todas`. O log diz o que mediu — `ETAPA 3 materia=INF250 nivel=normal agravante=0 aprendizados=arvore,overclock`, o caderno escrito como o `--aprendizados` que o refaz —, e com `--sair-no-fim` o jogo fecha no fim dessa prova. É a medida de uma etapa da [linha de base do semestre](#a-linha-de-base-do-semestre) |
| `--foco-em-ciclos 1.2,0.6` | o piloto segura o foco 1,2 s e solta 0,6 s, de novo e de novo. Sem ele, o foco é o de `--em-foco`. No semestre, o foco só vale com algum aprendizado da classe Foco no caderno; com um, o piloto que joga já o segura sozinho, em ciclos de 3,2 s e 0,8 s solto (`Simulacao::kSeguraOFoco`), e este parâmetro troca o ciclo |
| `--imortal` | a nota a zero não encerra a luta (para fotografar o fim de uma fase) |
| `--ajuste <n>` | o degrau do ajuste automático de dificuldade (`Ajuste.h`, de 0 a 2), no lugar do que sairia das reprovações seguidas. Sem ele, a simulação não tem reprovação nenhuma, e o degrau é 0 |
| `--teclas "Space@100,B@200"` | aperta teclas por roteiro: nome (do SDL) e quadro; cada uma fica apertada três quadros |
| `--fotos 380,470` e `--fotos-em <pasta>` | fotografa a tela nesses quadros (`foto_00380.bmp`...) e sai depois da última |
| `--janela 1920x1080` | a janela de verdade; o jogo continua posicionado em 1200×800 |
| `--fim-em <q>`, `--fim-aprovado`, `--fim-nota <n>` | encerra a luta no quadro `q`, aprovada ou não, com aquela nota |
| `--pausa-em <q>`, `--foco-em <q>` | abre a pausa, ou faz a janela perder o foco, no quadro `q` |

As fotos do README saem daqui: `bash Ferramentas/fotos-do-readme.sh` roda cada uma
(a tela, o quadro e os parâmetros estão numa tabela no próprio script) e grava os PNG
em `Documentacao/imagens/`. Quando uma fase ou uma tela muda, rode de novo; `SO='^prof-'`
refaz só as que casam.

Um parâmetro de simulação que não se lê é dito no log e ignorado. Eles não vão
no script do gabinete. Com qualquer um deles, a tentativa não vai para os CSV da
pesquisa (`dados-das-tentativas.md`): uma foto que termina a luta com `--fim-em`
não vira dado do TCC.

### Medir

```bash
bash Ferramentas/medir-dificuldade.sh --batalha 1 --jogadores 2 --semente 10 --piloto segue
```

O script acrescenta o que toda medida usa (`--passo 0.016 --atira --relatorio
--sair-no-fim`, sem vídeo e sem som) e mostra o relatório:

```
q00060 nota=40.0000 sofridos=0
...
FIM nota=91.0038 acertos_sofridos=7 acertos_dados=489 aprovado=1
```

`q` é o quadro de luta, `sofridos` os acertos que a dupla levou; no `FIM`,
`acertos_dados` são os tiros que o professor ouviu. **Use várias sementes**: com
dois jogadores há mais colisões, e cada uma consome números do mesmo sorteador
— uma corrida mede o sorteio daquela corrida, e não a dificuldade.

### A linha de base

`Ferramentas/linha-de-base.sh` roda **89 batalhas** — as dezoito matérias (as
optativas INF 281, INF 425, INF 429 e INF 491 e a secreta INF 216 inclusive), solo e
dupla, Normal e Difícil, e o TCC com cada um dos dezessete orientadores — e compara
a nota, quadro a quadro, com a gravada em `Ferramentas/linha-de-base/`:

```bash
bash Ferramentas/linha-de-base.sh               # identicas=89 diferentes=0
bash Ferramentas/linha-de-base.sh --atualizar   # grava a de agora
```

**Uma refatoração tem de dar 89 idênticas, byte a byte.** Uma mudança de
balanceamento muda algumas de propósito: confira quais mudaram, e quanto — o
script mostra a linha `FIM` de antes e de agora —, e só então grave a nova com
`--atualizar`, no mesmo commit. Cada batalha ocupa uns 2,5 GB; `PARALELO=3` é o
padrão.

`Ferramentas/parado-reprova.sh` é o outro portão: o piloto parado não pode
aprovar em professor nenhum.

### A linha de base do semestre

`Ferramentas/linha-de-base-semestre.sh` mede o Modo Semestre etapa por etapa
(`requisitos-semestre.md`, S10): as oito provas das sementes 1 e 7, cada uma
direto pela `--etapa`, sem aprendizado nenhum e com os que o piloto teria
juntado até ali (`--aprendizados piloto`), e uma luta por combo (S12): a
`c8_e4`, a `c17_e4`, a `c46_e4` e a `c41_e4`, com o caderno do piloto que monta
*build* (`--aprendizados montador`), e a `c7_e4`, o *overflow*, e a `c9_e4`, o modo
kernel, com o caderno montado à mão; e a `c20_e8`, com dois combos. A `c2_e8` e a `c23_e3` estão na lista pela
matéria: a INF 491 e a INF 331, que o sorteio das outras não dá. A primeira passa pelas
seis fases, e a segunda, pelas quatro; com elas, toda matéria do semestre tem uma luta.
Três têm conexões (S13), também com o caderno montado à mão, porque o piloto quase
nunca junta uma: a `c3_e4`, a `c3_e6` e a `c9_e6`. A `c9_e4` e a `c9_e6` têm, juntas, os
treze poderes da classe Foco e as onze conexões deles. Mais cinco em dupla (S11): a `d1_e2`, a
`d7_e3`, a `d1_e6` e a `d7_e8`, com dois alunos e o caderno do piloto de cada um, e a
`d3_e4`, com os dois cadernos montados à mão para as conexões entre os dois alunos (S13).
São 47 lutas, uns 2 minutos com `PARALELO=3`: a janela é pequena e quem desenha é o
SDL (`SDL_RENDER_DRIVER=software`, `--janela 150x100`), porque a nota não depende do desenho, e a luta que levava 25 s leva 6. Compara a nota, quadro a quadro, com a
gravada em `Ferramentas/linha-de-base-semestre/`, e termina com a conta de P4: em cada
etapa, a nota sem e com, a diferença, os acertos sofridos e o caderno; e a nota
de cada combo, conexão e dupla. A luta da lista que ainda não tem gravada (uma
nova, antes do `--atualizar`) sai como `--- sem gravada` e conta como diferente.

```bash
bash Ferramentas/linha-de-base-semestre.sh               # identicas=45 diferentes=0, e a tabela
bash Ferramentas/linha-de-base-semestre.sh --atualizar   # grava a de agora
bash Ferramentas/linha-de-base-semestre.sh --tabela      # só a tabela, da gravada
SO='^s7_' bash Ferramentas/linha-de-base-semestre.sh     # só a semente 7
SO='^c' bash Ferramentas/linha-de-base-semestre.sh       # só os combos e as conexões
SO='^d' bash Ferramentas/linha-de-base-semestre.sh       # só as duplas
bash Ferramentas/linha-de-base-semestre.sh --lista       # só os nomes das lutas
bash Ferramentas/semestre-inteiro.sh                     # as oito provas seguidas, com as telas
bash Ferramentas/desenhos-no-lugar.sh                    # nenhum poder desenha por cima de outro, nem longe do aluno
SO=realloc,turing bash Ferramentas/desenhos-no-lugar.sh  # só estes poderes
```

A linha de base vai direto a cada prova, e por isso pula as telas entre elas e
a escolha do aprendizado. O `semestre-inteiro.sh` cobre esse caminho: joga o
semestre da semente 1 inteiro com o piloto (13 minutos no GitHub, medido em
23/12/2026), sozinho e em dupla ao mesmo tempo, e só confere que os dois chegam
à linha `SEMESTRE`, sem comparar nota com gravada nenhuma (`ALUNOS=2`: só em
dupla).

O `desenhos-no-lugar.sh` (uns 2 min) joga lutas com todos os poderes do catálogo, seis por
vez, e de novo com os pares que fecham uma conexão. Reprova o que anda com o aluno fora do
lugar que o poder reservou. Como os lugares nunca se cruzam nem passam do limite de distância
(`tests/test_desenhos_dos_poderes.cpp`), cada poder no lugar dele vale para qualquer mistura,
menos quando um muda o tamanho do desenho do outro (o *off-by-one* alarga a faixa do raspão: o
lugar já conta com ela larga). Ele não vê os atores (a capivara, os agentes), o que só pisca,
nem os desenhos de um aluno da dupla contra os do outro. No GitHub, roda sempre que alguma luta
do semestre roda.

A pasta é outra porque o `linha-de-base.sh` compara tudo o que está na dele, e
as duas mudam por razões diferentes: um aprendizado, um agravante ou uma regra
do semestre mudam esta de propósito, e as 89 não podem mudar com nada do
semestre. Uma mudança numa matéria do semestre muda as duas: grave as duas, no
mesmo commit. O workflow do GitHub roda esta quando a mudança mexe no semestre, e
uma luta diferente da gravada reprova ([No GitHub, a cada push](#no-github-a-cada-push)).

### O perfil das optativas

O piloto que segue o chefe é um mau termômetro para as optativas: elas pedem
que se pense na mecânica (a imagem que vem de baixo, os próprios tiros que
acendem a convolução, o neurônio que se derruba, a hora de ficar quieto), e ele
só anda atrás do professor, atirando. Para elas há um segundo perfil,
`--piloto esquiva`: o mesmo alvo do `segue`, mas a cada quadro ele olha os tiros
que machucam — meio segundo adiante — e escolhe o rumo mais seguro
(`Simulacao::Desviar`). É o teto de quem **só desvia**: vê tudo e reage na hora.
Ele anda do terço de cima do campo para baixo, e quem foge para além dele volta;
com um impulso, conta com ele só até acabar. As duas coisas são da revisão do
equilíbrio do semestre (`requisitos-semestre.md`, 7.8). Antes, às vezes ele ficava
preso atrás do professor, atirando para fora, e uma luta ou outra das medidas até
ali, como as destas tabelas, saía baixa por isso.
A linha de base continua com o `segue`; o `esquiva` é a segunda leitura de uma
optativa. Na INF 429, sozinho, com as sementes 101 a 106 no `esquiva` e 101 a
103 no `segue`:

| Piloto | Normal | Difícil |
|---|---|---|
| `segue` | 30 a 35 (reprova) | 0 (zera na fase 2) |
| `esquiva` | 67 a 82 (aprova nas seis) | 31 a 66 (aprova em três, raspando; uma vai à repescagem e reprova nela) |

Quem joga de verdade fica entre os dois: desvia pior que o `esquiva`, mas pode
entender a fase — e é isso que a INF 429 cobra. Antes, o `esquiva` passava sem
ser acertado nas fases 2 e 3 (82 a 88 no Normal, 70 a 72 no Difícil): a rede só
propagava tiros soltos e lentos. Agora o neurônio que dispara manda **pulsos**
— trens de tiros rápidos, depois do aviso da ligação acesa —, e o dropout os
corta; no Difícil, a convolução tem o **filtro de borda**, que dispara ao lado
de onde se atirou, e o vetor do pooling sai em dois anéis. O `esquiva` não para
de atirar na convolução (acende os dois mapas), só derruba os neurônios que
estão em cima dele e não se esconde do detector: o que ele perde, perde por não
entender a fase. Em dupla, o `esquiva` tira 75 a 83 no Normal e aprova em duas
de três no Difícil (62 e 63); na terceira, os dois sobem até o professor na rede
e a segmentação do MaVIlab os prende contra a parede de cima — quem joga sai da
célula que enche, e o `esquiva` não a vê encher.

A INF 491, da Sabrina, é mais dura que a INF 429 nos dois modos. Sozinho, com
as sementes 101 a 106 no `esquiva` e 101 a 103 no `segue`:

| Piloto | Normal | Difícil |
|---|---|---|
| `segue` | 9 a 21 (reprova; as fases 1 e 2 o derrubam) | 0 |
| `esquiva` | 60 a 81 (aprova nas seis) | 26 a 64 (aprova em uma; quatro vão à repescagem e reprovam nela) |

O `esquiva` não carrega a base que pareia (não pega as cápsulas), não se
encaixa no sítio ativo e não lê o guia do CRISPR: a parede do genoma o acerta a
cada fita. São três coisas que quem entende a fase faz, e o número dele é o de
quem só desvia. Por isso o encaixe mais fácil não aparece nele: quem entra no
sítio é que ganha o encaixe induzido (`Dobramento::kEncaixeInduzido`: a boca
gira e o sítio passeia a 45% da rapidez), a dessolvatação (`Dessolvata`: a água
que entra no sítio ocupado evapora) e os inibidores mais fracos
(`InibidoresNoOcupado`, `kInibidorNoOcupado`); fora dele, só a água ficou mais
rala (uma gota a cada 0,055 s, e não 0,045).

Na INF 425, do Daniel, o `esquiva` vai melhor que o `segue`. Sozinho, com as
sementes 101 a 103:

| Piloto | Normal | Difícil |
|---|---|---|
| `segue` | 62 a 76 (aprova nas três) | 0 a 13 (reprova nas três) |
| `esquiva` | 86 a 91 (aprova nas três) | 76 a 83 (aprova nas três) |

Desde 25/12/2026 as três esferas são do tipo que vence o do aluno, atiram das k-médias à repescagem
e guardam o dano de uma fase para a outra (`Sobreajuste.h`). O `segue` não desvia, e por isso cai no
Difícil, em que antes tirava 30 a 74.
Cada esfera pede 26 acertos no Normal e 36 no Difícil, e só fecha no overfitting, até o modelo errar.
Sem mirar nelas, o `esquiva` quebra uma ou duas por luta. Com 44 e 60, uma aberta por vez, não quebrava
nenhuma.

Na INF 281, do Mauro, só as balas de caramelo dão nota (`Boss::SoPagaNoQueEntrega`). O acerto no
professor, o raspão, a fase limpa e o Ponto Extra gasto não a sobem: enchem o anel em volta dele
(`Nota::Conta::Guardado`), e a cada `Caramelo::kCusto`, o que pagariam 12 Dúvidas de longe, ele joga uma
bala em algum lugar do campo, a 190 px ou mais de quem joga. Cada bala pega vale 4 de bruto, e a do
Ponto Extra, 2; com o anel cheio duas vezes, a jogada é recheada ("x2") e vale por duas. O que ainda está no anel quando a luta acaba se perde. Sozinho, com as sementes 101 a 103:

| Piloto | Normal | Difícil |
|---|---|---|
| `segue` | 2 a 30 (reprova nas três) | 0 (zera nas três) |
| `esquiva` | 56 a 73 (aprova em duas) | 44 a 67 (aprova em uma) |

É o tamanho da INF 429. Antes de 25/12/2026, com nota por acerto, o `esquiva` tirava 80 a 90 no Normal e
80 a 85 no Difícil. Em dupla, o `esquiva` tira 75 e 82 no Normal e 72 e 85 no Difícil (sementes 101 e
102). Na oitava prova do semestre, com o caderno do piloto, o `esquiva` aprova em três de quatro
(sementes 20, 34, 35 e 36: 81, 0, 71 e 64), e sem nenhum poder zera: os poderes de ataque servem para as
balas virem mais depressa, e recheadas. Nas duas fases extras de lá, cada etapa deixa uma bala no lugar que
a conta poupa (`Caramelo::DaExtra`).

Os dois pilotos vão até a bala de verdade mais perto e, na programação inteira, sem sair do ramo que não
vai ser podado (`Mauro::LugarDoPiloto`). Eles sabem qual é a do ótimo e a do mínimo global: quem joga
precisa ler a fase. O `caca` prefere o contorno vermelho no x, e nesta prova mede mal. O `parado` zera,
nos dois modos.

A luta é feita de tiros com tipo, e o `esquiva` desvia de todos (ele só sabe
que o do próprio tipo passa: não absorve nada). O `segue` fica embaixo do
professor, no caminho dos leques e dos tiros que o modelo da fase 3 manda para
onde ele estava indo. Nenhum dos dois faz o que a fase pede: absorver o que o
seu tipo vence, derrubar os outliers e quebrar os núcleos na validação, com o
tipo certo.

A INF 216, do Lucas Ferreira — a secreta —, é a mais dura de todas, e de
longe. Sozinho, com as sementes 101 a 103:

| Piloto | Normal | Difícil |
|---|---|---|
| `segue` | 0 (zera na prova 2, a câmera, nas três) | 0 (zera na câmera, nas três) |
| `esquiva` | 0 (zera na câmera, nas três) | 0 (zera na câmera, nas três) |

São sete provas e os créditos, um padrão de ataque por State (`StateOne` a
`StateSeven`, e o `StateFinal`), e a câmera é a segunda: pouco antes dela, a
nota tem o que sobrou da abertura e da barra — 15 para o `esquiva` no Normal
e 10 no Difícil, 8 e 4 para o `segue` —, e de dois a quatro acertos a zeram.
Com `--imortal` (a nota a zero não encerra a luta), o `esquiva` passa pela
luta inteira: termina com 6 a 19 no Normal e com 0 a 4 no Difícil. Cada prova
sozinha, começando com 40 (`--estado`, com `--imortal`), mostra o que cada uma
cobra. Acertos sofridos, sementes 101 a 103:

| Prova | Normal | Difícil |
|---|---|---|
| 1. A barra (`StateOne`) | 2 | 4 |
| 2. A câmera (`StateTwo`) | 5 ou 6 | 7 a 9 |
| 3. A física (`StateThree`) | 0 a 7 | 3 ou 4 |
| 4. O fogo amigo (`StateFour`) | 4 a 7 | 13 a 19 |
| 5. O FPS (`StateFive`) | 0 a 7 | 6 a 9 |
| 6. O save (`StateSix`) | 0 a 2 | 2 ou 3 |
| 7. Os poderes (`StateSeven`) | 0 a 5 | 0 a 9 |
| Os créditos (`StateFinal`) | 0 | 0 |

Somadas, são de 21 a 30 no Normal e de 38 a 53 no Difícil — de 6,6 a 9,4 por
minuto no Normal. Para comparar, no TCC, a última e a mais difícil do curso, o
mesmo piloto leva 4 em 88 s (semente 101): 2,7 por minuto. A INF 216 é a que
pede 6 notas cheias para aparecer, e é feita para ser a mais difícil do jogo
também para quem entende o que cada prova pede — e não só para os pilotos, que
nem mexem na câmera direito nem seguram o foco no FPS: nenhuma prova é calma.
Mas todo acerto continua desviável (a barra deixa passar pelo pedaço vazio, o
vão de cada parede está ao alcance, e o vão novo do FPS também), e o 100 segue
possível para quem quase não apanha. Na barra, os acertos da tabela vêm depois
do primeiro: o da barra cheia, que leva o 100 a 15, não conta (ver abaixo).

A câmera (`HudHostil::Camera`, a prova 2) é onde os dois zeram. O aluno fica
preso na âncora e o manche move a câmera: o mundo anda ao contrário na tela, e
o piloto pede ao manche o que pediria sem ela — com o aluno parado e o mundo
andando ao contrário, dá no mesmo para quem desvia. Com os eixos invertidos,
ele já pede o contrário (`InverterNaCamera`, em `PilotoDoAluno.cpp` — quem já
se acostumou); a suavização ele não compensa, como ninguém, e ele nunca pausa:
os graus da câmera dele são sempre os do professor. As paredes do cenário só
se passam levando o vão até o aluno, e a câmera fica presa no mundo
(`CameraNoMundo`) — sem isso, segurar o manche para baixo fazia o mundo subir
mais rápido que as paredes, e elas nunca chegavam. E o vão de cada parede fica
ao alcance do da anterior (`HudHostil::PertoDoVaoAnterior`): no mundo, os dois
meios ficam a no máximo `AlcanceEntreVaos` — 70% do que o manche sem foco leva
a câmera no intervalo entre as paredes, tirado meio segundo preso no vão de
agora. Sem isso, dois vãos sorteados nas pontas do que a câmera alcança pediam
mais do que ela anda até a parede seguinte: um acerto certo. Quem pausa de verdade
desfaz parte do que o professor mexeu: depois do primeiro menu dele, a pausa
ganha a linha *Opções da câmera*, que abre as mesmas três. O inverter desce até
SÓ O X, a suavização até 40% e o tremor até FRACO (`HudHostil::PisoDe`); o
menu seguinte dele vale por cima, só nas opções que ele muda
(`GrausDepoisDoMenu`).

Na física (a prova 3) o jogo vira de plataforma, e os dois pilotos andam nela.
O `segue` vai pelo chão atrás do professor, sem pular, e as pilhas de caixas e
as lanças o pegam. O `esquiva` simula, a cada quadro, seis escolhas — ficar ou
andar para um lado ou para o outro, com e sem pulo — com a física do próprio
aluno (`Plataforma::Passo`), e fica com a mais segura (`Simulacao::Saltar`):
começando nela com 40, no Normal ele sai com 20 a 65, apanhando de 0 a 7 vezes.

No fogo amigo (a prova 4), o `esquiva` vê cada bloco da cobrinha parado — ela
anda aos saltos, uma célula por passo — e não antecipa a cabeça: fica no fundo
do campo, e as cobras o cercam. São duas — no Difícil, mais rápidas —, e no
Difícil a invencibilidade é um terço da do Normal (`Dificuldade::Invencibilidade`): quem
fica dentro do corpo apanha a cada 0,4 s. Mesmo sem atirar — sem o próprio
tiro voltando por baixo —, ele apanha de 14 a 22 vezes só nessa prova
(`--estado StateFour --dificil --imortal`, sementes 101 a 103).

O FPS (a prova 5) é a que mais separa quem entende de quem só desvia: os
pilotos nunca seguram o foco (`Player::LerManche` o desliga para eles), então o
jogo fica no teto — 165 FPS no Normal, 240 no Difícil —, e a espiral vermelha,
feita sem deltaTime, anda 2,75 vezes (ou 4 vezes) o que está escrito nela.
Segurando o foco, o vermelho anda à metade, e só a parede azul — com deltaTime
— pede para soltá-lo (e soltar tem um respiro de 0,4 s,
`RegrasTrocadas::kFolgaAoSoltar`, antes de o FPS voltar a subir, e um impulso
de velocidade, `kImpulso`, para quem segurou o foco ao menos 0,3 s): o vão novo
fica longe o bastante para não ser alcançado com foco e perto o bastante para
ser alcançado sem ele (`RegrasTrocadas::VaoAlcancavel`). Para ver o foco numa
foto, rode sem piloto e segure a tecla com o roteiro — uma a cada 3 quadros,
que é o que uma tecla do roteiro dura (`Simulacao::kQuadrosDeTecla`):

```bash
TECLAS=$(python3 -c "print(','.join(f'Left Shift@{q}' for q in range(275, 588, 3)))")
./build/DPIBulletHellRe --batalha 16 --estado StateFive --imortal --passo 0.016 \
    --teclas "$TECLAS" --fotos 400,713 --fotos-em /tmp/fotos --fim-em 760
```

Nos poderes (a prova 7), o piloto vai até a cápsula mais perto que ainda espera
um dono (`Ferreira::LugarDoPiloto`). O poder dele multiplica os tiros que chegam
no professor (o teleguiado os vira para ele, o leque e o drone atiram mais), e
ela era a prova que mais pagava: o `esquiva` subia de 14 a 50 pontos nos 26 s
dela, sem apanhar nenhuma vez. Com cada acerto pagando 0,55 do de sempre e os
anéis e os leques do professor bem mais cheios, começando nela com 40
(`--estado StateSeven --imortal`, sementes 101 a 103), ele termina com 33 a 52
no Normal, apanhando de 0 a 5 vezes, e com 6 a 54 no Difícil, apanhando até 9.

Nos créditos nada machuca, e cada letra acesa paga 0,03
(`Lancamento::kPremioPorLetra`): as 160 juntas, 4,8. O piloto mira a letra
apagada mais perto, no x (`Ferreira::MiraDoPiloto`). Começando nos créditos
(`--estado StateFinal`, semente 101), o `segue` acende 89 delas (+2,67) e o
`esquiva`, 12 (+0,36): o alvo o puxa de leve, e a letra vizinha, a 26 px, fica
dentro do que ele não anda para corrigir — ele para numa coluna e acende só as
letras dela.

As provas duram de 16 s a 40 s (190 s ao todo, com os créditos), e cada acerto
no professor vale 0,55 do de uma matéria comum (`JogosDigitais::kFatorDoGanho`):
sem isso, o tempo a mais multiplicaria a nota de quem só atira. Na prova dos
poderes, só 0,55 disso (`TresPoderes::kFatorDoGanhoNosPoderes`, por
`JogosDigitais::FatorDoGanhoDa`): o poder já multiplica os acertos, e antes
ela era a que mais pagava — ficar embaixo do professor com o poder trabalhando
valia dezenas de pontos. O bônus de fase
limpa se divide (`JogosDigitais::FatorDaFaseLimpa`): as sete provas juntas pagam
o das três fases de um professor, e os créditos não pagam.

Na abertura, o professor reescreve a nota para 100 (`HudHostil::NumeroEm`,
`kNotaDaAbertura`), e o 100 fica na placa até a barra que ele arranca em
seguida — cheia de ponta a ponta, sem vão — acertar o aluno pela primeira vez:
esse acerto leva a nota a 15 (`HudHostil::kNotaDoPrimeiroAcerto`,
`Ferreira::DarOPrimeiroAcerto`). O 100 é só da placa
(`FaixaDaNota::MostrarNoLugar`): a conta nunca o guarda, então o registro da
pesquisa não marca nota cheia nem nota máxima por causa dele. O primeiro acerto
usa `Battle::GolpearSemContar`, que define a nota sem contar o acerto (não gasta
os dois que se pode tomar antes de perder o 100) — na dupla, a barra que pega o
outro aluno logo depois também não conta (`kFolgaDoPrimeiroAcerto`) —, e a
batalha guarda a final desbloqueada (`Battle::DesbloquearAFinal`):
`Nota::AposTerceiraFase` manda à prova final com qualquer nota. Toda partida da
INF 216 termina na final.

A brincadeira da barra: a onda do Ponto Extra que dissolve um segmento da barra
em campo (`EfeitosDaBatalha::DissolvidoPelaOnda`, que o `Ferreira::Sanear`
consulta antes de esquecer o segmento morto) a quebra. Os cacos
(`HudHostil::Cacos`, sem sorteio) caem por `kQuebraDaBarra` (1,6 s) enquanto a
nota escorre (`NotaNaQuebra`, que só é zero no fim), os acertos não contam, e
então `Battle::DestruirANota` zera a nota sem pagar a fase limpa, encerra a luta
reprovada e põe a frase (`Resultado::Resumo::fraseDoFim`) no lugar da devolutiva.
Para ver: `--batalha 16 --semente 101 --passo 0.016 --piloto esquiva --atira
--relatorio --sair-no-fim --teclas "B@560"` termina com `FIM nota=0.0000`. Os
pilotos não usam o Ponto Extra, e as linhas de base não mudam.

O modo deus do Lucas Ferreira no TCC (`Poder::Tipo::ModoDeus`) não crava mais a
nota em 100: a cada `kEntreRaios` (0,06 s) um raio apaga o tiro do Hugo mais
perto de um aluno (`Poder::MaisPerto`, um aluno por vez na dupla) e paga
`kNotaPorRaio` (0,30) por `Battle::Conquistar`. O rastro é o
`DrawAnimatedComponent::DefinirRastro` (cópias do desenho somadas na cor de
`Hud::ArcoIris`), e o acerto não carrega o poder em curso
(`Poder::CarregaDuranteOPoder`). Na linha de base `tcc_INF216` (semente 11,
`segue`), o primeiro modo deus leva a nota de 44 a 91, e a luta termina em
82,41 (antes, 99,74 com a nota cravada).

O TCC é um pouco mais leve no Normal, e só nele: a janela em que o Hugo toma
dano dura um segundo a mais (`Objetivo::kJanelaAMaisNoNormal`; 9 s, e 10 s nas
correções), e as páginas que caem embaixo dele se espalham por ela
(`Objetivo::EntrePaginasSoltas`, 0,27 s em vez de 0,24 s): caem as mesmas, e não
mais. O Difícil e os ataques não mudaram. Com 16 orientadores e as sementes 101
a 103, o piloto `esquiva` aprova as 48 lutas antes e depois, com média de 90,4
para 92,0 e a pior nota de 66,9 para 81,0. Cada fase sozinha, começando em 40
(`--estado`, `--imortal`, 30 s, 4 orientadores e 3 sementes), ganha de meio a
seis pontos: com `esquiva`, a proposta vai de 50,2 a 54,4, o desenvolvimento de
79,2 a 80,2, a defesa de 79,5 a 82,5 e as correções de 67,8 a 68,4. O `segue`,
que fica embaixo do Hugo e toma uns dez acertos por fase, vive no fio da
navalha: na semente 103 ele zera com 4 dos 16 orientadores (antes, com nenhum),
e a linha de base `tcc_INF451` cai de 67,35 para zero nas correções. Com o
Goulart em 20 sementes, o `segue` aprova 11 lutas antes e 11 depois, e as
correções sozinhas, de 40, vão de 50,8 a 58,4 de média, sem zero. Os outros 15
`tcc_*` da linha de base vão de 79,5 a 79,9 de média, e as `b10_D_*` não
mudaram. O piloto parado continua zerando o TCC (7 acertos, sem abrir o escudo).

A fase tutorial é a `--batalha 17` (INF 191): com `--piloto segue --atira`, ela
acaba sozinha perto de 58 s de fase (`Tutorial::Acabou`) com `FIM ...
aprovado=1`, e o jogo segue para a página das menções.

### Fotografar

```bash
./build/DPIBulletHellRe --batalha 1 --jogadores 2 --semente 11 --passo 0.016 \
    --piloto segue --atira --teclas "N@400" --fotos 404,414 --fotos-em /tmp/fotos
```

**Fotografe por instante de jogo, não por quadro de tela**: o carregamento dos
pools consome quadros antes de a batalha começar, então quadro não é tempo — mas,
com a semente e o passo presos, o mesmo quadro é sempre o mesmo instante. Para
ver uma tela que só aparece depois de uma tela de menu, o roteiro de teclas faz o
caminho: `--teclas "Space@100,8@200,9@215,..."` digita uma matrícula.

### Contar

Um `std::printf` com `std::fflush(stdout)` num ponto de passagem responde quase
qualquer pergunta de balanceamento. Foi assim que o expoente da curva da nota foi
escolhido: contando quantos tiros chegam no professor numa batalha inteira, com
o tiro preso, contra os quatro chefes. O relatório da simulação
(`Scenes/Battle/RelatorioDaSimulacao.h`) é um ouvinte da batalha: uma conta nova
que valha guardar vira um anúncio de `OuvinteDaBatalha` e uma linha nele.

> **Redirecione para arquivo, não para um `grep` numa pipe.** Se o `timeout`
> matar o processo, o `grep` pode perder a saída inteira por causa do buffer.
> `> saida.txt` e depois `grep saida.txt` nunca perde.

> **Um arnês que não reproduz o defeito não testou nada.** O primeiro arnês
> escrito aqui para um bug de troca de cena entrava na batalha por um caminho
> diferente do que tinha o defeito, e relatou que estava tudo bem. Antes de
> confiar numa medição, **veja o arnês falhar** com o código quebrado — a mesma
> disciplina dos testes.

### Comparar duas versões

Para ter certeza de que uma mudança não mexeu no que não devia, fotografe a
mesma cena antes e depois e compare pixel a pixel:

```python
from PIL import Image, ImageChops
a, b = Image.open("antes.bmp").convert("RGB"), Image.open("depois.bmp").convert("RGB")
print(sum(1 for p in ImageChops.difference(a, b).get_flattened_data() if p != (0,0,0)))
```

Zero é a resposta que se quer quando a mudança deveria ser invisível. Foi assim
que a correção da troca de vermelho por azul em `Font.cpp` foi liberada: ela
passa por todo texto do jogo, e o menu principal saiu com **0 pixels de
diferença**.
