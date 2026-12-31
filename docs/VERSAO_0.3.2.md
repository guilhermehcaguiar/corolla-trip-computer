# Versão 0.3.2: tanque em 0 e falha da boia

- **Placa:** só o ESP32-S3. O C3 continua na 0.3.0.
- **Uso:** só bancada. Não ligar no carro.

## O que mudou

Na 0.3.1, levar o potenciômetro até 0 mostrava `Boia` na hora, com o fio ligado. Agora 0 L é uma
leitura normal, e **o motor é a prova**: sem combustível ele morre; se continua girando, a boia está
errada.

| Situação | Resultado |
|---|---|
| Marca 0 L e o motor para | Nenhum alerta: acabou o combustível |
| Marca 0 L e o motor gira por 10 minutos | Alerta `Boia`; combustível e autonomia mostram `--` |
| A leitura volta a passar de 1 L | O alerta some e a contagem recomeça |
| Fio da boia solto | Alerta `Boia` em cerca de 1 s, como antes |

- A contagem começa abaixo de 0,5 L, faz pausa com o motor desligado e recomeça do zero ao religar o S3.
- **Ponta de 50 L:** na calibração de bancada, o fim do curso do potenciômetro vale 50 L, sem alerta.
  Fora dela, tensão mais de 0,10 V além do tanque cheio continua sendo falha.

**Limite:** um curto na boia que pareça tanque vazio também só é avisado depois dos 10 minutos.

## Requisitos para a versão do carro

Ainda **não implementados**. Os 10 minutos servem só para a bancada: esse tempo gasta cerca de 0,3 L em
marcha lenta e 1,3 L na estrada, então não prova o mesmo nos dois casos. No carro, usar **litros
gastos**, que o S3 já calcula pelos injetores.

| Verificação | Quando alertar |
|---|---|
| 1. Fio solto ou curto | Em segundos, com a tensão fora da faixa que a boia real produz |
| 2. Marca 0 e o motor continua | Depois de gastar mais que a reserva medida, com folga |
| 3. Boia travada em qualquer nível | Depois de gastar bastante (cerca de 10 L, a definir) sem o marcador se mexer |

**Regras da contagem de litros:**
- ficar salva na memória, para não recomeçar ao desligar o carro;
- zerar ao abastecer;
- ignorar o balanço do combustível em curvas e ladeiras.

**Medir antes, no carro:**
- vazão e tempo morto dos injetores;
- litros que restam quando o marcador chega a 0;
- curva da boia em vários níveis, com as tensões de vazio e de cheio.

A verificação 1 muda a regra atual: na bancada, 0 V vale tanque vazio; no carro, deve ser defeito, se as
medições confirmarem que a boia nunca chega a 0 V. A verificação 3 não pode ser testada com o
potenciômetro parado, porque o simulador gasta combustível sem baixar o nível.

## Como testar

- [x] O S3 inicia com `v0.3.2`
- [ ] Girar o potenciômetro de ponta a ponta: 0 a 50 L, sem alerta `Boia`
- [ ] Em 0 L com o motor girando: nenhum alerta antes de 10 minutos, e `Boia` ao completar 10 (interrompido em 2 min
      27 s, sem alerta)
- [ ] Voltar para uns 10 L: o alerta some sozinho
- [ ] Em 0 L com `rpm 0`: nenhum alerta

## Resultados

**Data:** 31/12/2026. **Teste na bancada incompleto**, interrompido a pedido do operador.

- **Testes no PC:** 46 aprovados, 3 deles novos para esta regra. Eles simulam os 10 minutos, o motor
  parado por falta de combustível e as duas pontas do potenciômetro.
- **Gravação:** S3 gravado e verificado; iniciou com `v0.3.2 boot OK`.
- **0 L com o fio ligado e o motor girando:** 147 leituras em 2 min 27 s, todas `0.0 L ok`, sem alerta.
  Na 0.3.1, a mesma posição mostrava `Boia` na hora.
- **Não testado na placa:** o alerta aos 10 minutos, a volta para 10 L, a ponta de 50 L e 0 L com o
  motor desligado.

As placas foram retiradas da protoboard e os fios ficaram no lugar. Para continuar, recolocar as duas
na mesma posição e no mesmo sentido, com o USB desligado, e seguir a lista acima.
