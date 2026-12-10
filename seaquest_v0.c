/**
 * @file seaquest_v0_documentado.c
 * @brief Versao inicial de um jogo inspirado em Seaquest, usando Allegro 5.
 *
 * Este arquivo e o ponto de partida do trabalho pratico de PDS-1.
 * O codigo fornecido ja cria a janela, trata as teclas W, A, S e D,
 * desenha um submarino e um objeto circular e atualiza suas posicoes.
 *
 * Nesta versao inicial, o submarino ainda pode sair dos limites da tela;
 * o objeto se move apenas para a direita, sem reaparecer ao sair da tela.
 * As mecanicas de resgate, inimigos, colisoes, oxigenio e recorde ainda
 * nao foram implementadas. A pontuacao comeca em zero e nao e alterada.
 *
 * O projeto utiliza Allegro 5.0.10 e requer o arquivo de fonte
 * "arial.ttf" no diretorio de execucao para desenhar textos.
 *
 * Os comentarios descrevem o comportamento efetivamente implementado.
 * As estruturas e constantes tambem incluem campos destinados a etapas
 * futuras do trabalho pratico.
 */

#include <stdio.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <math.h>
// Inclusao de time pra funcao random
#include <time.h>


/**
 * @brief Dados do submarino controlado pelo jogador.
 *
 * As coordenadas (x, y) correspondem ao canto superior esquerdo do
 * submarino. dir_x e dir_y representam a direcao solicitada pelo teclado
 * (-1, 0 ou 1, normalmente). A velocidade e medida em pixels por quadro.
 * O campo oxygen e inicializado, mas ainda nao e atualizado no jogo.
 */
typedef struct Sub {
	float x, y;
	int vel;	
	int dir_x;
	int dir_y;
	float oxygen;
	ALLEGRO_COLOR color;
	// Campos para atirar
	int mira;
	int timer_powerup;
	// CONSUMIR O2 OU NAO
	int consumindo; // 1 se estiver e 0 se nao estiver
} Sub;

// structs pro tiro
typedef struct Tiro {
	float x, y;
	int dir_x;
	int ativo; // 1 = voando na tela, 0 = livre para ser disparado
} Tiro;

typedef struct PowerUp {
	float x, y;
	int ativo; // 1 = visivel no oceano, 0 = aguardando aparecer
} PowerUp;

#define MAX_TIROS 5
const int VEL_TIRO = 8;

/**
 * @brief Dados de um objeto movel no oceano.
 *
 * O nome da estrutura e os campos dir_x e foe foram mantidos para
 * futuras etapas. No codigo atual, existe apenas um objeto, desenhado
 * como um circulo verde. O campo foe recebe zero e nao e consultado;
 * dir_x tambem nao e utilizado pela funcao de movimentacao atual.
 */
typedef struct Diver {
	float x,y;
	int dir_x;
	int vel;
	int foe; // Indicador reservado para diferenciar mergulhadores e inimigos.
	ALLEGRO_COLOR color;
	// CAMPO SO PRA FUNCAO DE RESGATE
	int resgatado;
} Diver;


/* Frequencia de atualizacao do jogo, em quadros por segundo.
 * As velocidades das estruturas sao medidas em pixels por quadro. */
const float FPS = 100;

/* Dimensoes da janela, tamanho do submarino e velocidades previstas.
 * Na versao inicial, initSub utiliza SUB_VEL_ABOVE; SUB_VEL_SEA ainda
 * nao e utilizado para alternar a velocidade ao mergulhar. */
const int SCREEN_W = 960;
const int SCREEN_H = 540;
const int SUB_HEIGHT = 20;
const int SUB_WIDTH = 80;
const int SUB_VEL_ABOVE = 5;
const int SUB_VEL_SEA = 1;

/* Constantes reservadas para a implementacao dos objetos e do oxigenio.
 * O programa inicial cria somente um Diver, sem utilizar NUM_DIVERS. */
#define NUM_DIVERS 12
const int DIVER_WIDTH = 8;
const int DIVER_HEIGHT = 3;
// CONSTANTES DO TAMANHO DA BARRA DE OXIGENIO
float BAR_WIDTH = 250.0;
float BAR_HEIGHT = 18.0;

