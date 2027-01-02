; ----------------------------------------------------------------------------
; DPI Bullet Hell (SNES) - inicializacao, vblank, DMA, controles, som, SRAM e o
; motor de projeteis.
;
; O C (cc65) roda com A, X e Y de 8 bits, no banco $80 (FastROM). As rotinas daqui
; recebem os argumentos em variaveis globais e devolvem o processador em 8 bits.
; ----------------------------------------------------------------------------
.p816
.smart -

.import _main
.import copydata, zerobss
.import _boss_bank
.importzp sp, ptr1, ptr2         ; ptr1 e ptr2 sao vizinhos: juntos, um endereco de 24 bits
.import __CSTACK_START__, __CSTACK_SIZE__
.export __STARTUP__ : absolute = 1

.macro A8
        sep #$20
        .a8
.endmacro
.macro A16
        rep #$20
        .a16
.endmacro
.macro I8
        sep #$10
        .i8
.endmacro
.macro I16
        rep #$10
        .i16
.endmacro
.macro AXY8
        sep #$30
        .a8
        .i8
.endmacro
.macro RET8                     ; volta ao C em 8 bits, sem mudar o que o montador supoe
        sep #$30
        rts
.endmacro
.macro AXY16
        rep #$30
        .a16
        .i16
.endmacro

; ---------------------------------------------------------------- constantes
MAXB     = 72          ; projeteis do professor
MAXS     = 12          ; Duvidas dos alunos
MAXEV    = 16          ; eventos por quadro para o C
QBG2     = 48          ; pedidos na fila do BG2
DATABANK = $83         ; o banco das constantes do C (RODATA) - fica sempre no DB

F_ALIVE   = $0001
F_DESTR   = $0002
F_PROMISE = $0004
F_NEEDAIM = $0008
F_GRAV    = $0010
F_BIG     = $0020      ; 16x16
F_HARMLESS = $0040     ; nao machuca (a tocha)
F_SOLID   = $0080      ; nem a onda nem o escudo desfazem (gosmas, tochas)
F_TGT1    = $0100      ; mirado no jogador 1
F_TGT2    = $0200      ; mirado no jogador 2

EV_BOSSHIT = 1
EV_PLAYERHIT = 2
EV_DESTR = 3
EV_SHIELD = 4
EV_T2HIT = 5           ; o segundo alvo (a fenix, as cinzas)

HB_PLAYER = 52         ; meio lado da caixa de colisao bala x aluno (12.4: 3,25 px)
HB_BIG    = 112        ; o mesmo, com um 16x16 (7 px)
HB_SHIELD = 208        ; 13 px
SHOT_DY   = 96         ; 6 px por quadro
BOSS_HW   = 176        ; 11 px
BOSS_HH   = 304        ; 19 px
SHOT_HX   = 96         ; Duvida x projetil destrutivel
SHOT_HY   = 128
SHOT_HXB  = 144        ; Duvida x destrutivel grande
SHOT_HYB  = 160

; ---------------------------------------------------------------- variaveis
.segment "BSS"
.export _lag_frames, _frame_count, _joy1, _joy2, _nmi_ready, _bright, _bg1_vofs, _bg1_hofs
.export _bg2_vofs, _bg2_hofs, _flash_r, _flash_g, _flash_b
.export _bg3_map, _bg3_dirty, _oam, _oam_n
.export _arg0, _arg1, _arg2
.export _bx, _by, _bvx, _bvy, _bk, _bf, _bt, _sx, _sy, _sk, _sa
.export _px, _py, _pcol, _pshield, _bossx, _bossy, _boss_on
.export _wave_x, _wave_y, _wave_r, _wave_cleared, _shield_kills, _need_aim
.export _ev_n, _ev_t, _ev_a, _ev_b, _ev_x, _ev_y
.export _sp_x, _sp_y, _sp_ang, _sp_spd, _sp_kind, _sp_flags, _sp_ret
.export _aim_x0, _aim_y0, _aim_x1, _aim_y1, _aim_ret
.export _ox, _oy, _ot, _osz, _sfx_id, _sfx_ch, _save_buf, _bullet_count
.export _t2_on, _t2x, _t2y, _t2hw, _t2hh, _bg2_patch, _bg2_dirty, _cg_buf, _cg_index, _cg_len, _cg_dirty
.export _bg2q_a, _bg2q_v, _bg2q_n, _bg2q_ini, _bg2q_fim

.export _linha
_frame_count: .res 2
_linha:       .res 2
_lag_frames:  .res 2
_joy1:        .res 2
_joy2:        .res 2
_nmi_ready:   .res 2
_bright:      .res 2
_bg1_vofs:    .res 2
_bg1_hofs:    .res 2
_bg2_vofs:    .res 2
_bg2_hofs:    .res 2
_flash_r:     .res 2
_flash_g:     .res 2
_flash_b:     .res 2
_bg3_dirty:   .res 32
_arg0:        .res 2
_arg1:        .res 2
_arg2:        .res 2
_oam_n:       .res 2
_oam:         .res 544
_bg3_map:     .res 32*28*2

_bx:   .res MAXB*2
_by:   .res MAXB*2
_bvx:  .res MAXB*2
_bvy:  .res MAXB*2
_bk:   .res MAXB*2        ; tile | atributo << 8
_bf:   .res MAXB*2
_bt:   .res MAXB*2
_sx:   .res MAXS*2
_sy:   .res MAXS*2
_sk:   .res MAXS*2
_sa:   .res MAXS*2        ; 0 livre, 1 jogador 1, 2 jogador 2

_px:   .res 4             ; centro dos alunos (12.4)
_py:   .res 4
_pcol: .res 4             ; 1 = pode ser atingido
_pshield: .res 4          ; quadros de escudo
_bossx: .res 2            ; centro do professor (12.4)
_bossy: .res 2
_boss_on: .res 2
_wave_x: .res 2           ; a onda dourada (pixels)
_wave_y: .res 2
_wave_r: .res 2
_wave_cleared: .res 2
_shield_kills: .res 2
_need_aim: .res 2
_bullet_count: .res 2

_ev_n: .res 2
_ev_t: .res MAXEV*2
_ev_a: .res MAXEV*2
_ev_b: .res MAXEV*2
_ev_x: .res MAXEV*2
_ev_y: .res MAXEV*2

_sp_x: .res 2
_sp_y: .res 2
_sp_ang: .res 2
_sp_spd: .res 2
_sp_kind: .res 2
_sp_flags: .res 2
_sp_ret: .res 2
_aim_x0: .res 2
_aim_y0: .res 2
_aim_x1: .res 2
_aim_y1: .res 2
_aim_ret: .res 2
_ox: .res 2
_oy: .res 2
_ot: .res 2
_osz: .res 2
_sfx_id: .res 2
_sfx_ch: .res 2
sfx_cnt: .res 2
_save_buf: .res 256
_t2_on: .res 2            ; o segundo alvo das Duvidas (12.4 e meias larguras)
_t2x:   .res 2
_t2y:   .res 2
_t2hw:  .res 2
_t2hh:  .res 2
_bg2_patch: .res 16*10*2  ; o canto do mapa do BG2 (a <div>), 16x10
_bg2_dirty: .res 2
_cg_buf:   .res 32        ; cores para a CGRAM no proximo vblank
_cg_index: .res 2
_cg_len:   .res 2
_cg_dirty: .res 2
.export _prof_n, _prof_arte, _prof_banco
_prof_banco: .res 1
_prof_arte: .res 2
_prof_n:   .res 2         ; 1 + o quadro do professor a copiar; 0 = nada
_bg2q_a: .res QBG2*2      ; a fila do BG2: endereco (bit 15 = na vertical), valor, quantos
_bg2q_v: .res QBG2*2
_bg2q_n: .res QBG2*2
_bg2q_ini: .res 2         ; o proximo a gravar e o primeiro livre (indices * 2)
_bg2q_fim: .res 2
hb:     .res 2
dhx:    .res 2
dhy:    .res 2

