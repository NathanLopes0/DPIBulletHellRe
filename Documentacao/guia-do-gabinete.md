# Guia do gabinete do DPI Bullet Hell

O gabinete funciona sozinho: liga, joga e volta à tela de abertura sem ninguém por perto. Este guia é para quem cuida dele, e não exige programar. Só é preciso um teclado e, para atualizar ou copiar dados, um pendrive.

**Preencha na entrega:** pasta do jogo na máquina: ____________ · quem cuida: ____________ · quem tem a senha do computador: ____________

## O dia a dia

- **Ligar:** ligue a máquina; o jogo abre sozinho. Se não abrir, use o ícone "DPI Bullet Hell" na área de trabalho.
- **Fechar:** ligue um teclado e segure **Ctrl + Esc por 2 segundos**. O painel não tem saída, de propósito.
- **Desligar:** desligue pelo sistema, e não pela tomada.
- **Alguém foi embora no meio:** depois de 1 minuto sem ninguém mexer, o jogo volta à abertura e solta a matrícula. Uma luta em andamento termina antes.
- **O jogo caiu:** ele reabre em poucos segundos.

## Uma vez só, nas Configurações do Ubuntu

- **Usuários:** login automático ligado, senão o jogo não abre ao ligar.
- **Energia e Privacidade:** tela apagada "Nunca", suspensão automática e bloqueio de tela desligados.
- **Notificações:** "Não perturbe" ligado. Um aviso na frente do jogo pode ficar com os botões.
- **Data e hora:** confira a cada visita. Sem internet, o relógio pode se perder, e dele dependem a prova da semana, os enfeites das datas e as datas dos registros.

## Cópia dos dados

Tudo fica na pasta **`Saves`**, dentro da pasta do jogo. Copie uma vez por mês e antes de atualizar:

1. Feche o jogo.
2. Copie a pasta `Saves` inteira para o pendrive, com a data no nome.
3. Abra o jogo pelo ícone.

Para recuperar uma cópia, feche o jogo e ponha a pasta guardada no lugar da atual, com o nome `Saves`.

## Atualizar

1. Extraia o `atualizacao-gabinete.zip` e copie a pasta para o pendrive.
2. No gabinete, feche o jogo, abra a pasta do pendrive, clique nela com o botão direito e escolha "Abrir no terminal".
3. Digite `bash atualizar.sh` e espere o "Pronto!".
4. Abra o jogo e confira o ranking, os manches e os botões.

Os dados e os ajustes do painel são mantidos. A versão anterior fica ao lado, com `-antigo-` no nome; apague-a depois de uma ou duas semanas sem problemas, porque ela também tem uma cópia dos dados.

## Se algo der errado

| O que acontece | O que fazer |
|---|---|
| Tela parada ou preta | Desligue e ligue a máquina. |
| O painel não responde, mas o jogo se mexe | Pode haver uma janela na frente: feche-a com o teclado. Se não for isso, confira o cabo USB do painel e reinicie. |
| Um botão ficou preso | Desemperre ou desligue o botão. O jogo volta à abertura mesmo assim. |
| Os botões fazem a coisa errada | Siga "Para acertar um encoder novo", em `Documentacao/gabinete.md`, no código. |
| Datas erradas | Feche o jogo, acerte Data e hora e abra de novo. |
| O jogo fecha toda hora | Copie a pasta `Saves` e envie `quedas.log` e `jogo.log` a quem mantém o código. |
| Outro programa vai abrir o jogo, como um menu de jogos | No terminal, na pasta do jogo, rode `./instalar.sh --nao-abrir-ao-ligar`. O menu deve abrir `./jogar.sh --uma-vez`, que não reabre o jogo sozinho. |

## Dados pessoais

A pasta `Saves` guarda **matrículas**, notas e o histórico de cada partida. Por isso:

- Só quem cuida do gabinete deve abrir ou copiar a pasta. Não a envie por grupos nem a publique.
- Para mostrar números a alguém, troque antes cada matrícula por um código.
- Quando a pesquisa terminar, os arquivos que começam com `tentativas` podem ser apagados com o jogo fechado. O ranking continua, porque vem das fichas (`<matrícula>.json`).
- **A decidir pelo departamento:** quem pode ver os dados e em que data o histórico é apagado.

O código e a documentação técnica estão em <https://github.com/NathanLopes0/DPIBulletHellRe>.