const int MAX_OXYGEN = 12;

/* Dimensoes previstas para inimigos; nao utilizadas nesta versao. */
const int FOE_WIDTH = 32;
const int FOE_HEIGTH = 14;

/* Altura da faixa superior da tela e pontuacao corrente.
 * SCORE permanece em zero, pois ainda nao ha sistema de resgate. */
int SEA_LEVEL;
int SCORE = 0;

/* Recursos globais: cores e fonte para a interface.
 * SKY_COLOR e as distancias maximas de colisao estao reservadas
 * para extensoes do projeto e ainda nao sao utilizadas. */
ALLEGRO_COLOR SEA_COLOR;
ALLEGRO_COLOR SKY_COLOR;
ALLEGRO_FONT *size_32;
float MAX_DIST_COLLISION_DIVER;
float MAX_DIST_COLLISION_FOE;

/**
 * @brief Inicializa o nivel da superficie, as cores e a fonte global.
 *
 * Define SEA_LEVEL como um sexto da altura da tela, define as cores
 * SEA_COLOR e SKY_COLOR e carrega a fonte "arial.ttf" no tamanho 32.
 * @note A funcao nao verifica se o carregamento da fonte teve sucesso.
 */
void initGlobalVars() {
	SEA_LEVEL = SCREEN_H/6;
	SEA_COLOR = al_map_rgb(0,0,155);
	SKY_COLOR = al_map_rgb(10,10,10);
	size_32 = al_load_font("arial.ttf", 32, 1);   
}


/**
 * @brief Desenha o fundo azul, a faixa superior cinza e a pontuacao.
 * @param sub Estado do submarino; parametro ainda nao utilizado aqui.
 *
 * @note Esta versao nao desenha a barra de oxigenio.
 * @note O vetor text_score comporta somente tres caracteres numericos
 *       e o terminador '\0'; o codigo original usa sprintf sem limite.
 */
void drawScenario(Sub sub) {

   al_clear_to_color(SEA_COLOR);   
   
   al_draw_filled_rectangle(0, 0, SCREEN_W, SEA_LEVEL, al_map_rgb(70,70,70)); 

   char text_score[4];
   sprintf(text_score, "%d", SCORE);

	// A ASSINATURA DESSA EH:
	// void al_draw_text(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
	// float x, float y, int flags, char const *text);
	// sendo x a coord hor
	// y a coord vert
	// controla o alinhamento do texto em relacao ao ponto x passado
   al_draw_text(size_32, al_map_rgb(0, 200, 0), 10, 10, 0, text_score);   


   // IMPLEMENTACAO DA BARRA DE OXIGENIO
   float preenchimento = BAR_WIDTH * (sub.oxygen / (float)MAX_OXYGEN);

// fundo da barra:
   al_draw_filled_rounded_rectangle(SCREEN_W - BAR_WIDTH - 10.0, 10.0, 
									SCREEN_W - 10.0, 
									10.0 + BAR_HEIGHT,
									5.0, 5.0, al_map_rgb(70,70,70));
	ALLEGRO_COLOR cor_da_barra = (sub.oxygen < MAX_OXYGEN * 0.25) 
								? al_map_rgb(255, 60, 60) 
								: al_map_rgb(255, 255, 255);

	// Filtro vermelho de morte na tela quando esta com O2 baixo
	if (sub.oxygen < MAX_OXYGEN * 0.25) {
		// Essa funcao al_map_rgba inclui "alpha" como parametro p definir opacidade
		float opacidade = (1.0 - sub.oxygen / (MAX_OXYGEN * 0.25)) * 0.55; 
		al_draw_filled_rectangle(0, 0, SCREEN_W, SCREEN_H, al_map_rgba(opacidade * 220, 0, 0, opacidade));
	}

	if (preenchimento > 0) {
// preenchimento da barra:
   al_draw_filled_rounded_rectangle(SCREEN_W - BAR_WIDTH - 10.0, 10.0, 
									SCREEN_W - BAR_WIDTH - 10.0 + preenchimento, 
									10.0 + BAR_HEIGHT,
									5.0, 5.0, cor_da_barra);
   }

}

