# Os dados do Modo Semestre

O jogo anota o que acontece no Modo Semestre, para saber o que as pessoas escolhem,
com que nota passam, onde param e no que gastam as Horas Complementares. Nada disso
aparece dentro do jogo, e nada sai da máquina.

Ficam em `Saves/`, e as atualizações não mexem neles:

| Arquivo | O que é |
|---|---|
| `semestre_resumo.html` | **O resumo pronto.** Abra com dois cliques, no navegador. |
| `semestre_dados.csv` | Os dados brutos, uma linha por acontecimento. Só cresce. |

O resumo é refeito quando um semestre começa ou acaba, a cada prova e a cada compra. Ele sai
inteiro do CSV: apagá-lo não perde nada. Para começar a contagem do zero, mova o CSV para outra pasta.

Cada máquina tem os seus. Para juntar duas, cole as linhas de um CSV no fim do outro, sem o
cabeçalho; o resumo sai na próxima prova.

O código está em `Source/Pesquisa/`: `DadosDoSemestre` (o formato e quem anota),
`ResumoDoSemestre` (a página) e `DadosDoSemestreArquivo` (o disco). O `Game` avisa cada acontecimento.

## O que não entra

- **O jogo rodando sozinho.** Com qualquer parâmetro de simulação (`--semestre`, `--piloto`,
  `--fotos`...), nada é anotado.
- **As provas do curso**, fora do Modo Semestre: essas estão em `dados-das-tentativas.md`.

Quem joga para testar, à mão, entra como qualquer pessoa. Mova o CSV antes de abrir para o público.

## As colunas de `semestre_dados.csv`

CSV em UTF-8, com vírgula entre as colunas e ponto decimal. A coluna que não vale para o evento fica vazia.

| Coluna | O que é |
|---|---|
| `formato` | A versão do formato da linha (hoje `1`). Coluna nova vai sempre no fim. |
| `versao_do_jogo` | O commit do executável. |
| `dia` | A data, sem a hora. |
| `semestre` | Um código sorteado, o mesmo em todo o semestre, também quando ele é guardado e continua outro dia. Vazio na compra feita fora de um semestre. |
| `sequencia` | A sequência de provas (`semestre.json`): sobe quando a dificuldade muda. |
| `modo` | `solo` ou `dupla`. |
| `evento` | O que aconteceu, na tabela abaixo. |
| `prova` | 1, 2, 3... Nas cartas, a prova que as deu; `0` nas do Veterano, de antes da primeira. |
| `aluno` | `1` ou `2`, nas cartas e nas compras. |
| `materia`, `dificuldade` | Da prova; na carta, a matéria de onde ela vem. |
| `resultado` | Na nota e no fim, abaixo. |
| `nota` | A da prova; no fim, a nota final (o CR, a média das provas). |
| `chave`, `nome` | Do poder, do combo, da conexão ou da compra; na nota, `nome` é o da matéria. A chave não muda quando o nome da tela muda. |
| `oferecidas` | Todas as cartas que passaram pela mesa nessa escolha, a trocada também, com um traço vertical entre elas. |
| `horas` | Na nota, as que a prova rendeu a cada aluno; na compra, as que custou. |
| `nivel` | Da melhoria comprada. |

| `evento` | Quando |
|---|---|
| `comeco` | Um semestre novo. `prova` passa de 1 só no que foi guardado por uma versão anterior a estes dados. |
| `entrada` | Foi para a prova. Sem nada depois, o jogo fechou no meio dela. |
| `nota` | A prova acabou: `aprovado`, `reprovado`, ou `substitutiva` (reprovou, e a Prova Substitutiva a refaz). |
| `carta`, `recusa`, `troca` | Escolheu uma carta, não quis nenhuma, ou trocou uma por outra (a `chave` é a que entrou). |
| `combo` | A carta fechou três da mesma classe. |
| `conexao`, `conexao_da_dupla` | A carta ativou uma conexão, do próprio aluno ou com o parceiro. |
| `fim` | `concluido`, `reprovado`, `trancado_na_prova` ou `trancado_entre_provas`. `prova` é onde parou. |
| `melhoria`, `cosmetico` | Gastou Horas Complementares. |

Em dupla, as provas e o fim são dos dois e saem uma vez só; as cartas e as compras, de cada um.

## Se o disco falhar

O jogo segue. As linhas que não couberam esperam na memória e entram na próxima gravação, inclusive se
o CSV estiver aberto no Excel. Uma linha cortada por queda de energia é ignorada na leitura, e a
seguinte começa em outra linha. Um arquivo com outras colunas é guardado de lado, com outro nome.

## Privacidade

Nenhuma linha leva matrícula, nome, hora ou a semente do semestre. Mas o `tentativas.csv`, ao lado,
tem a matrícula e as notas das mesmas provas: quem tiver os **dois** arquivos pode cruzá-los pela
nota e pelo dia. Para mostrar os dados a alguém, mande só o resumo ou só o `semestre_dados.csv`.
Enquanto um semestre está guardado, o arquivo dele (`semestre-<matrícula>.json`) também tem o código.
