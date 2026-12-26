#!/usr/bin/env bash
# A LINHA DE BASE DO SEMESTRE: cada prova do Modo Semestre, sozinha, sem e com os aprendizados.
#
# Roda o semestre direto numa prova (--etapa K: as de antes ficam aprovadas, raspando) de duas
# sementes, com o aluno sem aprendizado nenhum ("sem") e com o que o piloto teria escolhido ate ali
# ("com": --aprendizados piloto, Semestre::CadernoDoPiloto), e compara a nota quadro a quadro com a
# gravada em Ferramentas/linha-de-base-semestre/. No fim, a conta de P4 (requisitos-semestre.md, S10):
# a nota de cada etapa sem e com os aprendizados, e o que o caderno tinha.
#
#   bash Ferramentas/linha-de-base-semestre.sh                # compara, e a tabela desta rodada
#   bash Ferramentas/linha-de-base-semestre.sh --atualizar    # grava a de agora como a linha de base
#   bash Ferramentas/linha-de-base-semestre.sh --tabela       # so a tabela, da linha de base gravada
#   bash Ferramentas/linha-de-base-semestre.sh --lista        # so os nomes das lutas (com o SO)
#
# A pasta e outra, e nao a Ferramentas/linha-de-base/, porque a linha-de-base.sh compara tudo o que
# esta la. Uma mudanca que so mexe no semestre (o plano, os aprendizados, os agravantes) muda esta de
# proposito, e as 89 batalhas nao: grave esta com --atualizar, no mesmo commit da mudanca. Uma mudanca
# numa materia muda as duas.
#
# JOGO, PARALELO, SAIDA e SO como na linha-de-base.sh. As partidas sao s<semente>_e<etapa>_<sem|com>
# (SO='^s7_' so a semente 7, SO='_e4_' so a quarta prova). Nao ha a e1_com: antes da primeira prova o
# piloto nao escolheu nada, e ela seria a e1_sem.
#
# E uma luta por combo (S12), c<semente>_e<etapa> (SO='^c' so elas): a etapa de um semestre em que o
# piloto que monta build ja fechou o combo (--aprendizados montador) - e, na oitava prova, a de um em que
# ele fechou dois. O overflow e o modo kernel ele nao fecha - as cartas das classes Ponto Extra e Foco vem
# por ultimo na mao, e ele comeca pela primeira -, e o caderno deles e montado a mao: o do overflow, com um
# poder da classe de cada materia facil, e o do kernel, com cinco da classe e as tres conexoes que eles fecham.
# A c2_e8 e a c23_e3, tambem do piloto que monta build, estao aqui pela materia: a INF 491 e a INF 331,
# que o sorteio das outras lutas nao da. A c2_e8 passa pelas seis fases, e a c23_e3, pelas quatro, as
# extras inclusive. Com elas, toda materia do semestre tem uma luta gravada.
#
# E tres com conexoes (S13), tambem c<semente>_e<etapa>, com o caderno montado a mao: o piloto quase
# nunca junta uma. Na c9_e6 estao os outros oito poderes da classe Foco, cada um com a conexao dele: com a
# c9_e4, a do kernel, a classe inteira passa por aqui.
#
# E cinco em dupla (S11), d<semente>_e<etapa> (SO='^d' so elas): dois alunos, cada um com o caderno que
# o piloto teria juntado com o sorteio dele. Na d3_e4 os dois cadernos sao montados a mao, para as
# conexoes entre os dois alunos (S13).
#
# Cada uma: --semestre --semente S --etapa K, --passo 0.016, o piloto que segue o chefe e atira
# sempre. Sem --poder: no semestre nao ha orientador.
#
# Ninguem ve estas lutas, e a nota nao depende do desenho: a janela e pequena, e quem desenha e o SDL
# (SDL_RENDER_DRIVER=software). Uma luta leva uns 6 s, em vez de 25, e usa 0,3 GB, em vez de 2,5.