; temporarios do motor
dlist:  .res 32
dcount: .res 2
tmp0:   .res 2
tmp1:   .res 2
tmp2:   .res 2
rot:    .res 2
wr16:   .res 2
onda_r: .res 2            ; a onda no campo, em 12.4: raio (0 = nao ha) e centro
onda_x: .res 2
onda_y: .res 2
lento:  .res 2            ; ha onda ou escudo no campo
.export _spawn_prox, _spawn_base
_spawn_prox: .res 2         ; onde o spawn parou de procurar
_spawn_base: .res 2         ; os primeiros lugares, que um chefe escreve direto e o spawn nao toca
pn:     .res 2
gx0:    .res 2            ; o retangulo do golpe
gx1:    .res 2
gy0:    .res 2
gy1:    .res 2

; ---------------------------------------------------------------- partida
.segment "STARTUP"
reset:
        sei
        clc
        xce                     ; modo nativo
        AXY16
        cld
        ldx #$01FF
        txs
        lda #$0000
        tcd
        jml f:$800000 + fast_reset   ; FastROM: roda no banco $80
fast_reset:
        A8
        lda #DATABANK
        pha
        plb                     ; DB = $83: RAM baixa, registradores e os dados (RODATA)
        lda #$8F
        sta $2100               ; tela apagada
        stz $4200
        lda #$01
        sta $420D               ; FastROM
        ; zera a RAM baixa antes de qualquer jsr (a pilha mora nela)
        stz $2181
        stz $2182
        stz $2183
        lda #$08
        sta $4300
        lda #$80
        sta $4301
        ldx #.loword(zero)
        stx $4302
        lda #^zero
        sta $4304
        ldx #$2000
        stx $4305
        lda #$01
        sta $420B
        jsr init_regs
        jsr clear_mem
        jsr spc_boot
        ; ambiente do cc65
        AXY8
        lda #<(__CSTACK_START__ + __CSTACK_SIZE__)
        sta sp
        lda #>(__CSTACK_START__ + __CSTACK_SIZE__)
        sta sp+1
        jsr zerobss
        jsr copydata
        AXY16
        stz _oam_n
        lda #$008F
        sta _bright
        A8
        lda $2140               ; o contador em que a carga do som parou: o zerobss apagou o nosso
        sta sfx_cnt
        lda #$81
        sta $4200               ; NMI + leitura automatica dos controles
        AXY8
        jsr _main
@forever:
        bra @forever

.a8
.i16
init_regs:
        ldx #$2101
@r1:    stz $00,x               ; $2101-$210C
        inx
        cpx #$210D
        bne @r1
@r2:    stz $00,x               ; scroll: duas escritas
        stz $00,x
        inx
        cpx #$2115
        bne @r2
        lda #$80
        sta $2115
        stz $2116
        stz $2117
        stz $211A
        stz $211B
        lda #$01
        sta $211B
        stz $211C
        stz $211C
        stz $211D
        stz $211D
        stz $211E
        sta $211E
        stz $211F
        stz $211F
        stz $2120
        stz $2120
        stz $2121
        ldx #$2123
@r3:    stz $00,x
        inx
        cpx #$2130
        bne @r3
        lda #$30
        sta $2130
        stz $2131
        lda #$E0
        sta $2132
        stz $2133
        lda #$FF
        sta $4201
        ldx #$4202
@r4:    stz $00,x
        inx
        cpx #$420D
        bne @r4
        rts

; Zera a RAM baixa, a VRAM, a CGRAM. Usa o canal 0 com fonte fixa.
.a8
.i16
clear_mem:
        ; VRAM inteira
        lda #$80
        sta $2115
        ldx #$0000
        stx $2116
        lda #$09                ; fixo, dois registradores
        sta $4300
        lda #$18
        sta $4301
        ldx #$0000
        stx $4305               ; 0 = 65536 bytes
        lda #$01
        sta $420B
        ; CGRAM
        stz $2121
        lda #$08
        sta $4300
        lda #$22
        sta $4301
        ldx #512
        stx $4305
        lda #$01
        sta $420B
        rts

zero:   .word 0

; ---------------------------------------------------------------- som (SPC700)
.import __SPCDATA_LOAD__, __SPCDATA_SIZE__, __MUSDATA_LOAD__, __MUSDATA_SIZE__
.a8
.i16
spc_boot:
        ldx #$BBAA              ; o programa da partida do SPC esta pronto
@w0:    cpx $2140
        bne @w0
        ldx #.loword(__SPCDATA_LOAD__)
        stx ptr1
        lda #^__SPCDATA_LOAD__
        sta ptr2
        ldx #.loword(__SPCDATA_SIZE__)
        stx tmp2
        ldx #$0200
        lda #$CC
        jsr spc_bloco
        ; as musicas: os dois primeiros bytes sao o endereco delas la
        pha
        ldx #.loword(__MUSDATA_LOAD__)
        stx ptr1
        lda #^__MUSDATA_LOAD__
        sta ptr2
        ldy #$0000
        lda [ptr1],y
        xba
        iny
        lda [ptr1],y
        xba
        tax
        phx
        ldx ptr1
        inx
        inx
        stx ptr1
        plx
        ldy #.loword(__MUSDATA_SIZE__ - 2)
        sty tmp2
        pla
        jsr spc_bloco
        ldx #$0200              ; e comeca o driver
        stx $2142
        stz $2141
        sta $2140
@w3:    cmp $2140
        bne @w3
        sta sfx_cnt
        stz sfx_cnt+1
        rts

; manda tmp2 bytes de [ptr1] para o endereco x do SPC; a = o contador que abre o bloco, e volta com o do proximo
spc_bloco:
        stx $2142
        pha
        lda #$01
        sta $2141
        pla
        sta $2140
@w1:    cmp $2140
        bne @w1
        ldy #$0000
@loop:  lda [ptr1],y
        sta $2141
        tya
        sta $2140
@w2:    cmp $2140
        bne @w2
        iny
        cpy tmp2
        bne @loop
        tya
        clc
        adc #$02
        bne @nz
        inc a
@nz:    rts

; void sfx(void): toca sfx_id no canal sfx_ch
.export _sfx
.a8
.i8
_sfx:
        A8
        I16
        ldx #$0400              ; espera o SPC pegar o pedido anterior, sem travar
@w:     lda $2140
        cmp sfx_cnt
        beq @ok
        dex
        bne @w
@ok:    lda _sfx_id
        sta $2141
        lda _sfx_ch
        sta $2142
        lda sfx_cnt
        inc a
        sta sfx_cnt
        sta $2140
        RET8

; ---------------------------------------------------------------- vblank
.segment "CODE"
nmi_bank0:
        jml f:$800000 + nmi_fast
