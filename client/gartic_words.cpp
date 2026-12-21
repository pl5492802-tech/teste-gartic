// gartic_words.cpp - GERADO de server/words_data.js (node gen_words.js). Nao edite a mao.
#include "gartic_words.h"
#include <string.h>

static const char* const W_animais_pt[] = {"gato","cachorro","cavalo","vaca","porco","ovelha","galinha","pato","coelho","rato","elefante","girafa","leao","tigre","urso","macaco","zebra","hipopotamo","crocodilo","cobra","tartaruga","sapo","peixe","tubarao","baleia","golfinho","polvo","caranguejo","pinguim","coruja","aguia","papagaio","borboleta","abelha","aranha","formiga","joaninha","minhoca","camelo","canguru","panda","lobo","raposa","gorila","foca","morcego","cervo","esquilo","pavao","flamingo","lagarto","jacare","cisne","pombo"};
static const char* const W_animais_es[] = {"gato","perro","caballo","vaca","cerdo","oveja","gallina","pato","conejo","raton","elefante","jirafa","leon","tigre","oso","mono","cebra","hipopotamo","cocodrilo","serpiente","tortuga","rana","pez","tiburon","ballena","delfin","pulpo","cangrejo","pinguino","buho","aguila","loro","mariposa","abeja","arana","hormiga","mariquita","lombriz","camello","canguro","panda","lobo","zorro","gorila","foca","murcielago","ciervo","ardilla","pavo","flamenco","lagarto","caiman","cisne","paloma"};
static const char* const W_comida_pt[] = {"pizza","hamburguer","sorvete","bolo","biscoito","chocolate","pao","queijo","ovo","leite","cafe","suco","banana","maca","laranja","morango","melancia","abacaxi","uva","limao","cenoura","tomate","batata","milho","arroz","feijao","macarrao","sopa","sanduiche","salada","pipoca","pastel","churrasco","sushi","taco","pudim","brigadeiro","donut","cereja","pera","coco","mel","manteiga","presunto","salsicha","omelete","torta"};
static const char* const W_comida_es[] = {"pizza","hamburguesa","helado","pastel","galleta","chocolate","pan","queso","huevo","leche","cafe","zumo","platano","manzana","naranja","fresa","sandia","pina","uva","limon","zanahoria","tomate","patata","maiz","arroz","frijoles","espaguetis","sopa","bocadillo","ensalada","palomitas","empanada","barbacoa","sushi","taco","flan","caramelo","donut","cereza","pera","coco","miel","mantequilla","jamon","salchicha","tortilla","tarta"};
static const char* const W_objetos_pt[] = {"telefone","computador","televisao","relogio","oculos","chave","porta","janela","cadeira","mesa","cama","sofa","lampada","espelho","tesoura","martelo","mochila","vassoura","balde","panela","garfo","faca","colher","copo","garrafa","prato","livro","caneta","lapis","caderno","violao","guitarra","piano","tambor","microfone","camera","bateria","controle","fone","cadeado","vela","guardachuva","escada","tapete","cortina","travesseiro","geladeira","fogao","ventilador"};
static const char* const W_objetos_es[] = {"telefono","ordenador","television","reloj","gafas","llave","puerta","ventana","silla","mesa","cama","sofa","lampara","espejo","tijeras","martillo","mochila","escoba","cubo","cazuela","tenedor","cuchillo","cuchara","vaso","botella","plato","libro","boligrafo","lapiz","cuaderno","guitarra","piano","tambor","microfono","camara","bateria","mando","auriculares","candado","vela","paraguas","escalera","alfombra","cortina","almohada","nevera","cocina","ventilador"};
static const char* const W_natureza_pt[] = {"sol","lua","estrela","nuvem","chuva","neve","raio","arcoiris","vulcao","montanha","praia","ilha","deserto","floresta","cachoeira","rio","lago","mar","caverna","arvore","flor","folha","cacto","rosa","girassol","tornado","furacao","terremoto","onda","pedra","fogo","gelo","planeta","cometa","galaxia","ponte","campo","trovao","orvalho","pantano","geleira"};
static const char* const W_natureza_es[] = {"sol","luna","estrella","nube","lluvia","nieve","rayo","arcoiris","volcan","montana","playa","isla","desierto","bosque","cascada","rio","lago","mar","cueva","arbol","flor","hoja","cactus","rosa","girasol","tornado","huracan","terremoto","ola","piedra","fuego","hielo","planeta","cometa","galaxia","puente","campo","trueno","rocio","pantano","glaciar"};
static const char* const W_esportes_pt[] = {"futebol","basquete","volei","tenis","natacao","corrida","ciclismo","boxe","judo","golfe","surfe","skate","patins","esqui","ginastica","remo","xadrez","dama","dado","cartas","baralho","quebracabeca","bola","raquete","trave","rede","medalha","trofeu","apito","bandeira","boliche","pinguepongue","handebol","rugby","beisebol","escalada","mergulho","karate","pesca","arco"};
static const char* const W_esportes_es[] = {"futbol","baloncesto","voleibol","tenis","natacion","carrera","ciclismo","boxeo","judo","golf","surf","monopatin","patines","esqui","gimnasia","remo","ajedrez","damas","dado","cartas","baraja","rompecabezas","pelota","raqueta","porteria","red","medalla","trofeo","silbato","bandera","bolos","pingpong","balonmano","rugby","beisbol","escalada","buceo","karate","pesca","arco"};
static const char* const W_fantasia_pt[] = {"dragao","castelo","princesa","principe","rei","rainha","bruxa","mago","fada","duende","fantasma","vampiro","zumbi","monstro","alienigena","robo","ninja","pirata","cavaleiro","espada","escudo","coroa","tesouro","varinha","pocao","unicornio","sereia","gigante","anao","lobisomem","esqueleto","foguete","ovni","caldeirao","fenix","guerreiro"};
static const char* const W_fantasia_es[] = {"dragon","castillo","princesa","principe","rey","reina","bruja","mago","hada","duende","fantasma","vampiro","zombi","monstruo","extraterrestre","robot","ninja","pirata","caballero","espada","escudo","corona","tesoro","varita","pocion","unicornio","sirena","gigante","enano","licantropo","esqueleto","cohete","ovni","caldero","fenix","guerrero"};
static const char* const W_transportes_pt[] = {"carro","onibus","caminhao","moto","bicicleta","trem","metro","aviao","helicoptero","barco","navio","submarino","foguete","taxi","ambulancia","patinete","balao","trator","semaforo","aeroporto","estacao","ponte","jipe","lancha","canoa","teleferico","skate","carroca","triciclo","caminhonete","jetski"};
static const char* const W_transportes_es[] = {"coche","autobus","camion","moto","bicicleta","tren","metro","avion","helicoptero","barco","crucero","submarino","cohete","taxi","ambulancia","patinete","globo","tractor","semaforo","aeropuerto","estacion","puente","jeep","lancha","canoa","teleferico","monopatin","carreta","triciclo","furgoneta"};
static const char* const W_profissoes_pt[] = {"medico","enfermeiro","professor","policial","bombeiro","cozinheiro","padeiro","pintor","cantor","dentista","piloto","astronauta","fazendeiro","pescador","mecanico","eletricista","carteiro","juiz","soldado","palhaco","artista","fotografo","jornalista","advogado","engenheiro","bailarino","jardineiro","garcom","cientista","detetive","veterinario","lixeiro","motorista","atleta","construtor","barbeiro","costureira"};
static const char* const W_profissoes_es[] = {"medico","enfermero","profesor","policia","bombero","cocinero","panadero","pintor","cantante","dentista","piloto","astronauta","granjero","pescador","mecanico","electricista","cartero","juez","soldado","payaso","artista","fotografo","periodista","abogado","ingeniero","bailarin","jardinero","camarero","cientifico","detective","veterinario","basurero","conductor","atleta","constructor","barbero","costurera"};