set -uo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
BASE="$RAIZ/Ferramentas/linha-de-base-semestre"
SEMENTES="1 7"
ETAPAS="1 2 3 4 5 6 7 8"   # as oito provas de Assets/semestre.json
# Os combos: "semente:etapa:aprendizados", um de cada classe (compilacao, off-by-one, redundancia,
# interrupcao, overflow e modo kernel), e uma prova com dois (compilacao e off-by-one). As cartas saem do sorteio (Cartas.h): se ele
# mudar, confira na tabela que cada um ainda fecha o dele, e troque a semente do que nao fechar. A 2:8 e a
# da INF 491, e a 23:3, a da INF 331: se o sorteio das provas mudar, confira que elas ainda caem.
COMBOS="8:4:montador 17:4:montador 46:4:montador 41:4:montador 7:4:trigger,mochila,dma,overflow 9:4:join,avl,polling,mutex,lote,sleep,kernel 20:8:montador 2:8:montador 23:3:montador"
# As conexoes que sao so dados (Conexoes::Regra): entre as duas primeiras lutas agem onze, com todo gatilho e
# todo efeito, e na terceira, as da classe Foco. A linha MEDIDA do --relatorio diz quantas vezes cada uma agiu.
CONEXOES="3:4:corrida,observer,promise,css,bootstrap,guloso,roundrobin,malloc,realloc 3:6:fork,kill9,overclock,bombeamento,trycatch,return,deadlock,neuronio,regressao 9:6:recursao,divisao,simd,neuronio,vazia,borda,binaria,testes,gerador,agentes,while,kill9,amostragem,entrega,freeze,snapshot"
# As lutas em dupla: "semente:etapa", uma prova facil, uma facil com fase extra, uma dificil e uma optativa; e
# "semente:etapa:aprendizados", com o caderno de cada um (J1;J2). Nesta agem oito conexoes entre os dois alunos,
# cinco com codigo proprio e tres que sao so dados, e nenhum dos dois tem uma sozinho.
DUPLAS="1:2 7:3 1:6 7:8 3:4:particao,hlt,pilha,snapshot,rejeita,trycatch,corrida;select,promise,guloso,retropropagacao,return,observer"
modo="${1:-}"

