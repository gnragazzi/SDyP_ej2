#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#define MAX_PERSONAS 500
#define CAPACIDAD 5
#define LIMITE_TURNO 10

enum Genero {NINGUNO = -1, FEMENINO = 0, MASCULINO = 1};
enum Bool { FALSE = 0, TRUE = 1 };

typedef struct persona {
    int id;
    enum Genero genero;
} Persona;

int personas_adentro, esperando[2], ingresos_consecutivos;
enum Genero genero_actual;
pthread_mutex_t mutex;
pthread_cond_t condicion;

void *ir_al_baño(void *);

void *asignar_memoria(int , size_t);

void asignar_valores_a_personas(Persona *);

enum Bool puede_entrar(Persona);

int main(void) {
    personas_adentro = 0, genero_actual = NINGUNO, esperando[MASCULINO] = 0, esperando[FEMENINO] = 0, ingresos_consecutivos = 0;
    pthread_t *hilos = (pthread_t *) asignar_memoria(MAX_PERSONAS, sizeof(pthread_t));
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&condicion, NULL);
    srand(time(NULL));

    Persona *personas = (Persona *) asignar_memoria(MAX_PERSONAS, sizeof(Persona));

    asignar_valores_a_personas(personas);

    printf("INICIO de la simulación\n");

    for (int i = 0; i < MAX_PERSONAS; i++) {
        pthread_create(&hilos[i], NULL, ir_al_baño, &personas[i]);
        usleep((rand() % 200) * 1000);
    }

    for (int i = 0; i < MAX_PERSONAS; i++) {
        pthread_join(hilos[i], NULL);
    }

    printf("FIN de la simulación\n");

    free(personas);
    free(hilos);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&condicion);
    return 0;
}

enum Bool puede_entrar(Persona p) {
    enum Bool hay_capacidad_disponible = personas_adentro < CAPACIDAD;

    if (genero_actual == NINGUNO) {
        return TRUE;
    }

    if (!hay_capacidad_disponible) {
        return FALSE;
    }

    enum Bool es_mismo_genero_que_actual = genero_actual == p.genero;

    enum Bool se_supero_cupo = ingresos_consecutivos >= LIMITE_TURNO;

    enum Bool hay_espera_otro_genero = esperando[1 - p.genero] > 0;

    enum Bool esta_vacio = personas_adentro == 0;

    if (es_mismo_genero_que_actual && (!hay_espera_otro_genero || !se_supero_cupo)) {
        return TRUE;
    }

    if (!es_mismo_genero_que_actual && esta_vacio && (!hay_espera_otro_genero || se_supero_cupo)) {
        return TRUE;
    }

    return FALSE;
}

void usar_el_baño(void) {
    usleep((rand() % 500) * 1000);
}

void *ir_al_baño(void *persona) {
    Persona *p = (Persona *) persona;

    pthread_mutex_lock(&mutex);
    esperando[p->genero]++;

    while (!puede_entrar(*p)) {
        pthread_cond_wait(&condicion, &mutex);
    }

    esperando[p->genero]--;

    enum Bool estaba_vacio = personas_adentro == 0;
    personas_adentro++;

    if (estaba_vacio && genero_actual != p->genero) {
        genero_actual = p->genero;
        printf("*** CAMBIO DE GÉNERO ***\n");
        ingresos_consecutivos = 0;
    }

    ingresos_consecutivos++;
    printf("ENTRA [ID:%d %c] | Baño: %d/5 %c | Esperando: F=%d M=%d\n", p->id, p->genero == MASCULINO ? 'M' : 'F', personas_adentro, genero_actual == MASCULINO ? 'M' : 'F', esperando[FEMENINO],esperando[MASCULINO]);
    pthread_mutex_unlock(&mutex);

    usar_el_baño();

    pthread_mutex_lock(&mutex);
    personas_adentro--;
    printf("SALE  [ID:%d %c] | Baño: %d/5 %c | Esperando: F=%d M=%d\n", p->id, p->genero == MASCULINO ? 'M' : 'F', personas_adentro, genero_actual == MASCULINO ? 'M' : 'F', esperando[FEMENINO], esperando[MASCULINO]);
    pthread_cond_broadcast(&condicion);
    pthread_mutex_unlock(&mutex);

    return NULL;
}

void *asignar_memoria(int n, size_t tamaño) {
    void *temp = calloc(n, tamaño);
    if (temp == NULL) {
        printf("ERROR: problema en la asignación de memoria\n");
    }
    return temp;
}

void asignar_valores_a_personas(Persona *personas) {
    for (int i = 0; i < MAX_PERSONAS; i++) {
        personas[i].id = i + 1;
        personas[i].genero = rand() % 2 == 0 ? MASCULINO : FEMENINO;
    }
}