nmi_fast:
        AXY16
        pha
        phx
        phy
        phb
        phd
        A8
        lda #DATABANK
        pha
        plb
        A16
        lda #$0000
        tcd
        A8
        lda $4210
        lda _nmi_ready
        bne @upload
        A16
        inc _lag_frames         ; o C nao terminou o quadro a tempo
        A8
        jmp @joy
@upload:
        ; OAM
        stz $2102
        stz $2103
        stz $4300
        lda #$04
        sta $4301
        ldx #.loword(_oam)
        stx $4302
        lda #$80
        sta $4304
        ldx #544
        stx $4305
        lda #$01
        sta $420B
        ; linhas sujas do BG3 (no maximo 10 por quadro)
        lda #$80
        sta $2115
        lda #$01
        sta $4300
        lda #$18
        sta $4301
        lda #$80
        sta $4304
        ldy #10
        ldx #$0000
@row:   lda _bg3_dirty,x
        beq @nextrow
        stz _bg3_dirty,x
        A16
        txa
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc #$7000
        sta $2116
        txa
        asl a
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc #.loword(_bg3_map)
        sta $4302
        lda #64
        sta $4305
        A8
        lda #$01
        sta $420B
        dey
        beq @nobg3
@nextrow:
        inx
        cpx #28
        bne @row
@nobg3:
        A8
        ; o canto do BG2 (a <div>): 10 linhas de 16 palavras em $5C00
        lda _bg2_dirty
        beq @nobg2
        stz _bg2_dirty
        lda #$80
        sta $2115
        lda #$01
        sta $4300
        lda #$18
        sta $4301
        lda #$80
        sta $4304
        ldx #0
@b2:    A16
        txa
        asl a
        asl a
        asl a
        asl a
        asl a                   ; linha * 32
        clc
        adc #$5C00
        sta $2116
        txa
        asl a
        asl a
        asl a
        asl a
        asl a                   ; linha * 32 bytes
        clc
        adc #.loword(_bg2_patch)
        sta $4302
        lda #32
        sta $4305
        A8
        lda #$01
        sta $420B
        inx
        cpx #10
        bne @b2
@nobg2:
        ; cores pedidas pelo C
        lda _cg_dirty
        beq @nocg
        stz _cg_dirty
        lda _cg_index
        sta $2121
        stz $4300
        lda #$22
        sta $4301
        ldx #.loword(_cg_buf)
        stx $4302
        lda #$80
        sta $4304
        ldx _cg_len
        stx $4305
        lda #$01
        sta $420B
@nocg:
        ; o quadro do professor: duas linhas de 12 tiles, do banco do chefe para $7C00 e $7D00
        lda _prof_n
        beq @noprof
        lda #$80
        sta $2115
        lda #$01
        sta $4300
        lda #$18
        sta $4301
        lda _prof_banco
        sta $4304
        A16
        lda _prof_n
        dec a
        asl a
        adc _prof_n
        dec a                   ; 3 * quadro
        xba                     ; * 768
        clc
        adc _prof_arte
        sta $4302
        lda #$7C00
        sta $2116
        lda #384
        sta $4305
        A8
        lda #$01
        sta $420B
        A16
        lda #$7D00
        sta $2116
        lda #384
        sta $4305
        A8
        lda #$01
        sta $420B
        stz _prof_n
@noprof:
        ; a fila do BG2 (os chefes): ate 12 pedidos ou 128 palavras por quadro
        ldx _bg2q_ini
        cpx _bg2q_fim
        beq @qfim
        stz tmp1                ; pedidos
        stz tmp2                ; palavras (so o byte de baixo)
@q:     A16
        lda _bg2q_a,x
        bmi @qv
        sta $2116
        A8
        lda #$80
        bra @qm
@qv:    .a16
        and #$7FFF
        sta $2116
        A8
        lda #$81                ; anda de 32 em 32 palavras
@qm:    sta $2115
        A16
        lda _bg2q_n,x
        tay
        lda _bg2q_v,x
@qw:    sta $2118
        dey
        bne @qw
        A8
        lda _bg2q_n,x
        clc
        adc tmp2
        sta tmp2
        inx
        inx
        cpx #QBG2*2
        bne :+
        ldx #0
:       stx _bg2q_ini
        cpx _bg2q_fim
        beq @qfim
        inc tmp1
        lda tmp1
        cmp #12
        bcs @qfim
        lda tmp2
        cmp #97
        bcc @q
@qfim:  A8
        ; rolagem
        lda _bg1_hofs
        sta $210D
        lda _bg1_hofs+1
        sta $210D
        lda _bg1_vofs
        sta $210E
        lda _bg1_vofs+1
        sta $210E
        lda _bg2_hofs
        sta $210F
        lda _bg2_hofs+1
        sta $210F
        lda _bg2_vofs
        sta $2110
        lda _bg2_vofs+1
        sta $2110
        ; cor fixa somada (os lampejos)
        lda _flash_r
        and #$1F
        ora #$20
        sta $2132
        lda _flash_g
        and #$1F
        ora #$40
        sta $2132
        lda _flash_b
        and #$1F
        ora #$80
        sta $2132
        lda _bright
        sta $2100
        stz _nmi_ready
@joy:
        lda $4212
        and #$01
        bne @joy
        A16
        lda $4218
        sta _joy1
        lda $421A
        sta _joy2
        inc _frame_count
        AXY16
        pld
        plb
        ply
        plx
        pla
        rti

irq_bank0:
        rti

; void wait_frame(void)
.export _wait_frame
_wait_frame:
        .a8
        .i8
        ; a linha da tela em que o quadro terminou: os testes medem a folga por ela
        lda $213F
        lda $2137
        lda $213D
        sta _linha
        lda $213D
        and #1
        sta _linha+1
        AXY16
        lda #$0001
        sta _nmi_ready
        lda _frame_count
@w:     cmp _frame_count
        beq @w
        RET8

; ---------------------------------------------------------------- DMA para o C
.import asset_addr, asset_bank, asset_size

; void vram_load(void): asset arg0 -> VRAM arg1 (palavras)
.export _vram_load
_vram_load:
        AXY16
        A8
        lda #$01
        sta $4200
        lda #$80
        sta $2115
        A16
        lda _arg1
        sta $2116
        lda _arg0
        asl a
        tax
        lda asset_addr,x
        sta $4312
        lda asset_size,x
        sta $4315
        ldx _arg0
        A8
        lda asset_bank,x
        sta $4314
        lda #$01
        sta $4310
        lda #$18
        sta $4311
        lda #$02
        sta $420B
        lda #$81
        sta $4200
        RET8

; void vram_part(void): arg3 bytes do asset arg0, a partir do byte arg2 -> VRAM arg1
.export _vram_part, _arg3
.segment "BSS"
_arg3:  .res 2
.segment "CODE"
_vram_part:
        AXY16
        A8
        lda #$01
        sta $4200
        lda #$80
        sta $2115
        A16
        lda _arg1
        sta $2116
        lda _arg0
        asl a
        tax
        lda asset_addr,x
        clc
        adc _arg2
        sta $4312
        lda _arg3
        sta $4315
        ldx _arg0
        A8
        lda asset_bank,x
        sta $4314
        lda #$01
        sta $4310
        lda #$18
        sta $4311
        lda #$02
        sta $420B
        lda #$81
        sta $4200
        RET8

