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
| Autonomia | Demora a acompanhar o consumo: requisito ainda não atendido |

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

## Autonomia

**Problema encontrado:** com o tanque em 10 L, a autonomia não batia com a média da tela. O cálculo é
refeito 10 vezes por segundo, mas usa o consumo **recente** (peso maior para os últimos 10 km), que
não aparece na tela. Zerar a viagem zera a média e mantém o consumo recente, de propósito.

Registros lidos da memória do S3, em um trânsito simulado de cerca de 4 km/L:

| Situação | Média da viagem | Consumo recente | Autonomia com 10 L |
|---|---|---|---|
| Viagem zerada pelo botão, 2 min depois | 4,20 km/L | 19,62 km/L | 196 km |
| Memória da viagem apagada, 1 min depois | 3,70 km/L | 3,70 km/L | 37 km |

O consumo recente estava alto por causa do modo `ref` do C3 (60 km/h, 600 rpm e 2 ms), que equivale a
62,5 km/L. Esse modo serve para conferir sinais, não para avaliar consumo.

### Tanque fixo e média variando

Simulação no PC com o código de cálculo do S3 (não é leitura da placa), com o tanque fixo em 10 L:

| Minuto | Cenário | Consumo no minuto | Média da viagem | Autonomia |
|---|---|---|---|---|
| 1 | trânsito | 4,0 km/L | 4,0 km/L | 40 km |
| 5 | trânsito | 3,8 km/L | 4,1 km/L | 41 km |
| 6 | cidade | 8,1 km/L | 4,9 km/L | 49 km |
| 10 | cidade | 8,1 km/L | 6,0 km/L | 61 km |
| 11 | estrada | 13,1 km/L | 7,4 km/L | 78 km |
| 15 | estrada | 13,1 km/L | 9,9 km/L | 110 km |
| 16 | trânsito, com a viagem zerada | 4,1 km/L | 4,1 km/L | 105 km |
| 30 | trânsito | 3,8 km/L | 4,1 km/L | 72 km |
| 75 | trânsito | 3,8 km/L | 4,1 km/L | 49 km |

A autonomia muda a cada minuto, mas demora a chegar ao valor certo. No trânsito, uma hora depois de
zerar a viagem, ela ainda mostrava 49 km em vez de cerca de 41 km.

### Requisito

**A autonomia deve se atualizar a cada minuto, acompanhando a média de consumo.** Ainda **não atendido**
no firmware 0.2.0. Sem mudança no código, o atraso também acontecerá no carro.

## Pontos fracos encontrados

1. **Autonomia lenta:** demora a acompanhar o consumo, porque dá mais peso aos últimos 10 km.
2. **Zerar a viagem não zera o consumo recente:** a média recomeça, mas a autonomia continua usando
   valores antigos, sem nenhum aviso na tela.
3. **Velocidade atrasada** ao sair do zero e nas trocas de cenário.
4. **Autonomia e consumo não aparecem na serial:** só dá para conferir pela tela ou lendo a memória.
5. **Falha da tela não é detectada:** o S3 só envia dados ao OLED. Com a tela apagada, a serial mostra
   tudo normal.
6. **Modo inicial do C3 irreal para consumo:** `ref` equivale a 62,5 km/L e distorce a média e a
   autonomia se ficar ligado.
7. **O C3 volta ao modo `ref` quando reinicia,** o que aconteceu ao abrir a porta serial.
8. **Não há cenário de trânsito no C3:** os usados aqui rodam pelo PC, com
   `scripts/simulate_traffic.py`, e param se o cabo for desligado.
9. **Combustível oscila cerca de 1 L** com a bancada parada, o que também mexe na autonomia.

## Melhorias a fazer

Sugestões ainda não implementadas, em ordem de prioridade:

