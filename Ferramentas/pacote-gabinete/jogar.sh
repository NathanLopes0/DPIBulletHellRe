#!/bin/sh
# Abre o DPI Bullet Hell no modo gabinete e o reabre se ele cair.
#   ./jogar.sh              o de sempre
#   ./jogar.sh --uma-vez    nao reabre: para quando outro programa (um menu de jogos) cuida disso
# Para sair de vez: Ctrl + Esc, segurado por 2 segundos (num teclado ligado a maquina).
cd "$(dirname "$(readlink -f "$0")")" || exit 1
REABRIR=sim
if [ "${1:-}" = "--uma-vez" ]; then REABRIR=nao; shift; fi
mkdir -p Saves
# So uma tela de verdade: sem nenhuma, o SDL desenharia numa invisivel ("offscreen"), e o jogo ficaria aberto
# sem ninguem ver, ate depois de encerrada a sessao.
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11,wayland}"

# Um log passado de 5 MB vira o .1, no lugar do .1 de antes: nenhum cresce sem limite.
aparar() { if [ -f "$1" ] && [ "$(wc -c < "$1")" -gt 5000000 ]; then mv "$1" "$1.1"; fi; }
anotar() { echo "$(date '+%Y-%m-%d %H:%M:%S') $*" >> Saves/quedas.log; }

seguidas=0
while true; do
    aparar Saves/jogo.log   # o que o SDL_Log diz, e o diagnostico do joystick do painel
    aparar Saves/quedas.log
    echo "=== $(date '+%Y-%m-%d %H:%M:%S') abrindo o jogo" >> Saves/jogo.log
    abriu=$(date +%s)
    ./DPIBulletHellRe "$@" >> Saves/jogo.log 2>&1
    codigo=$?
    # Saida pedida: o Ctrl + Esc, ou a maquina desligando.
    [ "$codigo" -eq 0 ] && exit 0
    [ "$REABRIR" = nao ] && { anotar "o jogo fechou com o codigo $codigo"; exit "$codigo"; }

    # A queda de quem jogava ha mais de um minuto nao conta com as de antes.
    durou=$(($(date +%s) - abriu))
    if [ "$durou" -ge 60 ] || [ "$durou" -lt 0 ]; then seguidas=0; fi
    seguidas=$((seguidas + 1))
    # O 3 e o jogo que nem abriu, sem tela por exemplo: depois de encerrada a sessao, insistir seria para sempre.
    if [ "$codigo" -eq 3 ] && [ "$seguidas" -ge 5 ]; then
        anotar "o jogo nao conseguiu abrir $seguidas vezes seguidas; desisti"
        exit 3
    fi
    # Caindo logo ao abrir, uma vez atras da outra, ele tenta uma vez por minuto.
    espera=2
    [ "$seguidas" -ge 5 ] && espera=60
    anotar "o jogo fechou com o codigo $codigo; reabrindo em $espera segundos"
    sleep "$espera"
done
