# Relatório de atualização: Corolla Trip Computer

- **Período:** 30/12/2026 até a madrugada de 31/12/2026
- **Fase:** bancada encerrada, com pendências registradas. Próxima fase: medições no carro
- **Repositório:** https://github.com/guilhermehcaguiar/corolla-trip-computer
- **Versão final da bancada:** ESP32-S3 na 0.3.2, ESP32-C3 na 0.3.0

> **Para quem for atualizar o Notion:** registrar como concluído só o que está em "Concluído". Os itens de
> "Pendências" continuam abertos, mesmo com a bancada desmontada. Nada foi testado no carro.

## Resumo

Em um dia, a bancada foi montada, testada, corrigida e encerrada. O computador de bordo leu velocidade,
rotação, injetor, iluminação e combustível simulados, calculou consumo e autonomia, mostrou tudo na tela
e passou a avisar quando um sinal se perde.

Os testes foram satisfatórios para o operador. Alguns foram encurtados ou interrompidos, e a regra nova da
0.3.2 (alerta da boia após 10 minutos) não foi vista até o fim na placa.

## Situação atual

| Item | Situação |
|---|---|
| Montagem da bancada | Concluída e testada |
| Placas e tela | Retiradas da protoboard e guardadas |
| Fios e demais componentes | Mantidos na protoboard |
| Firmware do S3 e do C3 | Funcionando na bancada, só com calibração de bancada |
| Medições no carro | Não iniciadas |
| Placa final com proteção automotiva | Não iniciada |
| Exibição na multimídia | Ideia registrada, nada programado |

## Concluído

1. **Montagem:** duas protoboards BB-01, uma para o S3 com a tela, botões e potenciômetro, outra para o C3,
   que simula os sinais do carro.
2. **Guia visual de montagem** no navegador, com a ligação fio a fio.
3. **KiCad PROTO_V1** incluído no repositório.
4. **Firmware das duas placas**, com as telas aprovadas nos mockups.
5. **Gravação sem compilar:** arquivos prontos em `firmware/release`, com instruções para Linux e Windows.
6. **Alerta de fio solto** na tela.
7. **Autonomia mais rápida,** acompanhando o consumo da viagem.
8. **Resumo da última viagem** ao ligar.
9. **Distinção entre carro parado e falha da velocidade.**

## Versões do dia

| Versão | Placas | O que trouxe |
|---|---|---|
| 0.2.0 | S3 e C3 | Primeira versão completa de bancada: sinais, cálculos, telas, botões, memória da viagem e simulador |
| 0.3.0 | S3 e C3 | Alerta de fio solto; autonomia refeita a cada minuto; zerar a viagem recomeça a autonomia; combustível mais estável; médias na serial; cenários de trânsito no C3 |
| 0.3.1 | S3 | Resumo da última viagem; carro parado deixa de aparecer como falha; freio-motor como prova de movimento |
| 0.3.2 | S3 | Tanque em 0 L é leitura normal; vira falha se o motor girar por 10 minutos |

## Relatórios de teste

### Teste 1: versão 0.2.0 na bancada

**Resultado: aprovado, com melhorias pedidas.**

| Teste | Resultado |
|---|---|
| Comandos fixos do simulador | 28 de 28 |
| Comandos inválidos recusados | 10 de 10 |
| Pulsos perdidos | 0 |
| Velocidade, rotação e injetor | Leitura igual à do simulador em valores fixos |
| Combustível | 0 a 50 L; oscilava cerca de 1 L parado |
| Tela, botões e memória da viagem | Funcionando |

Problemas encontrados: autonomia lenta para acompanhar o consumo, velocidade atrasada ao sair do zero e
médias ausentes na serial.

### Teste 2: versão 0.3.0 na bancada

**Resultado: alertas aprovados; testes longos interrompidos.**

| Sinal | Como foi testado | Alerta | Voltou sozinho |
|---|---|---|---|
| Combustível | Fio real solto, 2 vezes | Apareceu | Sim |
| Velocidade | Simulado com `cut speed` | Cerca de 1 s | Sim |
| Rotação | Simulado com `cut rpm` | Cerca de 2 s | Sim |
| Injetor | Simulado com `cut inj` | Cerca de 2 s | Sim |

### Teste 3: versão 0.3.1 na bancada

**Resultado: aprovado, menos o potenciômetro na ponta de 0 L.**

