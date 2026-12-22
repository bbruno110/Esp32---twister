# Twister 2008 · Painel auxiliar com ESP32-S3

**V15 · 22 de dezembro de 2026 · Protótipo de bancada por USB**

O projeto reúne painel TFT, três botões, sensor de movimento e um portal local para celular. O objetivo é acompanhar os sinais da Twister 2008 em paralelo com o painel original, preservando suas funções.

**Situação atual.** O firmware V15 foi gravado e verificado na COM9 com rotação automática ativa. O display voltou a exibir imagem, mas a foto ainda mostra linhas e uma região escura. A falha física continua em aberto. XL6019 e chicote de 16 vias permanecem desconectados.

> **Limite da montagem.** Nenhuma das 16 vias foi caracterizada na moto. Não ligue fios do chicote diretamente aos GPIOs, à protoboard ou ao USB. O mapa abaixo documenta as entradas previstas depois de interfaces protegidas. Habilitar uma entrada no portal não fornece proteção elétrica.

## 1. O que já foi verificado

| Item | Resultado em bancada |
|---|---|
| Placa | ESP32-S3 rev. 0.2, 16 MB de flash e 8 MB de PSRAM. Adaptador CH343 na COM9 durante o ensaio |
| Firmware | Compilação concluída e gravação verificada. A versão final usa 1.034.167 bytes de programa e 50.556 bytes de variáveis globais |
| Tela | O usuário viu o QR na primeira montagem. Depois relatou quebra física e perda intermitente da imagem |
| Botões | A serial registrou eventos de B1, B2 e B3. O botão RESET/EN da placa reinicia o ESP inteiro |
| Wi-Fi | Ponto de acesso `Twister-F0C0` iniciado. Na busca final, 9 pontos de acesso anunciaram 5 nomes distintos |
| Portal | Os controles foram testados no PC com respostas simuladas e o formato do estado real. O fluxo completo no celular, inclusive ingresso em rede oculta, ainda precisa de confirmação |
| Movimento | GY-521 detectado em `0x68`, com `WHO_AM_I = 0x68` e leituras variando com o movimento. Último estado de calibração observado na serial foi `Sem ajuste` |
| Animações | Redline, Órbita e Horizonte enviaram 180 quadros em 3 s cada no ensaio otimizado. Houve nova medição de 60,0 fps em Horizonte na versão manual V13 |
| Setas | LT e RT iniciaram inativas. Falta validar o caminho completo pelos dois PC817 com pulsos conhecidos |
| Moto | Sem medições nas 16 vias, sem alimentação automotiva e sem teste em circulação |

**Histórico.** A V12 documentava a protoboard e o mapa de sinais. A V13 adicionou o portal, os QR, a calibração, o controle de orientação e três efeitos. A primeira medição de Órbita foi de 55,5 fps. A atualização parcial da imagem permitiu atingir 60,0 fps no ensaio. Por decisão do usuário, a versão final só avança telas e animações pelos botões físicos. A conexão ao Wi-Fi deixou de disparar a abertura.

**V14.** A rotação automática preserva o conteúdo atual. O sensor respondeu em 0x68 após a gravação. Testes no PC com dados sintéticos cobriram as quatro posições, giros horizontais, travamento, ajuste do topo e interrupção das leituras. O ESP iniciou com `autoRot = true`. A montagem utiliza o mesmo mapa elétrico da V13.

Durante o ensaio físico, a serial registrou 0° → 270° → 0° → 270° na página do QR e o firmware redesenhou o código em cada orientação. A conexão serial foi interrompida durante a movimentação. Na reconexão, o tempo de atividade indicou nova partida com a rotação automática ainda habilitada. A causa da interrupção não foi determinada. Evite tracionar a USB ao girar a base.

**V15.** A montagem fotografada usa o eixo −X do GY-521 como topo do LCD. A V15 aplica um deslocamento de 90° ao modo automático. Com USB à direita e pinos do LCD embaixo, o firmware agora seleciona 0°. O usuário confirmou a leitura correta com a USB à direita e também com a USB para cima. Não é preciso calibrar o sensor para aplicar essa correção.

**Calibrar IMU** corrige desvios do sensor com a placa deitada. Se a inclinação for grande, o LCD avisa **Deite a placa**. Para alterar o alinhamento após uma mudança física, use **Tela → Orientação → Corrigir o topo da tela**. O ajuste de montagem é independente da calibração da IMU.

