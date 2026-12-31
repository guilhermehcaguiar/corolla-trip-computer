# Gravar as placas sem compilar

Firmwares da bancada: S3 na versão 0.3.2 e C3 na 0.3.0. Só para a protoboard; não ligar no carro.

**Já está com a 0.3.0 ou a 0.3.1? Grave só o S3.** Vindo da 0.2.0, grave as duas placas: o sinal do injetor mudou na 0.3.0. Com versões misturadas, o
consumo sai errado. A viagem salva pela 0.2.0 é descartada.

## No notebook (Linux)

Nesta pasta, com as duas placas ligadas (S3 em `/dev/ttyUSB0`, C3 em `/dev/ttyACM0`):

```sh
python -m venv .venv && .venv/bin/pip install esptool==5.7.0   # só na primeira vez
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash \
  0x0 s3/bootloader.bin 0x8000 s3/partitions.bin 0x10000 s3/firmware.bin
.venv/bin/python -m esptool --chip esp32c3 --port /dev/ttyACM0 --baud 460800 write-flash \
  0x0 c3/bootloader.bin 0x8000 c3/partitions.bin 0x10000 c3/firmware.bin
```

## No notebook (Windows)

1. Instale o [Git](https://git-scm.com/download/win) e o
   [Python](https://www.python.org/downloads/) (marque **Add python.exe to PATH**).
2. No PowerShell:

```powershell
git clone https://github.com/guilhermehcaguiar/corolla-trip-computer.git
cd corolla-trip-computer\firmware\release
```

3. Com as placas soltas da protoboard, conecte **só o ESP32-S3**, na USB marcada
   UART ou COM, e grave:

```powershell
powershell -ExecutionPolicy Bypass -File .\gravar.ps1 s3
```

4. Desconecte o S3, conecte **só o ESP32-C3** e grave:

```powershell
powershell -ExecutionPolicy Bypass -File .\gravar.ps1 c3
```

O script recusa a gravação se a placa conectada não for a escolhida.

## Conferir

Acrescente `-Monitor` ao comando da placa. Para sair, `Ctrl+]`.

- S3: aperte RST. Aparece `corolla-trip-computer v0.3.2 boot OK`.
- C3: digite `help` e tecle Enter. Aparece a lista de comandos.

Com as duas placas ligadas, informe a porta: `-Porta COM5`.

## Se não funcionar

- **Nenhuma placa encontrada:** troque o cabo (alguns só carregam). No S3, pode faltar
  o driver do conversor USB: CH343 ou CP210x, conforme o chip da placa.
- **Não gravou:** segure BOOT, toque RST, solte BOOT e repita.

Para alterar o código, é preciso compilar: `docs/BUILD_AND_FLASH.md`. Depois de compilar,
copie `bootloader.bin`, `partitions.bin` e `firmware.bin` de `.pio/build/<env>/` para cá.
