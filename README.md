# Gartic 360 - desenhe e adivinhe no Xbox 360

Jogo online de desenhar e adivinhar, de 2 a 12 jogadores por sala, com:

- **Salas disponiveis** (lista com vagas, cadeado e se esta em jogo)
- **Partida rapida** (entra na sala publica mais cheia ou cria uma)
- **Sala privada** (nao aparece na lista, so entra com codigo de 4 letras)
- **Sala com senha** (aparece na lista com cadeado)

O Xbox so faz conexao **de saida**, entao **nao precisa mexer no roteador** de ninguem.
So o servidor precisa estar num lugar com IP publico (VPS).

```
gartic360/
  server/   servidor Node.js (sem dependencias) + teste com bots
  client/   cliente C++03 para o Xbox 360 (rede, estado, telas) + testes no PC
  docs/     capturas de tela geradas pelos testes
```

## O que foi testado e o que NAO foi

Testado aqui (Linux, de verdade, com o servidor rodando):

- Servidor: 22 verificacoes com bots (4 jogadores, sala privada, senha certa/errada, fila com 10 jogadores, desenhista saindo no meio, chute certo/errado, anti-spoiler do chat).
- Cliente C++: compila com `-std=c++98 -Wall -Wextra` sem avisos; 21 verificacoes contra o servidor real.
- Telas: simulei o controle (menus, criar sala, teclado na tela, desenhar com analogico, entrar em sala com senha) e conferi as capturas em `docs/`.

**Nao testado: rodar no Xbox 360 de verdade.** Eu nao tenho o XDK/xsdk aqui para compilar para o console.
Tudo que depende do console esta isolado em 2 pontos pequenos (veja "Integrar no seu projeto"):
o arquivo `client/gartic_net.cpp` (sockets) e a copia do framebuffer para a tela. Se algo falhar na primeira compilacao, o erro vai estar la.

## 1) Subir o servidor

Precisa de Node.js 16 ou mais novo. Nada para instalar.

```
cd server
node server.js              # porta 7777
PORT=9000 node server.js    # outra porta
```

Teste rapido (sobe um servidor temporario e roda 22 verificacoes):

```
node test_bots.js
```

### Na nuvem (VPS), 24 horas

1. Crie uma VPS (Oracle Cloud tem plano gratuito; Hetzner/Contabo sao baratas). Ubuntu serve.
2. Instale o Node: `sudo apt install -y nodejs`
3. Copie a pasta `server/` para `/opt/gartic360/`.
4. **Libere a porta 7777/TCP** no painel da VPS (na Oracle: Security List da VCN) e no firewall da maquina:
   `sudo ufw allow 7777/tcp` (e, na Oracle, `sudo iptables -I INPUT -p tcp --dport 7777 -j ACCEPT`).
   Isso e no servidor, nao no roteador de casa.
5. Rode como servico para voltar sozinho se cair:
   ```
   sudo cp gartic360.service /etc/systemd/system/
   sudo systemctl enable --now gartic360
   sudo systemctl status gartic360
   ```
6. O IP publico da VPS e o que voce digita no Xbox.

Sem VPS (so para testar em casa): rode `node server.js` no PC e use o IP do PC na rede local (ex.: 192.168.0.20). Funciona sem mexer no roteador, so dentro da mesma rede.

### Regras do jogo (ajuste no topo de `server.js`)

- Cada jogador desenha uma vez por partida; 80 s por rodada.
- Acertar vale 50 + ate 100 pontos pelo tempo que sobrou; o desenhista ganha 30 por acerto.
- A rodada acaba quando todos acertam ou o tempo termina.
- Dicas: uma letra aparece com metade do tempo e outra com 25%.
- Sala publica comeca sozinha 8 s depois de ter 2 jogadores. Sala privada: o dono aperta START.
- 130 palavras em portugues. Para usar as suas, crie `server/words.txt` (uma por linha).

### Seguranca ja embutida

- O servidor decide tudo: palavra secreta, quem acertou, pontos, senha, codigo. O console nunca recebe a palavra se nao for o desenhista.
- So o desenhista consegue mandar traco. Chat de quem acertou nao vaza para quem ainda nao acertou.
- Limites: 150 mensagens/s por jogador, 16 conexoes por IP (consoles na mesma casa dividem o IP; ajuste com `MAX_PER_IP`), 300 salas, linhas de ate 512 bytes, queda automatica de conexao parada por 60 s.
- Senha de sala e conferida no servidor. Atencao: o protocolo e texto puro (sem criptografia), entao nao reutilize senhas importantes.