/**
 * @brief Inicializa posicao, velocidade, direcoes, oxigenio e cor.
 * @param sub Ponteiro para o submarino a ser inicializado.
 *
 * O submarino comeca no limite da faixa superior, com velocidade
 * SUB_VEL_ABOVE, sem movimento e com o reservatorio cheio.
 */
void initSub(Sub *sub) {
	sub->x = 0;
	sub->y = SEA_LEVEL - SUB_HEIGHT/2;
	sub->vel = SUB_VEL_ABOVE;
	sub->dir_x = 0;
	sub->dir_y = 0;
	sub->oxygen = MAX_OXYGEN;
	sub->color = al_map_rgb(230, 230, 0);
	// Inicia a mira p direita
	sub->mira = 1;
	sub->timer_powerup = 0;

}


/**
 * @brief Imprime os atributos de um objeto para depuracao.
 * @param d Objeto cujos dados serao exibidos.
 * @param id Identificador exibido na mensagem.
 * @note Funcao auxiliar disponivel, mas nao chamada no laco principal.
 */
void printDiver(Diver d, int id) {
	printf("\n(%d) %.1f %.1f %d %d %d", id, d.x, d.y, d.dir_x, d.vel, d.foe);
}

// FUNCAO RANDINT COM MIN E MAX
// DEVE ESTAR ANTES DAS QUE AS USAM
int random(int n) {
	return rand() % n;
}
int randInt(int min, int max) {
	return min + random(max - min + 1);
}


/**
 * @brief Inicializa um unico objeto circular verde.
 * @param diver Ponteiro para o objeto a ser inicializado.
 *
 * Define a posicao inicial em (0, SCREEN_H/2), velocidade 1,
 * dir_x igual a 1 e foe igual a 0. Nao cria um vetor, nao sorteia
 * caracteristicas e nao distribui objetos por diferentes profundidades.
 */
void initDiver(Diver *diver) {
	diver->dir_x = 1;
	diver->x = 0;
	diver->y = SCREEN_H/2;
	diver->vel = 1;
	diver->foe = randInt(0, 1);
	diver->color = al_map_rgb(0,255,0);
		// CAMPO SO PRA FUNCAO DE RESGATE
	diver->resgatado = 0;
}


void geraDiver(Diver *diver) {
	diver->resgatado = 0;
	diver->color = al_map_rgb(0, 255, 0);
	if (diver->foe == 0) {
		diver->y = randInt(SEA_LEVEL + DIVER_HEIGHT, SCREEN_H - DIVER_HEIGHT);
	}
	else {
		diver->y = randInt(SEA_LEVEL + FOE_HEIGTH, SCREEN_H - FOE_HEIGTH);
	}
	if (randInt(0, 1) == 1)
		{
			diver->x = SCREEN_W + randInt(0, 2500);
			diver->dir_x = -1;
		}
	else {
			diver->x = 0 - randInt(0, 2500);
			diver->dir_x = 1;
		}
}

/**
 * @brief Desenha o submarino como um retangulo preenchido arredondado.
 * @param sub Estado utilizado para obter a posicao e a cor do desenho.
 *
 * As dimensoes sao definidas pelas constantes SUB_WIDTH e SUB_HEIGHT.
 */
void drawSub(Sub sub) {

/**
* Essa funcao da biblioteca Allegro tem a seguinte
* assinatura padrao:
* void al_draw_filled_rounded_rectangle(float x1, float y1, float x2, float y2,
* float rx, float ry, ALLEGRO_COLOR color);
* sendo x1 y1 as coord do canto sup esq
* x2 y2 as coord do canto inf dir
* rx ry as coord dos raios horizontal e vertical de arredondamento dos cantos
* ALLEGRO COLOR color a cor de preenchimento
*/	

	al_draw_filled_rounded_rectangle(sub.x, sub.y, sub.x+SUB_WIDTH, sub.y+SUB_HEIGHT, SUB_WIDTH/3, SUB_HEIGHT/3, sub.color);

}

/**
 * @brief Atualiza a posicao do submarino de acordo com o teclado.
 * @param s Ponteiro para o submarino a ser atualizado.
 *
 * A cada quadro, soma dir_x * vel a x e dir_y * vel a y.
 * Nesta versao, nao limita a posicao a tela, nao altera a velocidade
 * por profundidade e nao consome nem reabastece oxigenio.
 */