| Prioridade | Melhoria | Resolve |
|---|---|---|
| 1 | Atualizar a autonomia na tela a cada minuto, usando o consumo dos últimos 2 a 3 km | 1 |
| 1 | Recomeçar o cálculo da autonomia ao zerar a viagem | 2 |
| 2 | Mostrar médias, consumo recente e autonomia na serial | 4 |
| 2 | Separar o atraso de velocidade do C3 e do S3 e corrigir | 3 |
| 3 | Criar no C3 os cenários de trânsito pesado e leve, com esticadas de 4 a 5 mil rpm | 8 |
| 3 | Iniciar o C3 em um modo com consumo realista, mantendo `ref` só para conferir sinais | 6, 7 |
| 3 | Suavizar mais a leitura de combustível | 9 |

- **Por que não usar só o último minuto:** parado em um semáforo longo, o consumo seria 0 km/L e a
  autonomia cairia a zero.
- **Falha da tela (5):** sem melhoria definida. O firmware não recebe resposta do OLED, então a
  conferência continua visual.
- **Antes do carro:** além dessas melhorias, faltam a calibração com medições reais e a placa final com
  proteção automotiva.

## Conclusão

A bancada está funcionando. Os dois principais pontos em aberto estão abaixo; a lista completa está em
"Pontos fracos encontrados" e "Melhorias a fazer".

- **Placas:** S3 e C3 gravados com a versão 0.2.0 e se comunicando.
- **Comandos do C3:** todos testados; os inválidos são recusados.
- **Tela, botões e combustível:** funcionando.

**Em aberto 1:** a autonomia deve acompanhar o consumo a cada minuto (ver a seção Autonomia).

**Em aberto 2:** o atraso na velocidade ao sair do zero ou trocar de cenário. Não impede o uso da
bancada, mas deve ser investigado antes de qualquer uso no carro. Parte do atraso provavelmente
vem do simulador, então o primeiro passo é separar o que é do C3 e o que é do S3.

Esta montagem e esta calibração são só para bancada: **não ligar no carro**.

---

# Versão 0.3.0: o que mudou por causa deste relatório

> Validada por testes no PC e gravada nas duas placas em 30/12/2026. **Testada só em parte na bancada**
> (ver "Conferência na bancada").
> Os resultados acima são da 0.2.0. A gravação das duas placas precisa ser feita junta.

| Ponto fraco | Situação na 0.3.0 |
|---|---|
| 1. Autonomia lenta | Refeita a cada minuto (ou ao mudar 2 L no tanque), com média recente de 2,5 km em vez de 10 km |
| 2. Zerar não zerava o consumo recente | Zerar a viagem recomeça também a autonomia; ela mostra `--` nos primeiros 100 m |
| 3. Velocidade atrasada | Corrigida no C3, que esperava o pulso antigo terminar. Resta no S3 o limite natural: abaixo de 3 km/h há menos de um pulso a cada 2 s |
| 4. Médias e autonomia fora da serial | Linhas `TRIP`, `CONS` e `RANGE` a cada segundo (-1 equivale a `--`) |
| 5. Falha da tela | Sem solução: o OLED não responde ao S3 |
| 6 e 7. C3 iniciava em `ref` | Inicia em `scenario highway`, cerca de 13 km/L |
| 8. Sem cenário de trânsito | `scenario light` (cerca de 7 km/L) e `scenario heavy` (cerca de 4 km/L) |
| 9. Combustível oscilando | Filtro mais lento; mudanças grandes continuam aparecendo na hora |

## Alerta de fio solto

A tela mostra **FALHA DE SINAL** com o nome da entrada, mesmo se estiver apagada. Qualquer botão
fecha o aviso; `! FALHA` continua no painel até o sinal voltar. Os quilômetros rodados sem
velocidade ou sem injetor ficam fora das médias.

| Fio | Detecção | Limite |
|---|---|---|
| Combustível | cerca de 1 s, sempre | O S3 testa o fio 3 vezes por segundo |
| Rotação | cerca de 1 s com o motor ligado | Com o motor desligado, silêncio é normal |
| Injetor | cerca de 1 s com o motor ligado | Depende de a linha ficar em nível alto em repouso |
| Velocidade | cerca de 0,5 s acima de uns 35 km/h | Mais devagar, só após 10 s acima de 2500 rpm: parece um carro parado |
| Iluminação, botões e tela | Não detecta | Um fio solto é igual a "desligado" |