| Grupo | Resultado |
|---|---|
| Parado 3 minutos em marcha lenta | Sem alerta; Diagnóstico mostrou `Entradas ok` |
| Perda da velocidade a 100 km/h | Alerta em 1 a 2 s |
| Perda da velocidade parado e depois em freio-motor | Sem alerta parado; alerta em cerca de 4 s no freio-motor |
| Resumo da viagem e botões | Todos os casos passaram |
| Memória | Salvou 11,71 km e voltou com 11,71 km |
| Autonomia após zerar, em trânsito pesado | 46 km aos 2 minutos, para 45 km de litros × média |
| Cenários, de 23 s a cerca de 2 min cada | Nenhum alerta falso, pulso perdido ou reinício inesperado |
| Potenciômetro em 0 L | **Falhou:** mostrou `Boia` com o fio ligado. Corrigido na 0.3.2 |

### Teste 4: versão 0.3.2 na bancada

**Resultado: parcial, interrompido pelo operador.**

- Iniciou com `v0.3.2`.
- 0 L com o motor girando: 147 leituras em 2 min 27 s, sem alerta falso. A falha da 0.3.1 não se repetiu.
- Não testados na placa: o alerta aos 10 minutos, a volta para 10 L, a ponta de 50 L e 0 L com o motor
  desligado.

### Teste 5: testes automáticos no computador

**Resultado: aprovado.** Repetidos em 31/12/2026 com o código final: 55 de 55, sendo 46 do S3 e 9 do C3.
O firmware do S3 também compilou sem erros. Eles simulam os pulsos e incluem as regras que faltaram na
placa, mas não substituem o teste físico.

## Problemas resolvidos na montagem

| Problema | Causa | Solução |
|---|---|---|
| Tela apagada | S3 mal encaixado na protoboard | Encaixar até o fundo |
| Injetor marcando 0,0 ms | Um resistor encostava no outro | Afastar os dois |
| Autonomia de 1903 km | Quilômetros contados sem sinal do injetor | Quilômetros sem velocidade ou injetor agora ficam fora da média |
| Números da protoboard diferentes do guia | A protoboard tem duas linhas antes do número 1 | Seguir o nome do pino |

## Pendências

### Não conferido na bancada

- [ ] 0.3.2: os quatro itens não testados na placa (Teste 4)
- [ ] `highway` por 5 minutos e demais cenários por 3 minutos, sem alerta falso
- [ ] Soltar de verdade os fios de velocidade, rotação e injetor (só foram simulados)
- [ ] Picos isolados de 3,19 V no combustível ao girar o potenciômetro; possível mau contato, não confirmado

### Melhorias de firmware

- [ ] Atualizar a autonomia mais vezes no primeiro minuto após zerar a viagem
- [ ] Trocar a regra dos 10 minutos por litros gastos, salvos na memória
- [ ] Detectar boia travada em qualquer nível
- [ ] Salvar a viagem ao desligar a chave; hoje pode perder até 1 minuto

### Limites conhecidos do alerta

- Fio de velocidade solto com o carro parado ou devagar só é percebido depois que ele anda.
- Fios de iluminação, botões e tela não podem ser verificados.
- Rotação e injetor só são verificados com o motor ligado.

## Próximos passos para o carro

Etapas detalhadas e situação de cada uma: `docs/PASSO_A_PASSO.md`. Ferramenta disponível: só multímetro.

1. Medir no carro: pulsos por km, pulsos por volta, vazão e tempo morto dos injetores, curva da boia e
   litros restantes quando o marcador chega a 0.
2. Medir a forma e a tensão de cada sinal antes de projetar a entrada.
3. Projetar a placa com proteção automotiva. A linha do injetor precisa ficar em nível alto em repouso,
   para o alerta de fio solto funcionar.
4. Criar a calibração do carro e rever todos os limites de alerta.
5. Exibir os dados na multimídia, talvez pelo Wi-Fi do ESP32, enquanto não houver impressora 3D para a
   caixa. Falta confirmar o modelo da multimídia e se ela tem navegador.

**A montagem de protoboard e a calibração atual nunca devem ser ligadas ao carro.**

## Decisões registradas

- A bancada vem antes de qualquer trabalho na multimídia.
- Enquanto não houver impressora 3D, os dados devem ir para a multimídia do carro.
- A versão do carro deve mostrar na tela, na hora, quando um fio se soltar.
- Sem pulsos de velocidade, o carro é considerado parado até algo provar que está andando.
- A viagem continua somando ao religar, a menos que seja zerada.

## Documentos de origem

- `docs/BENCH_TEST_RESULTS.md`: testes da 0.2.0 e da 0.3.0
- `docs/VERSAO_0.3.1.md` e `docs/VERSAO_0.3.2.md`: mudanças e testes
- `docs/BUILD_AND_FLASH.md`: compilação e comandos do simulador
- `firmware/release/README.md`: gravação das placas
- `hardware/mockups/oled/todas.png`: todas as telas
