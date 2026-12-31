# Versão 0.3.1: o que mudou e como testar

- **Placa:** só o ESP32-S3. O C3 continua na 0.3.0.
- **Situação:** testes no PC aprovados (43) e firmware compilado. **Ainda não testada na bancada.**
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

- [ ] O S3 inicia com `v0.3.1`
- [ ] `scenario idle` por 3 minutos: nenhum alerta, e Diagnóstico mostra `Entradas ok`
- [ ] `scenario highway` por 10 s e depois `scenario idle`: a velocidade cai até 0 sem alerta
- [ ] `scenario highway` por 10 s e depois `cut speed`: alerta `Velocidade` em cerca de 1 s
- [ ] `restore speed`: o alerta some sozinho
- [ ] `scenario idle`, `cut speed`, esperar 30 s: nenhum alerta (limite descrito acima)
- [ ] Ainda com o corte: `rpm 1800`, `inj 0`: alerta `Velocidade` em cerca de 4 s
- [ ] `restore speed`, `scenario highway`: volta ao normal

### Resumo da viagem

- [ ] `scenario highway` até a serial do S3 mostrar `trip saved` (até 1 minuto); anotar a distância
- [ ] RST no S3: após a abertura, o resumo mostra a distância salva ou um pouco mais
- [ ] Sem apertar nada: em 10 s vai para o painel, e a distância continua de onde estava
- [ ] RST e botão esquerdo no resumo: vai para o painel sem zerar
- [ ] RST e botão direito no resumo: a distância volta a zero
- [ ] `speed 0`, zerar a viagem e RST: o resumo não aparece

### Testes longos que faltaram na 0.3.0

- [ ] `scenario highway` por 5 minutos: nenhum alerta
- [ ] `scenario deceleration`, `city`, `light` e `heavy`, 3 minutos cada: nenhum alerta
- [ ] Zerar a viagem em `heavy`: em 2 minutos, autonomia próxima de litros × média da tela
- [ ] Girar o potenciômetro de ponta a ponta: nenhum alerta `Boia`

## Resultados

Anotar aqui a data, o que passou e o que falhou. Com tudo aprovado, a bancada pode ser desmontada.