Uma freada com as rodas travadas pode mostrar um aviso falso de velocidade. Ele some quando o
carro volta a andar.

## Conferência na bancada

Feita em 30/12/2026 com a 0.3.0 nas duas placas, tanque em 9,9 L e `scenario highway`, pela serial.
Interrompida a pedido do operador antes do fim.

| Sinal | Como foi testado | Alerta na serial | Voltou ao normal |
|---|---|---|---|
| Combustível | Fio real solto 2 vezes | `FUEL`; aviso também visto na tela | Sim, sozinho, nas 2 vezes |
| Velocidade | Simulado com `cut speed` | `SPD`, em cerca de 1 s | Sim, sozinho, em cerca de 1 s |
| Rotação | Simulado com `cut rpm` | `RPM`, em cerca de 2 s | Sim, sozinho, em cerca de 1 s |
| Injetor | Simulado com `cut inj` | `INJ`, em cerca de 2 s | Sim, sozinho, em cerca de 1 s |

- Cada falha apontou só o sinal certo, e os outros continuaram normais.
- `cut` deixa a linha em nível baixo, como o S3 vê um fio solto. Não testa o contato do fio.
- Sem falha provocada, nenhum alerta apareceu. O maior período contínuo foi de cerca de 2 min 30 s,
  menos que os 5 minutos previstos.
- Leituras em `highway`: 100 km/h, 2800 rpm, 3,40 ms, 13,1 km/L e 128 a 131 km de autonomia com
  9,9 L, de acordo com litros × média. Nenhum pulso perdido nem reinício inesperado.
- `scenario idle`: 800 rpm e 2,60 ms, sem alerta nos cerca de 10 s observados.

## Conferência que falta na bancada

Com `scenario highway` rodando há 1 minuto. Repor cada fio antes de soltar o próximo.
Mexer só nos fios de sinal, nunca nos de 3V3, 5V ou GND.

- [x] As duas placas iniciam com `v0.3.0`
- [ ] Nenhum alerta aparece por 5 minutos seguidos (interrompido)
- [ ] Soltar o fio de sinal da velocidade (S3 GPIO6): alerta `Velocidade` (só simulado com `cut`)
- [ ] Soltar o da rotação (GPIO7): alerta `Rotação` (só simulado com `cut`)
- [ ] Soltar o do injetor (GPIO15): alerta `Injetor` (só simulado com `cut`)
- [x] Soltar o do combustível (GPIO1): alerta `Boia`
- [ ] Recolocar cada fio: o alerta some sozinho (feito no combustível; nos outros, simulado)
- [ ] Girar o potenciômetro de ponta a ponta: nenhum alerta `Boia`
- [ ] `scenario deceleration`, `city`, `light` e `heavy`, 3 minutos cada: nenhum alerta
- [ ] Zerar a viagem em `heavy`: em 2 minutos, autonomia próxima de litros × média da tela

## Para a versão do carro

1. **Medir no carro** pulsos por km, pulsos por volta, vazão e tempo morto do injetor e a curva da
   boia. Sem isso, nenhum número vale.
2. **Placa de entrada** com proteção automotiva. Ela precisa manter a linha do injetor em nível
   alto em repouso e baixa com o fio solto; é isso que permite o alerta imediato.
3. **Rever os limites do alerta** com sinais reais. São escolhas de bancada.
4. **Salvar a viagem ao desligar a chave.** Hoje perde até 1 minuto.
5. **Mostrar os dados na multimídia** enquanto não houver caixa impressa em 3D. Ideia: o S3 cria um
   Wi-Fi próprio e serve uma página aberta no navegador da multimídia. Falta confirmar o modelo
   e se ela tem navegador. Nada disso está no firmware ainda.
