# Conexões de Hardware — Digital Synth

## Raspberry Pi 3B+ — Pinos utilizados

| Pino físico | Função GPIO   | Conectado em                              |
|-------------|---------------|-------------------------------------------|
| Pino 1      | 3,3 V         | Trilha + protoboard (VCC encoders)        |
| Pino 3      | GPIO2 (SDA)   | LCD I2C — SDA                             |
| Pino 4      | 5 V           | LCD I2C — VCC                             |
| Pino 5      | GPIO3 (SCL)   | LCD I2C — SCL                             |
| Pino 6      | GND           | Trilha − protoboard (GND encoders + BTN) |
| Pino 9      | GND           | LCD I2C — GND                             |
| Pino 13     | GPIO27        | ENC0 CLK — Attack                         |
| Pino 18     | GPIO24        | ENC0 DT  — Attack                         |
| Pino 15     | GPIO22        | ENC1 CLK — Decay                          |
| Pino 16     | GPIO23        | ENC1 DT  — Decay                          |
| Pino 22     | GPIO25        | ENC2 CLK — Sustain                        |
| Pino 29     | GPIO5         | ENC2 DT  — Sustain                        |
| Pino 32     | GPIO12        | ENC3 CLK — Release                        |
| Pino 33     | GPIO13        | ENC3 DT  — Release                        |
| Pino 36     | GPIO16        | ENC4 CLK — Volume                         |
| Pino 37     | GPIO26        | ENC4 DT  — Volume                         |
| Pino 40     | GPIO21        | BTN — cicla Waveform                      |
| Jack 3,5mm  | Áudio         | Fone de ouvido                            |

---

## Botão Push Button — Waveform (x1)

Pull-up interno ativado via pigpio (sem resistor externo).
Lógica: HIGH em repouso, LOW ao pressionar.

| Botão | GPIO   | Pino físico | Função                                          |
|-------|--------|-------------|--------------------------------------------------|
| BTN1  | GPIO21 | Pino 40     | Cicla waveform: SINE → SQUARE → SAWTOOTH → TRIANGLE → SINE |

Conexão:
- Terminal A → GPIO21 (Pino 40)
- Terminal B → Trilha GND (Pino 6)

---

## Encoders KY-040 (x5)

Apenas CLK e DT são utilizados (SW não conectado).
Pull-up interno ativado via pigpio (sem resistores externos).

| Encoder | Parâmetro | CLK GPIO | CLK Pino | DT GPIO | DT Pino |
|---------|-----------|----------|----------|---------|---------|
| ENC0    | Attack    | GPIO27   | Pino 13  | GPIO24  | Pino 18 |
| ENC1    | Decay     | GPIO22   | Pino 15  | GPIO23  | Pino 16 |
| ENC2    | Sustain   | GPIO25   | Pino 22  | GPIO5   | Pino 29 |
| ENC3    | Release   | GPIO12   | Pino 32  | GPIO13  | Pino 33 |
| ENC4    | Volume    | GPIO16   | Pino 36  | GPIO26  | Pino 37 |

Conexão de cada KY-040:

```
KY-040          Protoboard / RPi
------          ----------------
GND  ─────────► Trilha GND (Pino 6)
 +   ─────────► Trilha 3,3V (Pino 1)
CLK  ─────────► GPIO do CLK (ver tabela)
DT   ─────────► GPIO do DT  (ver tabela)
SW   ─────────  (não conectar)
```

Faixas e passo de cada parâmetro:

| Parâmetro | Faixa          | Passo |
|-----------|----------------|-------|
| Attack    | 0,01s – 3,00s  | 0,05s |
| Decay     | 0,01s – 3,00s  | 0,05s |
| Sustain   | 0,00 – 1,00    | 0,05  |
| Release   | 0,01s – 3,00s  | 0,05s |
| Volume    | 0,00 – 1,00    | 0,05  |

---

## LCD 16x2 I2C (HD44780 + backpack PCF8574)

| Pino LCD | Conectado em        |
|----------|---------------------|
| GND      | RPi Pino 9 (GND)    |
| VCC      | RPi Pino 4 (5 V)    |
| SDA      | RPi Pino 3 (GPIO2)  |
| SCL      | RPi Pino 5 (GPIO3)  |

- Endereço I2C: 0x27
- Barramento: I2C1

Layout do display:

```
+----------------+
|Wave: SAWTOOTH  |  <- waveform ativa (sempre visível)
|Attack: 0.10s   |  <- parâmetro do último encoder girado + valor
+----------------+
```

- Linha 1: atualiza ao pressionar o botão de waveform ou ao receber mudança do frontend
- Linha 2: atualiza ao girar qualquer encoder ou ao receber mudança do frontend

---

## Áudio

Saída pelo jack 3,5 mm do Raspberry Pi diretamente para fone de ouvido.

---

## Alimentação — Resumo

| Tensão | Fonte        | Alimenta                          |
|--------|--------------|-----------------------------------|
| 5 V    | RPi Pino 4   | LCD I2C                           |
| 3,3 V  | RPi Pino 1   | Todos os KY-040 (VCC)             |
| GND    | RPi Pino 6   | Todos os KY-040 + botão waveform  |
| GND    | RPi Pino 9   | LCD I2C                           |