# A conta de P4, de uma pasta de saidas: uma linha por semente e etapa.
campo() {  # arquivo linha chave: o valor de chave=valor na linha que comeca com 'linha'
    tr -d '\r' < "$1" | awk -v l="$2" -v k="$3" '$1 == l { for (i = 2; i <= NF; i++) { n = index($i, "="); if (n && substr($i, 1, n - 1) == k) print substr($i, n + 1) } }'
}
linha_da_luta() {  # semente etapa arquivo: uma luta sozinha na tabela (os combos e as duplas)
    local f=$3; [ -f "$f" ] || return 0
    awk -v s="$1" -v k="$2" -v m="$(campo "$f" ETAPA materia)" -v nv="$(campo "$f" ETAPA nivel)" \
        -v ag="$(campo "$f" ETAPA agravante)" -v n="$(campo "$f" FIM nota)" -v a="$(campo "$f" FIM aprovado)" \
        -v ac="$(campo "$f" FIM acertos_sofridos)" -v cad="$(campo "$f" ETAPA aprendizados)" 'BEGIN {
            if (n == "") { printf "%-4s %-5s %-7s sem FIM\n", s, k, m; exit }
            printf "%-4s %-5s %-7s %-7s %-3s %8.2f%1s %8s  %s\n", s, k, m, nv, ag, n, (a == "1" ? "" : "!"), ac, cad }'
}
tabela() {  # pasta
    local d=$1 S K sem com
    echo "a conta de P4 (! = reprovado; acertos = os que o aluno sofreu):"
    printf '%-3s %-5s %-7s %-7s %-3s %9s %9s %7s %8s  %s\n' sem etapa materia nivel agr "nota sem" "nota com" dif acertos caderno
    for S in $SEMENTES; do for K in $ETAPAS; do
        sem="$d/s${S}_e${K}_sem.txt"; com="$d/s${S}_e${K}_com.txt"; [ "$K" = 1 ] && com="$sem"
        [ -f "$sem" ] && [ -f "$com" ] || continue
        awk -v s="$S" -v k="$K" -v m="$(campo "$sem" ETAPA materia)" -v nv="$(campo "$sem" ETAPA nivel)" \
            -v ag="$(campo "$sem" ETAPA agravante)" -v ns="$(campo "$sem" FIM nota)" -v nc="$(campo "$com" FIM nota)" \
            -v as="$(campo "$sem" FIM aprovado)" -v ac="$(campo "$com" FIM aprovado)" \
            -v ss="$(campo "$sem" FIM acertos_sofridos)" -v sc="$(campo "$com" FIM acertos_sofridos)" \
            -v cad="$(campo "$com" ETAPA aprendizados)" 'BEGIN {
                if (ns == "" || nc == "") { printf "%-3s %-5s %-7s sem FIM\n", s, k, m; exit }
                printf "%-3s %-5s %-7s %-7s %-3s %8.2f%1s %8.2f%1s %+7.2f %8s  %s\n", s, k, m, nv, ag,
                       ns, (as == "1" ? "" : "!"), nc, (ac == "1" ? "" : "!"), nc - ns, ss "/" sc, cad }'
    done; done
    local C A
    echo "os combos (S12), com o caderno do piloto que monta build ou montado a mao:"
    printf '%-4s %-5s %-7s %-7s %-3s %9s %8s  %s\n' sem etapa materia nivel agr nota acertos caderno
    for C in $COMBOS; do
        IFS=: read -r S K A <<< "$C"
        linha_da_luta "$S" "$K" "$d/c${S}_e${K}.txt"
    done
    echo "as conexoes (S13), com o caderno montado a mao:"
    for C in $CONEXOES; do
        IFS=: read -r S K A <<< "$C"
        linha_da_luta "$S" "$K" "$d/c${S}_e${K}.txt"
    done
    echo "as duplas (S11), com o caderno de cada um:"
    for C in $DUPLAS; do
        IFS=: read -r S K A <<< "$C"
        linha_da_luta "$S" "$K" "$d/d${S}_e${K}.txt"
    done
}

if [ "$modo" = "--tabela" ]; then tabela "$BASE"; exit 0; fi
atualizar=0; [ "$modo" = "--atualizar" ] && atualizar=1

# A lista: "nome parametros...", uma etapa por linha, sem espaco no fim (o xargs -L emendaria a linha
# com a seguinte; ver a linha-de-base.sh).
lista() {
    for S in $SEMENTES; do for K in $ETAPAS; do
        echo "s${S}_e${K}_sem --semestre --semente $S --etapa $K"
        if [ "$K" != 1 ]; then echo "s${S}_e${K}_com --semestre --semente $S --etapa $K --aprendizados piloto"; fi
    done; done
    local C A
    for C in $COMBOS $CONEXOES; do
        IFS=: read -r S K A <<< "$C"
        echo "c${S}_e${K} --semestre --semente $S --etapa $K --aprendizados $A"
    done
    for C in $DUPLAS; do
        IFS=: read -r S K A <<< "$C"
        echo "d${S}_e${K} --semestre --semente $S --etapa $K --jogadores 2 --aprendizados ${A:-piloto}"
    done
}
if [ "$modo" = "--lista" ]; then lista | awk '{print $1}' | grep -E "${SO:-.}"; exit 0; fi

JOGO="${JOGO:-}"
if [ -z "$JOGO" ]; then
    for c in "$RAIZ/build/DPIBulletHellRe" "$RAIZ/cmake-build-debug/DPIBulletHellRe" "$RAIZ/../build/DPIBulletHellRe"; do
        [ -x "$c" ] && { JOGO="$c"; break; }
    done