; void cgram_load(void): asset arg0 (512 bytes) -> CGRAM
.export _cgram_load
_cgram_load:
        AXY16
        A8
        lda #$01
        sta $4200
        stz $2121
        A16
        lda _arg0
        asl a
        tax
        lda asset_addr,x
        sta $4312
        lda asset_size,x
        sta $4315
        ldx _arg0
        A8
        lda asset_bank,x
        sta $4314
        stz $4310
        lda #$22
        sta $4311
        lda #$02
        sta $420B
        lda #$81
        sta $4200
        RET8

; void vram_fill(void): arg1 = endereco, arg2 = palavras, arg0 = valor
.export _vram_fill
_vram_fill:
        AXY16
        A8
        lda #$01
        sta $4200
        lda #$80
        sta $2115
        A16
        lda _arg1
        sta $2116
        lda _arg2
        asl a
        sta $4315
        lda #.loword(_arg0)
        sta $4312
        A8
        lda #$80
        sta $4314
        lda #$09
        sta $4310
        lda #$18
        sta $4311
        lda #$02
        sta $420B
        lda #$81
        sta $4200
        RET8

; void bg3_upload(void): o mapa inteiro do BG3 (so com a tela apagada)
.export _bg3_upload
_bg3_upload:
        AXY16
        A8
        lda #$01
        sta $4200
        lda #$80
        sta $2115
        A16
        lda #$7000
        sta $2116
        lda #.loword(_bg3_map)
        sta $4312
        lda #32*28*2
        sta $4315
        ldx #30
@cl:    stz _bg3_dirty,x
        dex
        dex
        bpl @cl
        A8
        lda #$80
        sta $4314
        lda #$01
        sta $4310
        lda #$18
        sta $4311
        lda #$02
        sta $420B
        lda #$81
        sta $4200
        RET8

; ---------------------------------------------------------------- SRAM (256 bytes)
.export _sram_read, _sram_write
_sram_read:
        AXY16
        ldx #254
@l:     lda f:$700000,x
        sta _save_buf,x
        dex
        dex
        bpl @l
        RET8
_sram_write:
        AXY16
        ldx #254
@l:     lda _save_buf,x
        sta f:$700000,x
        dex
        dex
        bpl @l
        RET8

; ---------------------------------------------------------------- as contas e as ajudas mais chamadas
; O cc65 multiplica e divide num laco de 16 voltas. O SNES faz isso em ferragem: estas rotinas tem os
; nomes das da biblioteca (mul.s e udiv.s do cc65) e tomam o lugar delas em todo o C. O vblank nao
; mexe nos registros da multiplicacao, entao ninguem os estraga no meio.
.importzp ptr1, ptr4, sreg
.import popptr1
.a8
.i8

; AX = (o de cima da pilha) * AX
.export tosumulax, tosmulax, tosumula0, tosmula0
tosumula0:
tosmula0:
        ldx #0
tosumulax:
tosmulax:
        sta ptr4
        stx ptr4+1
        ldy #1
        lda (sp),y
        tax                     ; o alto da pilha
        lda (sp)
        sta $4202
        ldy ptr4
        sty $4203               ; baixo * baixo
        lda sp                  ; tira da pilha, enquanto a conta corre
        clc
        adc #2
        sta sp
        bcc :+
        inc sp+1
:       ldy $4216
        lda $4217
        sta tmp1
        lda ptr4+1
        beq @a
        sta $4203               ; baixo * alto
        nop
        nop
        nop
        lda $4216
        clc
        adc tmp1
        sta tmp1
@a:     txa
        beq @b
        sta $4202               ; alto * baixo
        lda ptr4
        sta $4203
        nop
        nop
        nop
        lda $4216
        clc
        adc tmp1
        sta tmp1
@b:     ldx tmp1
        tya
        rts

; ptr1 / ptr4 -> ptr1, resto em sreg
.export udiv16, tosudivax, tosudiva0
tosudiva0:
        ldx #0
tosudivax:
        sta ptr4
        stx ptr4+1
        jsr popptr1
        jsr udiv16
        lda ptr1
        ldx ptr1+1
        rts
udiv16:
        AXY16
        lda ptr4
        cmp #$0100
        bcs @longa
        ldx ptr1
        stx $4204
        A8
        sta $4206               ; 16 ciclos
        A16
        nop
        nop
        nop
        nop
        nop
        lda $4214
        sta ptr1
        lda $4216
        sta sreg
        RET8
        .a16
        .i16
@longa: lda #0                  ; o divisor passa de 255: por subtracoes deslocadas
        ldx #16
@v:     asl ptr1
        rol a
        bcs @s
        cmp ptr4
        bcc @n
@s:     sbc ptr4
        inc ptr1
@n:     dex
        bne @v
        sta sreg
        RET8

; void spr(s16 x, s16 y, u16 ta, u8 big): os tres primeiros estao na pilha do C
.export _spr
_spr:
        .a8
        .i8
        sta _osz
        AXY16
        lda (sp)
        sta _ot
        ldy #2
        lda (sp),y
        sta _oy
        ldy #4
        lda (sp),y
        sta _ox
        lda sp
        clc
        adc #6
        sta sp
        jmp _oam_put

; void fire1(s16 x, s16 y, u8 ang, u8 spd, u16 kind, u16 flags)
.export _fire1
_fire1:
        .a8
        .i8
        sta _sp_flags
        stx _sp_flags+1
        ldy #2
        lda (sp),y
        ldx _dificil
        beq :+
        lsr a                   ; no Dificil, 1/4 mais rapido
        lsr a
        clc
        adc (sp),y
:       sta _sp_spd
        iny
        lda (sp),y
        sta _sp_ang
        AXY16
        lda (sp)
        sta _sp_kind
        ldy #4
        lda (sp),y
        asl a
        asl a
        asl a
        asl a
        sta _sp_y
        ldy #6
        lda (sp),y
        asl a
        asl a
        asl a
        asl a
        sta _sp_x
        lda sp
        clc
        adc #8
        sta sp
        jmp _spawn

; s16 cosm(u8 a, s16 r), sinm: cos(a) * r / 128, com r entre -255 e 255
.export _cosm, _sinm
_sinm:
        .a8
        .i8
        ldy #64
        bra :+
_cosm:
        ldy #0
:       sta tmp1
        stx tmp2                ; o sinal de r
        cpx #0
        bpl :+
        eor #$FF
        inc a
        sta tmp1
:       sty tmp0
        lda (sp)
        sec
        sbc tmp0
        tax
        inc sp
        bne :+
        inc sp+1
:       lda f:costab,x
        bpl :+
        eor #$FF
        inc a
        sta $4202
        lda tmp2
        eor #$FF
        sta tmp2
        bra @m
:       sta $4202
@m:     lda tmp1
        sta $4203
        nop
        nop
        nop
        A16
        lda $4216
        asl a                   ; >> 7 = o byte alto de (x * 2), com o nono bit
        A8
        xba
        ldx #0
        bcc :+
        inx
:       bit tmp2
        bpl :+
        eor #$FF                ; o negativo
        clc
        adc #1
        tay
        txa
        eor #$FF
        adc #0
        tax
        tya
:       rts

; s16 ppx(u8 p), ppy(u8 p): o centro do aluno, em pixels
.export _ppx, _ppy
_ppy:
        .a8
        .i8
        asl a
        tay
        A16
        lda _py,y
        bra :+
_ppx:
        .a8
        asl a
        tay
        A16
        lda _px,y