Antes da correção, a posição da foto retornou X = −0,822 g, Y = −0,019 g, Z = 0,604 g e rotação 270°. Após gravar a V15, a serial registrou X = −0,801 g, Y = −0,017 g, Z = 0,636 g, `autoRot = true`, `mount = 1` e rotação 0°. As quatro orientações passaram nos testes sintéticos. Duas foram confirmadas visualmente.

## 2. Tela danificada e diagnóstico

A tela de referência é uma IPS de 1,69″, 240 × 280 pixels, com controlador da família ST7789 e comunicação SPI. O modelo exato da placa do display e o circuito da luz de fundo ainda precisam ser identificados.

- O usuário relatou que, ao reconectar a USB, a imagem aparece brevemente e some. A luz de fundo continua acesa. A tentativa de voltar ao QR com B3 não recuperou a imagem.
- Durante o diagnóstico, o ESP respondeu por mais de 100 segundos com a página do QR selecionada. Os dois reinícios registrados coincidiram com acionamentos de RESET/EN confirmados pelo usuário. Depois, a serial voltou a registrar botões e quadros enviados.
- O firmware não tem temporizador para apagar o display. A mensagem `buffer OK` indica que o ESP conseguiu reservar memória. A conexão SPI utilizada só envia dados ao LCD e não confirma a imagem exibida.
- O dano físico no painel ou no cabo flexível é a principal hipótese. Alimentação instável, mau contato nos jumpers e falhas na comunicação SPI continuam possíveis. Não há medição que comprove queima por sobretensão ou identifique a causa.

### Antes de instalar outra tela

1. Desligue a USB. Se houver vidro solto, flex rasgado, aquecimento ou contatos expostos, mantenha o módulo danificado desconectado. Não pressione o vidro nem dobre o flex para tentar recuperar a imagem.
2. Com tudo desligado, compare as inscrições do módulo com a tabela da seção 3. Confira a continuidade de VCC e GND e a ausência de curto. Uma tela do mesmo tamanho pode ter outra ordem de pinos.
3. Com a tela removida e as pontas de medição posicionadas com segurança, confira a alimentação por USB. A tensão esperada entre os pontos da tela A34 e A33 é próxima de 3,3 V, com A34 positivo. Não há valor real registrado. Desligue antes de reconectar componentes.
4. Confirme a tensão admitida pelo módulo novo, a função de BLK e a capacidade do regulador da placa. Teste um display íntegro com fios curtos e suporte próprio, sem deixar a tela sustentada pelo vidro ou flex. Verifique a estabilidade da alimentação também com Wi-Fi ativo.
5. Se a imagem continuar falhando, compare a operação em SPI mais lento com o mesmo conjunto de fios. Registre por quanto tempo a imagem permaneceu visível e o que a serial informou.

**Ideias ainda não implementadas** incluem testar SPI a 10 MHz, adicionar barras de cores, reinicializar apenas o LCD por pressionamento longo e disponibilizar um QR alternativo no computador. O firmware instalado continua em 40 MHz. Segurar B3 por 0,8 s apenas volta ao QR.

## 3. Montagem documentada na V12

Os endereços são os da protoboard de 830 pontos. Na referência em retrato, a USB fica embaixo, a linha 1 embaixo e a 63 no alto. A–E e F–J formam dois grupos separados pela canaleta. Girar a visualização no guia não muda a ligação elétrica.

O ESP ocupa J22 até J1, com a outra fileira fora da borda. **J22 é 3V3 e J1 é GND** nessa orientação. Os endereços são uma referência do desenho. Confirme sempre as inscrições das placas reais.

| Distribuição | Caminho previsto |
|---|---|
| 3,3 V | G22 → A29 |
| Terra lógico | G1 → A27 |
| Terra de botões e sensor | E27 → F25, compartilhado de F25 a J25 |
| Alimentação atual | USB do ESP32-S3. Sem fonte automotiva |

### Tela ST7789

