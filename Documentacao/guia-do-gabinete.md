# Guia do gabinete do DPI Bullet Hell

O jogo liga, joga e volta à abertura sozinho. Para cuidar dele, bastam um teclado e um pendrive.

Pasta do jogo: ______________ · Quem cuida: ______________ · Quem tem a senha: ______________

## Todo dia

- **Ligar:** o jogo abre com a máquina. Se não abrir, use o ícone na área de trabalho.
- **Fechar:** num teclado, segure Ctrl + Esc por 2 segundos. Depois, desligue pelo sistema.
- **Sozinho:** parado por 1 minuto, ele volta à abertura. Se cair, reabre em segundos.

## Todo mês

1. Com o jogo fechado, copie a pasta **Saves**, que fica na pasta do jogo, para um pendrive. Para recuperar os dados, ponha a cópia no lugar dela.
2. Confira a data e a hora. Sem internet o relógio pode se perder, e a prova da semana depende dele.

## Para atualizar

1. Copie a Saves, como acima, e leve no pendrive a pasta atualizacao-gabinete, já extraída do zip.
2. Com o jogo fechado, abra essa pasta, clique com o botão direito num espaço vazio e escolha "Abrir no terminal".
3. Digite `bash atualizar.sh` e espere o "Pronto!". A versão anterior fica ao lado, com "-antigo-" no nome.

## Se algo der errado

| Problema | O que fazer |
| --- | --- |
| Tela parada ou preta | Desligue e ligue a máquina. |
| Os botões não respondem | Feche a janela que estiver na frente, ou confira o cabo USB do painel. |
| A tela apaga ou pede senha | Em Configurações, desligue a suspensão e o bloqueio, e ligue o login automático. |
| O jogo fecha toda hora | Envie jogo.log e quedas.log, da pasta Saves, a quem mantém o código. |

## Dados pessoais

A Saves guarda matrículas, notas e o histórico das partidas: não a publique nem a envie por grupos. O histórico (arquivos "tentativas") pode ser apagado sem perder o ranking. **A decidir:** quem pode ver os dados e quando apagar o histórico.

Mais detalhes, no [documento técnico do gabinete](gabinete.md).
