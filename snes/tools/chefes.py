"""Os professores da versao SNES: um lugar so para o que cada prova precisa fora do codigo C.

Cada chefe e um banco de codigo (src/<chave>.c), uma folha de sprites, um fundo (o "editor" do BG1)
e os nomes das fases. A ordem da lista e o numero do chefe (boss_id) e nao muda: a tabela das
materias (curso.py) aponta para ela.

Usado por gfx.py (sprites e fundos), data.py (nomes das fases), assets.py (bancos dos graficos) e
liga.py (o mapa de memoria e as entradas de cada banco).
"""

# (chave, banco de codigo, prefixo dos tiles no C, foto do professor, fases [(nome, assunto)])
CHEFES = [
    ('lucas', 0x01, 'L', 'Lucas', [('CSS', 'as regras mudam a forma'),
                                   ('JAVASCRIPT', 'as regras mudam o comportamento'),
                                   ('ELIXIR', 'processos e mensagens'),
                                   ('PHOENIX', 'a fênix renasce')]),
    ('andre', 0x02, 'D', 'Andre', [('CONDICIONAIS', 'if / else'), ('LAÇOS', 'for / while'),
                                   ('FUNÇÕES', 'chamada e retorno'), ('MARATONA', 'a prova no BOCA')]),
    ('salles', 0x10, 'SA', 'Salles', [('PILHA', 'push, pop e overflow'), ('TABELA HASH', 'h(k) = k % 8'),
                                      ('ÁRVORE BINÁRIA', 'menor à esquerda'), ('BUBBLE SORT', 'os pares trocam')]),
    ('ricardo', 0x11, 'RI', 'Ricardo', [('PORTAS LÓGICAS', 'AND, OR, XOR e NOT'), ('CLOCK', 'os bits andam na borda'),
                                        ('PIPELINE', 'IF, ID, EX, MEM e WB'), ('ARDUINO', 'quatro Blinks')]),
    ('thiago', 0x12, 'TH', 'Thiago', [('CONSULTAS', 'SELECT e WHERE'), ('DML', 'INSERT, UPDATE, DELETE'),
                                      ('TRANSAÇÕES', 'COMMIT e ROLLBACK'), ('PRODUTO', 'CROSS JOIN')]),
    ('luizinho', 0x13, 'LU', 'Luizinho', [('AMARRAÇÕES', 'quem declara o x?'), ('CONJUNTOS', 'união e interseção'),
                                          ('A PARADA', 'Termina(P) = ?'), ('EXCEÇÃO', 'try / except')]),
    ('vladimir', 0x14, 'VL', 'Vladimir', [('AUTÔMATO', 'a vai reto, b persegue'), ('COMPILADOR', 'tokens, árvore, código'),
                                          ('MÁQ. DE TURING', 'o castor ocupado'), ('3x + 1', 'será que para?')]),
    ('arroyo', 0x15, 'AR', 'Arroyo', [('TORRES DE HANÓI', '2^n - 1 lances'), ('TÉCNICAS', 'guloso, divisão, dinâmica'),
                                      ('N RAINHAS', 'backtracking'), ('CAIXEIRO', 'a rota mais curta')]),
    ('julio', 0x16, 'JU', 'Julio', [('TOKENS', 'a temperatura sobe'), ('AGENTES', 'pensa, age, observa'),
                                    ('GUARDRAILS', 'o filtro do modelo'), ('EM LOOP', 'e e e e e e')]),
    ('marialucia', 0x17, 'ML', 'MariaLucia', [('CASCATA', 'mudar custa caro'), ('SCRUM', 'a daily'),
                                              ('PADRÕES', 'Observer e Decorator'), ('LOBISOMEM', 'não há bala de prata')]),
    ('vitor', 0x18, 'VI', 'Vitor', [('SEMÁFOROS', 'P(s) e V(s)'), ('THREADS', 'quem tem o núcleo?'),
                                    ('MENSAGENS', 'cliente e servidor'), ('FILÓSOFOS', 'deadlock!')]),
    ('goulart', 0x19, 'GO', 'Goulart', [('PROCESSOS', 'Round Robin'), ('MEMÓRIA', 'páginas e molduras'),
                                        ('DISCO', 'FCFS, SSTF e SCAN'), ('NUVEM', 'o hipervisor')]),
    ('hugo', 0x1A, 'HU', 'Hugo', [('PROPOSTA', 'colha as assinaturas'), ('DESENVOLVIMENTO', 'cace os bugs'),
                                  ('DEFESA', 'passe os slides'), ('CORREÇÕES', 'apague o vermelho')]),
    ('daniel', 0x1B, 'DN', 'Daniel', [('COLETA', 'a amostra dos dados'), ('K-MÉDIAS', 'os centroides'),
                                      ('OVERFITTING', 'treino e previsão'), ('CONFUSÃO', 'a matriz do modelo')]),
    ('michel', 0x1C, 'MI', 'Michel', [('IMAGEM', 'a câmera escura'), ('DESCRITORES', 'gradiente e filtro'),
                                      ('REDE NEURAL', 'dropout!'), ('MaVILab', 'o detector procura')]),
    ('sabrina', 0x1D, 'SB', 'Sabrina', [('DUPLA HÉLICE', 'as duas fitas do DNA'), ('O CÓDIGO', 'A com T, C com G'),
                                        ('PROTEÍNA', 'a cadeia de aminoácidos'), ('SEQUENCIAR', 'PCR, shotgun, CRISPR')]),
    ('ferreira', 0x1E, 'FE', 'Ferreira', [('A BARRA', 'a HUD do jogo'), ('A CÂMERA', 'inverter eixos'),
                                          ('A FÍSICA', 'a gravidade manda'), ('FOGO AMIGO', 'fogoAmigo = true'),
                                          ('O FPS', 'sem deltaTime'), ('O SAVE', 'quick save, quick load'),
                                          ('OS PODERES', 'poderes.sortear(3)'), ('CRÉDITOS', 'obrigado por jogar')]),
    ('generico', 0x1F, 'GE', 'Generico', [('DESVIAR', 'ande com o direcional'), ('PERGUNTAR', 'segure B'),
                                          ('FOCO', 'segure L ou R'), ('PONTO EXTRA', 'aperte A')]),
    # divide o banco com o tutorial, que e pequeno (liga.py, LUGAR)
    ('mauro', 0x1F, 'MU', 'Mauro', [('SIMPLEX', 'o vértice ótimo'), ('REDES', 'fluxo máximo'),
                                    ('INTEIRA', 'branch and bound'), ('NÃO LINEAR', 'o mínimo global')]),
]
# quem nao e chefe mas mora num banco e entra pelas mesmas entradas (liga.py): (chave, banco)
MORADORES = [('semestre', 0x16), ('fasefinal', 0x16)]
# a prova final do semestre (fasefinal.c), depois das sete provas do Ferreira: a quebra e os quatro atos do motor
FASE_FINAL = [('O CRASH', 'Segmentation fault'), ('processarEntrada', 'o teclado e o mouse'),
              ('atualizar(dt)', 'o passo do jogo'), ('desenhar()', 'a luz e a tela'),
              ('while (jogando)', 'o laço do jogo')]