| Sinal | Pino na protoboard | Jumper | Destino |
|---|---|---|---|
| GND | B33 | A33 → B27 | Terra lógico |
| VCC | B34 | A34 → B29 | 3,3 V previstos |
| SCL / SCK | B35 | A35 → G5 | GPIO12 |
| SDA / MOSI | B36 | A36 → G6 | GPIO11 |
| RES | B37 | A37 → G11 | GPIO8 |
| DC | B38 | A38 → G8 | GPIO9 |
| CS | B39 | A39 → G7 | GPIO10 |
| BLK | B40 | Livre | Sem comando do ESP |

Os sinais SDA e SCL do display correspondem ao SPI. O sensor usa outro barramento. A configuração do firmware é SPI modo 0, sem MISO. O desenho não prevê aplicar 5 V à tela. Não faça pontes em BLK sem conhecer o circuito do módulo.

### GY-521 com MPU-6050

O módulo ocupa C10 a C17. Cada jumper entra em E na mesma linha do pino em C. A V12 mostra duas orientações alternativas. Identifique o VCC pela inscrição antes de escolher a coluna.

| Sinal | VCC em C10 | VCC em C17 | Outra ponta |
|---|---|---|---|
| VCC | E10 | E17 | E29, 3,3 V previstos para módulo compatível |
| GND | E11 | E16 | J25 |
| SCL | E12 | E15 | GPIO2 externo |
| SDA | E13 | E14 | GPIO1 externo |
| AD0 | E16 | E11 | I1, GND |
| XDA, XCL e INT | Livres | Livres | Sem jumper |

O I²C opera a 100 kHz. O firmware procura 0x68 e 0x69. Após três falhas seguidas de leitura, tenta detectar o sensor novamente a cada 5 s. O módulo fornece aceleração e velocidade angular em três eixos. Não há magnetômetro.

### Botões

| Botão | Pernas na protoboard | Sinal | Retorno |
|---|---|---|---|
| B1 | D62, D60, G62, G60 | I62 → GPIO42 | B60 → I25 |
| B2 | D54, D52, G54, G52 | I54 → GPIO41 | B52 → H25 |
| B3 | D47, D45, G47, G45 | I47 → GPIO40 | B45 → G25 |

As três entradas usam `INPUT_PULLUP`, acionamento em nível baixo e filtro de 30 ms. Os nomes antigos de modo, cor e brilho da V12 foram substituídos pelas funções da seção 4.

### Optoacopladores das setas

| Componente | U1 · esquerda | U2 · direita |
|---|---|---|
| PC817, pinos 1 a 4 | F56, F57, E57, E56 | F49, F50, E50, E49 |
| 1N4148, faixa e outra ponta | G56 e G57 | G49 e G50 |
| Resistor de 2,2 kΩ | J61 a J56 | J53 a J49 |
| Resistor de 10 kΩ | A61 a A56 | A53 a A49 |
| Ligação do pull-up | B61 → D29 | B53 → C29 |
| Emissor | C57 → D27 | C50 → C27 |
| Coletor | C56 → G19, GPIO4 | C49 → G18, GPIO5 |

O mapa descreve o circuito de bancada da V12. A presença física e a resposta elétrica de cada canal ainda precisam ser verificadas. GPIO21 para relé e GPIO47 para LEDs RGB ficam sem comando na V15. O conversor XL6019 está fora da montagem em uso.

## 4. Operação do painel e do celular

### Navegação manual

| Controle | Comportamento atual |
|---|---|
| B1 | Reproduz o efeito salvo no primeiro toque. Os próximos toques escolhem e reproduzem o seguinte |
| B2 | Percorre QR Wi-Fi → instrumentos → calibração → orientação → portal → QR Wi-Fi |
| B3 curto | Executa a ação da página. Durante ou depois de um efeito, volta à tela anterior |
| B3 por 0,8 s | Retorna ao QR Wi-Fi |
| RESET/EN | Reinicia o ESP inteiro, inclusive contadores e habilitações temporárias |

Na página de instrumentos, B3 reproduz o efeito selecionado. Na calibração, inicia a medição. Na orientação, alterna entre Auto, 0°, 90°, 180° e 270° e salva a escolha. Na página do QR, alterna para os dados de conexão ou para o QR da rede local.

Os três efeitos são **Redline**, **Órbita** e **Horizonte**. Cada um dura 3 s e mantém o último quadro até o próximo comando. A animação usa uma área de 192 × 108 em RGB565 e transfere as regiões que mudam. Os fps informam quantos quadros o ESP enviou por segundo. Não houve medição óptica da taxa exibida pelo LCD.

