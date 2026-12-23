# Twister S3 · Atualização do guia de montagem da tela ST7789

**23/12/2026 · Teste em bancada por USB · Firmware V16 · Tela IPS de 1,69″, 240 × 280**

Na tela de reposição, a iluminação voltou a funcionar com **um resistor de 1 kΩ entre VCC (3,3 V) e BLK**. O teste foi confirmado na bancada sem alterar o firmware. Para este módulo, substitua a indicação “BLK livre” no desenho e na tabela de ligações.

## Ligação para o guia

Inclua na lista de materiais **1 resistor de 1 kΩ**. Na versão de quatro faixas com tolerância de 5%, as cores são marrom, preto, vermelho e dourado. O resistor pode ser instalado em qualquer sentido.

```text
3,3 V do ESP32-S3 ──┬──────────────── VCC da tela
                    └───[ 1 kΩ ]──── BLK da tela
```

1. Desconecte o USB e qualquer outra fonte antes de mexer na montagem.
2. Localize **VCC** e **BLK** pelas inscrições na placa. Na vista frontal do módulo testado, com os pinos no alto, a ordem da esquerda para a direita é `GND  VCC  SCL  SDA  RES  DC  CS  BLK`.
3. Mantenha a alimentação de 3,3 V ligada diretamente ao VCC. Encaixe uma perna do resistor no grupo de contatos do VCC e a outra no grupo do BLK. O resistor fica apenas no ramo do BLK.
4. Confira se as pernas do resistor não encostam nos demais pinos. Reconecte o USB e verifique se a tela acende e mostra o QR de inicialização sem precisar tocar na placa.

| Sinal | Pino no desenho original | Ligação atualizada |
|---|---|---|
| VCC | B34 | Manter A34 → B29 (3,3 V) e acrescentar uma ponta do resistor no mesmo grupo de contatos de B34 |
| BLK | B40 | Ligar a outra ponta do resistor de 1 kΩ ao grupo de contatos de B40 |

As posições B34 e B40 são referências do desenho original. Se a protoboard estiver invertida ou a tela ocupar outras posições, siga os nomes impressos no módulo. As demais ligações permanecem iguais. Não é necessário reservar um GPIO.

**Limite do teste.** Esta ligação foi validada na tela de reposição. Para outra versão, confira a função do BLK na documentação do módulo. Não use 5 V nem substitua o resistor por um fio com base neste ensaio.

## Como reconhecer o sintoma

A tela original acendia com BLK livre. Na nova, o ESP32-S3 iniciava normalmente, mas a tela parecia apagada. No vídeo do teste, por volta de 1,6 s e 3,2 s, os textos “TWISTER” e “TUNEL” ficaram visíveis com brilho muito baixo quando o dedo se aproximou da região do BLK. A imagem já chegava ao LCD. A ligação com o resistor resolveu a falta de iluminação.

Se o sintoma voltar, ilumine a tela de lado com uma lanterna e procure texto ou o QR. Se houver imagem fraca, confira primeiro o resistor e os contatos de VCC, GND e BLK com a alimentação desligada. Evite pressionar o vidro ou os pinos.

## Por que a tela antiga funcionava com BLK livre?

O ST7789 identifica o controlador da imagem. O circuito de iluminação pode variar entre placas. Uma possibilidade é que a tela antiga já tivesse um resistor na própria placa mantendo BLK em nível alto. Na nova, o resistor externo liga BLK a 3,3 V e pode cumprir essa função, chamada *pull-up*. A diferença exata entre os circuitos permanece sem confirmação.

Como referência, o [manual do módulo MSP1691](https://www.lcdwiki.com/1.69inch_IPS_Module) descreve uma versão em que o nível alto no BLK acende a iluminação. O modelo exato das duas placas do projeto ainda não foi identificado.
