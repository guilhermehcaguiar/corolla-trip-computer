# Versão 0.3.1: o que mudou e como testar

- **Placa:** só o ESP32-S3. O C3 continua na 0.3.0.
- **Situação:** testes no PC aprovados (43) e firmware compilado. Testada na bancada em 30 e 31/12/2026, com
  **1 falha no combustível** (ver "Resultados").
- **Uso:** só bancada. Não ligar no carro.

## O que mudou

### 1. Resumo da última viagem ao ligar

Se a viagem anterior não foi zerada e tem pelo menos 100 m, o resumo aparece depois da abertura:
distância, tempo, consumo médio e velocidade média.

| Ação | Resultado |
|---|---|
| Nada por 10 s | Segue para o painel e a viagem continua somando |
| Botão esquerdo | O mesmo, na hora |
| Botão direito | Zera a viagem; a autonomia mostra `--` nos primeiros 100 m |

Se houver fio solto, o alerta aparece primeiro e o resumo vem depois dele.

### 2. Carro parado não é mais mostrado como falha

Parado no sinal, em marcha lenta, a tela Diagnóstico mostrava a velocidade "sem pulso". Agora mostra
`Entradas ok`. O mesmo vale para o injetor quando o carro corta a injeção em uma descida.

Sem pulsos de velocidade, o S3 considera o carro **parado, por quanto tempo for**, até algo provar
que ele está andando:

| Prova de movimento sem velocidade | Tempo até o alerta |
|---|---|
| A velocidade sumiu mais rápido do que uma freada permite (acima de uns 35 km/h) | cerca de 0,5 s |
| Freio-motor: acima de 1200 rpm com a injeção cortada (novo) | 3 s |
| Acima de 2500 rpm sem parar | 10 s |

Um temporizador sozinho não serve: daria alarme falso em um sinal demorado.

**Limite:** se o fio soltar com o carro parado ou devagar, o alerta só vem quando uma dessas provas
aparecer. Os valores são escolhas de bancada, a confirmar com medições no carro.

## Como testar

Gravar o S3 conforme `firmware/release/README.md`. Tudo é feito por comandos do C3, pelo botão RST
e pelos botões da tela. **Não é preciso soltar fios.** Abrir a serial pode reiniciar as placas.

### Parado ou fio solto

- [x] O S3 inicia com `v0.3.1`
- [x] `scenario idle` por 3 minutos: nenhum alerta, e Diagnóstico mostra `Entradas ok`
- [x] `scenario highway` por 10 s e depois `scenario idle`: a velocidade cai até 0 sem alerta
- [x] `scenario highway` por 10 s e depois `cut speed`: alerta `Velocidade` em cerca de 1 s
- [x] `restore speed`: o alerta some sozinho
- [x] `scenario idle`, `cut speed`, esperar 30 s: nenhum alerta (limite descrito acima)
- [x] Ainda com o corte: `rpm 1800`, `inj 0`: alerta `Velocidade` em cerca de 4 s
- [x] `restore speed`, `scenario highway`: volta ao normal

### Resumo da viagem

- [x] `scenario highway` até a serial do S3 mostrar `trip saved` (até 1 minuto); anotar a distância
- [x] RST no S3: após a abertura, o resumo mostra a distância salva ou um pouco mais
- [x] Sem apertar nada: em 10 s vai para o painel, e a distância continua de onde estava
- [x] RST e botão esquerdo no resumo: vai para o painel sem zerar
- [x] RST e botão direito no resumo: a distância volta a zero
- [x] `speed 0`, zerar a viagem e RST: o resumo não aparece

### Testes longos que faltaram na 0.3.0

- [ ] `scenario highway` por 5 minutos: nenhum alerta (feito só por 2 min 8 s, sem alerta)
- [ ] `scenario deceleration`, `city`, `light` e `heavy`, 3 minutos cada: nenhum alerta (feito
      por menos tempo, sem alerta)
