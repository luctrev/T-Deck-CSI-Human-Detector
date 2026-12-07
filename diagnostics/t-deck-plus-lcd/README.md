# Teste da tela do LilyGO T-Deck Plus

Use a imagem combinada `t-deck-plus-lcd-test-0x0.bin`. O arquivo contém o bootloader, a tabela de partições, os dados de seleção OTA e a aplicação de teste.

1. Conecte o T-Deck Plus ao computador por USB.
2. Pressione o centro da trackball e mantenha-o pressionado. Pressione e solte **RST**. Solte a trackball.
3. Grave `t-deck-plus-lcd-test-0x0.bin` no endereço `0x0`. Mantenha a opção de apagar toda a flash desativada.
4. Libere a porta no gravador. Abra o monitor serial a 115200 bit/s.
5. Solte a trackball. Pressione **RST**.
6. Observe a tela por 20 segundos. Anote as frequências nas linhas `[LCD TEST]` que correspondem às cores visíveis.

O programa envia branco, vermelho, verde e azul primeiro a 10 MHz e depois a 40 MHz. A sequência se repete.

| Resultado | Indicação |
| --- | --- |
| Cores visíveis nas duas frequências | O painel recebe dados pelo SPI direto. Investigue o caminho gráfico do radar. |
| Cores visíveis apenas a 10 MHz | O resultado depende da frequência. Investigue o SPI a 40 MHz. |
| Linhas `[LCD TEST]` no console e nenhuma cor | O teste executa. Verifique a luz de fundo, o painel e sua conexão. |
| A ROM mostra `entry 0x40377084` logo após ligar | A ROM leu a aplicação no endereço do bootloader. Grave a imagem combinada em `0x0`. |

Para restaurar o radar, grave a imagem combinada do radar `6cc047a` em `0x0`. [Baixar a imagem do radar](https://raw.githubusercontent.com/luctrev/T-Deck-CSI-Human-Detector/b31a98f6f81d5ea7a7ba366c1d615f7652eb7de7/firmware/t-deck-plus-csi-6cc047a.bin)

## Compilação

No diretório deste teste, execute `pio run` para gerar os componentes. Use o `esptool merge_bin` para combinar o bootloader em `0x0`, as partições em `0x8000`, o `boot_app0.bin` em `0xe000` e a aplicação em `0x10000`.

A configuração do ST7789 segue a tabela do fabricante. [LilyGoLib](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/master/src/display/TDeckDisplayConfig.h)

## English summary

This test uses Arduino SPI to show four colors at 10 MHz and 40 MHz. Flash the merged image at `0x0`.
