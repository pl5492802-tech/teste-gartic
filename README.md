# Gartic 360 - desenhe e adivinhe no Xbox 360

Jogo online de desenhar e adivinhar, de 2 a 12 jogadores por sala, **sem servidor seu e sem digitar IP**.

## Como o online funciona agora (MQTT)

- Todos os consoles falam com um **broker MQTT publico e gratis** (ele so repassa mensagens). O endereco dele vai **fixo dentro do jogo**; o jogador so digita o apelido.
- Quem **cria a sala** vira o "dono": o console dele roda as regras (palavra secreta, pontos, tempo, senha). Os outros entram pela lista de salas ou pelo codigo de 4 letras.
- Sala com senha: a senha e conferida pelo console do dono. Sala privada: nao aparece na lista, so entra com o codigo.
- Se o dono sair ou o console dele cair, a sala fecha para todos.
- O Xbox so faz conexao de saida: nao mexe no roteador.

Aviso honesto: o broker publico e aberto. Quem souber o topico consegue **ler** as mensagens (inclusive a palavra do desenhista) e a senha da sala trafega sem criptografia. Serve para jogar com amigos; nao use senhas importantes.

## Onde mudar o broker (um lugar so)

`CMakeLists.txt`, linha `GARTIC_HOST`: lista de brokers separados por virgula, tentados em ordem (padrao: `5.196.78.28,test.mosquitto.org,broker.hivemq.com`).
- Prefira **IP em texto** (nao precisa de DNS no console). Para conferir o IP atual de um broker, no PC: `ping test.mosquitto.org`.
- Nomes so funcionam se o console conseguir falar DNS (o jogo tem um cliente DNS proprio via UDP 8.8.8.8 / 1.1.1.1, nao testado no console).
- Se um broker mudar de IP ou sair do ar, troque a linha e rode o build de novo.

## Arquivos

```
client/gartic_mqtt.*    cliente MQTT 3.1.1 (QoS 0) em cima de gartic_net (sockets)
client/gartic_hub.*     regras da partida (porta do server/server.js), roda no dono da sala
client/gartic_words.*   palavras por tema (gerado de server/words_data.js)
client/gartic_client.*  junta tudo: lista de salas, entrar, criar, partida rapida
client/gartic_app.*     telas; gartic_render.* desenho; main.cpp ponte com o xsdk
server/mini_broker.js   broker MQTT minimo so para testar no PC
server/server.js        servidor TCP antigo (NAO e mais usado pelo jogo)
```

## Topicos MQTT

```
g360/v1/list/req            pedido de lista (os donos de sala escutam)
g360/v1/list/res/<id>       resposta so para quem pediu
g360/v1/r/<sala>/up         jogador -> dono   ("<id>\tCOMANDO\t...")
g360/v1/r/<sala>/dn/all     dono -> todos     |  .../dn/<id>  dono -> um jogador
```

## Testar no PC (sem internet)

```
node server/mini_broker.js 1890 &
cd client
g++ -std=c++11 -o test_mqtt_game test_mqtt_game.cpp gartic_client.cpp gartic_hub.cpp gartic_words.cpp gartic_mqtt.cpp gartic_net.cpp
./test_mqtt_game 127.0.0.1 1890      # 3 consoles simulados: lista, senha, codigo, desenho, palpites, saida
```

## O que NAO foi testado

Rodar no Xbox 360 de verdade (nao tenho o console nem o xsdk aqui). Os pontos de risco estao em `client/gartic_net.cpp` (sockets do xsdk) e no acesso do console aos brokers publicos (porta 1883).

## Controles

| Onde | Botao | Acao |
|---|---|---|
| Menus | direcional / analogico, A, B | navegar, escolher, voltar |
| Teclado na tela | A digita, X apaga, Y espaco, START confirma, B cancela | |
| Sala (lobby) | START (dono) | iniciar a partida |
| Sala | A ou Y | digitar palpite / mensagem |
| Desenhista | analogico esquerdo | mover o cursor |
| | RT ou A | desenhar |
| | direcional esq/dir | trocar cor (16 cores) |
| | LB / RB | pincel menor / maior |
| | X | borracha |
| | Y | limpar tudo |
| Sala | BACK | sair da sala |

## Protocolo interno (linhas de texto, campos separados por TAB)

Igual ao do servidor antigo, agora trafegando dentro de mensagens MQTT. Extras: `CLOSED motivo` (dono saiu) e `CLEARD` (desenhista limpou a tela).

## Aviso: nao deixe copias dos arquivos na raiz

`main.cpp` fica na raiz e faz `#include "gartic_app.h"`. O compilador procura primeiro ao lado do `main.cpp`, entao uma copia velha de `gartic_app.h` (ou `gartic_render.h`, `gartic_assets.h`) na raiz vence a de `client/`. O `main.cpp` passa a achar que a classe `GarticApp` e menor do que realmente e, ao rodar, o jogo escreve fora da area reservada e trava no fim da rodada. Os arquivos do jogo vivem **so** em `client/`.