- [x] Zerar a viagem em `heavy`: em 2 minutos, autonomia próxima de litros × média da tela
- [ ] Girar o potenciômetro de ponta a ponta: nenhum alerta `Boia` (**falhou** na ponta de 0 L)

## Resultados

**Data:** 30 e 31/12/2026. S3 na 0.3.1 e C3 na 0.3.0, com o tanque em cerca de 9,9 L. Os sinais foram
conferidos pela serial. A tela e os botões foram conferidos pelo operador.

**Conclusão: tudo o que foi testado passou, menos o potenciômetro na ponta de 0 L.** A bancada ainda
não deve ser desmontada.

### Falhou: alerta `Boia` com o tanque em 0

Ao girar o potenciômetro até o fim, a leitura caiu a cerca de 0,01 V e apareceu `FALHA DE SINAL` com
`Boia`. O alerta continuou enquanto ele ficou nessa ponta, embora o fio estivesse ligado.

- **Causa, pelo código:** a curva começa em 0,20 V (0 L), com margem de 0,10 V. Abaixo de 0,10 V, a
  leitura é tratada como falha.
- **Ponta de 50 L: não testada.** O mesmo limite vale acima de 3,10 V, então o alerta também deve
  aparecer lá.
- **Leituras estranhas:** no começo do giro houve dois picos isolados de 3,19 V, com o potenciômetro
  perto de 0,8 a 0,9 V, e os litros na serial saltaram de 12 para 24. Pode ser mau contato do potenciômetro.
- **A decidir:** aceitar as pontas do potenciômetro como 0 e 50 L na bancada, ou manter o alerta. No
  carro, tensão fora da faixa da boia pode ser um curto, então o limite deve vir de medições.

### Passou: parado ou fio solto

| Teste | Resultado |
|---|---|
| Início | `v0.3.1 boot OK` |
| `idle` por 3 min | Nenhum alerta; Diagnóstico mostrou `Entradas ok` |
| `highway` e depois `idle` | Parou sem alerta |
| `cut speed` a 100 km/h, 2 vezes | Alerta em 1 a 2 s |
| `restore speed` | Sumiu sozinho em cerca de 1 s |
| Corte parado, por 30 s | Nenhum alerta |
| `rpm 1800` e `inj 0` com o corte | Alerta em cerca de 4 s |
| `restore speed` e `highway` | Voltou ao normal |

### Passou: resumo da viagem

| Teste | Resultado |
|---|---|
| Salvar e reiniciar | Salvou 11,71 km, voltou com 11,71 km e continuou somando |
| Sem apertar nada | Resumo apareceu e seguiu sozinho para o painel |
| Botão esquerdo | Foi ao painel sem zerar (12,51 km) |
| Botão direito | Zerou a viagem |
| Viagem zerada e RST | O resumo não apareceu |

### Passou, com duração reduzida: cenários

Encurtados a pedido do operador, com pelo menos um ciclo completo de cada. Um alerta falso raro pode
não ter aparecido. Nenhum pulso perdido nem reinício inesperado.

| Cenário | Duração | Alertas |
|---|---|---|
| `highway` | 2 min 8 s | 0 |
| `deceleration` | 23 s | 0 |
| `city` | 43 s | 0 |
| `light`, até cerca de 4400 rpm | 2 min 16 s | 0 |
| `heavy` | mais de 2 min | 0 |

### Passou: zerar a viagem em `heavy`

| Depois de zerar | Média | Autonomia | Litros × média |
|---|---|---|---|
| 11 s | `--` | `--` | |
| 21 s | 6,1 km/L | 62 km | 61 km |
| 1 min 01 s | 4,4 km/L | 62 km | 44 km |
| 2 min 01 s | 4,5 km/L | 46 km | 45 km |

**Observação:** o primeiro valor usa só 100 m e fica 1 minuto na tela, por isso mostrou 62 km. Uma
melhoria possível é atualizar mais vezes no início da viagem.
