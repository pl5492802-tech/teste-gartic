// test_ui_shots.cpp - joga uma partida simulando o controle e salva capturas de tela (PPM) para conferir o visual
// g++ -std=c++98 -Wall -Wextra -o test_ui_shots test_ui_shots.cpp gartic_app.cpp gartic_client.cpp gartic_net.cpp gartic_render.cpp
// uso: ./test_ui_shots <porta> <pasta_saida>
#include "gartic_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <string>

static int fails = 0;
static void Check(const char* name, bool ok) { printf("%s %s\n", ok ? "OK   " : "FALHA", name); if (!ok) fails++; }

static GarticApp* gApp; static GarticClient* gBot; static GarticClient* gBot2; static GSoftRenderer* gR; static std::string gOut;

static void Frames(int n, const GInput& in) {
    for (int i = 0; i < n; i++) { gApp->Update(in); gBot->Update(); gBot2->Update(); usleep(16000); }
}
static void Idle(int ms) { GInput in; Frames(ms / 16 + 1, in); }
static void Press(int which, int hold = 2) {   // 0 up 1 down 2 left 3 right 4 A 5 B 6 X 7 Y 8 start
    GInput in;
    switch (which) { case 0: in.up = true; break; case 1: in.down = true; break; case 2: in.left = true; break; case 3: in.right = true; break;
        case 4: in.a = true; break; case 5: in.b = true; break; case 6: in.x = true; break; case 7: in.y = true; break; case 8: in.start = true; break; }
    Frames(hold, in);
    Idle(60);
}
static void Shot(const char* name) {
    gApp->Render(*gR);
    std::string p = gOut + "/" + name + ".ppm";
    gR->SavePPM(p.c_str());
}
static bool WaitFor(bool (*cond)(), int ms) {
    for (int t = 0; t < ms; t += 16) { Idle(16); if (cond()) return true; }
    return false;
}
static bool InMenu()   { return gApp->ScreenId() == 1; }
static bool InRoom()   { return gApp->ScreenId() == 4; }
static bool Drawing()  { return gApp->client.phase == GPH_DRAW; }
static bool BotInRoom(){ return gBot->inRoom; }

static void PlayerDrawsSomething() {
    // stick em circulo com A segurado
    for (int i = 0; i < 90; i++) {
        GInput in; in.a = true;
        in.lx = (float)cos(i * 0.12); in.ly = (float)sin(i * 0.12);
        if (i % 30 == 0) { in.right = true; }   // troca de cor de vez em quando
        gApp->Update(in); gBot->Update(); gBot2->Update(); usleep(16000);
    }
    Idle(100);
}

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : 7777;
    gOut = argc > 2 ? argv[2] : ".";
    GarticApp app; GarticClient bot, bot2; GSoftRenderer rr(1280, 720);
    gApp = &app; gBot = &bot; gBot2 = &bot2; gR = &rr;
    app.SetDefaults("127.0.0.1", port, "Ana");

    Idle(100); Shot("01_conectar");
    Check("comeca na tela de conexao", app.ScreenId() == 0);
    Press(4);                                  // A em CONECTAR
    Check("entra no menu apos conectar", WaitFor(InMenu, 3000));
    Shot("02_menu");

    Press(1); Press(1);                        // CRIAR SALA
    Press(4);
    Check("abre tela de criar sala", app.ScreenId() == 3);
    Press(1); Press(1);                        // TIPO
    Press(3);                                  // alterna para privada
    Shot("03_criar");
    Press(1); Press(1);                        // CRIAR
    Press(4);
    Check("entra na sala privada", WaitFor(InRoom, 3000));
    Check("sala tem codigo e sou dono", app.client.roomCode.size() == 4 && app.client.isHost);
    Idle(200); Shot("04_lobby_sozinho");

    bot.Connect("127.0.0.1", port, "Beto");
    Idle(400);
    bot.JoinCode(app.client.roomCode);
    Check("bot entra pelo codigo", WaitFor(BotInRoom, 3000));
    Idle(300); Shot("05_lobby_2_jogadores");
    Press(8);                                  // START
    Check("partida comeca", WaitFor(Drawing, 3000));
    Idle(300);

    bool shotDrawer = false, shotGuesser = false;
    for (int round = 0; round < 2; round++) {
        if (!WaitFor(Drawing, 9000)) { Check("rodada iniciou", false); break; }
        Idle(300);
        if (app.client.iAmDrawer()) {
            Check("desenhista ve a palavra", !app.client.word.empty());
            PlayerDrawsSomething();
            Check("tracos chegaram ao bot", bot.newStrokes.size() > 5);
            if (!shotDrawer) { Shot("06_desenhista"); shotDrawer = true; }
            std::string w = app.client.word;
            bot.SendGuess(w);
            Idle(700);
            Shot(round == 0 ? "08_fim_rodada_a" : "08_fim_rodada_b");
        } else {
            for (int i = 0; i < 40; i++) {
                GStroke s; s.x1 = 100 + i * 15; s.y1 = 200 + (int)(150 * sin(i * 0.3)); s.x2 = s.x1 + 15;
                s.y2 = 200 + (int)(150 * sin((i + 1) * 0.3)); s.color = 2 + (i / 10); s.size = 3;
                bot.SendStroke(s); Idle(20);
            }
            Idle(300);
            Check("tracos do bot apareceram no canvas do palpiteiro", app.CanvasInkPixels() > 500);
            if (!shotGuesser) { Shot("07_palpiteiro"); shotGuesser = true; }
            Press(4);                          // abre teclado
            Idle(100); Shot("09_teclado");
            Check("teclado abriu", app.OskIsOpen());
            Press(5);                          // cancela
            Check("teclado fechou", !app.OskIsOpen());
            app.client.SendGuess(bot.word);
            Idle(700);
        }
    }
    Idle(6500);
    Shot("10_fim_jogo_ou_lobby");
    Check("jogo terminou e voltou ao lobby", app.client.phase == GPH_LOBBY);

    // sair da sala
    GInput back; back.back = true; Frames(2, back); Idle(300);
    Check("saiu da sala e voltou ao menu", app.ScreenId() == 1);
    // salas publicas para a lista: uma com senha (bot) e uma rapida (bot2)
    bot.LeaveRoom(); Idle(300);
    bot.CreateRoom("Sala do Beto", 6, false, "123");
    bot2.Connect("127.0.0.1", port, "Carla"); Idle(400);
    bot2.QuickMatch(); Idle(500);
    Press(1); Press(4);
    Check("abre lista de salas", app.ScreenId() == 2);
    Idle(500); app.client.RefreshRooms(); Idle(400);
    Check("lista mostra 2 salas abertas", app.client.rooms.size() == 2);
    Shot("11_lista_salas");

    Press(4);                                  // sala com senha
    Check("pede a senha", app.OskIsOpen());
    Press(0); Press(4); Press(3); Press(4);    // digita "12" (errada)
    Press(8);                                  // OK
    Idle(500);
    Check("senha errada: nao entra e mostra erro", app.ScreenId() == 2 && !app.client.lastError.empty());
    Press(4);                                  // tenta de novo
    Press(0); Press(4); Press(3); Press(4); Press(3); Press(4);   // "123"
    Shot("12_teclado_senha");
    Press(8);
    Check("senha certa: entra na sala", WaitFor(InRoom, 3000));
    Check("entrou na sala certa", app.client.roomName == "Sala do Beto");
    Idle(300); Shot("13_sala_publica");

    printf(fails ? "\n%d falha(s)\n" : "\nTUDO CERTO\n", fails);
    return fails ? 1 : 0;
}