fi
[ -x "${JOGO:-}" ] || { echo "!!! nao achei o executavel; diga qual com JOGO=..."; exit 2; }
JOGO="$(cd "$(dirname "$JOGO")" && pwd)/$(basename "$JOGO")"

SAIDA="${SAIDA:-$(mktemp -d)}"; mkdir -p "$SAIDA"
PARALELO="${PARALELO:-3}"
SO="${SO:-.}"

rodar() {  # nome parametros...
    local nome=$1; shift
    ( cd "$RAIZ" && SDL_RENDER_DRIVER=software SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy timeout 900 "$JOGO" "$@" \
        --janela 150x100 --passo 0.016 --piloto segue --atira --relatorio --sair-no-fim > "$SAIDA/$nome.log" 2>/dev/null )
    # Para arquivo, e so depois o filtro: se o timeout matar o jogo, nada se perde num pipe.
    grep -E "^ETAPA|^q|^FIM" "$SAIDA/$nome.log" | tr -d '\r' > "$SAIDA/$nome.txt"; rm -f "$SAIDA/$nome.log"
}
export -f rodar; export JOGO SAIDA RAIZ

quantas=$(lista | awk '{print $1}' | grep -cE "$SO")
[ "$quantas" -gt 0 ] || { echo "!!! nenhuma etapa casa com SO='$SO'"; exit 2; }
echo "rodando $quantas etapas do semestre com $JOGO ($PARALELO por vez) em $SAIDA..."
lista | awk -v so="$SO" '$1 ~ so' | xargs -P "$PARALELO" -L 1 bash -c 'rodar "$@"' _

sem_fim=0
for f in "$SAIDA"/*.txt; do grep -q '^FIM' "$f" || { echo "!!! sem FIM: $(basename "$f" .txt)"; sem_fim=$((sem_fim+1)); }; done

if [ $atualizar = 1 ]; then
    [ $sem_fim = 0 ] || { echo "!!! $sem_fim etapa(s) sem FIM: a linha de base nao foi gravada"; exit 1; }
    mkdir -p "$BASE" && cp "$SAIDA"/*.txt "$BASE/"
    echo "linha de base do semestre gravada em $BASE ($(ls "$BASE" | wc -l) etapas)"
    tabela "$BASE"
    exit 0
fi

# Sem o \r: o .gitattributes poe os .txt com CRLF no checkout, e o jogo escreve LF (no Linux).
iguais=0; diferentes=0
for f in "$BASE"/*.txt; do
    [ -f "$f" ] || continue
    n=$(basename "$f")
    [[ "${n%.txt}" =~ $SO ]] || continue
    if cmp -s <(tr -d '\r' < "$f") "$SAIDA/$n"; then iguais=$((iguais+1))
    else
        diferentes=$((diferentes+1))
        echo "--- difere: ${n%.txt}"
        echo "    antes: $(grep '^FIM' "$f" | tr -d '\r')"
        echo "    agora: $(grep '^FIM' "$SAIDA/$n" 2>/dev/null)"
    fi
done
# A luta da lista que nao tem gravada (uma nova, antes do --atualizar) tambem difere.
for f in "$SAIDA"/*.txt; do
    [ -f "$f" ] || continue
    n=$(basename "$f")
    [[ "${n%.txt}" =~ $SO ]] || continue
    [ -f "$BASE/$n" ] && continue
    diferentes=$((diferentes+1))
    echo "--- sem gravada: ${n%.txt}"
    echo "    agora: $(grep '^FIM' "$f")"
done
tabela "$SAIDA"
echo "identicas=$iguais diferentes=$diferentes (saidas em $SAIDA)"
[ $diferentes = 0 ] && [ $sem_fim = 0 ]
