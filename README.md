# Twister S3 · V26 de bancada

Firmware para ESP32-S3 N16R8, painel ST7789 SPI 240 × 280 e GY-521 conforme os arquivos Twister-V12. O ESP cria um portal local. Nenhum serviço externo, aplicativo ou internet é necessário.

## Primeira conexão

1. Leia o QR na tela inicial e confirme a entrada no Wi-Fi **Twister-**. Mantenha a conexão mesmo sem internet. O painel de moto aparece quando o primeiro aparelho entra nessa rede. O QR volta quando o último sai. O celular pode se reconectar se o sistema guardar a rede e permitir conexão automática.
2. No navegador normal do celular, abra [192.168.4.1](http://192.168.4.1/). Em **Wi-Fi → Celulares**, você começa como visitante. Para cadastrar um administrador, segure o vermelho por 0,8 s no início do ESP e toque no verde. Digite o código da tela no portal. Ele vale por 90 segundos, com até cinco tentativas, e expira após o uso. Rosa sai da tela de conexão.
3. O administrador pode salvar limites de 1 a 4 conexões simultâneas e de 1 até esse número de administradores cadastrados. O padrão é 4 e 1. O limite de conexões inclui qualquer aparelho na rede do painel. A alteração pode interromper momentaneamente o Wi-Fi. Para reduzir os limites, desconecte os aparelhos excedentes e retire os acessos de administrador que sobrarem.
4. Para adicionar outro celular, segure o vermelho no início para exibir o QR da rede Twister. Para dar permissão de administrador, reserve uma vaga e repita o cadastro no novo celular. Visitantes podem ler o painel. O cadastro de administrador fica salvo na placa e depende do endereço Wi-Fi usado nessa rede e de uma credencial no navegador. Limpar os dados do navegador, trocar de navegador ou mudar o endereço privado pode exigir novo cadastro. Cadastrar o mesmo endereço em outro navegador substitui o acesso anterior.
5. Se perder todos os acessos, abra o QR com o vermelho e segure o verde por 5 s até aparecer **TROCAR ADMINS**. No portal, em **Perdi o acesso de administrador**, marque a substituição, digite o código e confirme. Isso retira todos os administradores anteriores e cadastra o atual. Os limites e o Wi-Fi salvo permanecem.
6. Opcionalmente, como administrador, use **Wi-Fi → Buscar redes** para conectar o ESP a um roteador de 2,4 GHz. A placa salva a rede após obter um IP. Para remover, use **Esquecer rede**. Para consultar pela rede doméstica, segure o vermelho no início e toque novamente no vermelho para ler o QR LAN. A LAN permite apenas leitura e não ativa a simulação.

O portal usa HTTP local. A rede e as credenciais de administração ficam na memória da placa sem criptografia adicional. Use redes confiáveis e proteja os QR, o código e o acesso físico ao ESP. A placa não compartilha a internet.

## Comandos · V26

Da tela para a ponta ficam o vermelho (B3 · GPIO40), o verde (B2 · GPIO41) e o rosa (B1 · GPIO42). O rodapé do LCD e o portal mostram a função atual e destacam os toques.

| Tela | Vermelho | Verde | Rosa |
|---|---|---|---|
| Início | Início | Abrir calibração | Abrir animações |
| Calibração | OK, medir com a base deitada | Voltar ao início | Voltar ao início |
| Animações comuns | Efeito anterior | Próximo efeito | Início |
| Líquido | Anterior | Adicionar água | Início |
| Mapa automático | Efeito anterior | Assumir direção | Início |
| Mapa manual | Freio e ré | Acelerar e frear a ré | Retomar percurso automático |

Em **Líquido**, segure o verde por 2 s para reiniciar ou o vermelho por 0,8 s para avançar. No **mapa automático**, segure o verde por 0,8 s para avançar. No **mapa manual**, os pedais continuam ativos enquanto estiverem pressionados. Em ambos os modos de mapa, segure rosa por **2 segundos** para alternar a câmera. A troca de vista não altera o percurso nem o modo de direção.

No início, sem aparelhos conectados ao Twister, aparece o QR da rede Twister. Ao conectar um celular ao Wi-Fi do ESP, a página inicial passa a exibir uma simulação de painel de moto em ciclos de 26 segundos, com marcha, velocidade, RPM, setas e combustível fictícios. Segure o vermelho por 0,8 s para abrir os dados de conexão ou o QR da rede local. Segure o verde por 0,8 s para acessar instrumentos e toque verde novamente para abrir a orientação.

## Animações e FPS · V26

A sequência é **Redline → Órbita → Horizonte → Líquido → Túnel → Radar → Minimapa**. Para abrir diretamente um efeito, selecione-o em **Tela** no portal e toque o rosa no início.

### Minimapa · câmera e pontos de interesse

O mapa tem cantos arredondados e se dissolve no fundo ao longo de 21 pixels. Os ponteiros e os indicadores ficam opacos. O mapa inicia no percurso automático A ↔ B. Cada entrada gera uma cidade. O rosa mantido por 2 s alterna entre a vista superior e a perspectiva 2,5D, com fachadas, setas azul e amarela em relevo e visão mais longa da rua. Os balões crescem ao se aproximar e desaparecem ao se afastar.

| Cor | Ícone | Local |
|---|---|---|
| Vermelho | Carrinho | Mercado |
| Verde | Bomba | Posto de combustível |
| Branco | Telhado | Casa |
| Azul-claro | Cruz | Hospital |

[Ver simulação das duas câmeras e dos balões](Minimapa-25D.gif)

Toque o verde para assumir a direção. Ao entrar no modo manual, o veículo para onde está. A seta azul acompanha a inclinação e o N vermelho indica o norte. A velocidade e a distância são simuladas.

| Comando | Resposta |
|---|---|
| Segurar B2 | Acelera para a frente até 72 km/h. Em ré, freia até parar e depois avança |
| Segurar B3 | Freia o movimento para a frente. Ao parar, entra em ré até cerca de 25 km/h |
| Soltar os dois | Diminui a velocidade gradualmente |
| Segurar os dois | Freia sem acelerar na direção oposta |
| Inclinar a base | A seta azul responde antes da esquina. A seta amarela aparece quando a inclinação seleciona um lado para a curva. Nivele para seguir reto |
| B1 curto | Retoma o percurso automático |
| B1 por 2 s | Alterna a câmera |

Incline a base antes de chegar à esquina e mantenha a inclinação até iniciar a curva. Se a saída escolhida não existir, o veículo segue reto quando há rua. Uma barra vermelha indica que o caminho acabou. Incline para uma saída livre e acelere, ou dê ré. Na troca de sentido, há uma pausa curta em zero. O canto superior direito mostra D para frente e R para ré. A tela mantém a orientação de entrada para que o gesto não gire o LCD.

A linha verde mostra a rota pelas ruas até o destino. Você pode escolher outra rua e o sistema atualiza o caminho. As 64 esquinas ficam conectadas e há três pontes para atravessar o rio. Ao chegar a B, o destino muda para A e vice-versa. O veículo permanece nas vias, inclusive em ré. Sem o sensor, o avanço segue a rota automaticamente.

O portal também permite alternar entre demonstração e direção manual. A cidade ocupa 256 KiB de PSRAM. Pela serial a 115200 baud, `m` inicia o modo manual e `d` inicia a demonstração. Os dois comandos geram uma nova cidade quando acionados no Minimapa ou fora dos efeitos. A consulta `?` mostra o ângulo da seta em `pointerDeg` e inclui `mapSeed`, `mapReady`, `pilot`, `steer`, `blocked`, `reverse`, `simKph`, `simMeters` e `destination`.

[Prévia do ponteiro com a base inclinada, parado e em movimento](Ponteiro.gif)

### Líquido e ruptura por pressão

A esfera começa com 144 gotas (33%). Com a base nivelada e a tela para cima, as gotas se espalham em todas as direções. Com a base inclinada, elas se acumulam no lado mais baixo. Movimentos curtos e giros produzem respingos. O efeito trava temporariamente a orientação do LCD e exibe **SEM IMU** se o sensor estiver ausente.

Cada toque curto em B2 injeta 48 gotas. Seis toques enchem a esfera até 432 gotas (100%). A borda pulsa e aparece **B2 +PRESSAO**. O sétimo toque aumenta a pressão. A esfera estufa e começa a vazar. Depois de 1,38 s, a casca se rompe a partir da fissura e a água se espalha. As 432 gotas continuam colidindo entre si e com os limites do quadro. Incline a placa para mover a água mesmo após a ruptura. Segure B2 por 2 s para recomeçar ou saia do efeito. Ao entrar novamente, a esfera volta a 33%. A quantidade de água é temporária.

[Prévia da simulação no PC](Liquido-ruptura.gif)

O LCD e o portal mostram a taxa de quadros enviados. A meta é 60 fps e o desempenho pode variar com a quantidade de gotas. O efeito usa 144 × 144 pixels, com atualização parcial em faixas. O Minimapa usa duas faixas de 192 × 96 pixels. Os demais efeitos usam até 192 × 108. O SPI não confirma a imagem exibida.

Para ensaiar apenas o Líquido, envie `l` minúsculo pela serial fora de um efeito. Em 13 segundos, a placa enche a esfera, rompe a esfera e volta à página anterior. O campo `burst` fica ativo desde o início da sobrepressão até a reinicialização ou saída. O comando `?` inclui `drops`, `capacity` e `burst` durante o efeito.

Para repetir o ensaio pela USB, envie `f` a 115200 baud fora de uma animação. O teste exibe cada efeito por sete segundos, registra o FPS na serial e retorna à página inicial do ensaio sem alterar a escolha salva. Um toque em qualquer botão interrompe o teste e executa a função normal do botão.

## Rotação automática · V15

A montagem fotografada usa o eixo −X do GY-521 como topo do LCD. A V15 aplica um deslocamento de 90° ao modo automático. Com USB à direita e pinos do LCD embaixo, o firmware agora seleciona 0°. O usuário confirmou a leitura correta com a USB à direita e também com a USB para cima. Não é preciso calibrar o sensor para aplicar essa correção.

**Calibrar IMU** corrige desvios do sensor com a placa deitada. Se a inclinação for grande, o LCD avisa **Deite a placa**. Para alterar o alinhamento após uma mudança física, use **Tela → Orientação → Corrigir o topo da tela**. O ajuste de montagem é independente da calibração da IMU.

O modo automático começa ativo na primeira instalação. A placa do GY-521 precisa acompanhar a tela, com a face do sensor voltada para o mesmo lado do LCD. A seleção do modo, o último ângulo manual e o ajuste de montagem ficam salvos. Os giros automáticos não geram escritas na memória flash.

- **Em pé ou inclinada** — vire a base e mantenha a posição por cerca de meio segundo. O acelerômetro define o topo em quatro direções. Na diagonal, com movimento excessivo, durante a calibração ou sem o sensor, a imagem conserva a orientação.
- **Na mesa, tela para cima** — deixe a base parada por meio segundo. Faça um giro contínuo de 90° ou 180° em cerca de 1 a 2 segundos e pare. O giroscópio estima a mudança relativa ao terminar o gesto. Giros muito rápidos, lentos ou interrompidos podem não ser reconhecidos. Ao ligar deitada, a base parte do último ângulo manual ou de 0°. O sensor não fornece direção absoluta nesse plano.
- **Travar pelo painel** — No início, segure o verde por 0,8 s e depois toque verde. B2 percorre Auto → 0° → 90° → 180° → 270° → Auto. Também é possível escolher o modo em **Tela → Orientação** pelo portal.
- **Corrigir a montagem** — com a placa em pé, escolha no portal um ângulo fixo que deixe o texto para cima. Aguarde o sensor estabilizar. Em **Corrigir o topo da tela**, pressione **Salvar topo e ativar automática**. Esse ajuste é independente da calibração horizontal do acelerômetro.

Como o display sofreu dano físico, movimente apenas uma base firme e sem vidro exposto. Não pressione o LCD nem force o cabo USB. O projeto continua destinado à bancada.

Para calibrar, apoie o sensor plano e imóvel, com o eixo Z vertical. Na tela **Calibrar**, toque B3 ou use **Calibrar** no portal. São 200 amostras a intervalos de pelo menos 10 ms. O ajuste subtrai os desvios de X, Y e giro e preserva ±1 g em Z. Movimento excessivo ou posição incompatível rejeitam o ajuste. É uma correção em uma posição, sem calibração de escala em seis faces. Girar a tela não muda os eixos físicos.

## Mapa elétrico e interpretação

- Tela em SCK 12, MOSI 11, RES 8, DC 9, CS 10. Na tela de reposição testada, um resistor de 1 kΩ entre VCC de 3,3 V e BLK ativou a luz de fundo. Consulte [o guia do BLK](Twister-Atualizacao-Guia-BLK.md). A tela não fornece retorno de imagem pela ligação SPI usada. Se não houver luz, confira o circuito do backlight do módulo exato antes de alterar BLK. Confira VCC, GND e a ordem dos sinais com a alimentação desligada.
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

## Ensaio da V26 em 23/12/2026

Na COM9, a gravação passou na verificação de integridade. Na amostra curta da demonstração em 2D, a distância caiu de 359 para 339 m e a taxa ficou entre 14,2 e 18,4 fps. No PC foram verificadas a gradação de opacidade, a mistura de cores RGB565 e as rotas de 100 cidades. A prévia mostra o renderizador no PC em 2D e 2,5D.

## Ensaio da V25 em 23/12/2026

A gravação na COM9 passou na verificação de integridade. A demonstração iniciou em 2D e a distância até o destino caiu de 513 para 493 m. No PC, os testes verificaram o limiar de 2 segundos, os dois modos de direção, o relevo das duas setas à esquerda e à direita e as rotas de 100 cidades. A prévia foi renderizada no PC. O acionamento físico do rosa e a imagem do LCD ainda dependem de conferência na placa.

## Ensaio da V24 em 23/12/2026

Na COM9, a gravação passou na verificação de integridade. A serial confirmou a progressão de 144 a 432 gotas, 25,9 a 26,5 fps com a esfera cheia antes da ruptura, o comando de reinício e a volta ao início sem clientes. No PC, os testes cobriram os botões, o preenchimento em pé, as colisões e a mudança de direção após a ruptura, além das regras de acesso e do portal com respostas simuladas. O cadastro e as conexões simultâneas com celulares reais ainda precisam de validação.

## Ensaio da V23 em 23/12/2026

O ESP32-S3 na COM9 iniciou sem rede doméstica e informou os comandos da tela inicial. No teste do mapa automático em vista superior, a cidade gerada tinha 44 pontos de interesse. Durante a leitura serial, o percurso passou de 368 m a 100 m restantes, com taxa de 18,8 a 25,2 fps. No PC foram verificados os comandos, a câmera, 100 cidades e o ciclo do painel de moto. A troca do QR pela simulação com conexão doméstica não foi observada no LCD durante esse ensaio.

## Ensaio USB da V22 em 23/12/2026

A gravação passou na verificação de integridade. No teste físico a partir de 0 km/h, a serial registrou o botão vermelho ao lado do LCD como B3, GPIO40. O usuário confirmou o destaque vermelho e o indicador R no visor. A placa registrou velocidade em ré e retorno ao repouso depois de soltar, permanecendo no Minimapa. As demais telas e as duas orientações foram verificadas com simulação dos comandos e da área reservada ao rodapé no PC.

## Ensaio USB da V20 em 23/12/2026

A placa confirmou a gravação. A demonstração iniciou com 372 m restantes e chegou a 292 m antes de o modo automático ser interrompido. O monitor encerrou sem reiniciar a placa. No PC, o teste de 100 cidades verificou a continuidade das vias, a passagem pelos dois destinos e a permanência do veículo nas ruas. Freio, ré, retomada, inclinação e botões mantidos foram testados com entradas simuladas.

## Ensaio USB da V19 em 23/12/2026

A gravação foi verificada na COM9. A telemetria do Minimapa registrou 0 m e 0 km/h em B e em A. Aos 65 s, o destino voltou a B com 348 m restantes. A velocidade máxima observada foi de 68 km/h e a taxa medida durante o ensaio ficou entre 21,8 e 27,7 fps. A seleção salva permaneceu em Líquido. O GIF usa o mesmo renderizador da placa, amostrado no PC.

## Ensaio USB da V18 em 23/12/2026

A gravação na COM9 passou na verificação de integridade. O ensaio por USB confirmou o enchimento de 144 a 432 gotas, a sequência de sobrepressão e o retorno ao QR. A esfera cheia registrou 24,5 fps e a sequência de ruptura teve janelas de 54,4 e 39,7 fps. A prévia foi gerada com o renderizador no PC. A imagem no LCD depende de verificação visual.

## Ensaio USB da V17 em 23/12/2026

O ESP32-S3 na COM9 confirmou 144, 192, 240, 288, 336, 384 e 432 gotas, entrada na supernova e retorno ao QR com a animação salva preservada. No ensaio com consultas seriais, a taxa ficou entre 25 e 26 fps com a esfera cheia e chegou a 57,3 fps durante a supernova. A sequência de botões e o limite de 2 segundos foram testados no PC. A posição física dos botões segue o desenho de montagem e ainda precisa de confirmação pelos toques na placa.

## Arquivos da V26

O filtro fica em `TwisterS3/Orientation.h`, as simulações em `TwisterS3/Liquid.h` e `TwisterS3/Minimap.h` e o controle de quadros em `TwisterS3/FrameClock.h`. Os testes sintéticos em `tests/rotation.cpp`, `tests/animation.cpp` e `tests/minimap.cpp` usam C++17. O estado JSON inclui `rot` (0 a 3), `autoRot`, `rotationLocked` (bloqueio temporário de Líquido e Minimapa), `canAlign`, `mount`, `style` (0 a 6), `activeStyle`, `playing` e `fps`. A versão mantém o namespace de preferências da V13 para preservar a configuração da placa.

O ZIP contém os binários gravados. Os endereços da versão para este S3 são 0x0000 para `TwisterS3.ino.bootloader.bin`, 0x8000 para `TwisterS3.ino.partitions.bin`, 0xE000 para `boot_app0.bin` e 0x10000 para `TwisterS3.ino.bin`. O script de compilação usa as ferramentas locais em `.tools` no PC original. O ZIP não inclui o ambiente Arduino.
