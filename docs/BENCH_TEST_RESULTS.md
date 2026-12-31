# Resultados do teste de bancada

- **Data:** 30/12/2026
- **Firmware:** 0.2.0 nas duas placas (imagens de `firmware/release`)
- **Montagem:** ESP32-C3 (simulador) e ESP32-S3 (computador de bordo) na protoboard, cada um em uma USB
- **Método:** um script enviou os comandos ao C3 e comparou a resposta dele com a leitura do S3 pela serial

> A calibração é só de bancada. Estes resultados não valem para o carro.

## Resumo

| Teste | Resultado |
|---|---|
| Inicialização das duas placas | OK |
| Comandos com valor fixo, `cut`/`restore`, `ill`, `status` e cenários estáveis | 28 de 28 passos OK |
| `help` | OK, lista completa |
| Comandos inválidos | 10 de 10 recusados, sem alterar os sinais |
| Cenários `acceleration`, `deceleration` e `city` | RPM e injeção OK; velocidade OK, com atraso em baixa velocidade |
| Pulsos perdidos no S3 (`dropped`) | 0 |
| Reinícios inesperados | Nenhum (só o reinício do início do teste) |
| Gravação da viagem na memória | OK: restaurou 26,67 km e salvou 27,81, 28,73 e 29,47 km |
| Combustível (potenciômetro) | OK, de 0 a 50 L |
| Tela OLED e botões | OK, conferidos visualmente |

## Comandos com valor fixo

A leitura do S3 foi feita cerca de 3 s após cada comando. Tolerância: 2% ou, se maior,
0,05 Hz, 0,3 km/h, 2 rpm e 0,05 ms.

| Comando | SPD: C3 → S3 | RPM: C3 → S3 | INJ: C3 → S3 | ILL no S3 | Resultado |
|---|---|---|---|---|---|
| `ref` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `status` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `rpm 0` | 10,00 Hz, 60,0 km/h → 60,0 km/h | sem pulsos → `no-signal` | sem pulsos → `no-signal` | off | OK |
| `rpm 800` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 26,67 Hz, 800 rpm → 800 rpm | 13,33 Hz, 2,00 ms → 2,00 ms | off | OK |
| `rpm 3000` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 100,00 Hz, 3000 rpm → 3000 rpm | 50,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `rpm 8000` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 266,67 Hz, 8000 rpm → 8000 rpm | 133,33 Hz, 2,00 ms → 2,00 ms | off | OK |
| `ref` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `speed 0` | sem pulsos → `no-pulses` | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `speed 30` | 5,00 Hz, 30,0 km/h → 30,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `speed 120` | 20,00 Hz, 120,0 km/h → 120,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `speed 220` | 36,67 Hz, 220,0 km/h → 220,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `ref` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `inj 0` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | sem pulsos → `no-pulses` | off | OK |
| `inj 5` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 5,00 ms → 5,00 ms | off | OK |
| `inj 20` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 20,00 ms → 20,00 ms | off | OK |
| `ref` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `ill on` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | on | OK |
| `ill off` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `cut speed` | sem pulsos → `no-pulses` | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `restore speed` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `cut rpm` | 10,00 Hz, 60,0 km/h → 60,0 km/h | sem pulsos → `no-signal` | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `restore rpm` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `cut inj` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | sem pulsos → `no-pulses` | off | OK |
| `restore inj` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |
| `scenario idle` | sem pulsos → `no-pulses` | 26,67 Hz, 800 rpm → 800 rpm | 13,33 Hz, 2,60 ms → 2,60 ms | off | OK |
| `scenario highway` | 16,67 Hz, 100,0 km/h → 100,0 km/h | 93,34 Hz, 2800 rpm → 2800 rpm | 46,67 Hz, 3,40 ms → 3,40 ms | off | OK |
| `scenario manual` | 16,67 Hz, 100,0 km/h → 100,0 km/h | 93,34 Hz, 2800 rpm → 2800 rpm | 46,67 Hz, 3,40 ms → 3,40 ms | off | OK |
| `ref` | 10,00 Hz, 60,0 km/h → 60,0 km/h | 20,00 Hz, 600 rpm → 600 rpm | 10,00 Hz, 2,00 ms → 2,00 ms | off | OK |

