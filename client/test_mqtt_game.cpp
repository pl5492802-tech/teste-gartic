// test_mqtt_game.cpp - 3 consoles simulados jogando por MQTT (precisa de um broker: node server/mini_broker.js 1890)
// Uso: ./test_mqtt_game 127.0.0.1 1890
#include "gartic_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails = 0;
#define CHECK(c, msg) do { if (c) printf("OK    %s\n", msg); else { printf("FALHOU %s\n", msg); fails++; } } while (0)

static GarticClient *A, *B, *C;
static void Pump(int ms) {
    unsigned end = GarticTickMs() + ms;
    while ((int)(end - GarticTickMs()) > 0) { A->Update(); B->Update(); C->Update(); usleep(5000); }
}
template <class F> static bool Until(int ms, F f) {
    unsigned end = GarticTickMs() + ms;
    while ((int)(end - GarticTickMs()) > 0) { A->Update(); B->Update(); C->Update(); if (f()) return true; usleep(5000); }
    return false;
}
static bool Chat(GarticClient* c, const char* sub) {
    for (size_t i = 0; i < c->chat.size(); i++) if (c->chat[i].text.find(sub) != std::string::npos) return true;
    return false;
}

int main(int argc, char** argv) {
    setvbuf(stdout, 0, _IONBF, 0);
    std::string broker = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? atoi(argv[2]) : 1883;
    GarticClient a, b, c; A = &a; B = &b; C = &c;
    a.Connect(broker.c_str(), port, "Ana"); b.Connect(broker.c_str(), port, "Beto"); c.Connect(broker.c_str(), port, "Caio");
    CHECK(Until(3000, [] { return A->GetConn() == GarticClient::C_ONLINE && B->GetConn() == GarticClient::C_ONLINE && C->GetConn() == GarticClient::C_ONLINE; }), "3 consoles conectaram no broker");
    CHECK(a.myId != b.myId && b.myId != c.myId, "ids diferentes");

    // sala publica com senha, criada pela Ana
    a.CreateRoom("Sala da Ana", 4, false, "123", "pt", "animais");
    CHECK(Until(1000, [] { return A->inRoom; }) && a.isHost, "Ana criou a sala e e dona");
    Pump(1700); b.roomsUpdated = false;   // espera a busca automatica do login terminar
    b.RefreshRooms();
    CHECK(Until(3000, [] { return B->roomsUpdated; }) && b.rooms.size() == 1 && b.rooms[0].locked && b.rooms[0].name == "Sala da Ana", "Beto ve a sala com cadeado na lista");
    // senha errada
    if (b.rooms.empty()) { printf("sem salas, abortando\n"); return 1; }
    b.JoinRoom(b.rooms[0].id, "999");
    CHECK(Until(2000, [] { return B->lastError.find("Senha") != std::string::npos; }) && !b.inRoom, "senha errada e recusada");
    b.lastError.clear();
    b.JoinRoom(b.rooms[0].id, "123");
    CHECK(Until(2000, [] { return B->inRoom; }) && !b.isHost, "Beto entrou com a senha certa");
    CHECK(Until(1000, [] { return A->players.size() == 2 && B->players.size() == 2; }), "os dois veem 2 jogadores");

    // sala privada com codigo criada pelo Caio? (o Caio ja cria a dele)
    c.CreateRoom("Secreta", 4, true, "", "pt", "todos");
    CHECK(Until(1000, [] { return C->inRoom; }) && c.roomCode.size() == 4, "Caio criou sala privada com codigo de 4 letras");
    std::string code = c.roomCode;
    a.LeaveRoom();   // a Ana e a dona da sala 1: fecha a sala, o Beto volta ao menu
    CHECK(Until(2000, [] { return !A->inRoom && !B->inRoom; }) && b.lastError.find("encerrada") != std::string::npos, "dono saiu: sala fechada para todos");
    a.JoinCode("zzzz");
    CHECK(Until(6000, [] { return A->lastError.find("Codigo invalido") != std::string::npos; }), "codigo errado da erro (timeout)");
    a.JoinCode(code);
    CHECK(Until(2000, [] { return A->inRoom; }) && a.roomName == "Secreta", "Ana entrou na sala privada pelo codigo");
    b.JoinCode(code);
    CHECK(Until(2000, [] { return B->inRoom && C->players.size() == 3; }), "Beto tambem entrou, 3 jogadores");

    // so o dono inicia
    a.lastError.clear(); a.StartGame();
    CHECK(Until(1000, [] { return A->lastError.find("dono") != std::string::npos; }), "convidado nao consegue iniciar");
    c.StartGame();
    CHECK(Until(2000, [] { return C->phase == GPH_DRAW && A->phase == GPH_DRAW && B->phase == GPH_DRAW; }), "partida iniciou nos 3");
    GarticClient* cl[3] = { &a, &b, &c };
    GarticClient* drawer = 0; for (int i = 0; i < 3; i++) if (cl[i]->iAmDrawer()) drawer = cl[i];
    CHECK(drawer != 0, "um desenhista definido");
    CHECK(Until(1000, [&] { return !drawer->word.empty(); }), "so o desenhista recebeu a palavra");
    int withWord = 0; for (int i = 0; i < 3; i++) if (!cl[i]->word.empty()) withWord++;
    CHECK(withWord == 1, "os outros nao veem a palavra (so a dica)");
    std::string secret = drawer->word;
    GarticClient* g1 = 0; GarticClient* g2 = 0; for (int i = 0; i < 3; i++) if (cl[i] != drawer) { if (!g1) g1 = cl[i]; else g2 = cl[i]; }
    for (int i = 0; i < 3; i++) cl[i]->newStrokes.clear();
    GStroke s; s.x1 = 100; s.y1 = 100; s.x2 = 200; s.y2 = 220; s.color = 3; s.size = 2;
    drawer->SendStroke(s);
    CHECK(Until(1500, [&] { return g1->newStrokes.size() >= 1 && g2->newStrokes.size() >= 1; }), "traco do desenhista chega aos outros");
    Pump(200);
    CHECK(drawer->newStrokes.empty(), "desenhista nao recebe o proprio traco de volta");
    g1->SendGuess("zzzzzz");
    Pump(450);                       // o servidor limita 1 mensagem a cada 400 ms por jogador
    g1->SendGuess(secret);
    CHECK(Until(1500, [&] { return Chat(g1, "acertou") && Chat(g2, "acertou"); }), "acerto aparece para todos");
    usleep(450000);
    g2->SendGuess(secret.substr(0, secret.size() - 1) + "q");   // quase
    CHECK(Until(1500, [&] { return Chat(g2, "Quase"); }), "palpite quase certo avisa \"Quase la\"");
    Pump(450);
    g2->SendGuess(secret);
    CHECK(Until(3000, [&] { return drawer->evRoundEnd && g1->evRoundEnd; }), "rodada acabou quando todos acertaram");
    int sc = 0; for (size_t i = 0; i < drawer->players.size(); i++) if (drawer->players[i].id == drawer->myId) sc = drawer->players[i].score;
    CHECK(sc >= 60, "desenhista pontuou (+30 por acerto)");

    // convidado sai no meio; depois o dono fecha
    b.LeaveRoom();
    CHECK(Until(2000, [] { return !B->inRoom && C->players.size() == 2; }), "convidado saiu e a lista dos outros atualizou");
    c.LeaveRoom();
    CHECK(Until(2000, [] { return !C->inRoom && !A->inRoom; }), "dono saiu, sala encerrada");
    printf(fails ? "\n%d FALHA(S)\n" : "\nTUDO CERTO\n", fails);
    return fails ? 1 : 0;
}
