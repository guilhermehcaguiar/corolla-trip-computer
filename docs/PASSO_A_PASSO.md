# Passo a passo do projeto: Corolla Trip Computer

- **Atualizado em:** 31/12/2026
- **Etapa atual:** 2, medições no carro (ainda não iniciada)
- **Próxima ação:** foto do multímetro, para montar o roteiro com as posições do seletor

> **Para quem for atualizar o Notion:** usar uma página ou cartão por etapa, com a situação indicada aqui.
> Só a etapa 1 terminou, e com pendências. Resultados e testes estão em `docs/RELATORIO_2026-12-31.md`.

## Visão geral

| Etapa | Situação | Depende de |
|---|---|---|
| 1. Bancada | Encerrada, com pendências | – |
| 2. Medições no carro com multímetro | A fazer (atual) | Identificar os fios |
| 3. Circuito de entrada protegido | A fazer | Etapa 2 |
| 4. Medição dos pulsos com o ESP32 | A fazer | Etapa 3 |
| 5. Calibração e firmware do carro | A fazer | Etapas 2 e 4 |
| 6. Exibição na multimídia | A fazer, em estudo | Modelo da multimídia |
| 7. Placa final e instalação | A fazer | Etapas 3 a 6 |
| 8. Validação rodando | A fazer | Etapa 7 |

## 1. Bancada

- [x] Montar, gravar e testar as duas placas
- [x] Alerta de fio solto, autonomia mais rápida e resumo da última viagem
- [x] Guardar placas e tela, mantendo os fios na protoboard
- [ ] Terminar os testes incompletos da 0.3.2 (lista no relatório); não impede a etapa 2

## 2. Medições no carro com multímetro

**Ferramenta disponível:** só multímetro. Sem osciloscópio nem analisador lógico.

- [ ] Enviar foto do multímetro e confirmar se ele mede Hz
- [ ] Identificar cada fio por esquema elétrico e medição. Nenhuma cor ou pino está confirmado
- [ ] Alimentação: tensão com a chave desligada, ligada e com o motor ligado
- [ ] Iluminação: tensão com o farol desligado e ligado
- [ ] Boia: tensão em vários níveis, anotada a cada abastecimento, incluindo vazio e cheio
- [ ] Tensão de repouso de velocidade, rotação e injetor, com o carro parado
- [ ] Se o multímetro medir Hz: frequência da rotação em marcha lenta
- [ ] Registrar tudo em uma tabela no repositório

| O multímetro resolve | O multímetro não resolve |
|---|---|
| Alimentação, iluminação, curva da boia e tensões de repouso | Tempo de abertura do injetor e formato dos sinais |
| Pulsos por km e por volta, em parte | Picos rápidos de tensão |

### Segurança

- Não ligar o ESP32 nem a protoboard ao carro.
- Medir tensão em V DC, com o fio vermelho na entrada V, nunca na de corrente (A).
- Medir resistência só com o circuito sem energia.
- Não encostar em conectores amarelos, que costumam ser do airbag.
- Não furar nem cortar fios; encostar a ponta por trás do conector.
- Não medir dirigindo.

## 3. Circuito de entrada protegido

- [ ] Definir a proteção de cada sinal a partir das tensões medidas
- [ ] Manter a linha do injetor em nível alto em repouso, para o alerta de fio solto funcionar
- [ ] Conferir o formato dos sinais com osciloscópio; opção: oficina de elétrica automotiva
- [ ] Testar o circuito na bancada antes de ir ao carro

## 4. Medição dos pulsos com o ESP32

Só depois da etapa 3. O ESP32 já conta pulsos e tempos, e completa o que o multímetro não mede.

- [ ] Pulsos por km
- [ ] Pulsos por volta do motor
- [ ] Tempo de abertura dos injetores
- [ ] Vazão e tempo morto dos injetores: definir como obter

## 5. Calibração e firmware do carro

- [ ] Criar a calibração do carro, separada da de bancada
- [ ] Rever os limites do alerta com sinais reais
- [ ] Boia: trocar a regra dos 10 minutos por litros gastos e detectar boia travada
- [ ] Salvar a viagem ao desligar a chave
- [ ] Atualizar a autonomia mais vezes no primeiro minuto após zerar

## 6. Exibição na multimídia

Solução enquanto não houver impressora 3D para a caixa da tela.

- [ ] Informar o modelo da multimídia e se ela tem navegador
- [ ] Confirmar se ela aceita o Wi-Fi do próprio ESP32
- [ ] Fazer um protótipo da página com dados simulados
- [ ] Levar o alerta de fio solto para essa página

## 7. Placa final e instalação

- [ ] Fonte e entradas com proteção automotiva
- [ ] Testar a placa na bancada com o simulador
- [ ] Definir conector, chicote e local, sem cortar a fiação original

## 8. Validação rodando

- [ ] Comparar velocidade com GPS e distância com um percurso conhecido
- [ ] Comparar consumo calculado com abastecimentos reais
- [ ] Conferir autonomia, alertas e memória em uso normal, com um passageiro anotando

## Informações que faltam do dono do projeto

1. Foto do multímetro, com o seletor e as entradas visíveis.
2. Modelo da multimídia e se ela tem navegador.