### Rotação automática

O modo automático começa ativo na primeira instalação. A placa do GY-521 precisa acompanhar a tela, com a face do sensor voltada para o mesmo lado do LCD. A seleção do modo, o último ângulo manual e o ajuste de montagem ficam salvos. Os giros automáticos não geram escritas na memória flash.

- **Em pé ou inclinada** — vire a base e mantenha a posição por cerca de meio segundo. O acelerômetro define o topo em quatro direções. Na diagonal, com movimento excessivo, durante a calibração ou sem o sensor, a imagem conserva a orientação.
- **Na mesa, tela para cima** — deixe a base parada por meio segundo. Faça um giro contínuo de 90° ou 180° em cerca de 1 a 2 segundos e pare. O giroscópio estima a mudança relativa ao terminar o gesto. Giros muito rápidos, lentos ou interrompidos podem não ser reconhecidos. Ao ligar deitada, a base parte do último ângulo manual ou de 0°. O sensor não fornece direção absoluta nesse plano.
- **Travar pelo painel** — B2 até **Orientação**. B3 percorre Auto → 0° → 90° → 180° → 270° → Auto. Também é possível escolher o modo em **Tela → Orientação** pelo portal.
- **Corrigir a montagem** — com a placa em pé, escolha no portal um ângulo fixo que deixe o texto para cima. Aguarde o sensor estabilizar. Em **Corrigir o topo da tela**, pressione **Salvar topo e ativar automática**. Esse ajuste é independente da calibração horizontal do acelerômetro.

Como o display sofreu dano físico, movimente apenas uma base firme e sem vidro exposto. Não pressione o LCD nem force o cabo USB. O projeto continua destinado à bancada.

### Conexão ao portal