void updateSub(Sub *s) {

	// Alterar velocidade por profundidade

	if (s->y <= SEA_LEVEL - (SUB_HEIGHT / 2.0)) {
		s->vel = SUB_VEL_ABOVE;
	} else {
		s->vel = SUB_VEL_SEA;
	}

	s->x += s->dir_x * s->vel;

	s->y += s->dir_y * s->vel;

	// Limitar a posicao da tela

	if (s->y > SCREEN_H - SUB_HEIGHT) {
		s->y = SCREEN_H - SUB_HEIGHT;
	}

	// Isso nao esta exatamente igual ao modelo, falta um tp?
	if (s->y < SEA_LEVEL - (SUB_HEIGHT / 2.0)) {
		s->y = SEA_LEVEL - (SUB_HEIGHT / 2.0);
	}

	if (s->x > SCREEN_W - SUB_WIDTH) {
		s->x = SCREEN_W - SUB_WIDTH;
	}

	if (s->x < 0) {
		s->x = 0;
	}

	// SISTEMA DE CONSUMO DE OXIGENIO

	// recarga e maximo
	if (s->consumindo%2 == 0) {
		if (s->y <= SEA_LEVEL - (SUB_HEIGHT / 2.0)) {
			s->oxygen += 0.08;
			if (s->oxygen > MAX_OXYGEN) {
				s->oxygen = MAX_OXYGEN;
			}
		// reducao embaixo d'agua
		} else {
			s->oxygen -= 0.01;
			if (s->oxygen <= 0) {
				s->oxygen = 0;
			}
		}
	}

	// Atualiza a mira do sub pra onde ele esta olhando

	if (s->dir_x != 0) {
		s->mira = s->dir_x;
	}

	if (s->timer_powerup > 0) {
		s->timer_powerup--;
	}
}


/**
 * @brief Desenha o objeto como um circulo preenchido.
 * @param diver Objeto que fornece centro e cor do circulo.
 *
 * O raio do circulo e fixo em 10 pixels; DIVER_WIDTH e
 * DIVER_HEIGHT ainda nao sao utilizados no desenho.
 */
void drawDiver(Diver diver) {
/**
* Importante: a forma muda dependendo se eh foe ou folk
* Vou representar o DIVER_WIDTH diferente de cada um com condicional
* E a cor tambem muda!
*/
	if (diver.foe == 0) {

/**
* Essa funcao da biblioteca Allegro tem a seguinte
* assinatura padrao:
* void al_draw_filled_circle(float cx, float cy, float r,
* ALLEGRO_COLOR color)
* sendo cx e cy as coord. do centro do circulo a partir do
* topo da janela, r o raio, color a cor de preenchimento 
*/	
	al_draw_filled_circle(diver.x, diver.y, 10, diver.color);
	}
	if (diver.foe == 1) {
		if (diver.dir_x == 1)
		al_draw_filled_triangle(
			diver.x + (FOE_WIDTH / 2.0), diver.y,
			diver.x - (FOE_WIDTH / 2.0), diver.y - (FOE_HEIGTH / 2.0),
			diver.x - (FOE_WIDTH / 2.0), diver.y + (FOE_HEIGTH / 2.0),
			al_map_rgb(255, 0, 0));
		else {
			al_draw_filled_triangle(
			diver.x - (FOE_WIDTH / 2.0), diver.y,
			diver.x + (FOE_WIDTH / 2.0), diver.y - (FOE_HEIGTH / 2.0),
			diver.x + (FOE_WIDTH / 2.0), diver.y + (FOE_HEIGTH / 2.0),
			al_map_rgb(255, 0, 0));
		}
	}
}

/**
 * @brief Desloca um unico objeto horizontalmente para a direita.
 * @param diver Ponteiro para o objeto cuja posicao sera atualizada.
 *
 * Acrescenta vel a coordenada x em cada quadro. Ainda nao considera
 * dir_x, nao testa os limites da tela e nao reposiciona o objeto.

 * ESTAREI MUDANDO PARA CONSIDERAR, TESTAR OS LIMITES DA TELA, REPOSICIONAR
 */
