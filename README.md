# Detector de movimento por Wi-Fi CSI

Este firmware usa informações do estado do canal Wi-Fi (CSI) para estimar movimento no ambiente. O ESP32-S3 mede variações de amplitude e fase dos sinais recebidos. Quando o valor de movimento ultrapassa o limiar, a interface indica um contato.

Os marcadores do radar são ilustrativos. A posição angular é simulada e o raio usa a intensidade do sinal recebido (RSSI). O sistema pode reagir a pessoas, animais e objetos em movimento. A detecção depende do tráfego Wi-Fi e da posição do dispositivo.

## Requisitos

| Placa | Ambiente PlatformIO | Tela |
| --- | --- | --- |
| LilyGO T-Deck Plus | `t-deck-plus-radar-csi` | ST7789 integrada de 320 × 240. A tela alterna entre radar, visualização 3D e painel de estado. |
| M5Stack Cardputer ADV | `cardputer-radar-csi` | Tela integrada para o painel de estado. Tela ILI9341 externa para o radar ou a visualização 3D. |

Use um cabo USB-C com suporte a dados e uma rede Wi-Fi de 2,4 GHz. A placa mede o CSI localmente. A tela externa é necessária somente para exibir o radar e a visualização 3D do Cardputer ADV.

## Instalação

### Compilar e gravar com PlatformIO