## 2) Integrar no seu projeto Xbox 360

Copie para o seu projeto e adicione ao CMake/projeto:

```
client/gartic_net.h  gartic_net.cpp
client/gartic_client.h  gartic_client.cpp
client/gartic_render.h  gartic_render.cpp
client/gartic_app.h  gartic_app.cpp
```

No `main.cpp` (tela de 1280x720):

```cpp
#include "gartic_app.h"

GarticApp app;
GSoftRenderer fb(1280, 720);

// uma vez, ao iniciar:
app.SetDefaults("203.0.113.10", 7777, "Jogador");   // IP da sua VPS

// todo frame:
GInput in;
in.up = dpadUp;  in.down = dpadDown;  in.left = dpadLeft;  in.right = dpadRight;
in.a = btnA;  in.b = btnB;  in.x = btnX;  in.y = btnY;
in.lb = btnLB;  in.rb = btnRB;  in.start = btnStart;  in.back = btnBack;
in.lx = stickLX;  in.ly = stickLY;      // -1..1 (ly positivo = para cima)
in.rt = triggerR;                       // 0..1
app.Update(in);
app.Render(fb);
// copie fb.pixels (1280*720 uint32 ARGB) para a sua tela/textura, como nos outros jogos de software renderer
```

Se o seu projeto ja usa outro desenho (GPU/Xenos), implemente a classe `GRenderer` (4 funcoes: `FillRect`, `Text`, `TextWidth`, `Blit`) em vez de usar o `GSoftRenderer`.

### Sockets (`gartic_net.cpp`)

- Com `_XBOX` definido (XDK): usa Winsock + `XNetStartup` com `XNET_STARTUP_BYPASS_SECURITY`, necessario para falar com um IP comum.
- Sem `_XBOX`/`_WIN32`: usa sockets BSD (serve para Linux e deve servir para toolchains com API BSD). Se o seu xsdk precisar de uma chamada de inicializacao de rede propria, coloque em `NetInitOnce()`.
- Conecta so por **IP em texto** (`203.0.113.10`), nao por nome. O DNS do console costuma nao estar disponivel no homebrew.
- O codigo e C++03 (sem `auto`, lambdas, `nullptr`), para compilar em compiladores antigos.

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

## Protocolo (se quiser mexer)

Texto, uma mensagem por linha, campos separados por TAB. Resumo:

```
Cliente -> servidor: HELLO nick | LIST | CREATE nome max priv senha | JOIN id senha | JOINCODE codigo
                     QUICK | LEAVE | START | STROKE x1 y1 x2 y2 cor tam | CLEAR | GUESS texto | PING
Servidor -> cliente: WELCOME id nick | ROOMLIST/ROOM.../ROOMEND | JOINED ... | PLAYERS n ... | STATE fase rodada total tempo
                     WORD palavra (so desenhista) | HINT dica | TIME s | STROKE ... | CLEAR | CHAT | CORRECT | CLOSE
                     ROUNDEND palavra motivo | GAMEEND motivo | SYS texto | ERR texto | LEFT | HOST
```

Coordenadas dos tracos vao de 0 a 1000 (independente da resolucao).

## Testes no PC (opcional)

```
cd client
g++ -std=c++98 -Wall -Wextra -o test_client_core test_client_core.cpp gartic_client.cpp gartic_net.cpp
g++ -std=c++98 -Wall -Wextra -o test_ui_shots test_ui_shots.cpp gartic_app.cpp gartic_client.cpp gartic_net.cpp gartic_render.cpp
(em outro terminal: PORT=7777 node ../server/server.js)
./test_client_core 7777
./test_ui_shots 7777 pasta_das_capturas      # gera .ppm das telas
```

## Ideias para depois

- Salvar IP e nome do jogador em arquivo (hoje voltam ao padrao toda vez que abre o jogo).
- Fonte com minusculas e acentos (a fonte 5x7 embutida so tem maiusculas; acentos viram a letra base).
- Criptografia (TLS) se um dia o jogo for publico de verdade.