:       lsr a
        lsr a
        lsr a
        lsr a
volta_ax:                       ; A de 16 bits -> A e X do C
        .a16
        A8
        xba
        tax
        xba
        rts

; void txt(u8 x, u8 y, u8 pal, const char* s): escreve no mapa do BG3, ate a borda da tela
.export _txt
_txt:
        .a8
        .i8
        sta ptr1
        stx ptr1+1
        lda (sp)
        asl a
        asl a
        ora #$20                ; a paleta e a prioridade
        sta tmp1+1
        stz tmp1
        ldy #1
        lda (sp),y
        tax
        stx tmp2+1              ; y * 256
        stz tmp2
        lda #1
        sta _bg3_dirty,x
        iny
        lda (sp),y
        sta tmp0
        stz tmp0+1
        lda sp
        clc
        adc #3
        sta sp
        bcc :+
        inc sp+1
:       AXY16
        lda tmp2
        lsr a
        lsr a
        lsr a
        ora tmp0                ; y * 32 + x
        asl a
        tax
        lda #32
        sec
        sbc tmp0
        bcc @f
        beq @f
        tay
@l:     lda (ptr1)
        and #$00FF
        beq @f
        sec
        sbc #32
        ora tmp1
        sta _bg3_map,x
        inx
        inx
        inc ptr1
        dey
        bne @l
@f:     RET8

; void bg3_guarda(void), bg3_devolve(void): as linhas 11 a 15 do BG3, na RAM de cima ($7E2000)
.export _bg3_guarda, _bg3_devolve
_bg3_guarda:
        AXY16
        ldx #.loword(_bg3_map + 11*64)
        ldy #$2000
        bra :+
_bg3_devolve:
        AXY16
        ldx #$2000
        ldy #.loword(_bg3_map + 11*64)
:       lda #5*64-1
        phb
        mvn #$7E,#$7E
        plb
        RET8

; void ps_add(const char* s): junta a linha do placar, ate 32 letras
.export _ps_add
.import _ps, _ps_n
_ps_add:
        .a8
        .i8
        sta ptr1
        stx ptr1+1
        ldx _ps_n
        ldy #0
@l:     lda (ptr1),y
        beq @f
        cpx #32
        bcs @f
        sta _ps,x
        inx
        iny
        bra @l
@f:     stz _ps,x
        stx _ps_n
        rts

; void golpe(s16 x0, s16 y0, s16 x1, s16 y1): machuca o aluno dentro do retangulo
.export _golpe
.import _take_hit
.import _nplayers, _dificil
_golpe:
        .a8
        .i8
        sta gy1
        stx gy1+1
        AXY16
        lda (sp)
        sta gx1
        ldy #2
        lda (sp),y
        sta gy0
        ldy #4
        lda (sp),y
        sta gx0
        lda sp
        clc
        adc #6
        sta sp
        lda gx1                 ; todo para fora, a esquerda ou acima: nao pega ninguem
        ora gy1
        bmi @f
        ldy #0
        jsr @um
        .a16
        .i16
        lda _nplayers
        and #$00FF
        dec a
        beq @f
        ldy #2
        jsr @um
@f:     RET8
        .a16
        .i16
@um:    lda _pcol,y
        beq @r
        lda _pshield,y
        bne @r
        lda _px,y
        lsr a
        lsr a
        lsr a
        lsr a
        sec
        sbc gx0
        bmi @r
        clc
        adc gx0
        cmp gx1
        bcs @r
        lda _py,y
        lsr a
        lsr a
        lsr a
        lsr a
        sec
        sbc gy0
        bmi @r
        clc
        adc gy0
        cmp gy1
        bcs @r
        tya
        lsr a
        AXY8
        jsr _take_hit
        AXY16
@r:     rts

; void pontilha(s16 x0, s16 y0, s16 x1, s16 y1, u8 n, u16 ta): n pontos de (x0, y0) a (x1, y1), que
; andam. Divide uma vez por eixo e depois so soma.
.export _pontilha
_pontilha:
        .a8
        .i8
        sta _ot
        stx _ot+1
        stz _osz
        stz _osz+1
        lda (sp)
        beq @nada
        sta pn
        stz pn+1
        AXY16
        ldy #7
        jsr @eixo
        sta gx0
        lda tmp1
        sta gx1
        ldy #5
        jsr @eixo
        sta gy0
        lda tmp1
        sta gy1
@p:     lda gx0
        tax
        clc
        adc gx1
        sta gx0
        txa
        jsr asr4
        sta _ox
        lda gy0
        tax
        clc
        adc gy1
        sta gy0
        txa
        jsr asr4
        sta _oy
        jsr _oam_put
        AXY16
        dec pn
        bne @p
        AXY8
@nada:  lda sp
        clc
        adc #9
        sta sp
        bcc :+
        inc sp+1
:       rts
        .a16
        .i16
; um eixo: o comeco esta na pilha em Y, e o fim em Y - 4. Devolve o primeiro ponto (12.4) em A e o
; passo em tmp1.
@eixo:  lda (sp),y
        sta tmp0
        dey
        dey
        dey
        dey
        lda (sp),y
        sec
        sbc tmp0
        sta tmp1
        bpl :+
        eor #$FFFF
        inc a
:       asl a
        asl a
        asl a
        asl a
        sta $4204
        A8
        lda pn
        sta $4206               ; 16 ciclos
        A16
        lda tmp0
        sec
        sbc #4
        asl a
        asl a
        asl a
        asl a
        sta tmp0
        lda $4214
        bit tmp1
        bpl :+
        eor #$FFFF
        inc a
:       sta tmp1
        jsr asr3
        sta wr16
        lda _frame_count
        lsr a
        and #7
        tax
        lda tmp0
@k:     dex
        bmi @f
        clc
        adc wr16
        bra @k
@f:     rts

; ---------------------------------------------------------------- OAM
; void oam_begin(void)
.export _oam_begin
_oam_begin:
        AXY16
        stz _oam_n
        ldx #30
@z:     stz _oam+512,x
        dex
        dex
        bpl @z
        RET8

; void oam_put(void): ox, oy (canto, pixels com sinal), ot (tile|atributo<<8), osz (1 = grande)
.export _oam_put
_oam_put:
        AXY16
        ldy _oam_n
        cpy #512
        bcs @full
        lda _oy
        cmp #224
        bcc @yok
        cmp #$FFF0              ; -16..-1 ainda aparece
        bcc @full
@yok:   A8
        xba
        lda _ox
        A16
        sta _oam,y
        lda _ot
        sta _oam+2,y
        ; bits altos: x9 e tamanho
        lda _ox
        and #$0100
        beq @nx
        lda #$0001
@nx:    ldx _osz
        beq @ns
        ora #$0002
@ns:    sta tmp0
        beq @nohi
        tya
        lsr a
        lsr a                   ; n
        sta tmp1
        and #$0003
        tax
        lda tmp0
@sh:    dex
        bmi @shd
        asl a
        asl a
        bra @sh
@shd:   sta tmp0
        lda tmp1
        lsr a
        lsr a
        tax
        A8
        lda _oam+512,x
        ora tmp0
        sta _oam+512,x
        A16
@nohi:  tya
        clc
        adc #4
        sta _oam_n
@full:  AXY8
        rts

; void oam_finish(void): Duvidas, projeteis (em rodizio) e esconde o resto
.export _oam_finish
_oam_finish:
        AXY16
        ldy _oam_n
        ; Duvidas
        ldx #0