struct Pool { const char* theme; const char* lang; const char* const* w; int n; };
static const Pool kPools[] = {
  {"animais","pt",W_animais_pt,54},
  {"animais","es",W_animais_es,54},
  {"comida","pt",W_comida_pt,47},
  {"comida","es",W_comida_es,47},
  {"objetos","pt",W_objetos_pt,49},
  {"objetos","es",W_objetos_es,48},
  {"natureza","pt",W_natureza_pt,41},
  {"natureza","es",W_natureza_es,41},
  {"esportes","pt",W_esportes_pt,40},
  {"esportes","es",W_esportes_es,40},
  {"fantasia","pt",W_fantasia_pt,36},
  {"fantasia","es",W_fantasia_es,36},
  {"transportes","pt",W_transportes_pt,31},
  {"transportes","es",W_transportes_es,30},
  {"profissoes","pt",W_profissoes_pt,37},
  {"profissoes","es",W_profissoes_es,37}
};

const char* GarticWordRandom(const char* lang, const char* theme, unsigned r) {
    const char* L = (lang && strcmp(lang, "es") == 0) ? "es" : "pt";
    int total = 0, i;
    bool all = !theme || !*theme || strcmp(theme, "todos") == 0;
    for (i = 0; i < (int)(sizeof(kPools) / sizeof(kPools[0])); i++)
        if (strcmp(kPools[i].lang, L) == 0 && (all || strcmp(kPools[i].theme, theme) == 0)) total += kPools[i].n;
    if (total == 0) return "casa";
    int k = (int)(r % (unsigned)total);
    for (i = 0; i < (int)(sizeof(kPools) / sizeof(kPools[0])); i++) {
        if (strcmp(kPools[i].lang, L) != 0 || !(all || strcmp(kPools[i].theme, theme) == 0)) continue;
        if (k < kPools[i].n) return kPools[i].w[k];
        k -= kPools[i].n;
    }
    return "casa";
}