void updateDiver(Diver *diver) {

	// Implementei aumento linear de vel conforme ganha score
	diver->vel = 1 + (SCORE / 15);

	if (diver->vel > 3) {
		diver->vel = 3;
	}

	if (diver->dir_x == 1) {
		diver->x += diver->vel;
	}
	else {
		diver->x -= diver->vel;
	}
}

// Implementei a funcao de detectar colisoes

int detectar_colisoes(Sub sub, Diver diver) {

	float sub_centro_x = sub.x + (SUB_WIDTH / 2.0);
	float sub_centro_y = sub.y + (SUB_HEIGHT / 2.0);

	float w = (diver.foe == 1) ? FOE_WIDTH : 20.0;     
	float h = (diver.foe == 1) ? FOE_HEIGTH : 20.0;

	if ((fabs(sub_centro_x - diver.x) < (SUB_WIDTH + w) / 2.0) &&
	(fabs(sub_centro_y - diver.y) < (SUB_HEIGHT + h) / 2.0)) {
		return 1;
	} else {
		return 0;
	}
}

// Funcao apenas para impedir que os divers nascam juntos
int nascem_juntos(Diver diver1, Diver diver2) {
	float w1 = (diver1.foe == 1) ? FOE_WIDTH : 20.0;     
	float h1 = (diver1.foe == 1) ? FOE_HEIGTH : 20.0;
	float w2 = (diver2.foe == 1) ? FOE_WIDTH : 20.0;     
	float h2 = (diver2.foe == 1) ? FOE_HEIGTH : 20.0;

	if ((fabs(diver1.x - diver2.x) < (w1 + w2) / 2.0 + 100.0) &&
		(fabs(diver1.y - diver2.y) < (h1 + h2) / 2.0 + 50.0)) {
			return 1;
	} else {
		return 0;
	}
	
}

// Funcao animacao de resgate
void resgate(Diver divers[], int n) {
	divers[n].dir_x = 0;
	divers[n].y -= 4;
	
	if (divers[n].y <= SEA_LEVEL) {
		float desaparecendo = divers[n].y / (float)SEA_LEVEL;
		if (desaparecendo < 0) {
			desaparecendo = 0;
		} 
		// IGUAL AQUELA DE RGBA MAS PARA FLOATS (necessario nesse caso)
		divers[n].color = al_map_rgba_f(0.0, 1 * desaparecendo, 0.0, desaparecendo);
		if (divers[n].y <= 0) {
			geraDiver(&divers[n]);
				for (int j = 0; j < NUM_DIVERS; j++) {
					if (j != n && nascem_juntos(divers[n], divers[j])) {
							geraDiver(&divers[n]);
							j = -1;
						}
					}
		}
	}
}

// funcoes pro powerup que permite atirar
void geraPowerUp(PowerUp *p) {
    p->x = randInt(50, SCREEN_W - 50);
    p->y = randInt(SEA_LEVEL + 30, SCREEN_H - 30);
    p->ativo = 1;
}

void drawPowerUp(PowerUp p) {
    if (p.ativo) {
        al_draw_filled_circle(p.x, p.y, 4, al_map_rgb(255, 0, 255));
    }
}

// funcoes pros tiros em si
void atirar(Sub sub, Tiro tiros[]) {
	// SO DEVE ATIRAR QUANDO ESTIVER COM O POWER-UP:
    if (sub.timer_powerup <= 0) return; 
    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo == 0) {
            tiros[i].ativo = 1;
            tiros[i].dir_x = sub.mira;
            tiros[i].y = sub.y + (SUB_HEIGHT / 2.0);
            tiros[i].x = (sub.mira == 1) ? (sub.x + SUB_WIDTH) : sub.x;
			// Necessario break para disparar apenas 1 tiro por aperto de tecla
            break; 
        }
    }
}

void updateTiros(Tiro tiros[]) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) {
            tiros[i].x += tiros[i].dir_x * VEL_TIRO;
            if (tiros[i].x < 0 || tiros[i].x > SCREEN_W) {
                tiros[i].ativo = 0;
            }
        }
    }
}