@sl:    lda _sa,x
        beq @sn
        cpy #512
        bcs @hide
        jsr put_small_s
@sn:    inx
        inx
        cpx #MAXS*2
        bne @sl
        ; projeteis, comecando num ponto diferente a cada quadro
        lda rot
        clc
        adc #14
        cmp #MAXB*2
        bcc @r
        sec
        sbc #MAXB*2
@r:     sta rot
        tax
        lda #MAXB
        sta tmp2
@bl:    lda _bf,x
        and #F_ALIVE
        beq @bn
        cpy #512
        bcs @hide
        jsr put_small_b
@bn:    inx
        inx
        cpx #MAXB*2
        bne @bc
        ldx #0
@bc:    dec tmp2
        bne @bl
@hide:  ; o resto fora da tela
        lda #$F000
@h:     cpy #512
        bcs @done
        sta _oam,y
        iny
        iny
        iny
        iny
        bra @h
@done:  sty _oam_n
        RET8

; escreve o projetil X (8x8 centrado) na OAM Y; Y += 4
.a16
.i16
put_small_b:
        lda _bf,x
        bit #F_BIG
        beq :+
        jmp put_big_b
:       lda _by,x
        jsr asr4
        sec
        sbc #4
        cmp #224
        bcc @yok
        cmp #$FFF8
        bcs @yok
        rts                     ; fora (vai morrer no proximo quadro)
@yok:   sta tmp0
        lda _bx,x
        jsr asr4
        sec
        sbc #4
        sta tmp1
        A8
        lda tmp0
        xba
        lda tmp1
        A16
        sta _oam,y
        lda _bk,x
        sta _oam+2,y
        bra put_hi

put_small_s:
        lda _sy,x
        jsr asr4
        sec
        sbc #4
        cmp #224
        bcc @yok
        cmp #$FFF8
        bcs @yok
        rts
@yok:   sta tmp0
        lda _sx,x
        jsr asr4
        sec
        sbc #4
        sta tmp1
        A8
        lda tmp0
        xba
        lda tmp1
        A16
        sta _oam,y
        lda _sk,x
        sta _oam+2,y
put_hi: lda tmp1
        and #$0100
        beq @nh
        ; x negativo: liga o x9
        phx
        tya
        lsr a
        lsr a
        pha
        and #$0003
        tax
        lda himask,x
        sta tmp0
        pla
        lsr a
        lsr a
        tax
        A8
        lda _oam+512,x
        ora tmp0
        sta _oam+512,x
        A16
        plx
@nh:    iny
        iny
        iny
        iny
        rts

; o mesmo, 16x16 (grande): canto = centro - 8, liga o bit de tamanho
put_big_b:
        lda _by,x
        jsr asr4
        sec
        sbc #8
        cmp #224
        bcc @yok
        cmp #$FFF0
        bcs @yok
        rts
@yok:   sta tmp0
        lda _bx,x
        jsr asr4
        sec
        sbc #8
        sta tmp1
        A8
        lda tmp0
        xba
        lda tmp1
        A16
        sta _oam,y
        lda _bk,x
        sta _oam+2,y
        phx
        tya
        lsr a
        lsr a
        pha
        and #$0003
        tax
        A8
        lda tmp1+1
        lsr a                   ; o nono bit do x
        lda tammask,x
        bcc :+
        ora himask,x
:       sta tmp0
        A16
        pla
        lsr a
        lsr a
        tax
        A8
        lda _oam+512,x
        ora tmp0
        sta _oam+512,x
        A16
        plx
        iny
        iny
        iny
        iny
        rts

.pushseg
.segment "CONSTC"
himask: .byte 1, 4, 16, 64, 0
tammask: .byte 2, 8, 32, 128, 0   ; o bit do tamanho (16x16)
.popseg

; A >>= 4 com sinal
.a16
asr4:   cmp #$8000
        bcs @neg
        lsr a
        lsr a
        lsr a
        lsr a
        rts
@neg:   ror a
        cmp #$8000
        ror a
        cmp #$8000
        ror a
        cmp #$8000
        ror a
        rts

; ---------------------------------------------------------------- disparo
; void spawn(void): sp_x, sp_y (12.4), sp_ang (0-255; 0 = direita, 64 = baixo),
; sp_spd (12.4 por quadro, 0-255), sp_kind, sp_flags -> sp_ret (indice ou $FFFF)
.export _spawn
_spawn:
        AXY16
        ldx _spawn_prox         ; do ultimo lugar dado em diante: quase sempre o seguinte serve
        ldy #MAXB
@f:     inx
        inx
        cpx #MAXB*2
        bcc :+
        ldx _spawn_base
:       lda _bf,x
        beq @got
        dey
        bne @f
        lda #$FFFF
        sta _sp_ret
        RET8
@got:   stx _spawn_prox
        stx tmp2
        lda _sp_x
        sta _bx,x
        lda _sp_y
        sta _by,x
        lda _sp_kind
        sta _bk,x
        stz _bt,x
        lda _sp_flags
        ora #F_ALIVE
        sta _bf,x
        ; vx = cos(ang) * spd / 128
        lda _sp_ang
        and #$00FF
        jsr mul_cos
        ldx tmp2
        sta _bvx,x
        lda _sp_ang
        sec
        sbc #64
        and #$00FF
        jsr mul_cos
        ldx tmp2
        sta _bvy,x
        txa
        lsr a
        sta _sp_ret
        RET8

; A = angulo (0-255) -> A = cos(ang) * sp_spd / 128, com sinal (16 bits)
.a16
.i16
mul_cos:
        tax
        A8
        lda costab,x
        sta tmp0
        bpl @pos
        eor #$FF
        inc a
@pos:   sta $4202
        lda _sp_spd
        sta $4203
        nop
        nop
        nop
        nop
        A16
        lda $4216
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp1
        A8
        lda tmp0
        A16
        bmi @neg
        lda tmp1
        rts
@neg:   lda tmp1
        eor #$FFFF
        inc a
        rts

; ---------------------------------------------------------------- mira
; void aim_angle(void): de (aim_x0, aim_y0) a (aim_x1, aim_y1), pixels -> aim_ret 0-255
.export _aim_angle
_aim_angle:
        AXY16
        lda _aim_x1
        sec
        sbc _aim_x0
        sta tmp0                ; dx
        bpl @ax
        eor #$FFFF
        inc a
@ax:    sta tmp1                ; |dx|
        lda _aim_y1
        sec
        sbc _aim_y0
        sta tmp2                ; dy
        bpl @ay
        eor #$FFFF
        inc a
@ay:    sta wr16                ; |dy|
        ; reduz os dois ate caberem em 8 bits
@red:   lda tmp1
        ora wr16
        cmp #$0100
        bcc @fit
        lsr tmp1
        lsr wr16
        bra @red
@fit:   ora #0
        bne @nz
        lda #64
        sta _aim_ret
        RET8
@nz:    lda tmp1
        cmp wr16
        bcc @steep
        ; |dx| >= |dy|: a = atan(|dy|/|dx|)
        lda wr16
        asl a
        asl a
        asl a
        asl a
        asl a
        sta $4204
        A8
        lda tmp1
        sta $4206
        jsr divwait
        A16
        lda $4214
        tax
        lda atantab,x
        and #$00FF
        bra @quad
