# TrabalhoSD — Controle de Servos via WiFi (Arduino Uno R4 WiFi)

Interface web 3D para configurar, mover e automatizar até 6 servos conectados a um Arduino Uno R4 WiFi, acessada pelo navegador do celular (ou computador) na mesma rede.

## Arquivos

- `firmware_servo_controler.ino` — sketch principal: WiFi, controle dos servos, servidor HTTP, motor de reprodução de caminhos/execuções, armazenamento em EEPROM.
- `webpage.h` — a interface (HTML/CSS/JS) embutida na flash do Arduino e servida por ele.

## Requisitos

- **Placa**: Arduino Uno R4 WiFi.
- **Arduino IDE** com o pacote de placas **"Arduino UNO R4 Boards"** instalado (Boards Manager).
- **Biblioteca ArduinoJson** (por Benoit Blanchon), instalada via Library Manager.
- 6 pinos PWM usados: 3, 5, 6, 9, 10, 11.

## Como usar

1. Abra `firmware_servo_controler.ino` no Arduino IDE (mantenha `webpage.h` na mesma pasta).
2. Selecione a placa **Arduino UNO R4 WiFi** e a porta correta, e grave o sketch (não precisa editar SSID/senha — veja "Configuração de WiFi" abaixo).
3. Abra o Serial Monitor (115200 baud) para acompanhar.
4. Se o Arduino não conseguir conectar em nenhuma rede salva, ele cria a rede **"ServoController-Setup"** (senha `config1234`). Conecte o celular nela, abra o IP mostrado (geralmente `192.168.4.1`) e configure sua rede real na tela que aparece.
5. Depois de conectado, no celular (mesma rede do Arduino), abra `http://<IP>` no Safari/Chrome.
6. Na página inicial, toque em **"Iniciar simulação"**.

## Funcionalidades

- **Simulação 3D**: cada servo configurado aparece como um modelo estilo micro servo MG90, numa fileira. Toque para selecionar, arraste para orbitar a câmera, use dois dedos para zoom/pan.
- **Controle do servo**: slider de posição (movimento instantâneo), campos de movimento absoluto/relativo com controle de velocidade, botão de retorno à posição inicial (0°). Todo campo numérico é um slider — toque no número para digitar um valor exato.
- **Configurar servos** (menu): nome, pino PWM, posição no espaço 3D (1–6), cor (paleta com swatches rápidos, barra de matiz e quadrado de saturação/tom) e limites de ângulo mínimo/máximo (protege servos com curso mecânico menor que 0–180°).
- **Configurar caminho** (menu): sequências reutilizáveis de posições e pausas, com botão "Capturar posição atual" (usa a posição do servo selecionado na simulação). Reprodução com repetição (nenhuma/repetir/ida-e-volta) e contagem de repetições ou infinito, escolhida no painel do servo.
- **Configurar execução de caminhos** (menu): para cada servo, monta uma sequência própria combinando vários caminhos e delays, com opção de repetir. Um botão de play na tela da simulação dispara as execuções de todos os servos ao mesmo tempo.
- **Exportar / Importar configuração** (menu): baixa/restaura um arquivo `.json` de backup com servos e caminhos.
- **Reconfigurar WiFi** (menu): apaga a rede salva e reinicia no modo de configuração (AP), sem precisar recompilar.
- **Modo simulação** (menu): move o modelo 3D sem mexer nos servos físicos.
- **Abrir arquivo** (menu): mostra o conteúdo bruto salvo na EEPROM do Arduino (servos e caminhos).
- **Manual** (menu): guia de uso dentro do próprio app, com link para este repositório.
- **Ícone próprio**: gerado por canvas no carregamento da página, usado ao "Adicionar à Tela de Início".

## Arquitetura

- O Arduino serve a interface e expõe uma API HTTP simples (`/status`, `/move`, `/configure`, `/servos`, `/paths`, `/play`, `/playExec`, `/stopPlayback`, `/wifiStatus`, `/wifiScan`, `/wifiSave`, `/wifiReset`).
- Servos, caminhos, execuções e a credencial WiFi ficam salvos na EEPROM emulada do Uno R4 — o Arduino é a fonte de verdade, não o navegador.
- A reprodução de caminhos/execuções roda **de forma nativa no Arduino** (máquina de estados baseada em `millis()`), sem depender de requisições HTTP repetidas — o WiFi só é usado para iniciar/parar a reprodução e para reportar a posição atual dos servos.
- No boot, o Arduino tenta conectar com a rede salva; se falhar, vira ele mesmo um roteador (modo AP) e serve a mesma interface pra você configurar a rede real, sem editar código.

## Avisos

- Alimente os servos com fonte externa 5V (não pelo pino 5V do Arduino) e una os GNDs entre a fonte e o Arduino.
- O modo de configuração de WiFi (AP + `NVIC_SystemReset()`) usa APIs padrão do `WiFiS3`/núcleo Renesas, mas não foi testado em hardware real nesta sessão — se o Arduino não criar a rede "ServoController-Setup" ou não reiniciar sozinho após salvar, sinalize para ajuste.
