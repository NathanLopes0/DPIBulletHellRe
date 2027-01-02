# DPIBulletHellRe: guia para o Claude Code

Jogo *bullet hell* em C++20 + SDL2 (CMake 3.26+). A documentação para pessoas está no
README (§ "Para quem desenvolve") e em `Documentacao/`. Este arquivo traz só o
necessário para trabalhar aqui. Consulte os documentos citados **sob demanda**: procure a
seção com `grep -n` e leia só ela.

## Arquitetura

### Pastas
- `Source/Motor/`: `Game` (o laço, as cenas e o estado global, inclusive o do semestre),
  matemática, sorteio, som, JSON e caminhos.
- `Source/Scenes/`: as telas (base `Scene.h`). `Scenes/Battle/` é a luta. `Battle`
  orquestra o quadro e delega aos colaboradores (`Colisoes`, `FaixaDaNota`,
  `EfeitosDaBatalha`, `PausaDaBatalha`, `TelaDoResultado`, `ProjectileManager`...).
- `Source/Actors/`: `Player/` (o aluno e o `PilotoDoAluno` da simulação), `Teachers/` (os
  chefes; um por linha em `Chefes.cpp`), `Orientador/` e os projéteis (`ProjectilePool`).
- `Source/Components/`: desenho, colisor, corpo e máquina de estados (`FSMComponent`).
- `Source/Attacks/`, `Source/Movements/`: as estratégias dos chefes, montadas do JSON.
- `Source/Regras/`: as regras puras da luta (nota, Ponto Extra, raspão, dupla...).
- `Source/Curso/`: matérias, mapa e orientação. Do semestre: `Semestre` (regras e
  andamento) e a pasta `Aprendizados/` (catálogo, caderno, cartas, combos, ritmo e raspões;
  as regras de cada matéria em `Poderes/` e as prévias das cartas em `Previas/`).
- `Source/Scenes/Battle/PoderesDoAluno/`: um `.cpp` por poder do aluno (lado SDL), atrás
  de `Campo.h`. Quem cria os poderes é o `AprendizadosEmCampo`.
- `Source/Simulacao/`: o jogo rodando sozinho (piloto, semente, relatório, fotos).
- `Source/Aluno/`, `Personagem/`, `Interface/`, `Entrada/`, `Pesquisa/`: perfil,
  personagem, contas da HUD, painel do gabinete e registro das tentativas.
- `Assets/`: sprites, sons e os JSON (`materias.json`, `semestre.json`, `personagens.json`,
  `cosmeticos.json`, `painel.json`, `como-jogar.json`, `Attacks/<chefe>/`) e as traduções
  (`Idiomas/`). Os formatos estão em
  `Documentacao/arquivos-de-dados.md`, e o professor novo em `adicionar-um-chefe.md`.
- `tests/`: a suíte (doctest), só da camada pura.

### Camada pura x ponte
- `X.cpp` é puro (sem SDL nem disco) e testável. `XArquivo.cpp` lê disco ou fala com SDL.
  Só os puros entram no alvo `dpi_tests`.
- Regra ou conta nova vira função pura com teste. O desenho fica no lado SDL.

### Princípios a preservar
- **P1: o jogo de sempre não muda.** O semestre entra só por caminhos guardados
  (`EmSemestre()`, `mAprendizados` em `Battle`...). A prova é a linha de base tradicional
  idêntica.
- O que é dado fica no JSON, não no C++.
- `Battle` e `Game` são orquestradores. Assunto novo vai para um colaborador, e não para
  dentro deles.
- Padrões em uso (README § "Padrões de projeto"): Component, State, Strategy,
  Factory/Template (`FabricaDeChefe<T>`), Object Pool, Observer (`OuvinteDaBatalha`) e
  inversão de dependência (`Colisoes::Regras`). Siga o padrão do vizinho.
- Semestre: os princípios P1–P8, a ordem dos passos e o catálogo estão em
  `Documentacao/requisitos-semestre.md` §1, §4 e §5.2.