NOVOS = [c for c in CHEFES if c[0] not in ('lucas', 'andre')]


def _seq(nomes, arq, cw, ch, idx, w, h, pal):
    return [(n, arq, cw, ch, i, w, h, pal) for n, i in zip(nomes, idx)]


# Os sprites de cada chefe novo: (nome, folha, largura e altura da celula, indice, tamanho no SNES,
# paleta 5 ou 6). A folha e Teachers/Projectiles/DPIBH<nome>.png.
ARTE = {
    'salles': _seq([f'NO{i}' for i in range(10)], 'SallesPilha', 40, 40, range(10), 16, 16, 5)
              + _seq([f'CHAVE{i}' for i in range(8)], 'SallesHash', 40, 40, range(8), 16, 16, 6)
              + _seq(['CAPI0', 'CAPI1'], 'SallesCapivarona', 96, 64, (0, 1), 32, 16, 6),
    'ricardo': _seq(['BIT0', 'BIT1', 'AND', 'OR', 'XOR', 'NOT', 'LW', 'SW', 'ADD', 'ADDI', 'BNE', 'J', 'NOP'],
                    'RicardoLogica', 32, 32, (0, 1, 3, 5, 7, 9, 15, 16, 17, 18, 19, 20, 21), 16, 16, 5)
               + _seq(['UNO0', 'UNO1'], 'RicardoLogica', 32, 32, (22, 23), 32, 32, 6),
    'thiago': _seq(['T1', 'T2', 'T3', 'T4'], 'ThiagoSelo', 40, 40, (0, 2, 4, 6), 16, 16, 5)
              + _seq(['CELULA'], 'ThiagoCelula', 16, 16, (0,), 8, 8, 6)
              + _seq(['CACO0', 'CACO1'], 'ThiagoCaco', 12, 12, (0, 1), 8, 8, 6),
    'luizinho': _seq([f'R{i}' for i in range(1, 10)], 'LuizinhoRespostas', 24, 24, range(9), 16, 16, 5)
                + _seq(['CONTRA'], 'LuizinhoContradicao', 24, 24, (0,), 16, 16, 6)
                + _seq(['VOLTA'], 'LuizinhoVoltas', 16, 16, (0,), 8, 8, 6)
                + _seq(['CHAMADA'], 'LuizinhoPilha', 18, 18, (1,), 16, 16, 6),
    'vladimir': _seq(['A', 'B', 'S', 'E'], 'VladimirSimbolo', 32, 32, (0, 4, 8, 12), 16, 16, 5)
                + _seq(['PA', 'PB'], 'VladimirSimbolo', 32, 32, (0, 4), 8, 8, 5),
    'arroyo': [(f'DISCO{l + 1}{p}', 'ArroyoDiscos', 36, 36, l * 4 + i, 16, 16, 5)
               for l in range(5) for i, p in enumerate('EMD')]
              + _seq(['M50', 'M25', 'M10', 'M5', 'M4', 'M1'], 'ArroyoMoedas', 30, 30, (1, 2, 3, 6, 7, 9), 16, 16, 6)
              + _seq(['RAINHA'], 'ArroyoRainha', 34, 34, (0,), 16, 16, 6)
              + _seq(['MALA'], 'ArroyoCaixeiro', 24, 24, (0,), 16, 16, 6)
              + _seq(['CIDADE0', 'CIDADE1'], 'ArroyoCidades', 30, 30, (0, 1), 16, 16, 6),
    'julio': _seq(['TK0', 'TK1', 'TK2', 'TK3', 'TK4', 'TK5', 'TK6', 'TK7'], 'JulioToken', 32, 32, range(8), 16, 16, 5)
             + _seq(['ROBO0', 'ROBO1', 'ENGRENAGEM', 'GUARDA'], 'JulioToken', 32, 32, (8, 9, 12, 16), 16, 16, 6)
             + _seq(['DADO0', 'DADO1', 'DADO2'], 'JulioDado', 16, 16, (0, 4, 8), 8, 8, 5),
    'marialucia': _seq(['LOBO0', 'LOBO1'], 'MariaLuciaLobisomem', 64, 64, (0, 1), 32, 32, 6)
                  + _seq(['P1', 'P2', 'P3', 'P5', 'P8'], 'MariaLuciaPadroes', 32, 32, range(5), 16, 16, 5)
                  + _seq(['NOTA', 'CODIGO', 'BUG', 'OLHO', 'CLASSE', 'AVISO', 'MANUAL', 'BALA'], 'MariaLuciaRequisito',
                         32, 32, (0, 8, 12, 20, 24, 32, 36, 44), 16, 16, 5),
    'vitor': _seq(['TH1', 'TH2', 'TH3', 'TH4'], 'VitorThreads', 32, 32, (0, 4, 8, 12), 16, 16, 5)
             + _seq(['TAREFA', 'SEMAFORO', 'ELO', 'NUVEM', 'PRODUTO', 'QUEBRADO'], 'VitorTarefa', 32, 32,
                    (0, 4, 8, 12, 20, 24), 16, 16, 6)
             + _seq(['GARFO', 'PRATO', 'ESPERA'], 'VitorFilosofos', 32, 32, (0, 4, 8), 16, 16, 6)
             + _seq(['CARTA', 'CARTAX', 'ACK'], 'VitorMensagens', 32, 32, (0, 4, 8), 16, 16, 6),
    'goulart': _seq([f'P{i}' for i in range(1, 6)], 'GoulartProcessos', 44, 28, range(5), 16, 16, 5)
               + _seq([f'PAG{i}' for i in range(8)], 'GoulartPaginas', 22, 26, range(8), 16, 16, 6)
               + _seq(['PEDIDO', 'PEDIDO1', 'FOME'], 'GoulartPedidos', 26, 26, range(3), 16, 16, 5)
               + _seq(['INSTR', 'SETOR', 'BLOCO', 'CHAMADA'], 'GoulartTiros', 16, 16, range(4), 8, 8, 6)
               + _seq(['TRAP'], 'GoulartTrap', 18, 18, (0,), 16, 16, 5),
    'hugo': _seq(['FOLHA', 'LIVRO', 'DUVIDA', 'MEMORANDO', 'GRAFICO', 'RASURA', 'BUG',
                  'REFERENCIA', 'MEDALHA'],
                 'HugoTcc', 32, 32, (0, 1, 2, 10, 13, 17, 18, 19, 27), 16, 16, 5),
    'daniel': _seq(['FOGO', 'AGUA', 'PLANTA', 'OUTLIER', 'INTERROGA'], 'DanielDados', 16, 16, (0, 1, 2, 5, 6), 16, 16, 5)
              + _seq(['PFOGO', 'PAGUA', 'PPLANTA', 'POUTLIER'], 'DanielDados', 16, 16, (0, 1, 2, 5), 8, 8, 5)
              + _seq(['CFOGO', 'CAGUA', 'CPLANTA'], 'DanielCentroides', 28, 28, (0, 1, 2), 16, 16, 6)
              + _seq(['NFOGO', 'NAGUA', 'NPLANTA'], 'DanielNucleos', 24, 24, (1, 3, 5), 16, 16, 6),
    'michel': _seq(['CASA', 'ARVORE', 'PESSOA', 'CARRO', 'ICASA', 'IMACA', 'IPESSOA', 'ICARRO'], 'MichelCena', 20, 20,
                   range(8), 16, 16, 5)
              + _seq(['COLEGA0', 'COLEGA1', 'COLEGA2', 'COLEGA3'], 'MichelColegas', 64, 64, range(4), 32, 32, 6)
              + _seq(['NEURONIO', 'NEURONIO1'], 'MichelNeuronios', 24, 24, (0, 1), 16, 16, 5),
    'sabrina': _seq(['A', 'C', 'G', 'T', 'U'], 'SabrinaBases', 20, 20, range(5), 16, 16, 5)
               + _seq(['PAA', 'PAC', 'PAG', 'PAT', 'PAU'], 'SabrinaBases', 20, 20, range(5), 8, 8, 5)
               + _seq(['FITA', 'ONDA', 'PRIMER', 'AMINO', 'PROTEASE'], 'SabrinaGenomica', 24, 24, (0, 1, 2, 4, 5), 16, 16, 6)
               + _seq(['POLI', 'RIBO', 'CAS9'], 'SabrinaMaquinas', 48, 48, (0, 1, 2), 32, 32, 6)
               + _seq(['MOL0', 'MOL1', 'MOL2', 'MOL3'], 'SabrinaMoleculas', 20, 20, (0, 1, 2, 3), 8, 8, 6),
    'ferreira': _seq(['CAIXA'], 'FerreiraFisica', 28, 28, (0,), 16, 16, 5)
                + _seq(['DISCO', 'DISCOF', 'DISCOP'], 'FerreiraSave', 34, 34, range(3), 16, 16, 6)
                + _seq(['PLASMA', 'MOEDA', 'GLITCH', 'PIXEL', 'RELOGIO'], 'FerreiraTiros', 20, 20, range(5), 8, 8, 5)
                + _seq(['PODER', 'PODERX'], 'FerreiraPoder', 20, 20, (0, 1), 16, 16, 5),
    'mauro': _seq(['BALA'], 'MauroBalas', 16, 16, (0,), 16, 16, 5)
             + _seq(['PIVO'], 'MauroPivo', 22, 22, (0,), 16, 16, 5)
             + _seq(['PACOTE'], 'MauroPacotes', 16, 16, (0,), 16, 16, 5)
             + _seq(['ALVO'], 'MauroPodas', 28, 28, (0,), 16, 16, 6)
             + _seq(['MENOR', 'MAIOR'], 'MauroRestricoes', 16, 16, (0, 1), 16, 16, 6)
             + _seq(['QUEBRADO'], 'MauroQuebrados', 22, 16, (0,), 16, 16, 6)
             + _seq(['LOSANGO', 'REDONDO'], 'MauroTiros', 12, 12, (0, 1), 8, 8, 5)
             + _seq(['BOLINHA'], 'MauroBolinhas', 12, 12, (0,), 8, 8, 6),
    'generico': _seq(['BOLA', 'BOLAC'], 'GenericoBola', 32, 32, (0, 1), 16, 16, 5)
                + _seq(['BOLINHA'], 'GenericoBola', 32, 32, (0,), 8, 8, 5),
}

