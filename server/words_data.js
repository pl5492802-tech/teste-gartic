// words_data.js - palavras por tema, em portugues (pt) e espanhol (es). Sem acentos e sem enhe (o teclado do jogo nao tem).
const w = s => s.split(/\s+/).filter(Boolean);
const THEMES = ['todos', 'animais', 'comida', 'objetos', 'natureza', 'esportes', 'fantasia', 'transportes', 'profissoes'];
const DATA = {
  animais: {
    pt: w(`gato cachorro cavalo vaca porco ovelha galinha pato coelho rato elefante girafa leao tigre urso macaco zebra hipopotamo crocodilo cobra
      tartaruga sapo peixe tubarao baleia golfinho polvo caranguejo pinguim coruja aguia papagaio borboleta abelha aranha formiga joaninha minhoca
      camelo canguru panda lobo raposa gorila foca morcego cervo esquilo pavao flamingo lagarto jacare cisne pombo`),
    es: w(`gato perro caballo vaca cerdo oveja gallina pato conejo raton elefante jirafa leon tigre oso mono cebra hipopotamo cocodrilo serpiente
      tortuga rana pez tiburon ballena delfin pulpo cangrejo pinguino buho aguila loro mariposa abeja arana hormiga mariquita lombriz
      camello canguro panda lobo zorro gorila foca murcielago ciervo ardilla pavo flamenco lagarto caiman cisne paloma`)
  },
  comida: {
    pt: w(`pizza hamburguer sorvete bolo biscoito chocolate pao queijo ovo leite cafe suco banana maca laranja morango melancia abacaxi uva limao
      cenoura tomate batata milho arroz feijao macarrao sopa sanduiche salada pipoca pastel churrasco sushi taco pudim brigadeiro donut cereja pera coco
      mel manteiga presunto salsicha omelete torta`),
    es: w(`pizza hamburguesa helado pastel galleta chocolate pan queso huevo leche cafe zumo platano manzana naranja fresa sandia pina uva limon
      zanahoria tomate patata maiz arroz frijoles espaguetis sopa bocadillo ensalada palomitas empanada barbacoa sushi taco flan caramelo donut cereza pera coco
      miel mantequilla jamon salchicha tortilla tarta`)
  },
  objetos: {
    pt: w(`telefone computador televisao relogio oculos chave porta janela cadeira mesa cama sofa lampada espelho tesoura martelo mochila vassoura balde
      panela garfo faca colher copo garrafa prato livro caneta lapis caderno violao guitarra piano tambor microfone camera bateria controle fone cadeado vela
      guardachuva escada tapete cortina travesseiro geladeira fogao ventilador`),
    es: w(`telefono ordenador television reloj gafas llave puerta ventana silla mesa cama sofa lampara espejo tijeras martillo mochila escoba cubo
      cazuela tenedor cuchillo cuchara vaso botella plato libro boligrafo lapiz cuaderno guitarra piano tambor microfono camara bateria mando auriculares candado vela
      paraguas escalera alfombra cortina almohada nevera cocina ventilador`)
  },
  natureza: {
    pt: w(`sol lua estrela nuvem chuva neve raio arcoiris vulcao montanha praia ilha deserto floresta cachoeira rio lago mar caverna arvore flor folha
      cacto rosa girassol tornado furacao terremoto onda pedra fogo gelo planeta cometa galaxia ponte campo trovao orvalho pantano geleira`),
    es: w(`sol luna estrella nube lluvia nieve rayo arcoiris volcan montana playa isla desierto bosque cascada rio lago mar cueva arbol flor hoja
      cactus rosa girasol tornado huracan terremoto ola piedra fuego hielo planeta cometa galaxia puente campo trueno rocio pantano glaciar`)
  },
  esportes: {
    pt: w(`futebol basquete volei tenis natacao corrida ciclismo boxe judo golfe surfe skate patins esqui ginastica remo xadrez dama dado cartas baralho
      quebracabeca bola raquete trave rede medalha trofeu apito bandeira boliche pinguepongue handebol rugby beisebol escalada mergulho karate pesca arco`),
    es: w(`futbol baloncesto voleibol tenis natacion carrera ciclismo boxeo judo golf surf monopatin patines esqui gimnasia remo ajedrez damas dado cartas baraja
      rompecabezas pelota raqueta porteria red medalla trofeo silbato bandera bolos pingpong balonmano rugby beisbol escalada buceo karate pesca arco`)
  },
  fantasia: {
    pt: w(`dragao castelo princesa principe rei rainha bruxa mago fada duende fantasma vampiro zumbi monstro alienigena robo ninja pirata cavaleiro espada
      escudo coroa tesouro varinha pocao unicornio sereia gigante anao lobisomem esqueleto foguete ovni caldeirao fenix guerreiro`),
    es: w(`dragon castillo princesa principe rey reina bruja mago hada duende fantasma vampiro zombi monstruo extraterrestre robot ninja pirata caballero espada
      escudo corona tesoro varita pocion unicornio sirena gigante enano licantropo esqueleto cohete ovni caldero fenix guerrero`)
  },
  transportes: {
    pt: w(`carro onibus caminhao moto bicicleta trem metro aviao helicoptero barco navio submarino foguete taxi ambulancia patinete balao trator semaforo
      aeroporto estacao ponte jipe lancha canoa teleferico skate carroca triciclo caminhonete jetski`),
    es: w(`coche autobus camion moto bicicleta tren metro avion helicoptero barco crucero submarino cohete taxi ambulancia patinete globo tractor semaforo
      aeropuerto estacion puente jeep lancha canoa teleferico monopatin carreta triciclo furgoneta`)
  },
  profissoes: {
    pt: w(`medico enfermeiro professor policial bombeiro cozinheiro padeiro pintor cantor dentista piloto astronauta fazendeiro pescador mecanico eletricista
      carteiro juiz soldado palhaco artista fotografo jornalista advogado engenheiro bailarino jardineiro garcom cientista detetive veterinario lixeiro motorista
      atleta construtor barbeiro costureira`),
    es: w(`medico enfermero profesor policia bombero cocinero panadero pintor cantante dentista piloto astronauta granjero pescador mecanico electricista
      cartero juez soldado payaso artista fotografo periodista abogado ingeniero bailarin jardinero camarero cientifico detective veterinario basurero conductor
      atleta constructor barbero costurera`)
  }
};
function pool(lang, theme) {
  const l = lang === 'es' ? 'es' : 'pt';
  if (theme && theme !== 'todos' && DATA[theme]) return DATA[theme][l];
  const all = [];
  for (const k of Object.keys(DATA)) all.push(...DATA[k][l]);
  return all;
}
module.exports = { THEMES, DATA, pool };