@steep: lda tmp1
        asl a
        asl a
        asl a
        asl a
        asl a
        sta $4204
        A8
        lda wr16
        sta $4206
        jsr divwait
        A16
        lda $4214
        tax
        lda atantab,x
        and #$00FF
        sta tmp1
        lda #64
        sec
        sbc tmp1
@quad:  ; a em A (0..64), quadrante pelos sinais
        sta tmp1
        lda tmp0
        bmi @left
        lda tmp2
        bpl @q1
        lda #256                ; direita, para cima
        sec
        sbc tmp1
        bra @out
@q1:    lda tmp1
        bra @out
@left:  lda tmp2
        bmi @q3
        lda #128
        sec
        sbc tmp1
        bra @out
@q3:    lda #128
        clc
        adc tmp1
@out:   and #$00FF
        sta _aim_ret
        RET8

divwait:
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        rts

; ---------------------------------------------------------------- o motor
; void engine_update(void): move tudo, colide e enche a fila de eventos
.export _engine_update
.macro PUSH_EV t, a_, b_, xx, yy
        ; usa A; X e Y preservados
        phy
        ldy _ev_n
        cpy #MAXEV*2
        bcs :+
        lda t
        sta _ev_t,y
        lda a_
        sta _ev_a,y
        lda b_
        sta _ev_b,y
        lda xx
        sta _ev_x,y
        lda yy
        sta _ev_y,y
        iny
        iny
        sty _ev_n
:       ply
.endmacro

_engine_update:
        AXY16
        stz _ev_n
        stz dcount
        stz _bullet_count
        lda _wave_r             ; a onda passa para 12.4 uma vez so, e nao a cada projetil
        asl a
        asl a
        asl a
        asl a
        sta onda_r
        lda _wave_x
        asl a
        asl a
        asl a
        asl a
        sta onda_x
        lda _wave_y
        asl a
        asl a
        asl a
        asl a
        sta onda_y
        lda onda_r
        ora _pshield
        ora _pshield+2
        sta lento
        ldx #0
@bl:    lda _bf,x
        bit #F_ALIVE
        bne @alive
        jmp @bnext
@alive: inc _bullet_count
        bit #F_PROMISE|F_GRAV|F_DESTR|F_HARMLESS
        beq @curto
        jmp @completo
@curto:
        ; o caminho curto, do projetil comum: anda e confere a onda, os escudos e os alunos
        ldy #HB_PLAYER
        bit #F_BIG
        beq :+
        ldy #HB_BIG
:       sty hb
        lda _bx,x
        clc
        adc _bvx,x
        sta _bx,x
        clc
        adc #128
        cmp #4352
        bcs @some
        lda _by,x
        clc
        adc _bvy,x
        sta _by,x
        adc #128
        cmp #3840
        bcs @some
        lda lento
        beq @c1
        lda onda_r
        beq @c0
        jsr na_onda
        bcc @some
@c0:    lda _pshield
        beq @c1
        lda _bx,x               ; longe do escudo nos lados, longe do aluno tambem
        sec
        sbc _px
        clc
        adc #HB_SHIELD
        cmp #HB_SHIELD*2
        bcs @c2
        ldy #0
        jsr no_escudo
        bcc @some
@c1:    lda _pcol
        beq @c2
        lda _bx,x
        sec
        sbc _px
        clc
        adc hb
        lsr a
        cmp hb
        bcs @c2
        lda _by,x
        sec
        sbc _py
        clc
        adc hb
        lsr a
        cmp hb
        bcs @c2
        ldy #0
        jmp @atingiu
@some:  jmp @kill
@c2:    lda lento
        beq @c3
        lda _pshield+2
        beq @c3
        lda _bx,x               ; longe do escudo nos lados, longe do aluno tambem
        sec
        sbc _px+2
        clc
        adc #HB_SHIELD
        cmp #HB_SHIELD*2
        bcs @seg
        ldy #2
        jsr no_escudo
        bcc @some
@c3:    lda _pcol+2
        beq @seg
        lda _bx,x
        sec
        sbc _px+2
        clc
        adc hb
        lsr a
        cmp hb
        bcs @seg
        lda _by,x
        sec
        sbc _py+2
        clc
        adc hb
        lsr a
        cmp hb
        bcs @seg
        ldy #2
        jmp @atingiu
@seg:   jmp @bnext
@completo:
        ldy #HB_PLAYER
        bit #F_BIG
        beq :+
        ldy #HB_BIG
:       sty hb
        bit #F_PROMISE|F_GRAV
        beq @move
        bit #F_GRAV
        beq @prom
        lda _bvy,x
        cmp #48
        bpl @move
        clc
        adc #2
        sta _bvy,x
        bra @move
@prom:  ; a promessa: freia, espera e pede mira
        inc _bt,x
        lda _bt,x
        cmp #32
        bcs @p2
        lda _bvx,x
        jsr asr3
        eor #$FFFF
        inc a
        clc
        adc _bvx,x
        sta _bvx,x
        lda _bvy,x
        jsr asr3
        eor #$FFFF
        inc a
        clc
        adc _bvy,x
        sta _bvy,x
        bra @move
@p2:    bne @p3
        stz _bvx,x
        stz _bvy,x
        bra @move
@p3:    cmp #56
        bne @move
        lda _bf,x
        and #.loword(~F_PROMISE)
        ora #F_NEEDAIM
        sta _bf,x
        inc _need_aim
@move:  lda _bx,x
        clc
        adc _bvx,x
        sta _bx,x
        clc
        adc #128
        cmp #4352
        bcc @xin
        jmp @kill
@xin:   lda _by,x
        clc
        adc _bvy,x
        sta _by,x
        clc
        adc #128
        cmp #3840
        bcc @yin
        jmp @kill
@yin:
        ; destrutivel: entra na lista
        lda _bf,x
        bit #F_DESTR
        beq @nod
        ldy dcount
        cpy #32
        bcs @nod
        txa
        sta dlist,y
        iny
        iny
        sty dcount
@nod:
        lda onda_r
        beq @nowave
        jsr na_onda
        bcs @nowave
        jmp @kill
@nowave:
        lda _bf,x
        bit #F_HARMLESS
        beq :+
        jmp @bnext
:
        ; os alunos (0 e 1)
        ldy #0
@pl:    lda _pshield,y
        beq @noshield
        jsr no_escudo
        bcs @noshield
        jmp @kill
@noshield:
        lda _pcol,y
        beq @pnext
        lda _bx,x
        sec
        sbc _px,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp hb
        bcs @pnext
        lda _by,x
        sec
        sbc _py,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp hb
        bcs @pnext
@atingiu:                       ; o C decide o resto
        lda #0
        sta _pcol,y
        sty tmp2
        lda tmp2
        lsr a
        sta tmp2
        PUSH_EV #EV_PLAYERHIT, tmp2, {_bk,x}, {_bx,x}, {_by,x}
        jmp @kill
@pnext: iny
        iny
        cpy #4
        beq :+
        jmp @pl
:
@bnext: inx
        inx
        cpx #MAXB*2
        beq @shots
        jmp @bl
@kill:  stz _bf,x
        bra @bnext

        ; ---- as Duvidas
@shots: ldx #0
@sl:    lda _sa,x
        bne @salive
        jmp @snext
@salive:
        lda _sy,x
        sec
        sbc #SHOT_DY
        sta _sy,x
        bpl @sok
        cmp #$FF80              ; acima de -8 px: some
        bcs @sok
        jmp @sfree