void drawTiros(Tiro tiros[]) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) {
            al_draw_filled_rectangle(tiros[i].x - 6, tiros[i].y - 2,
                                     tiros[i].x + 6, tiros[i].y + 2,
                                     al_map_rgb(255, 255, 0));
        }
    }
}

// colisao entre tiro e torpedo iunimigo
int colisao_tiro_inimigo(Tiro t, Diver d) {
    if (fabs(t.x - d.x) < (12.0 + FOE_WIDTH) / 2.0 &&
        fabs(t.y - d.y) < (4.0 + FOE_HEIGTH) / 2.0) {
        return 1;
    }
    return 0;
}


 
/**
 * @brief Inicializa a Allegro e executa o laco principal do jogo.
 *
 * Inicializa os modulos graficos, o temporizador, a janela, o teclado
 * e a fila de eventos. Cria um Sub e um Diver. A cada evento do timer,
 * desenha o cenario, atualiza as duas posicoes e apresenta o quadro.
 * As teclas W, A, S e D controlam a direcao; fechar a janela encerra
 * o laco. Ao terminar, apresenta uma tela com a pontuacao corrente.
 *
 * Nao ha verificacao de colisoes, oxigenio ou recorde. O unico evento
 * que encerra normalmente a partida e o fechamento da janela.
 *
 * @param argc Quantidade de argumentos de linha de comando (nao usada).
 * @param argv Vetor de argumentos de linha de comando (nao usado).
 * @return 0 em caso de encerramento normal, ou -1 em determinadas
 *         falhas de inicializacao.
 */
