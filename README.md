# Twister S3 · V16 de bancada

Firmware para ESP32-S3 N16R8, painel ST7789 SPI 240 × 280 e GY-521 conforme os arquivos Twister-V12. O ESP cria um portal local. Nenhum serviço externo, aplicativo ou internet é necessário.

## Primeira conexão

1. Com a placa alimentada por USB, leia o QR Wi-Fi da tela. A rede começa por **Twister-**. A senha exclusiva aparece na parte inferior. B3 mostra os dados em tamanho maior enquanto a placa está sem rede.
2. Mantenha o celular conectado mesmo se o sistema indicar falta de internet. Abra [192.168.4.1](http://192.168.4.1/) se o portal não abrir sozinho. O navegador completo do celular é preferível para exportar arquivos.
3. Em **Wi-Fi**, toque em **Buscar redes** ou marque **Rede oculta ou inserir nome**. Informe a senha da rede de 2,4 GHz. Para rede aberta, deixe a senha vazia. Toque em **Conectar à rede**. O ponto de acesso do ESP continua disponível. O rádio pode mudar de canal e o celular pode precisar reconectar.
4. Após obter um IP, o ESP salva a rede e permanece na tela atual. Em caso de erro, tente novamente pelo ponto de acesso. O último cadastro bem-sucedido é preservado. Para removê-lo, use **Esquecer rede** no ponto de acesso do ESP.
5. Para usar o portal pela rede de casa, conecte o celular à mesma rede do ESP. Segure B3 para ver o QR inicial, solte e dê um toque curto em B3. Leia o novo QR **Portal / LAN**. Ele contém o IP e a chave de acesso. Se a rede isolar os clientes ou o IP mudar, volte ao ponto de acesso ou leia o QR atualizado.

O AP e o acesso LAN usam chaves geradas no próprio ESP. Quem tiver o QR pode controlar o painel. A configuração de Wi-Fi é exclusiva do AP. O portal usa HTTP local e a rede salva fica em NVS sem criptografia adicional. Use redes confiáveis e não publique os QR. A senha da rede informada não é devolvida pela API. A placa não compartilha a internet.

## Comandos

| Controle | Ação |
|---|---|
| B1 · IO42 | Primeiro toque reproduz o efeito salvo. Cada novo toque passa para o próximo |
| B2 · IO41 | Percorre QR Wi-Fi, instrumentos, calibração, orientação e portal |
| B3 · IO40 | Confirma a ação exibida, alterna os QR ou sai do efeito e volta à tela anterior |
| B3 por 0,8 s | Volta ao QR inicial |
| Tela no portal | Salva um dos seis efeitos para o próximo B1. Mostra o FPS e permite escolher rotação automática ou ângulo fixo |
| Painel no portal | Exibe setas, contadores, acelerômetro, giroscópio e calibração |

Na operação normal, as telas só avançam pelos botões físicos. Cada efeito fica em loop até outro toque. B3 na tela de instrumentos reproduz o efeito escolhido. Mudar a orientação preserva a página e o efeito exibido.

## Animações e FPS · V16

B1 percorre **Redline → Órbita → Horizonte → Líquido → Túnel → Radar** e volta a Redline. Para ir direto à água, selecione **Tela → Líquido** no portal e aperte **B1**. O efeito em execução pode ser diferente do salvo para o próximo toque.

Em **Líquido**, a tela fica no ângulo de entrada. O sensor controla 90 partículas de água que se juntam, se separam e colidem com a borda. Incline a base com a tela em pé para ver as gotas caírem para o lado mais baixo. Com a tela deitada para cima, faça um giro curto. O giroscópio estima a mudança de direção nesse plano e pode acumular desvio. Incline a base novamente para recuperar a referência da gravidade.

Durante o efeito, os controles de orientação e alinhamento do portal ficam bloqueados. Ao trocar de efeito ou sair, o firmware retoma o modo anterior, automático ou fixo. Nenhuma preferência de rotação é alterada. Sem o MPU-6050, o LCD indica **SEM IMU** e as gotas deixam de responder ao movimento da placa.

O LCD e a aba **Tela** mostram a taxa de quadros enviados pelo firmware, atualizada a cada segundo. A meta é 60 fps. Wi-Fi, troca de orientação e outras tarefas podem reduzir a taxa. O SPI não confirma o que o vidro exibiu. Líquido usa 128 × 128 pixels e os demais efeitos usam até 192 × 108. Todos compartilham o mesmo buffer RGB565. Líquido guarda também o último quadro para enviar apenas as partes que mudaram.

Para repetir o ensaio pela USB, envie `f` a 115200 baud fora de uma animação. O teste exibe cada efeito por sete segundos, registra o FPS na serial e retorna à página inicial do ensaio sem alterar a escolha salva. Um toque em qualquer botão interrompe o teste e executa a função normal do botão.

## Rotação automática · V15

A montagem fotografada usa o eixo −X do GY-521 como topo do LCD. A V15 aplica um deslocamento de 90° ao modo automático. Com USB à direita e pinos do LCD embaixo, o firmware agora seleciona 0°. O usuário confirmou a leitura correta com a USB à direita e também com a USB para cima. Não é preciso calibrar o sensor para aplicar essa correção.

**Calibrar IMU** corrige desvios do sensor com a placa deitada. Se a inclinação for grande, o LCD avisa **Deite a placa**. Para alterar o alinhamento após uma mudança física, use **Tela → Orientação → Corrigir o topo da tela**. O ajuste de montagem é independente da calibração da IMU.

O modo automático começa ativo na primeira instalação. A placa do GY-521 precisa acompanhar a tela, com a face do sensor voltada para o mesmo lado do LCD. A seleção do modo, o último ângulo manual e o ajuste de montagem ficam salvos. Os giros automáticos não geram escritas na memória flash.

- **Em pé ou inclinada** — vire a base e mantenha a posição por cerca de meio segundo. O acelerômetro define o topo em quatro direções. Na diagonal, com movimento excessivo, durante a calibração ou sem o sensor, a imagem conserva a orientação.
- **Na mesa, tela para cima** — deixe a base parada por meio segundo. Faça um giro contínuo de 90° ou 180° em cerca de 1 a 2 segundos e pare. O giroscópio estima a mudança relativa ao terminar o gesto. Giros muito rápidos, lentos ou interrompidos podem não ser reconhecidos. Ao ligar deitada, a base parte do último ângulo manual ou de 0°. O sensor não fornece direção absoluta nesse plano.
- **Travar pelo painel** — B2 até **Orientação**. B3 percorre Auto → 0° → 90° → 180° → 270° → Auto. Também é possível escolher o modo em **Tela → Orientação** pelo portal.
- **Corrigir a montagem** — com a placa em pé, escolha no portal um ângulo fixo que deixe o texto para cima. Aguarde o sensor estabilizar. Em **Corrigir o topo da tela**, pressione **Salvar topo e ativar automática**. Esse ajuste é independente da calibração horizontal do acelerômetro.

Como o display sofreu dano físico, movimente apenas uma base firme e sem vidro exposto. Não pressione o LCD nem force o cabo USB. O projeto continua destinado à bancada.

Para calibrar, apoie o sensor plano e imóvel, com o eixo Z vertical. Na tela **Calibrar**, toque B3 ou use **Calibrar** no portal. São 200 amostras a intervalos de pelo menos 10 ms. O ajuste subtrai os desvios de X, Y e giro e preserva ±1 g em Z. Movimento excessivo ou posição incompatível rejeitam o ajuste. É uma correção em uma posição, sem calibração de escala em seis faces. Girar a tela não muda os eixos físicos.

## Mapa elétrico e interpretação

- Tela em SCK 12, MOSI 11, RES 8, DC 9, CS 10. BLK livre conforme a V12. A tela não fornece retorno de imagem pela ligação SPI usada. Se não houver luz, confira o circuito do backlight do módulo exato antes de alterar BLK. Confira VCC, GND e a ordem dos sinais com a alimentação desligada.
- GY-521 em SDA 1 e SCL 2, I²C 100 kHz. Procura 0x68 e 0x69 com WHO_AM_I 0x68. Botões ativos em nível baixo com filtro de 30 ms.
- Relé IO21 e RGB IO47 ficam sem comando. XL6019 fora do ensaio. A referência atual é a alimentação USB.
- O painel **16 vias** usa os rótulos locais da V12. Nenhuma função do conector foi comprovada por medição da moto. As duas setas são as únicas entradas de veículo monitoradas na partida. O estado inativo de uma entrada não comprova presença de sinal nem de opto.
- As outras oito entradas com GPIO podem ser habilitadas individualmente no portal, após validar a interface elétrica. A ativação vale até reiniciar. Os seis contatos sem GPIO ficam apenas identificados. O arquivo JSON exporta uma leitura instantânea, incluindo contadores, movimento e estados.

| Via | GPIO | Leitura disponível |
|---|---|---|
| T01 IGN | 18 | Alto ou baixo, polaridade a confirmar |
| T02 LT | 4 | PC817 esquerdo, ativo baixo, 15 ms de filtro, conta ativações |
| T03 SIDE | 17 | Alto ou baixo |
| T04 BK | — | Desconhecida |
| T05 FUEL | 6 | ADC1 bruto, sem conversão de nível |
| T06 N? | 16 | Alto ou baixo |
| T07 GND A | — | Retorno a identificar |
| T08 Temp | 14 | ADC2 bruto, hipótese de sinal analógico |
| T09 REV | 15 | Bordas de subida, Hz e rpm se calibrado |
| T10 BAT+ | 13 | ADC2 bruto após interface, sem conversão para tensão de bateria |
| T11 SPD | 7 | Bordas de subida, Hz e km/h se calibrado |
| T12 GND B | — | Retorno a identificar |
| T13 SPD+ | — | Possível alimentação do sensor |
| T14 RT | 5 | PC817 direito, ativo baixo, 15 ms de filtro, conta ativações |
| T15 GND C | — | Retorno a identificar |
| T16 LP | — | Desconhecida |

A leitura ADC é bruta de 0 a 4095. Se a aquisição falhar, inclusive por disputa do ADC2 com Wi-Fi, a API retorna −1 e a tela indica indisponibilidade. Não interprete entradas flutuantes. Frequência calculada em janelas de aproximadamente um segundo. Os fatores preenchidos permanecem na aba aberta do navegador. RPM = 60 × Hz / pulsos por volta do motor. Velocidade = 3,6 × circunferência em metros × Hz / pulsos por volta da roda.

**Nada do chicote vai direto ao ESP.** É preciso medir cada via, identificar polaridade, referência e transientes e validar a interface protegida de cada canal, inclusive as setas. Preserve o painel original. Não una retornos por suposição. Não use esta montagem em circulação. O XL6019 não foi validado para a instalação. Consulte a [referência de proteção automotiva da TI](https://www.ti.com/tool/TIDA-01167) e o [guia da placa da Espressif](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html).

## Recompilar

No PC preparado, use PowerShell na pasta do projeto. A primeira linha apenas compila. A segunda também grava. Confirme a porta atual antes de gravar.

```powershell
.\Compilar.ps1
.\Compilar.ps1 -Porta COM9
```

Em outro PC, use Arduino CLI ou abra `TwisterS3/TwisterS3.ino` no Arduino IDE. Instale Arduino-ESP32 3.3.12, Adafruit ST7735 and ST7789 Library 1.12.0, Adafruit GFX Library 2.0.1, Adafruit BusIO 1.17.4 e ArduinoJson 7.4.3. Placa ESP32S3 Dev Module, flash 16 MB, partição app3M_fat9M_16MB, PSRAM OPI e CDC no boot desligado para o CH343. A biblioteca [QR Code generator de Nayuki v1.8.0](https://github.com/nayuki/QR-Code-generator/tree/v1.8.0/c) está incluída com licença MIT.

Serial UART a 115200. Envie `?` para obter o estado JSON ou `w` para testar a busca de redes sem revelar seus nomes. Feche o monitor antes de gravar novamente.

## Histórico do ensaio USB V13 de 22/12/2026

ESP32-S3 rev. 0.2 na COM9, 16 MB de flash e 8 MB de PSRAM. O firmware foi gravado com verificação de integridade. Rede Twister-F0C0 iniciada, QR gerado com 29 módulos e MPU-6050 detectado em 0x68. A busca na versão manual retornou 5 nomes de rede e a tela permaneceu no QR. No ensaio dos efeitos antes da mudança de navegação, cada efeito enviou 180 quadros em 3 segundos. No PC foram testados os comandos do portal com respostas simuladas e o formato do estado real da placa. O ensaio não validou as interfaces elétricas da moto.

## Arquivos da V16

O filtro fica em `TwisterS3/Orientation.h`, a simulação em `TwisterS3/Liquid.h` e o controle de quadros em `TwisterS3/FrameClock.h`. Os testes sintéticos em `tests/rotation.cpp` e `tests/animation.cpp` usam C++17. O estado JSON inclui `rot` (0 a 3), `autoRot`, `rotationLocked` (bloqueio temporário de Líquido), `canAlign`, `mount`, `style` (0 a 5), `activeStyle`, `playing` e `fps`. A versão mantém o namespace de preferências da V13 para preservar a configuração da placa.

O ZIP contém os binários gravados. Os endereços da versão para este S3 são 0x0000 para `TwisterS3.ino.bootloader.bin`, 0x8000 para `TwisterS3.ino.partitions.bin`, 0xE000 para `boot_app0.bin` e 0x10000 para `TwisterS3.ino.bin`. O script de compilação usa as ferramentas locais em `.tools` no PC original. O ZIP não inclui o ambiente Arduino.
