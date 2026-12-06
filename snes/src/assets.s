; Os graficos e o som, cada um num banco da ROM.
.export asset_addr, asset_bank, asset_size

.segment "BANK1"
corredor:      .incbin "gen/corredor.bin"
corredor_end:

.segment "SPCDATA"
               .incbin "gen/spc.bin"

.segment "BANK3"
corredor_map:  .incbin "gen/corredor_map.bin"
corredor_map_end:
logo:          .incbin "gen/logo.bin"
logo_end:
logo_map:      .incbin "gen/logo_map.bin"
logo_map_end:
obj:           .incbin "gen/obj.bin"
obj_end:
font:          .incbin "gen/font.bin"
font_end:
editor:        .incbin "gen/editor.bin"
editor_end:
editor_map:    .incbin "gen/editor_map.bin"
editor_map_end:
cgram_title:   .incbin "gen/cgram_title.bin"
cgram_title_end:
cgram_battle:  .incbin "gen/cgram_battle.bin"
cgram_battle_end:

.define ASSETS corredor, corredor_map, logo, logo_map, obj, font, editor, editor_map, cgram_title, cgram_battle

.segment "RODATA"
asset_addr:
.word .loword(corredor), .loword(corredor_map), .loword(logo), .loword(logo_map), .loword(obj)
.word .loword(font), .loword(editor), .loword(editor_map), .loword(cgram_title), .loword(cgram_battle)
asset_bank:
.byte ^corredor, ^corredor_map, ^logo, ^logo_map, ^obj, ^font, ^editor, ^editor_map, ^cgram_title, ^cgram_battle
asset_size:
.word corredor_end - corredor, corredor_map_end - corredor_map, logo_end - logo, logo_map_end - logo_map
.word obj_end - obj, font_end - font, editor_end - editor, editor_map_end - editor_map
.word cgram_title_end - cgram_title, cgram_battle_end - cgram_battle