- Sem RPM, velocidade e injeção paradas aparecem como `no-signal`. Com RPM, aparecem como
  `no-pulses`. O RPM parado aparece sempre como `no-signal`. É o previsto no código.
- `rpm 0` também para a injeção, porque ela acompanha o RPM no simulador.
- `scenario manual` mantém os últimos valores, por isso repete os de `highway`.

## Comandos inválidos

Todos responderam `comando invalido; digite help` e mantiveram os sinais:

`rpm 8001`, `speed 221`, `inj 21`, `rpm -1`, `rpm abc`, `ill talvez`, `cut ill`,
`scenario x`, `foo`, `rpm 1 2`

## Cenários variáveis

Um ciclo completo de cada, comparado uma vez por segundo.

| Cenário | Leituras | Velocidade no S3 | RPM no S3 | Injeção no S3 | Maior diferença de RPM |
|---|---|---|---|---|---|
| `acceleration` | 21 | 3,4 a 100,0 km/h | 1666 a 4000 | 3,4 a 8,0 ms | 113 rpm |
| `deceleration` | 21 | 0,0 a 96,3 km/h | 800 a 2900 | 0,0 a 2,6 ms | 38 rpm |
| `city` | 41 | 0,0 a 45,0 km/h | 800 a 2411 | 0,0 a 5,0 ms | 36 rpm |

As leituras do C3 e do S3 não são simultâneas, então alguma diferença é esperada enquanto os
valores mudam. O corte de injeção em `deceleration` e `city` apareceu corretamente como `no-pulses`.

## Ponto de atenção

**Velocidade atrasada na saída e nas trocas de cenário.** Em 4 leituras o S3 ficou fora da
faixa esperada:

| Cenário | Leitura | C3 | S3 |
|---|---|---|---|
| `acceleration` | 2ª | 15,5 km/h | 3,4 km/h |
| `deceleration` | 1ª | 94,2 km/h | 3,3 km/h |
| `city` | 1ª | 2,1 km/h | 12,9 km/h |
| `city` | 3ª | 11,2 km/h | 3,5 km/h |

Causa provável, pela leitura do código: perto de 3 km/h há um pulso a cada 2 s. O C3 termina
o pulso em andamento antes de adotar a nova velocidade, e o S3 só atualiza quando chegam novos
pulsos. Na parada, o S3 leva até 2 s para mostrar zero. Nos valores fixos não houve erro.

## Combustível

- **Estabilidade:** 41 leituras em cerca de 40 s, com a bancada parada: 2,691 a 2,770 V, mediana de
  2,694 V, 44,5 a 45,4 L. A oscilação é de até 0,08 V, cerca de 1 L.
- **Curso completo:** ao girar o potenciômetro de ponta a ponta, a tela foi de 0 a 50 L.
  Conferido visualmente, sem registro da serial.

As leituras de combustível feitas durante o teste dos comandos foram descartadas, porque o
potenciômetro foi tocado.

## Tela e botões

Conferidos visualmente pelo operador:

- A tela acende e mostra a abertura ao apertar RST.
- Toque curto no botão direito avança a tela; no esquerdo, volta.
- Os toques longos funcionam.
- O toque simultâneo nos dois botões funciona.

## Conclusão

A bancada está funcionando, sem testes pendentes nesta lista:

- **Placas:** S3 e C3 gravados com a versão 0.2.0 e se comunicando.
- **Comandos do C3:** todos testados; os inválidos são recusados.
- **Tela, botões e combustível:** funcionando.

**Em aberto:** o atraso na velocidade ao sair do zero ou trocar de cenário. Não impede o uso da
bancada, mas deve ser investigado antes de qualquer uso no carro. Parte do atraso provavelmente
vem do simulador, então o primeiro passo é separar o que é do C3 e o que é do S3.

Esta montagem e esta calibração são só para bancada: **não ligar no carro**.