# A cor do fundo de cada prova: multiplica a paleta do editor.
TOM = {
    'salles': (0.85, 1.15, 0.85), 'ricardo': (0.8, 1.2, 1.0), 'thiago': (0.9, 1.0, 1.25),
    'luizinho': (1.25, 0.9, 1.1), 'vladimir': (0.9, 1.0, 1.35), 'arroyo': (1.2, 1.1, 0.8),
    'julio': (0.8, 1.15, 1.25), 'marialucia': (1.05, 0.95, 1.25), 'vitor': (0.8, 1.05, 1.3),
    'goulart': (1.0, 1.05, 1.1), 'hugo': (1.3, 0.95, 0.85), 'daniel': (1.1, 1.0, 1.2),
    'michel': (1.0, 0.95, 1.3), 'sabrina': (0.9, 1.2, 1.05), 'ferreira': (1.3, 0.8, 1.3),
    'generico': (1.0, 1.1, 1.0), 'mauro': (0.85, 1.1, 1.25),
}

# O texto do fundo: k: palavra-chave, t: texto, s: valor, b: chave, g: comentario
CODIGO = {
    'salles': '''
k:struct| t: No |b:{
t:  |k:int| t: chave;
t:  No *esq, *dir;
b:};

k:void| t: push(No *p) |b:{
t:  p->prox = topo;
t:  topo = p;
b:}

k:int| t: h(|k:int| t: k) |b:{
t:  |k:return| t: k % |s:8|t:;
b:}

k:for| t: (i = |s:0|t:; i < n; i++)
t:  |k:for| t: (j = |s:0|t:; j < n-i; j++)
t:    |k:if| t: (v[j] > v[j+|s:1|t:])
t:      troca(j, j+|s:1|t:);

g:/* a capivara abriga */
''',
    'ricardo': '''
k:module| t: ula(a, b, y);
t:  |k:input| s: [7:0]| t: a, b;
t:  |k:output| s: [7:0]| t: y;
t:  |k:assign| t: y = a & b;
k:endmodule

k:always| t: @(|k:posedge| t: clk)
t:  q <= d;

t:lw   |s:$t0, 0($s1)
t:add  |s:$t2, $t0, $t1
t:sw   |s:$t2, 4($s1)
t:bne  |s:$t2, $0, laco

k:void| t: loop() |b:{
t:  digitalWrite(|s:13|t:, HIGH);
t:  delay(|s:1000|t:);
t:  digitalWrite(|s:13|t:, LOW);
t:  delay(|s:1000|t:);
b:}
''',
    'thiago': '''
k:CREATE TABLE| t: turma (
t:  id    |k:INTEGER|t:,
t:  nome  |k:VARCHAR|t:(|s:40|t:),
t:  curso |k:CHAR|t:(|s:3|t:),
t:  nota  |k:INTEGER
t:);

k:SELECT| t: nome
k:  FROM| t: turma
k: WHERE| t: nota >= |s:60
k: ORDER BY| t: nota |k:DESC|t:;

k:BEGIN|t:;
k:UPDATE| t: turma
k:   SET| t: nota = nota - |s:6|t:;
k:ROLLBACK|t:;

g:-- quem esta no resultado
g:-- leva a consulta
''',
    'luizinho': '''
k:program| t: Aula;
k:var| t: x: |k:integer|t:;

k:procedure| t: F;
k:begin
t:  writeln(x)
k:end|t:;

k:type
t:  Notas = |k:set of| s: 0..100|t:;
k:var
t:  v: |k:array| t:[|s:1..9|t:] |k:of| t: Notas;

k:if| t: x |k:in| t: [|s:1..3|t:, |s:7|t:] |k:then
t:  nota := nota - |s:1|t:;

k:function| t: Termina(p): boolean;
k:begin
t:  Termina := |s:true
k:end|t:;

k:try
t:  Prova
k:except
t:  |k:on| t: EReprovade |k:do| t: ;
k:end|t:;
k:end|t:.
''',
    'vladimir': '''
t:S -> aSb | s: vazio
t:E -> E + T
t:E -> T
t:T -> T * F
t:F -> ( E )

t:M = (Q, S, G, d, q0, F)
t:d(q0, a) = q1
t:d(q0, b) = q0
t:d(q1, b) = q2

k:PUSH| s: 2
k:LOAD| t: x
k:MUL
k:STORE| t: y

k:while| t: (x != |s:1|t:)
t:  x = x % |s:2
t:    ? |s:3| t: * x + |s:1
t:    : x / |s:2|t:;
''',
    'arroyo': '''
k:void| t: hanoi(n, a, b, c) |b:{
t:  |k:if| t: (!n) |k:return|t:;
t:  hanoi(n-|s:1|t:, a, c, b);
t:  move(a, c);
t:  hanoi(n-|s:1|t:, b, a, c);
b:}

g:/* T(n) = 2T(n/2) + n */
t:p = particiona(v, lo, hi);
t:quick(v, lo, p - |s:1|t:);
t:quick(v, p + |s:1|t:, hi);

k:if| t: (a[i] == b[j])
t:  t[i][j] = |s:1
t:    + t[i-|s:1|t:][j-|s:1|t:];

k:bool| t: segura(l, c);
g:/* O(n!) */
''',
    'julio': '''
k:def| t: gera(prompt, t):
t:  |k:while| s: True|t::
t:    p = modelo(prompt)
t:    tok = sorteia(p, t)
t:    prompt += tok
t:    |k:if| t: tok == FIM:
t:      |k:break

k:for| t: passo |k:in| t: agente:
t:  penso()
t:  ajo(ferramenta)
t:  observo()

t:softmax(QK / raiz(d)) V

g:# temperatura = 0.2
g:# temperatura = 1.8
''',
    'marialucia': '''
k:class| t: Observador |b:{
t:  |k:virtual| k: void
t:    notifica() = |s:0|t:;
b:};

k:class| t: Decorator
t:  : |k:public| t: Bala |b:{
t:  Bala* dentro;
b:};

g:// requisito 1.0
g:// requisito 1.1
g:// requisito 2.0 (final)
g:// requisito 2.0 (final 2)

t:assert(testes == |s:OK|t:);

g:// custo de mudar:
g:// 1  2  3  5  8
''',
    'vitor': '''
t:sem_wait(&s);
g:  /* secao critica */
t:sem_post(&s);

k:void| t: *trabalha(|k:void| t: *a);
t:pthread_create(&t, ...);
t:pthread_join(t, |s:NULL|t:);

t:barreira_espera(&b);

t:send(servidor, |s:"GET"|t:);
t:recv(servidor, buf);

t:pega(garfo[i]);
t:pega(garfo[(i+|s:1|t:) % |s:5|t:]);
t:come();
t:solta(garfo[i]);

b:$| t: kill |s:-9| t: 310
''',
    'goulart': '''
b:$| t: ps aux
t:PID  %CPU  COMMAND
s:  1| t:   0.1  init
s: 42| t:  97.3  prova
s: 43| t:   2.6  voce

k:struct| t: pcb |b:{
t:  |k:int| t: pid, estado;
t:  |k:int| t: quantum;
b:};

t:pagina = end >> |s:12|t:;
k:if| t: (!presente)
t:  page_fault();

t:seek(|s:98|t:); seek(|s:183|t:);

b:$| t: virsh list --all
g:# VM1 VM2 VM3 VM4
''',
    'hugo': '''
t:\\documentclass{|s:tcc|t:}
t:\\title{|s:Um Bullet Hell|t:}
t:\\begin{|k:document|t:}

t:\\section{|s:Proposta|t:}
g:% TODO: escrever
t:\\section{|s:Trabalhos|t:}
t:\\cite{|s:alguem2019|t:}
t:\\section{|s:Resultados|t:}
g:% TODO: ter resultados
t:\\section{|s:Conclusao|t:}
g:% funcionou na minha maquina

t:\\bibliography{|s:refs|t:}
t:\\end{|k:document|t:}

b:$| t: git commit -m
s:  "agora vai (final)"
''',
    'daniel': '''
k:import| t: pandas |k:as| t: pd
t:df = pd.read_csv(|s:"x.csv"|t:)
t:df.dropna()

k:from| t: sklearn |k:import| t: *
t:km = KMeans(|s:3|t:)
t:km.fit(X)
t:km.cluster_centers_

t:modelo.fit(X, y)
t:modelo.score(X, y)
g:# 1.00  (treino)
t:modelo.score(Xt, yt)
g:# 0.33  (teste)

t:confusion_matrix(y, p)
b:[[|s: 9 1 0|b:]
b: [|s: 2 7 1|b:]
b: [|s: 0 3 8|b:]]
''',
    'michel': '''
k:import| t: cv2
t:img = cv2.imread(|s:"x.png"|t:)
t:cinza = cv2.cvtColor(img)

t:kernel = |b:[[|s:-1 0 1|b:]
b:          [|s:-2 0 2|b:]
b:          [|s:-1 0 1|b:]]
t:g = conv(img, kernel)

t:rede = Sequential(
t:  Conv(|s:32|t:), ReLU(),
t:  Dropout(|s:0.5|t:),
t:  Dense(|s:10|t:))

t:perda.backward()

t:caixa, p = detecta(img)
g:# voce: 0.98
''',
    'sabrina': '''
s:>seq1 Homo sapiens
b:ATGGCCATTGTAATGGGCCGC
b:TGAAAGGGTGCCCGATAG

k:def| t: complemento(s):
t:  par = |b:{|s:"A"|t:: |s:"T"|t:,
t:         |s:"C"|t:: |s:"G"|b:}

t:rna = dna.replace(|s:"T"|t:,|s:"U"|t:)
t:codon = rna[i:i+|s:3|t:]
t:prot += tabela[codon]

s:AUG| t: Met  |s:UAA| t: fim
s:GCC| t: Ala  |s:UGG| t: Trp

t:reads = shotgun(genoma)
t:monta(reads)
g:# PAM: NGG
''',
    'ferreira': '''
k:while| t: (rodando) |b:{
t:  dt = relogio.tick();
t:  entrada();
t:  atualiza(dt);
t:  desenha();
b:}

g:// TODO: usar deltaTime
t:tiro.x += tiro.vx;

t:corpo.vy += gravidade * dt;
k:if| t: (colide(a, b))
t:  resolve(a, b);

t:save.nota = voce.nota;
t:fwrite(&save, ...);

k:enum| b:{| t: PAUSA, OPCOES |b:}
t:camera.inverter = |s:true|t:;
''',
    'mauro': '''
g:/* pesquisa operacional 2 */
k:max| t: z = |s:3|t:x + |s:2|t:y
k:s.a.
t:  x +   y <= |s:4
t:  x + |s:3|t:y <= |s:6
t:  x, y >= |s:0

k:while| t: (custo_reduzido() < |s:0|t:)
t:  pivo(entra, sai);

t:fluxo = max_flow(s, t);
t:corte = min_cut(s, t);
k:assert| t: (fluxo == corte);

t:ramo(x <= |s:3|t:);
t:ramo(x >= |s:4|t:);
k:if| t: (z < melhor) poda();

k:do| b:{
t:  x = x - passo * grad(x);
b:}| k:while| t: (norma > eps);

g:/* pergunte: vale bala */
''',
    'generico': '''
g:/* Boas-vindas ao DPI! */

k:int| t: main() |b:{
t:  printf(|s:"Ola, mundo"|t:);
t:  |k:return| s: 0|t:;
b:}

g:/* no lugar de vidas,
g:   ha a nota */
''',
}