int main(int argc, char **argv){

	// Seed para a funcao rand
	srand(time(NULL));
	
	ALLEGRO_DISPLAY *display = NULL;
	ALLEGRO_EVENT_QUEUE *event_queue = NULL;
	ALLEGRO_TIMER *timer = NULL;
   
	// ----------------------- Rotinas de inicializacao -----------------------
    
	// Inicializa a biblioteca Allegro.
	if(!al_init()) {
		fprintf(stderr, "failed to initialize allegro!\n");
		return -1;
	}
	
    // Inicializa o modulo de primitivas graficas da Allegro.
    if(!al_init_primitives_addon()){
		fprintf(stderr, "failed to initialize primitives!\n");
        return -1;
    }	
	
	// Inicializa o modulo de carregamento de imagens (ainda nao utilizado).
	if(!al_init_image_addon()){
		fprintf(stderr, "failed to initialize image module!\n");
		return -1;
	}
   
	// Cria um temporizador que gera eventos a cada 1.0/FPS segundos.
    timer = al_create_timer(1.0 / FPS);
    if(!timer) {
		fprintf(stderr, "failed to create timer!\n");
		return -1;
	}
 
	// Cria uma janela de SCREEN_W por SCREEN_H pixels.
	display = al_create_display(SCREEN_W, SCREEN_H);
	if(!display) {
		fprintf(stderr, "failed to create display!\n");
		al_destroy_timer(timer);
		return -1;
	}

	// Habilita a entrada por teclado.
	if(!al_install_keyboard()) {
		fprintf(stderr, "failed to install keyboard!\n");
		return -1;
	}
	

	// Inicializa o modulo de fontes da Allegro.
	al_init_font_addon();

	// Inicializa o modulo que permite carregar fontes TrueType (TTF).
	if(!al_init_ttf_addon()) {
		fprintf(stderr, "failed to load tff font module!\n");
		return -1;
	}
	
	// Carrega novamente uma fonte local de tamanho 32 para uso na tela final.
    ALLEGRO_FONT *size_32 = al_load_font("arial.ttf", 32, 1);   
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
	}

 	// Cria a fila de eventos utilizada pelo laco principal.
	event_queue = al_create_event_queue();
	if(!event_queue) {
		fprintf(stderr, "failed to create event_queue!\n");
		al_destroy_display(display);
		return -1;
	}
   


	// Registra eventos da janela (por exemplo, o clique no botao de fechar).
	al_register_event_source(event_queue, al_get_display_event_source(display));
	// Registra os eventos produzidos pelo temporizador.
	al_register_event_source(event_queue, al_get_timer_event_source(timer));
	// Registra eventos de pressionamento e liberacao de teclas.
	al_register_event_source(event_queue, al_get_keyboard_event_source());

	initGlobalVars();

	Sub sub;
	initSub(&sub);

	/** Inicializacao de 12 objetos distribuidos 
	* em diferentes profundidades
	* FIZ UMA STRUCT PRA ARMAZENAR ESSES DIVERS
	* se fosse me guiar so pelo int i nao funciona
	* porque i eh uma variavel local
	*FIZ O FOR E ALTEREI A POSICAO NA STRUCT
	*/
	Diver divers[NUM_DIVERS];

	for (int i = 0; i < NUM_DIVERS; i++) {
		Diver diver;
		initDiver(&diver);
		geraDiver(&diver);

		// Checa se eles nascem juntos num for que volta a 
		// contagem pra -1 pra poder sempre conferir
		for (int j = 0; j < i; j++) {
			if (nascem_juntos(diver, divers[j])) {
				geraDiver(&diver);
				j = -1;
			}
		}

		divers[i] = diver;
	}


	// Inicializando vetor de tiros e power-up
	Tiro tiros[MAX_TIROS];
	for (int i = 0; i < MAX_TIROS; i++) {
		tiros[i].ativo = 0;
	}
	PowerUp powerup;
	geraPowerUp(&powerup);

	// Inicia a emissao de eventos periodicos pelo temporizador.
	al_start_timer(timer);
	
	int playing = 1;
	while(playing) {
		ALLEGRO_EVENT ev;
		// Aguarda o proximo evento e armazena seus dados em ev.
		al_wait_for_event(event_queue, &ev);

		// A cada evento do temporizador, atualiza e desenha um quadro.
		if(ev.type == ALLEGRO_EVENT_TIMER) {

			drawScenario(sub);


			updateSub(&sub);

			// Checa se o oxigenio acabou depois de dar update no sub
			if (sub.oxygen <= 0.15) {
				playing = 0;
			}

			// A line original abaixo era so updateDiver(&diver);
			// So que eu evolui meu codigo p comportar 12 divers
			// E p checar se passou do limite da tela
			for (int i = 0; i < NUM_DIVERS; i++) {
				if (divers[i].resgatado == 1) {
					resgate(divers, i);
				} else {
					updateDiver(&divers[i]);
				
				if ((divers[i].dir_x == 1 && divers[i].x > SCREEN_W + DIVER_WIDTH) ||
    			(divers[i].dir_x == -1 && divers[i].x < 0 - DIVER_WIDTH)) {

					geraDiver(&divers[i]);
					for (int j = 0; j < NUM_DIVERS; j++) {
						if (j != i && nascem_juntos(divers[i], divers[j])) {
							geraDiver(&divers[i]);
							j = -1;
						}
					}
				}
				// Deteccao de colisoes + sistema de resgate + sistema de colisao
				if (detectar_colisoes(sub, divers[i])) {
					if (divers[i].foe == 1) {
						playing = 0;
					} else {
						SCORE++;
						divers[i].resgatado = 1;
					}
				}
				}
			}
			// Sistema de coleta do power-up
			if (powerup.ativo) {
    			float sub_cx = sub.x + SUB_WIDTH / 2.0;
    			float sub_cy = sub.y + SUB_HEIGHT / 2.0;
    			if (fabs(sub_cx - powerup.x) < (SUB_WIDTH + 8) / 2.0 &&
        			fabs(sub_cy - powerup.y) < (SUB_HEIGHT + 8) / 2.0) {
					// 4 segundos de tiro (a 100 FPS)
        			sub.timer_powerup = 400;
        			powerup.ativo = 0;
   			 	}
			} else if (randInt(1, 800) == 1) {
    			// Chance aleatoria de reaparecer um novo power-up a cada ~8 segundos
   					geraPowerUp(&powerup);
					}
			
			updateTiros(tiros);

		for (int t = 0; t < MAX_TIROS; t++) {
    		if (tiros[t].ativo) {
        		for (int i = 0; i < NUM_DIVERS; i++) {
            		if (divers[i].foe == 1 && colisao_tiro_inimigo(tiros[t], divers[i])) {
                	tiros[t].ativo = 0;
                	SCORE++; // Ganha ponto ao destruir o torpedo (opcional)
                	geraDiver(&divers[i]);
                	for (int j = 0; j < NUM_DIVERS; j++) {
                    	if (j != i && nascem_juntos(divers[i], divers[j])) {
                        	geraDiver(&divers[i]);
                        	j = -1;
                    	}
                	}
                	break;
            	}
        	}
    	}
	}


			drawSub(sub);
		
			// Desenhando o powerup
			drawPowerUp(powerup);
			drawTiros(tiros);

			// A line original abaixo era so drawDiver (diver);
			// So que eu evolui meu codigo p comportar 12 divers
			for (int i = 0; i < NUM_DIVERS; i++) {
				drawDiver(divers[i]);
			}

			// Apresenta na janela o quadro que acabou de ser desenhado.
			al_flip_display();
		}
		// Fecha a partida caso a janela seja encerrada.
		else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
			playing = 0;
		}

		// Ao pressionar uma tecla, altera a direcao de movimento.
		else if(ev.type == ALLEGRO_EVENT_KEY_DOWN) {

			switch(ev.keyboard.keycode) {
			// Tecla W: movimento para cima (no evento de pressionamento).
				case ALLEGRO_KEY_W:
					sub.dir_y--;
				break;

				case ALLEGRO_KEY_S:
					sub.dir_y++;
				break;

				case ALLEGRO_KEY_A:
					sub.dir_x--;
				break;

				case ALLEGRO_KEY_D:
					sub.dir_x++;
				break;
				// ATIRRA QUANDO APERTA TECLA SPACE
				case ALLEGRO_KEY_SPACE:
    				atirar(sub, tiros);
				break;

				case ALLEGRO_KEY_O:
					sub.consumindo++;
				break;
			}
		}			

		else if(ev.type == ALLEGRO_EVENT_KEY_UP) {
			// Linha auxiliar de depuracao (desabilitada).
			//printf("\ncodigo tecla: %d", ev.keyboard.keycode);

			switch(ev.keyboard.keycode) {
			// Tecla W: interrompe a contribuicao da tecla para o movimento.
				case ALLEGRO_KEY_W:
					sub.dir_y++;
				break;

				case ALLEGRO_KEY_S:
					sub.dir_y--;
				break;

				case ALLEGRO_KEY_A:
					sub.dir_x++;
				break;

				case ALLEGRO_KEY_D:
					sub.dir_x--;
				break;	
				
			}
		}			
	// Testar se ultrapassou o limite da tela


	} // Fim do laco principal.
     
	// Aguarda brevemente, exibe a pontuacao e libera recursos.
	
	al_rest(2);
	
	
	char my_text[20];
	// String p recorde
	char record_text[50];	
	int record; // Variavel reservada para o futuro sistema de recorde.
	record = 0;

	// Sistema de recorde - carregando o recorde salvo se o arquivo existir
	FILE *arq = fopen("recorde_v0.txt", "r");
	if (arq != NULL) {
		if (fscanf(arq, "%d", &record) != 1) {
			record = 0;
		}
		fclose(arq);
	}

	// Limpa a tela com uma cor clara para o resultado final.
	al_clear_to_color(al_map_rgb(230,240,250));

	
	// Sistema de recorde - salvando se bater o recorde
	
	if (SCORE > record) {
		record = SCORE;
		arq = fopen("recorde_v0.txt", "w");
		if (arq != NULL) {
			fprintf(arq, "%d", record);
			fclose(arq);
		}
	// Exibindo o recorde tambem:
		sprintf(my_text, "NEW RECORD: %d", record);
		al_draw_text(size_32, al_map_rgb(200, 200, 0), SCREEN_W/3, SCREEN_H/2, 0, my_text);
	} else {
	sprintf(my_text, "Score: %d, Record: %d", SCORE, record);
	al_draw_text(size_32, al_map_rgb(200, 0, 30), SCREEN_W/3, SCREEN_H/2, 0, my_text);
	}

	// Apresenta a tela final na janela.
	al_flip_display();	
    al_rest(3);	
	
 
	al_destroy_timer(timer);
	al_destroy_display(display);
	al_destroy_event_queue(event_queue);
   
 
	return 0;
}