- Para mudar a arquitetura, explique antes o motivo e os impactos.

## Desenvolvimento

### Compilar
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # uma vez; igual ao CI
cmake --build build --target dpi_tests                    # só a suíte: o mais barato
cmake --build build --target DPIBulletHellRe              # o jogo
```
- O `CMakeLists.txt` não fixa o tipo de build. As linhas de base só valem com Release e
  GCC 13, como no CI.
- Arquivo novo é listado à mão no `CMakeLists.txt`. O puro aparece **duas** vezes (no jogo
  e no `dpi_tests`). Não ponha `Source` no include path.
- Fontes em UTF-8. Na cópia de trabalho, `.cpp`, `.h` e `.txt` (o `CMakeLists.txt`
  inclusive) ficam em **CRLF** (`.gitattributes`); o resto, em LF. Confira com `file`.

### Testar
```bash
./build/dpi_tests                        # a suíte toda
./build/dpi_tests -tc="*Aprendizados*"   # casos pelo nome
./build/dpi_tests -sf="*test_semestre*"  # casos de um arquivo
./build/dpi_tests -ltc                   # lista sem rodar
```
Teste novo tem de ser visto falhando pelo motivo certo antes de valer (`build-e-testes.md`
§ "A disciplina de teste").

### Rodar sem tela e investigar
- `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./build/DPIBulletHellRe --batalha N
  --semente S --passo 0.016 --piloto caca --atira --relatorio --sair-no-fim > LOG`. O
  `--relatorio` não tem argumento: as linhas `q...` e `FIM` saem na saída padrão (`LOG` fora
  do repositório). No semestre, troque `--batalha N` por `--semestre --etapa K
  --aprendizados piloto`. Todos os parâmetros estão em `build-e-testes.md` § "Os parâmetros".
- Medir, fotografar, contar e comparar versões está em `build-e-testes.md`
  § "Investigar o que não tem teste". As contas de P4 já feitas estão em
  `requisitos-semestre.md` §7. Não refaça investigação documentada.

### Convenções
- Nomes e textos em português; siga o estilo do arquivo vizinho.
- **Gênero neutro nos textos do jogo.** Não se sabe se quem joga é homem, mulher ou de outro
  gênero. Todo texto que aparece na tela e fala de quem joga (telas, JSON, falas, cosméticos)
  usa uma palavra sem gênero ("estudante", "quem joga", "solo", "a outra pessoa", "J1") e, só
  quando não houver uma natural, a forma com "e" ("Aprovade", "MATRICULADE", "Veterane").
  Professores e professoras reais ficam como são; nomes no código, chaves salvas e rótulos de
  sorteio (`Variacao::Rotulo`) não mudam.
- **Idiomas.** O texto é escrito em português, no código ou no JSON; quem traduz é a `Font`, com
  `Assets/Idiomas/ingles/*.json`. Texto novo ou mudado numa tela já traduzida ganha a tradução no
  mesmo commit (`Documentacao/idiomas.md`).
- Mensagem de commit em português, só ASCII, em lista, com título
  `tipo(área): ...` (feat, fix, refactor, docs, test, chore). Escreva-a num arquivo e use
  `git commit -F`.
- Branch só para feat ou fix, com nome que diga o assunto (`feat/...`, `fix/...`); nada de
  `claude/...`. Merge na master só com aprovação, com `--no-ff` e título `merge(área): ...`.
- O pacote do gabinete (`Ferramentas/executavel-gabinete.sh`, Ubuntu 20.04 sem rede) é
  entregue como arquivo, nunca por branch ou workflow.

## Estratégia de testes

Custos (4 núcleos): a suíte é o mais barato. A linha de base do semestre leva uns 2 min
(47 lutas) e a tradicional uns 30 min (89 batalhas). Com sanitizers,
`qualidade.sh testes` leva alguns minutos; o `tidy` sozinho, uns 40 min. Cada processo
do jogo usa ~2,5 GB (na do semestre, com a janela pequena, 0,3), então no máximo `PARALELO=3`.

### As duas linhas de base
- `Ferramentas/linha-de-base.sh` é o jogo de sempre: 89 batalhas (18 matérias × solo/dupla
  × Normal/Difícil, mais 17 TCC). Compara a nota quadro a quadro com
  `Ferramentas/linha-de-base/`. Os nomes são `b<i>_<N|D>_<1|2>` e `tcc_<código>`. Filtre
  com `SO` (grep -E no nome), por exemplo `SO='^b3_'` ou `SO='^b0_N_1$'`.
- `Ferramentas/linha-de-base-semestre.sh` é o semestre: 47 lutas (sementes 1 e 7 ×
  etapas 1–8, sem e com o caderno do piloto; uma por combo, `c<semente>_e4`, uma com
  dois, `c20_e8`, a da INF 491, `c2_e8`, e a da INF 331, `c23_e3`; três com conexões,
  `c3_e4`, `c3_e6` e `c9_e6`; e cinco em dupla,
  `d<semente>_e<etapa>`, uma delas com conexões entre os dois alunos, `d3_e4`). Compara com
  `Ferramentas/linha-de-base-semestre/`. Use `SO='^s7_'`, `SO='_e4_'`, `SO='^c'` ou
  `SO='^d'`; `--tabela` mostra a tabela da gravada sem rodar.
- `Ferramentas/parado-reprova.sh` confere que o piloto parado não aprova com ninguém.
- `Ferramentas/semestre-inteiro.sh` joga as oito provas seguidas, com as telas entre elas,
  sozinho e em dupla (~13 min no GitHub); só confere que o semestre chega ao fim.
- `Ferramentas/desenhos-no-lugar.sh` (~2 min) confere que nenhum poder do semestre desenha por
  cima de outro nem longe do aluno. Poder novo que desenha perto do aluno reserva o lugar com
  `Campo::Reservar` ou declara a figura (`EmVolta`, `Livrar`, `DesenhaLonge`).
- O CI roda a suíte, os testes do classificador, os sanitizers e o que
  `Ferramentas/batalhas-afetadas.py` escolhe nas duas linhas de base. Uma branch de passo
  compara com a `feat/modo-semestre`; um push nela, com o commit de antes do push (só o que
  ele trouxe; na dúvida, desde a master: `Ferramentas/base-da-mudanca.py`). Uma luta
  diferente da gravada reprova nas duas (`SEMESTRE_ESTRITO: sim`). Detalhes em `build-e-testes.md`
  § "No GitHub, a cada push".

### Como escolher
1. Veja o que mudou: `git status --short` e `git diff --stat`; da branch,
   `git diff master...HEAD --stat`.
2. Classifique a mudança em uma de três:
   - **Só semestre:** as listas `SEMESTRE` e `SEMESTRE_TELAS` de
     `batalhas-afetadas.py` (`Curso/Aprendizados/`, `Curso/Semestre*`, `PoderesDoAluno/`,
     `AprendizadosEmCampo`, `semestre.json`, as telas e a grade) e os testes do semestre.
     Arquivo de fora que passe a usar o semestre entra em `PORTAS`, com a guarda conferida.
   - **Compartilhada:** `Battle`, `Game`, `Player`, `PilotoDoAluno`, `Colisoes`,
     `ProjectileManager`, `BossProjectile`, `Components/`, `Regras/`, `Attacks/`,
     `Movements/`, `Simulacao/`, `TelaDoResultado`, `materias.json`, `Assets/Attacks/`, e
     o CMake fora da lista de fontes.
   - **As duas.**
3. Vá do mais barato e específico ao mais caro: compilar o alvo, depois `dpi_tests`
   filtrado, a suíte toda, as linhas de base com `SO` e por fim as completas.
4. **Só semestre:** a suíte, a linha de base do semestre (filtrada primeiro) e uma fumaça
   tradicional (`SO='^b0_N_1$'`); numa tela do semestre, `semestre-inteiro.sh`. Dispense as
   89 só quando puder mostrar que o código novo só roda em caminhos guardados pelo
   semestre, e diga quais são.
5. **Compartilhada:** use o `SO` de cada linha de base que
   `python3 Ferramentas/batalhas-afetadas.py <base> HEAD` escolhe. Ele compara commits, não
   a cópia de trabalho, então para mudança não commitada escolha pela lista do item 2. Os
   testes dele: `python3 -B -m unittest discover -s Ferramentas/testes`.
6. Nunca rode `qualidade.sh` inteiro sem pedido. As validações completas (as 89, os
   sanitizers e o `tidy`) ficam para os marcos: fim de passo, antes de merge e antes de
   entrega.

### Ler o resultado
- Numa mudança só do semestre, a linha de base tradicional tem de dar **idêntica, byte a
  byte**. Qualquer diferença é regressão de P1 até prova em contrário.
- Uma linha de base diferente não é erro automático; pode ser balanceamento de propósito.
  Mostre quais lutas mudaram e a linha `FIM` de antes e de agora, e explique a diferença.
- **Nunca rode `--atualizar` sem autorização explícita**, e nunca antes de inspecionar as
  diferenças. A nova gravação vai no mesmo commit da mudança.

## Contexto e tokens
- Não releia inteiros o README nem os `.md` grandes de `Documentacao/`. Procure a seção
  com `grep -n` e leia só ela.
- Abra só os arquivos que a tarefa toca. Para achar quem usa X, comece com `grep -rn`.
- Mande a saída longa (build, linhas de base) para um arquivo e leia só o resumo: as
  contagens, a primeira falha e as linhas `FIM`. Não cole log na conversa.
- Mande tarefa auxiliar de saída longa para um subagente. O que é rápido, faça direto.
- Não repita investigação já documentada.
- Em sessão longa, use `/compact`. Tarefa independente começa em sessão nova. Decisão
  importante vai para os docs do repositório, e não fica só na conversa.
- Arquivo temporário (script, log, `__pycache__`) fica fora do repositório.

## Segurança e integridade
- Preserve todas as alterações existentes, inclusive as não commitadas, e nunca sobrescreva
  trabalho do usuário. Leia o arquivo modificado antes de editá-lo.
- Nada de `git reset --hard`, `git clean`, `git checkout --`/`git restore` em mudança
  alheia, rebase, `push --force` ou outra reescrita de histórico sem autorização.
- Na `feat/modo-semestre` e nas branches de passo dela: commit e push liberados, e merge na
  `feat/modo-semestre` quando a tarefa ficar pronta, sem esperar o CI; se ele falhar, um
  conserto ou um commit de revert. Fora delas, sem commit, push ou merge sem
  pedido explícito. Não troque de branch sem pedido.
- Não atualize linha de base sem autorização: nunca rode `--atualizar` por conta própria.
- Teste gerado automaticamente não está certo por definição. Confira que ele testa o
  comportamento certo e que falha sem a mudança.

## Subagentes (`.claude/agents/`)
- `test-runner` (Haiku) escolhe e roda as verificações de uma mudança e devolve só o
  resumo. Use-o depois de mudanças relevantes, sobretudo quando a saída for longa.
- `code-reviewer` (Sonnet) procura bugs, regressões (no jogo de sempre e no semestre) e
  violações de arquitetura. Só tem `Read`, `Grep` e `Glob`: sem terminal, passe o diff no
  pedido ou num arquivo. Use-o em mudanças significativas ou antes de fechar um passo
  importante. Não chame os dois a cada mudança pequena.
- O agente principal responde pela arquitetura, pelas decisões e pelas edições. Os
  subagentes não editam. No `test-runner` isso é regra, e não trava: sem ferramenta de
  edição, o Bash dele ainda pode escrever. Confira o `git status` depois dele.
- Nunca deixe dois agentes editando os mesmos arquivos ao mesmo tempo.
- Trabalhe com o resumo do subagente; não peça o log inteiro.
