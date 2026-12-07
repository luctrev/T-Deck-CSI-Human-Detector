# Referência de desenvolvimento do radar Wi-Fi CSI

## Arquitetura

O firmware se conecta a uma rede Wi-Fi de 2,4 GHz no modo estação. O callback do ESP32-S3 recebe as amostras de CSI e calcula a variação de amplitude e fase. O laço principal lê o valor de movimento, aplica o limiar e atualiza `RadarLink` em intervalos de aproximadamente 66 ms. O histórico retém 240 amostras.

Os dois ambientes de produção usam `RADAR_CSI=1` e `RADAR_FAKE=0`. O código de `RadarLink` também pode ler quadros de uma UART. No modo CSI, o laço principal injeta os quadros localmente. O projeto dispensa um módulo sensor separado.

O valor de movimento tem escala de 0 a 1. A indicação de contato persiste por aproximadamente 10 segundos após a última detecção. O radar usa o RSSI para distribuir os marcadores no raio da tela. O ângulo representa uma posição simulada.

## Configuração de compilação

| Parâmetro | T-Deck Plus | Cardputer ADV |
| --- | --- | --- |
| Ambiente | `t-deck-plus-radar-csi` | `cardputer-radar-csi` |
| Plataforma | `espressif32@6.12.0` | `espressif32@6.12.0` |
| Framework | Arduino | Arduino |
| Flash | 16 MB, QIO | 8 MB, QIO |
| PSRAM | 8 MB, OPI | Indisponível |
| Partições | `default_16MB.csv` do Arduino-ESP32 | `partitions.csv` do repositório |
| Biblioteca gráfica | M5GFX | M5Unified, M5Cardputer e M5GFX |

A definição base do T-Deck Plus no PlatformIO é `esp32-s3-devkitc-1`. O ambiente ajusta o tamanho da flash, o tipo de memória e a tabela de partições. `src/radar_board.cpp` configura os periféricos da placa. Os dois ambientes usam `Serial` por USB CDC a 115200 bit/s.

## Pinagem do LilyGO T-Deck Plus

| Função | GPIO ou endereço |
| --- | --- |
| Habilitação da alimentação dos periféricos | GPIO10 |
| SPI da tela, do microSD e do LoRa | SCK 40, MOSI 41, MISO 38 |
| Seleção da tela ST7789 e comando ou dados | CS 12, DC 11 |
| Seleção do microSD | CS 39 |
| Seleção do rádio LoRa | CS 9 |
| Controle da luz de fundo | GPIO42 |
| Barramento do teclado | SDA 18, SCL 8, endereço I²C 0x55 |
| Centro da trackball e pino BOOT | GPIO0 |
| Medição da tensão da bateria | GPIO4 |

A inicialização ativa a alimentação dos periféricos. Antes de usar o SPI, ela coloca os três sinais CS em nível alto. A sequência do ST7789 usa os parâmetros de alimentação e gama publicados pela LilyGO. O controle da luz de fundo usa pulsos no GPIO42 e 16 níveis. O código lê o teclado em modo caractere. Ao ligar a placa para executar o firmware, mantenha a trackball solta.

A tela integrada exibe uma visualização por vez. O menu e o seletor Wi-Fi têm prioridade sobre o radar. O buffer de estado tem 320 × 240 pixels. O buffer das visualizações radar e 3D tem 240 × 180 pixels. O M5GFX amplia a imagem no buffer de estado. O Arduino SPI envia os pixels RGB565 do buffer de estado ao ST7789 a 40 MHz.

[Pinagem e exemplos da LilyGO](https://github.com/Xinyuan-LilyGO/T-Deck) · [Documentação do T-Deck Plus](https://wiki.lilygo.cc/products/t-deck-series/t-deck-plus/)

## Pinagem da tela externa do Cardputer ADV

Use um módulo ILI9341 de 320 × 240 pixels. Consulte a especificação do módulo para ligar a alimentação e a luz de fundo.

| Sinal da tela | GPIO |
| --- | --- |
| CS | 5 |
| RST | 3 |
| DC | 6 |
| MOSI | 14 |
| SCK | 40 |

O firmware usa `SPI2_HOST` a 27 MHz para o ILI9341. A tela integrada tem um buffer de 240 × 135 pixels. O radar usa um buffer de 240 × 180 pixels e amplia a imagem para a tela externa. A configuração evita um segundo buffer de 320 × 240 pixels na RAM interna.

## Verificação em bancada

1. Compile o ambiente de cada placa.

   ```sh
   pio run -e cardputer-radar-csi -e t-deck-plus-radar-csi
   ```

2. Grave o firmware do T-Deck Plus.
3. Use **Enter** para escolher uma rede de 2,4 GHz e confirmar a senha.
4. Confirme que o painel de estado mostra o endereço IP.
5. Reinicie a placa. Verifique se a conexão usa as credenciais salvas.
6. Pressione `v` três vezes. Confirme a sequência radar, 3D, estado e radar.
7. Abra **SETTINGS** com `s`. Ajuste **SCREEN**. Verifique a mudança na luz de fundo.
8. Abra **WIFI NET**. Pressione o centro da trackball. Confirme que a placa volta à rede salva.
9. Mantenha a placa parada. Mova-se no ambiente e observe o histórico. Altere o limiar com `a` ou `d` e verifique o novo valor no painel de estado.
10. No Cardputer ADV, verifique o painel de estado na tela integrada e a troca entre radar e 3D no ILI9341.

A compilação verifica a configuração das dependências e a geração dos binários. Use o ensaio em bancada para verificar os periféricos e o comportamento da detecção.

## Melhorias planejadas

- Adicionar calibração manual com indicação de progresso.
- Avaliar um sistema com duas antenas para estimar a direção de um contato.
- Registrar eventos de presença com opção de armazenamento em microSD.
