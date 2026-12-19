// test_client_core.cpp - testa o cliente C++ contra o servidor real (roda no PC, nao no Xbox)
// g++ -std=c++98 -Wall -Wextra -o test_client_core test_client_core.cpp gartic_client.cpp gartic_net.cpp
#include "gartic_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int fails = 0;
static void Check(const char* name, bool ok) { printf("%s %s\n", ok ? "OK   " : "FALHA", name); if (!ok) fails++; }

static void Pump(GarticClient& a, GarticClient& b, int ms) {
    unsigned end = GarticTickMs() + ms;
    while (GarticTickMs() < end) { a.Update(); b.Update(); usleep(5000); }
}

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : 7777;
    GarticClient a, b;
    Check("A conecta", a.Connect("127.0.0.1", port, "Ana"));
    Check("B conecta", b.Connect("127.0.0.1", port, "Beto"));
    Pump(a, b, 400);
    Check("A online com id", a.GetConn() == GarticClient::C_ONLINE && !a.myId.empty());
    Check("B online com id", b.GetConn() == GarticClient::C_ONLINE && !b.myId.empty());

    a.CreateRoom("Teste Privada", 4, true, "");
    Pump(a, b, 300);
    Check("A criou sala privada com codigo", a.inRoom && a.roomCode.size() == 4 && a.isHost);

    b.RefreshRooms(); Pump(a, b, 300);
    bool seen = false;
    for (size_t i = 0; i < b.rooms.size(); i++) if (b.rooms[i].name == "Teste Privada") seen = true;
    Check("sala privada nao aparece na lista", !seen);

    b.JoinCode(a.roomCode); Pump(a, b, 300);
    Check("B entrou pelo codigo", b.inRoom && b.players.size() == 2 && a.players.size() == 2);
    Check("A ainda e o dono", a.isHost && !b.isHost);

    a.StartGame(); Pump(a, b, 500);
    Check("jogo em fase de desenho", a.phase == GPH_DRAW && b.phase == GPH_DRAW);
    GarticClient* drawer = a.iAmDrawer() ? &a : &b;
    GarticClient* guesser = a.iAmDrawer() ? &b : &a;
    Check("desenhista ve a palavra", !drawer->word.empty());
    Check("quem chuta ve so a dica", guesser->word.empty() && !guesser->hint.empty());
    Check("dica tem o tamanho certo", guesser->hint.size() == drawer->word.size() * 2 - 1);

    GStroke s; s.x1 = 100; s.y1 = 200; s.x2 = 300; s.y2 = 400; s.color = 5; s.size = 2;
    drawer->SendStroke(s); Pump(a, b, 300);
    Check("traco chegou", guesser->newStrokes.size() == 1 && guesser->newStrokes[0].x2 == 300 && guesser->newStrokes[0].color == 5);

    guesser->SendGuess("errado"); Pump(a, b, 600);
    bool gotChat = false;
    for (size_t i = 0; i < drawer->chat.size(); i++) if (drawer->chat[i].kind == 0 && drawer->chat[i].text == "errado") gotChat = true;
    Check("chute errado aparece no chat", gotChat);

    guesser->SendGuess(drawer->word); Pump(a, b, 500);
    bool gotCorrect = false;
    for (size_t i = 0; i < guesser->chat.size(); i++) if (guesser->chat[i].kind == 2) gotCorrect = true;
    Check("acerto registrado", gotCorrect);
    Check("round terminou (so 1 chutador)", a.evRoundEnd && b.evRoundEnd);
    int gs = 0;
    for (size_t i = 0; i < guesser->players.size(); i++) if (guesser->players[i].id == guesser->myId) gs = guesser->players[i].score;
    Check("pontuacao subiu", gs >= 50);

    b.LeaveRoom(); Pump(a, b, 500);
    Check("B saiu da sala", !b.inRoom);
    Check("A segue na sala e fim de jogo", a.inRoom && a.evGameEnd);

    // fila rapida
    a.LeaveRoom(); Pump(a, b, 300);
    a.QuickMatch(); b.QuickMatch(); Pump(a, b, 500);
    Check("fila: os dois na mesma sala", a.inRoom && b.inRoom && a.roomId == b.roomId);

    a.Disconnect();
    Pump(a, b, 400);
    Check("A desconectou", a.GetConn() == GarticClient::C_OFF);

    printf(fails ? "\n%d falha(s)\n" : "\nTUDO CERTO\n", fails);
    return fails ? 1 : 0;
}
