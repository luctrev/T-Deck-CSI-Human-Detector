# Teste da tela do LilyGO T-Deck Plus

Use este teste com o bootloader e a tabela de partições da imagem combinada do radar `6cc047a` já instalados. Os dois arquivos neste diretório são imagens de aplicação.

1. Grave `t-deck-plus-lcd-test.bin` no endereço `0x10000`. Mantenha a opção de apagar toda a flash desativada.
2. Libere a porta no gravador. Abra o monitor serial a 115200 bit/s.
3. Solte a trackball. Pressione **RST**.
4. Observe a luz de fundo e as cores da tela por 20 segundos.
5. Anote as frequências nas linhas `[LCD TEST]` que correspondem às cores visíveis.

O teste mantém a luz de fundo ligada durante o envio. O programa envia branco, vermelho, verde e azul primeiro a 10 MHz e depois a 40 MHz. A sequência se repete.

| Resultado | Indicação |
| --- | --- |
| Cores visíveis nas duas frequências | O painel recebe dados pelo SPI direto. Investigue o caminho gráfico do radar. |
| Cores visíveis apenas a 10 MHz | O resultado depende da frequência. Investigue o SPI a 40 MHz. |
| Linhas `[LCD TEST]` no console e nenhuma cor | O teste executa. Verifique a luz de fundo, o painel e sua conexão. |

Para restaurar o radar, grave `t-deck-plus-csi-6cc047a-app.bin` no endereço `0x10000` com a opção de apagar toda a flash desativada.

## Compilação

No diretório deste teste, execute `pio run`.

A configuração do ST7789 segue a tabela do fabricante. [LilyGoLib](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/master/src/display/TDeckDisplayConfig.h)

## English summary

This test uses Arduino SPI to show four colors at 10 MHz and 40 MHz. Flash the application at `0x10000` with the radar bootloader and partition table in place.
