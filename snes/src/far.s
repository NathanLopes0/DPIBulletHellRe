; ----------------------------------------------------------------------------
; Chamadas entre bancos. O C de cada chefe mora no fim de um banco
; ($A800-$FFFF), com as constantes dele; o comeco ($8000-$A7FF) de todo banco
; de codigo e uma copia do codigo compartilhado (o runtime do cc65, o crt0 e o
; core.c), feita depois do link (tools/bancos.py). Assim o codigo de qualquer
; banco chama o compartilhado com um jsr comum, e o compartilhado entra num
; chefe por aqui.
;
; Dentro do chefe, o DB e o banco dele: as constantes dele e as copiadas com o
; codigo compartilhado (costab, atantab...) estao a mao; as das telas, nao.
; ----------------------------------------------------------------------------
.p816
.smart -
.export _chefe_call, _boss_bank, _boss_entra

.segment "BSS"
_boss_bank: .res 1
_boss_entra: .res 1
alvo:       .res 3

.segment "CODE"
.a8
.i8
; void __fastcall__ chefe_call(u8 entrada): entrada = EN_* (chefes.h)
_chefe_call:
        clc
        adc _boss_entra         ; o segundo chefe do banco tem as entradas dele logo depois
        sta alvo
        lda #$A8
        sta alvo+1
        lda _boss_bank
        sta alvo+2
        phb
        pha
        plb
        phk                     ; o rtl do chefe volta para ca, neste banco
        pea volta-1
        jml [alvo]
volta:  plb
        rts