@sok:
        ; o professor
        lda _boss_on
        beq @nob
        lda _sx,x
        sec
        sbc _bossx
        bpl :+
        eor #$FFFF
        inc a
:       cmp #BOSS_HW
        bcs @nob
        lda _sy,x
        sec
        sbc _bossy
        bpl :+
        eor #$FFFF
        inc a
:       cmp #BOSS_HH
        bcs @nob
        lda _sa,x
        dec a
        sta tmp2
        PUSH_EV #EV_BOSSHIT, tmp2, #0, {_sx,x}, {_sy,x}
@sfree: stz _sa,x
        jmp @snext
@nob:   ; o segundo alvo
        lda _t2_on
        beq @not2
        lda _sx,x
        sec
        sbc _t2x
        bpl :+
        eor #$FFFF
        inc a
:       cmp _t2hw
        bcs @not2
        lda _sy,x
        sec
        sbc _t2y
        bpl :+
        eor #$FFFF
        inc a
:       cmp _t2hh
        bcs @not2
        lda _sa,x
        dec a
        sta tmp2
        PUSH_EV #EV_T2HIT, tmp2, #0, {_sx,x}, {_sy,x}
        stz _sa,x
        jmp @snext
@not2:  ; projeteis destrutiveis
        ldy #0
@dl:    cpy dcount
        bcc :+
        jmp @snext
:
        phy
        lda dlist,y
        bpl :+
        jmp @dskip
:
        tay
        lda #SHOT_HX
        sta dhx
        lda #SHOT_HY
        sta dhy
        lda _bf,y
        bit #F_BIG
        beq :+
        lda #SHOT_HXB
        sta dhx
        lda #SHOT_HYB
        sta dhy
:       lda _sx,x
        sec
        sbc _bx,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp dhx
        bcs @dskip
        lda _sy,x
        sec
        sbc _by,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp dhy
        bcs @dskip
        ; derrubou
        lda _bf,y
        and #$0300              ; alvo << 8 | indice do projetil
        sta tmp1
        tya
        lsr a
        ora tmp1
        sta tmp1
        lda #0
        sta _bf,y
        lda _sa,x
        dec a
        sta tmp2
        lda _bx,y
        sta tmp0
        lda _by,y
        ply
        pha
        lda #$FFFF
        sta dlist,y             ; nao derruba duas vezes
        pla
        sta wr16
        PUSH_EV #EV_DESTR, tmp2, tmp1, tmp0, wr16
        stz _sa,x
        bra @snext
@dskip: ply
        iny
        iny
        jmp @dl
@snext: inx
        inx
        cpx #MAXS*2
        beq @done
        jmp @sl
@done:  AXY8
        rts

; o projetil X esta na onda? carry limpo = esta, e a onda o desfaz. Preserva X.
; Um eixo mais longe que o raio ja basta para dizer que nao; o solido a onda nao desfaz.
.a16
.i16
na_onda:
        lda _bx,x
        sec
        sbc onda_x
        bpl :+
        eor #$FFFF
        inc a
:       cmp onda_r
        bcs @nao
        sta tmp0
        lda _by,x
        sec
        sbc onda_y
        bpl :+
        eor #$FFFF
        inc a
:       cmp onda_r
        bcs @nao
        cmp tmp0
        bcs :+
        ldy tmp0                ; A = max, tmp0 = min
        sta tmp0
        tya
:       lsr tmp0
        clc
        adc tmp0                ; max + min/2
        cmp onda_r
        bcs @nao
        lda _bf,x
        bit #F_SOLID
        bne @sol
        inc _wave_cleared
        clc
@nao:   rts
@sol:   sec
        rts

; o projetil X esta no escudo do aluno Y (0 ou 2)? carry limpo = esta. Preserva X e Y.
no_escudo:
        lda _bx,x
        sec
        sbc _px,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp #HB_SHIELD
        bcs @nao
        lda _by,x
        sec
        sbc _py,y
        bpl :+
        eor #$FFFF
        inc a
:       cmp #HB_SHIELD
        bcs @nao
        lda _bf,x
        bit #F_SOLID
        bne @sol
        inc _shield_kills
        clc
@nao:   rts
@sol:   sec
        rts

; void wave_draw(void): os 12 brilhos da onda (o tile em ot), cada um mais um passo para fora
.import _wave_ix, _wave_iy, _wave_ox, _wave_oy
.segment "MAINCODE"
.export _wave_draw
_wave_draw:
        AXY16
        stz _osz
        ldx #22
@b:     lda _wave_ox,x
        tay
        clc
        adc _wave_ix,x
        sta _wave_ox,x
        tya
        jsr asr4
        clc
        adc _wave_x
        sec
        sbc #4
        sta _ox
        lda _wave_oy,x
        tay
        clc
        adc _wave_iy,x
        sta _wave_oy,x
        tya
        jsr asr4
        clc
        adc _wave_y
        sec
        sbc #4
        sta _oy
        lda _ox                 ; fora dos lados: o oam_put so confere a altura
        clc
        adc #7
        cmp #263
        bcs @n
        phx
        jsr _oam_put
        AXY16
        plx
@n:     dex
        dex
        bpl @b
        RET8

; void shield_draw(u8 p): os 6 brilhos que giram em volta do aluno p (o tile em ot)
.import _shield_dx, _shield_dy
.export _shield_draw
_shield_draw:
        .a8
        .i8
        asl a
        tax
        AXY16
        stz _osz
        lda _px,x
        jsr asr4
        sec
        sbc #4
        sta gx0
        lda _py,x
        jsr asr4
        sec
        sbc #4
        sta gy0
        lda #6
        sta pn
        lda _frame_count
        lsr a
@b:     and #$001E              ; (frame_count >> 2) & 15, em palavras
        tax
        lda _shield_dx,x
        clc
        adc gx0
        sta _ox
        lda _shield_dy,x
        clc
        adc gy0
        sta _oy
        phx
        jsr _oam_put
        AXY16
        pla
        clc
        adc #6                  ; de 3 em 3
        dec pn
        bne @b
        RET8
.segment "CODE"

.a16
.i16
asr3:   cmp #$8000
        ror a
        cmp #$8000
        ror a
        cmp #$8000
        ror a
        rts

.import costab, atantab

; ---------------------------------------------------------------- cabecalho e vetores
.segment "HEADER"
        .byte "DPI BULLET HELL      "   ; 21 bytes
        .byte $30               ; LoROM + FastROM
        .byte $02               ; ROM + RAM + bateria
        .byte $0A               ; 1 MB
        .byte $01               ; 2 KB de SRAM
        .byte $01               ; NTSC
        .byte $00
        .byte $00               ; versao
        .word $FFFF, $0000      ; soma de verificacao (corrigida depois)

.segment "VECTORS"
        ; nativos ($FFE0)
        .word 0, 0
        .word irq_bank0         ; COP
        .word irq_bank0         ; BRK
        .word irq_bank0         ; ABORT
        .word nmi_bank0         ; NMI
        .word 0
        .word irq_bank0         ; IRQ
        ; emulacao ($FFF0)
        .word 0, 0
        .word irq_bank0         ; COP
        .word 0
        .word irq_bank0         ; ABORT
        .word nmi_bank0         ; NMI
        .word reset             ; RESET
        .word irq_bank0         ; IRQ/BRK
