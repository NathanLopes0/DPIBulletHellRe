; ----------------------------------------------------------------------------
; Chamadas entre bancos. O C de cada chefe mora no fim de um banco
; ($A800-$FFFF); o comeco ($8000-$A7FF) de todo banco de codigo e uma
; copia do codigo compartilhado (o runtime do cc65, o crt0 e o core.c), feita
; depois do link (tools/bancos.py). Assim o codigo de qualquer banco chama o
; compartilhado com um jsr comum, e o compartilhado entra num chefe por aqui.
; ----------------------------------------------------------------------------
.p816
.smart -

.macro FAR name, bank, seg
        .import name
        .export .ident(.concat("_far", .string(name)))
        .segment "CODE"
.ident(.concat("_far", .string(name))):
        jsl f:.ident(.concat(.string(name), "_rtl")) + bank * $10000
        rts
        .segment seg
.ident(.concat(.string(name), "_rtl")):
        jsr name
        rtl
.endmacro

FAR _lucas_begin,  $81, "LUCASCODE"
FAR _lucas_phase,  $81, "LUCASCODE"
FAR _lucas_update, $81, "LUCASCODE"
FAR _lucas_draw,   $81, "LUCASCODE"
FAR _lucas_event,  $81, "LUCASCODE"
FAR _lucas_end,    $81, "LUCASCODE"

FAR _andre_begin,  $82, "ANDRECODE"
FAR _andre_phase,  $82, "ANDRECODE"
FAR _andre_update, $82, "ANDRECODE"
FAR _andre_draw,   $82, "ANDRECODE"
FAR _andre_event,  $82, "ANDRECODE"
FAR _andre_end,    $82, "ANDRECODE"