1. Leia o QR inicial ou selecione a rede **Twister-F0C0** e informe a senha exibida no LCD. Se o telefone já salvou a rede, ele pode reconectar mesmo com a tela apagada.
2. Permaneça na rede mesmo que o telefone indique falta de internet. Abra [http://192.168.4.1/](http://192.168.4.1/) se o navegador não abrir sozinho.
3. Em **Wi-Fi**, toque em **Buscar redes** ou selecione **Rede oculta ou inserir nome**. Informe a rede de 2,4 GHz e toque em **Conectar à rede**.
4. A placa salva as credenciais depois de obter um IP e permanece na tela atual. O ponto de acesso continua disponível. Uma mudança de canal pode exigir reconectar o celular.
5. Para acessar pela rede de casa, coloque o telefone na mesma rede e leia o QR **Portal / LAN**. Ele inclui o endereço e a chave de acesso. Para mudar ou esquecer a rede salva, volte ao ponto de acesso do ESP.

**Se a tela estiver ilegível e o celular não tiver a senha**, o nome da rede e o IP sozinhos não permitem entrar. A V15 não mostra senhas pela serial. O acesso alternativo de primeiro uso continua pendente.

| Aba | Funções |
|---|---|
| Painel | Setas, contadores, acelerômetro, giroscópio e calibração |
| Tela | Salva o efeito para o próximo B1 e permite escolher rotação automática, ângulo fixo ou ajuste do topo |
| 16 vias | Estados, sinais brutos, frequência, fatores de conversão e exportação de uma leitura em JSON |
| Wi-Fi | Busca de redes, cadastro manual, estado da conexão e remoção da rede salva |

O portal funciona localmente por HTTP. A placa gera as chaves do ponto de acesso e da rede local e guarda preferências na memória NVS. O firmware não adiciona criptografia às credenciais salvas. Use uma rede confiável e mantenha os QR privados. Este documento não inclui senhas nem chaves.

### Calibração do sensor

Apoie o GY-521 plano e imóvel, com o eixo Z vertical. Em **Calibrar**, toque B3 ou use o botão correspondente no portal. O firmware coleta 200 amostras com intervalo mínimo de 10 ms. Aguarde a indicação **Ajuste salvo**.

O ajuste corrige os desvios de X, Y e giro, preservando aproximadamente +1 g ou −1 g em Z. Movimento excessivo ou inclinação incompatível rejeitam o ajuste e preservam o anterior. O procedimento usa uma posição. Girar a imagem do LCD não altera os eixos do sensor.

## 5. Conector de 16 vias da moto

T01 a T16 são etiquetas locais da V12, seguindo a tabela impressa na placa do painel, linha por linha, da esquerda para a direita, com a trava embaixo. A vista do plugue pode estar espelhada. **A numeração e as funções não foram confirmadas em um esquema Honda da moto real.**

| Via | Identificação provisória | GPIO | Estado na partida | Leitura prevista após interface |
|---|---|---|---|---|
| T01 | IGN · pós-chave | 18 | Desativada | Nível alto ou baixo |
| T02 | LT · seta esquerda | 4 | Ativa | PC817, estado e ativações |
| T03 | SIDE · cavalete | 17 | Desativada | Nível alto ou baixo |
| T04 | BK · desconhecida | — | Sem GPIO | Identificar |
| T05 | FUEL · combustível | 6 | Desativada | ADC1 bruto |
| T06 | N? · possível neutro | 16 | Desativada | Nível alto ou baixo |
| T07 | GND A | — | Sem GPIO | Identificar retorno |
| T08 | Temp · possível temperatura | 14 | Desativada | ADC2 bruto, se aplicável |
| T09 | REV · rotação | 15 | Desativada | Bordas de subida e Hz |
| T10 | BAT+ · possível positivo permanente | 13 | Desativada | ADC2 bruto após proteção |
| T11 | SPD · velocidade | 7 | Desativada | Bordas de subida e Hz |
| T12 | GND B | — | Sem GPIO | Identificar retorno |
| T13 | SPD+ · possível alimentação do sensor | — | Sem GPIO | Manter livre |
| T14 | RT · seta direita | 5 | Ativa | PC817, estado e ativações |
| T15 | GND C | — | Sem GPIO | Identificar retorno |
| T16 | LP · desconhecida | — | Sem GPIO | Identificar |

**Como interpretar as leituras**

- LT e RT usam lógica ativa em nível baixo e filtro de 15 ms. Os contadores registram novas ativações desde a partida. Uma entrada inativa também pode estar sem sinal conectado.
- As outras oito entradas com GPIO podem ser habilitadas uma a uma pelo portal após validar a interface de cada sinal. Voltam a ficar desativadas ao reiniciar. Os seis contatos restantes não têm GPIO.
- As leituras analógicas vão de 0 a 4095. O código retorna −1 se a aquisição falhar. Verifique a disponibilidade do ADC2 com Wi-Fi. Não há conversão validada para litros, temperatura ou tensão da bateria.
- REV e SPD contam bordas de subida. A frequência usa uma janela de aproximadamente 1 s. Os fatores ficam na aba aberta do navegador e devem vir de medições reais.
- **RPM** = 60 × frequência de REV em Hz ÷ pulsos por volta do motor.
- **Velocidade em km/h** = 3,6 × circunferência real da roda em metros × frequência de SPD em Hz ÷ pulsos por volta da roda.

A extensão de teste deve preservar o painel original. Não una GND A, B e C por suposição. Não use SPD+ para alimentar o ESP. Antes de qualquer ligação à moto, é preciso validar função, referência, polaridade, amplitude, transientes, carga admissível e proteção de cada canal. A alimentação automotiva requer avaliação separada. O XL6019 ainda não foi validado para essa instalação.

## 6. Arquivos e reprodução do firmware

Pasta do projeto no PC original — `E:\downloads\teste`. As referências anteriores ficam em `E:\downloads\Twister-V12.md` e `E:\downloads\Twister-V12.html`.

| Arquivo | Conteúdo |
|---|---|
| [TwisterS3-V15.zip](TwisterS3-V15.zip) | Versão arquivada com código, binários, README e script |
| [TwisterS3.ino](TwisterS3/TwisterS3.ino) | Inicialização, laço principal e comandos da serial |
| [Display.h](TwisterS3/Display.h) | SPI, QR, desenho e animações |
| [Screens.h](TwisterS3/Screens.h) | Botões e navegação manual |
| [Orientation.h](TwisterS3/Orientation.h) | Filtro de orientação e estimativa dos giros no plano horizontal |
| [rotation.cpp](tests/rotation.cpp) | Testes sintéticos de orientação com C++17 |
| [Inputs.h](TwisterS3/Inputs.h) | MPU-6050, calibração, setas, pulsos e ADC |
| [TwisterNet.h](TwisterS3/TwisterNet.h) | Rede, armazenamento, DNS, servidor e API |
| [Portal.h](TwisterS3/Portal.h) | HTML, CSS e JavaScript servidos pelo ESP |
| `qrcodegen.c` e `qrcodegen.h` | Gerador de QR de Nayuki v1.8.0, licença MIT |
| [Compilar.ps1](Compilar.ps1) | Compilação local e gravação opcional |

O projeto usa Arduino-ESP32 3.3.12, Adafruit ST7735 and ST7789 Library 1.12.0, Adafruit GFX Library 2.0.1, Adafruit BusIO 1.17.4 e ArduinoJson 7.4.3. O ambiente local está em `.tools` e não acompanha o ZIP.

**Placa** — ESP32S3 Dev Module, flash de 16 MB, partição `app3M_fat9M_16MB`, PSRAM OPI, CDC no boot desligado para o CH343.

No PowerShell, a partir da pasta do projeto, a primeira linha compila. A segunda compila e grava. Confira a porta USB atual e feche o monitor serial antes de gravar.

```powershell
.\Compilar.ps1
.\Compilar.ps1 -Porta COM9
```

**Serial a 115200 baud.** Envie `?` para ler o estado em JSON ou `w` para contar as redes disponíveis. O campo `uptime` mostra os segundos desde o último reinício. O campo `page` identifica a página base de 0 a 4. Durante uma animação, `playing` indica movimento e `showingEffect` continua verdadeiro enquanto o último quadro estiver retido. A versão manual removeu os atalhos seriais que simulavam botões.

O JSON inclui os campos `rot` (0 a 3), `autoRot` (modo), `canAlign` (posição estável para alinhar) e `mount` (compensação em quartos de volta).

A API local oferece `GET /api/status`, `GET /api/networks` e `POST /api/set`. A interface consulta o estado aproximadamente a cada 650 ms. O JSON exportado é uma captura instantânea. Não há histórico contínuo de viagem.

**Identificação do binário gravado** — SHA-256 de `firmware/TwisterS3.ino.bin` em 22/12/2026.

```text
4BC821D4127A73A8AF7A21BBA3A70A1ACD8B81311B0072F3485C162F4C19B4F0
```

## 7. Próximas verificações

- [ ] Identificar a placa exata do LCD e conferir as tensões antes de instalar outro módulo.
- [ ] Testar o display íntegro com QR parado, Wi-Fi ativo e as três animações. Registrar tempo até qualquer falha e estado da serial.
- [ ] Confirmar no celular o acesso direto, a rede oculta, o acesso LAN, a rotação e a exportação JSON.
- [ ] Calibrar o MPU-6050 e confirmar a persistência do ajuste após reiniciar.
- [ ] Validar separadamente os dois PC817 em bancada e comparar dez pulsos conhecidos com a contagem no portal.
- [ ] Documentar as 16 vias com medições e validar as interfaces antes de conectar o ESP.
- [ ] Avaliar separadamente a alimentação protegida, a fixação, o alívio de esforço dos cabos e a vedação.

### Ficha para o próximo ensaio

| Data e instrumento | Ponto | Referência | Condição | Leitura | Resultado ou ação |
|---|---|---|---|---|---|
| — | A34 | A33 | USB, tela removida | — | Conferir alimentação |
| — | VCC da tela | GND da tela | Tela íntegra e Wi-Fi ativo | — | Verificar estabilidade |
| — | LT / RT | Lado lógico isolado | Pulsos conhecidos em bancada | — | Comparar contagens |
| — | T__ e cor do fio | Retorno confirmado | OFF / ON / acionado | — | Registrar níveis e função |

## Referências técnicas

A [pinagem da ESP32-S3-DevKitC-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) e as [orientações elétricas da Espressif](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html) servem para conferir a placa real. A [ficha do ST7789V2](https://files.waveshare.com/wiki/ESP32-S3-LCD-1.69/ST7789V2.pdf#page=44) é uma referência de temporização para a família de controladores. O fabricante do módulo específico ainda precisa ser identificado. Para a futura etapa de alimentação, consulte a [referência de proteção automotiva da Texas Instruments](https://www.ti.com/tool/TIDA-01167).
