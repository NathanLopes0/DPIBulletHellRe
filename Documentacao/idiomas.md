# Os idiomas

O jogo é escrito em português, e a opção **Idioma / Language** (Opções) o mostra em inglês. O
português é o padrão. A escolha fica em `Saves/opcoes.cfg` (`idioma=ingles`) e vale na hora.

## Como funciona

A frase em português é a chave da tradução, como no gettext. O código e os outros JSON não mudam:
todo texto do jogo é desenhado e medido pela `Font`, e é ela que pergunta a `Idioma::NaTela` como a
frase fica no idioma de agora. Uma frase sem tradução aparece em português.

- `Source/Interface/Idioma.h`: as regras (puro, com testes em `tests/test_idioma.cpp`).
- `Source/Interface/IdiomaArquivo.h`: lê os arquivos e escolhe as imagens.
- `Assets/Idiomas/ingles/*.json`: as traduções. Todos os `.json` da pasta são lidos.

## O arquivo

Grupos de frases; o nome do grupo é só para quem lê.

```json
{
  "Menu principal": {
    "Como Jogar": "How to Play",
    "Aprovadas: {n} de {n}": "Passed: {1} of {2}"
  }
}
```

A chave com marcas vale para todas as frases daquele molde, e a tradução diz onde cada pedaço entra,
pelo número dele, na ordem que quiser:

| Marca | O que aceita |
| --- | --- |
| `{n}` | um número (a vírgula decimal vira ponto) |
| `{t}` | um texto, que também se traduz |
| `{l}` | uma lista separada por `, `, traduzida item por item |
| `{p}` | uma palavra, que fica como está |
| `{v}` | qualquer coisa, que fica como está: um nome, uma matrícula |

A ordem: a frase inteira; depois cada pedaço entre quebras de linha, ` · ` e espaços dobrados; e por
fim os moldes, do que tem mais letra fixa para o que tem menos. Use `{n}` sempre que o pedaço for um
número, porque um molde largo demais pega frases que não são dele.

Quem corta ou compara um texto antes de desenhar tem de traduzi-lo primeiro, com `Idioma::NaTela`
(como a `TelaDoBoletim` faz com o nome da matéria).

## As imagens com texto

`IdiomaArquivo::Imagem("Icons/DPIBHSelos.png")` devolve `Assets/Idiomas/ingles/Icons/DPIBHSelos.png`
quando ela existe, e a de sempre quando não. A folha (`.json`) é a mesma, então a imagem tem o mesmo
tamanho e os mesmos quadros.

As folhas de projétil com palavras (`Assets/Teachers/Projectiles/`) passam pelo mesmo caminho, sozinhas:
basta pôr a folha traduzida em `Idiomas/ingles/Teachers/Projectiles/`. Quando a luta usa as letras do texto
(os créditos da INF 216, a tabela da INF 332), o chefe pede a palavra a `Idioma::NaTela` antes de montar as
peças; a tradução tem de caber na folha de letras e na tabela, e `tests/test_idioma.cpp` confere.

## Achar o que falta

`--idioma ingles`, na simulação, abre o jogo em inglês e escreve no log cada texto que apareceu sem
tradução: `IDIOMA: falta: "..."`. Nomes próprios e códigos de matéria aparecem na lista, e está certo.

## As escolhas do inglês

- As piadas são adaptadas, e não traduzidas ao pé da letra.
- O texto que fala de quem joga continua sem gênero.
- O vocabulário (Dúvida, Ponto Extra, matrícula, menção...) está no alto de `menus.json`.

## O que está pronto

| Etapa | Situação |
| --- | --- |
| Os menus: início, opções, como jogar, matrícula, personagem, dificuldade, seleção, boletim, ranking, pausa e resultado | pronta |
| As matérias: os ataques, o TCC e a tela do orientador | pronta |
| O Modo Semestre, com os cosméticos, as horas complementares e os broches | pronta |
