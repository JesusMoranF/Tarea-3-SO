#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
using namespace std;

struct archivo{
    int id;
    int tam;  // tamano en KB
    vector<int> datos; // bloques de datos, en orden logico
    vector<int> indices; // bloques indice 
};

const int ptr = 4; // bytes por puntero

int nbloques, bloquekb, bloquebytes, tammin, tammax;
int modo; // 1 contigua, 2 enlazada, 3 indexada
string nombremodo;
vector<int> disco;  // 0 = libre, otro valor = id del archivo dueno
vector<int> sig;    // enlazada es el siguiente bloque de datos, en indexada es el siguiente bloque indice -1 
vector<int> esidx;  // 1 si el bloque es un bloque indice
vector<archivo> archivos;
int creados = 0, eliminados = 0;
int sumaacc = 0, nacc = 0;
double sumafrag = 0, maxfrag = 0;
int nmuestras = 0;

int unidad = 1000; // milisegundos por "segundo" simulado (1 en modo rapido)
chrono::steady_clock::time_point inicio;
mutex mtx;
condition_variable cv;
bool activo = true;
string motivo = "";