1. Instale o [PlatformIO](https://platformio.org/install/).
2. Abra um terminal no diretório deste repositório.
3. Conecte a placa ao computador com o cabo USB-C.
4. Execute o comando da sua placa.

T-Deck Plus

```sh
pio run -e t-deck-plus-radar-csi -t upload
```

Cardputer ADV

```sh
pio run -e cardputer-radar-csi -t upload
```

Para compilar sem gravar, remova `-t upload` do comando.

### Gravar um binário de uma versão publicada

1. Abra a página de [versões publicadas](https://github.com/luctrev/T-Deck-CSI-Human-Detector/releases).
2. Baixe o arquivo combinado da sua placa quando ele estiver disponível.
   - T-Deck Plus: `t-deck-plus-csi-<versão>.bin`.
   - Cardputer ADV: `cardputer-csi-<versão>.bin`.
3. Abra o [ESP Web Flasher](https://esptool.spacehuhn.com/) em um navegador compatível com Web Serial.
4. Selecione **Connect**.
5. Selecione a porta USB da placa.
6. Grave o arquivo combinado no endereço `0x0`.
7. Pressione **RST** para iniciar o firmware.

O arquivo `firmware.bin` do PlatformIO contém somente a aplicação. Use o arquivo combinado para gravar no endereço `0x0`.

### Se a porta USB do T-Deck Plus não aparecer

1. Desconecte o cabo USB-C.
2. Pressione e mantenha pressionado o centro da trackball (**BOOT**).
3. Conecte o cabo USB-C.
4. Solte a trackball.
5. Repita a gravação.
6. Pressione **RST** com a trackball solta.

[Guia de instalação da LilyGO](https://wiki.lilygo.cc/products/t-deck-series/t-deck-plus/quick-start)

## Configurar o Wi-Fi

1. Ligue a placa. O seletor de rede abre quando ainda não há uma rede salva.
2. Selecione a rede com as teclas de navegação da sua placa.
3. Confirme a seleção.
4. Se a rede for protegida, o seletor exibe **Digite a senha** e o nome da rede.
5. Digite a senha no teclado da placa. Pressione **Enter** para conectar.
6. Verifique o endereço IP no painel de estado.

O firmware salva as credenciais após uma conexão bem-sucedida. Para trocar de rede, abra **SETTINGS**. Selecione **WIFI NET**. Pressione uma das teclas de ajuste para abrir o seletor.

| Ação no seletor | T-Deck Plus | Cardputer ADV |
| --- | --- | --- |
| Mover para cima ou para baixo | `w` ou `x` | `;` ou `.` |
| Selecionar a rede ou confirmar a senha | **Enter** | **Enter** ou `/` |
| Apagar o último caractere | **Backspace** | **Backspace** |
| Cancelar | Pressione o centro da trackball | Tecla do acento grave (`` ` ``) |

Use **SYM** no T-Deck Plus para digitar os símbolos impressos no teclado. Use uma senha que o teclado da placa consiga digitar.

## Operação

| Ação | T-Deck Plus | Cardputer ADV |
| --- | --- | --- |
| Alternar visualização | `v` alterna entre radar, 3D e estado | `.` alterna entre radar e 3D na tela externa |
| Reduzir ou aumentar o limiar | `a` ou `d` | `,` ou `/` |
| Abrir ou salvar e fechar **SETTINGS** | `s` | Tecla do acento grave (`` ` ``) |
| Mover para cima ou para baixo no menu | `w` ou `x` | `;` ou `.` |
| Alterar o item selecionado no menu | `a` ou `d` | `,` ou `/` |

O limiar inicial do modo CSI é de 15%. Cada ajuste altera o valor em 5 pontos percentuais, entre 5% e 95%. O firmware calcula a referência do sinal automaticamente. Após detectar movimento, o indicador pode continuar ativo por cerca de 10 segundos.

- **PALETTE** altera as cores.
- **SCREEN** ajusta o brilho da tela integrada.
- **EXT PANEL** ajusta o brilho da imagem externa no Cardputer ADV.
- **WIFI NET** abre o seletor de rede.

O ícone de bateria do T-Deck Plus mostra uma estimativa baseada na tensão da bateria.

## Solução de problemas

| Condição | Ação |
| --- | --- |
| Tela preta após gravar o T-Deck Plus | Solte a trackball. Pressione **RST**. Se a tela continuar preta, abra o monitor serial a 115200 bit/s. Pressione **RST** e registre as primeiras linhas. |
| Nenhuma rede na lista | Verifique se o ponto de acesso transmite em 2,4 GHz. Pressione uma tecla para pesquisar novamente. |
| A conexão falha | Selecione **WIFI NET** e tente novamente. Confira a rede e a senha. |
| O indicador muda quando a placa se move | Coloque a placa sobre uma superfície estável. Repita a observação com a placa parada. |
| O radar indica contato com frequência em um ambiente estável | Aumente o limiar. Aguarde o indicador voltar a **CLEAR**. |
| O radar reage pouco ao movimento | Reduza o limiar. Mova-se novamente no ambiente. |

O T-Deck Plus exibe **T-Deck Plus: Starting Wi-Fi CSI** antes de configurar o Wi-Fi. A linha `[T-Deck Plus] LCD commands sent over SPI at 40 MHz` indica que o programa enviou os comandos de inicialização ao ST7789.

## Privacidade

Use o detector em ambientes onde você tem autorização. Sinais Wi-Fi podem atravessar algumas divisórias. Por isso, o movimento fora da área de interesse pode alterar o sinal medido.

## Referência técnica

- `platformio.ini` define os ambientes e as dependências.
- `src/radar_board.cpp` inicializa os periféricos de cada placa.
- `src/main.cpp` contém a aquisição de CSI e a interface.
- `include/radar_link.h` mantém o estado e o histórico de movimento.
- `include/ext_panel.h` configura a tela ILI9341 do Cardputer ADV.

Consulte [CLAUDE.md](CLAUDE.md) para ver a pinagem, a configuração de memória e a verificação em bancada. O texto em português aplica princípios de redação da ASD-STE100, como frases curtas, termos consistentes e instruções no imperativo. A ASD-STE100 define um vocabulário controlado para o inglês. [ASD-STE100](https://www.asd-ste100.org/about_STE.html)

## English summary

This ESP32-S3 firmware uses Wi-Fi Channel State Information (CSI) to estimate motion. The LilyGO T-Deck Plus uses its built-in ST7789 display and keyboard. Press **V** to change views and **S** to open settings. Build with `pio run -e t-deck-plus-radar-csi`. The M5Stack Cardputer ADV uses the `cardputer-radar-csi` environment.
