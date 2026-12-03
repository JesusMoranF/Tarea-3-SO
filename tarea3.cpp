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
vector<int> disco;  // 0 = libre, otro valor = id del archivo dueño
vector<int> sig;  // enlazada es el siguiente bloque de datos, en indexada es el siguiente bloque indice -1 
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

int techo(long a, long b){
    return (a+b - 1) /b;
}

int libres(){
    int c = 0;
    for (int i = 0; i< nbloques; i++){
        if (disco[i] == 0) c++;
 }
    return c;
}

void huecos(int &mayor, int &cant){
    int run = 0;
    mayor = 0;
    cant = 0;
    for (int i = 0; i < nbloques; i++){
        if (disco[i] == 0){
            run++;
            if (run == 1) cant++;
            if (run > mayor) mayor = run;
        }else{
            run = 0;
     }
    }
}

double fragmentacion(){
    int l = libres(), m, c;
    if (l == 0) return 0;
    huecos(m, c);
    return 100.0 * (l - m) / l;
}

void muestra(){
    double f = fragmentacion();
    sumafrag += f;
    if (f > maxfrag) maxfrag = f;
    nmuestras++;
}

void liberarbloque(int b) {
    disco[b] = 0;
    sig[b] = -1;
    esidx[b] = 0;
}

    int segundos(){
    return chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - inicio).count()/unidad;
}

string rangos(vector<int> v){
    string s = "";
    int i = 0;
    while (i < (int)v.size()){
        int j = i;
        while (j + 1 < (int)v.size() && v[j + 1] == v[j] + 1) j++;
        if (s != "") s += ", ";
        s += to_string(v[i]);
        if (j > i) s += "-" + to_string(v[j]);
        i = j + 1;
 }
    return s;
}

// mayuscula = datos, minuscula = bloque indice, '.' = libre
void mapa(){
    if (nbloques > 128) return;
    cout << "  mapa: ";
    for (int i = 0; i < nbloques; i++){
        if (disco[i] == 0) cout << '.';
        else cout << (char)((esidx[i] ? 'a' : 'A') + disco[i] % 26);
    }
    cout << endl;
}

string corto(string s){
    if (s.size() > 80) return s.substr(0, 80) + "...";
    return s;
}

// 0 = ok, 1 = no hay espacio total, 2 = hay espacio pero no contiguo
int asignar(archivo &a){
    long bytes = (long)a.tam * 1024;
    int d, ni = 0;
    if (modo == 2) d = techo(bytes, bloquebytes - ptr);
    else d = techo(bytes, bloquebytes);
    if (modo == 3) ni = techo(d, bloquebytes / ptr - 1);
    if (libres() < d + ni) return 1;

    if (modo == 1){
        int run = 0, ini = -1;
        for (int i = 0; i < nbloques && ini < 0; i++){
            if (disco[i] == 0) run++;
            else run = 0;
            if (run==d) ini = i - d +1;
    }
        if (ini < 0) return 2;
        for (int i = 0; i < d; i++){
            disco[ini + i] = a.id;
            a.datos.push_back(ini + i);
     }
    }else{
        int pi = ni, pd = d;
        int antdato = -1, antidx = -1;
        for (int i = 0; i < nbloques && (pi > 0 || pd > 0); i++){
            if (disco[i] != 0) continue;
            disco[i] = a.id;
            if (pi > 0){
                esidx[i] = 1;
                if (antidx>= 0) sig[antidx] = i;
                antidx = i;
                a.indices.push_back(i);
                pi--;
            }else{
                if (modo == 2 && antdato >=0) sig[antdato] = i;
                antdato = i;
                a.datos.push_back(i);
                pd--;
         }
        }
    }
return 0;
}


    // se llama con mtx tomado
void terminar(string m){
    motivo = m;
    activo = false;
    cv.notify_all();
}

void crear(){
    archivo a;
    a.id = creados + 1;
    a.tam = tammin + rand() % (tammax - tammin +1);
    int r = asignar(a);
    if (r != 0){
        cout << "[t=" << segundos() << "s] No se pudo crear archivo " << a.id << " (" << a.tam << " KB)" <<endl;
        if (r == 1) terminar("no hay espacio suficiente en el disco");
        else terminar("hay espacio libre pero la fragmentación externa impide la asignacion contigua");
        return;
    }
    creados++;
    archivos.push_back(a);
    muestra();
    cout << "[t=" << segundos() << "s] CREAR archivo " << a.id << " (" << a.tam << " KB): ";
    if (modo == 3) cout << "indice en [" << rangos(a.indices) << "], ";
    cout << a.datos.size() << " bloques de datos en [" << rangos(a.datos) << "]" << endl;
    cout << "  libres: " << libres() << ", fragmentación externa: " << fragmentacion() << "%" <<endl;
    mapa();
}

void eliminar(){
    if (archivos.empty()) return;
    int k = rand() % archivos.size();
    archivo a = archivos[k];
    for (int i = 0; i < (int)a.datos.size(); i++) liberarbloque(a.datos[i]);
    for (int i = 0; i < (int)a.indices.size(); i++) liberarbloque(a.indices[i]);
    archivos.erase(archivos.begin() + k);
    eliminados++;
    muestra();
    cout << "[t=" << segundos() << "s] eliminar archivo " << a.id << " (" << a.tam << " KB), libera " << a.datos.size() + a.indices.size() << " bloques"<<endl;
    cout << " libres: " << libres() <<", fragmentacion externa: " << fragmentacion() << "%" <<endl;
    mapa();
}

void acceso(){
    if (archivos.empty()) return;
    archivo &a = archivos[rand() % archivos.size()];
    long bytes = (long)a.tam * 1024;
    long pos = rand() % bytes;
    int usable = bloquebytes;
    if (modo == 2){
    usable -= ptr; 
}
    int lb = pos/usable;
    int acc = 1, fis, idx = -1;

    if (modo == 1){
        fis = a.datos[0] + lb; // inicio + desplazamiento
    } else if (modo == 2){
        fis = a.datos[0];
        for (int i = 0; i < lb; i++) { // se recorre la lista enlazada
            fis = sig[fis];
            acc++;
        }
    }else{
        int porindice = bloquebytes / ptr - 1;
        idx = a.indices[0];
        for (int i = 0; i < lb /porindice; i++){ // se recorre la cadena de bloques indice
            idx = sig[idx];
            acc++;
     }
        acc++; // lectura del bloque de datos
        fis = a.datos[lb];
    }

    sumaacc += acc;
    nacc++;
    muestra();
    cout << "[t=" << segundos() << "s] acceso archivo " << a.id << ": byte " << pos << " -> bloque logico " << lb << " -> bloque fisico " << fis;
    if (modo == 3) cout << " (via bloque indíce " << idx << ")";
    cout << ", accesos a disco: " << acc << endl;
    int m, c;
    huecos(m, c);
    cout << "  fragmentacion externa: " << fragmentacion() << "% (" << c << " huecos, mayor hueco " << m << " de " << libres() << " bloques libres)" << endl;
    mapa();
}

// primer hilo, crea un archivo cada 2 segundos
void hilocrear(){
    auto prox = inicio + chrono::milliseconds(2 * unidad);
    unique_lock<mutex> lk(mtx);
    while (activo) {
        if (cv.wait_until(lk, prox, [] {return !activo;})) break;
        crear();
        prox += chrono::milliseconds(2 * unidad);
    }
}

// segundo hilo, desde t=30s cada 5s elimina un archivo y simula un acceso
void hiloeventos(){
    auto prox = inicio + chrono::milliseconds(30 * unidad);
    unique_lock<mutex> lk(mtx);
    while (activo){
        if (cv.wait_until(lk, prox, [] {return !activo;})) break;
        eliminar();
        acceso();
        prox += chrono::milliseconds(5 * unidad);
    }
}

void estadisticas(){
    int libre = libres();
    int usados = nbloques - libre;
    int overhead = 0;
    for (int i = 0; i < (int)archivos.size(); i++) {
        if (modo ==3) overhead += archivos[i].indices.size();
        if (modo ==2) overhead += archivos[i].datos.size();
    }
    cout << endl << "stats" << endl;
    cout <<"Motivo del termino: " <<motivo <<endl;
    cout <<"Mecanismo: "<<nombremodo <<", duracion: " << segundos()<< " s" << endl;
    cout << "Bloques usados: " <<usados << " de " << nbloques << " (" << 100.0 * usados/nbloques << "% del disco)"<<endl;
    cout <<"Bloques libres: " << libre<< " (" << (long)libre * bloquekb << " KB)" << endl;
    if (modo == 3) cout<< "Bloques indice: " << overhead << endl;
    if (modo == 2) cout << "Punteros: " << overhead << " de " <<ptr << " bytes = "<< overhead*ptr << " bytes" << endl;
    cout << "Archivos creados: " << creados << ", eliminados: " <<eliminados << ", presentes: "<< archivos.size()<<endl;
    cout << "Fragmentacion externa final: "<< fragmentacion()<< "%";
    if (nmuestras > 0) cout << ", promedio: "<<sumafrag/nmuestras << "%, maxima: "<<maxfrag<< "%";
    cout <<endl;
    if (nacc > 0) cout << "Promedio de accesos para localizar un bloque: " << (double)sumaacc/nacc << " (" << nacc << " accesos simulados)" <<endl;
    else cout << "No hubo accesos simulados (el programa termino antes de los 30s)" <<endl;

    cout << "Archivos presentes en el disco:" <<endl;
    for (int i = 0; i < (int)archivos.size(); i++){
        archivo &a = archivos[i];
        cout<<"  archivo "<< a.id<< " (" << a.tam << " KB): ";
        if (modo == 3) cout << "indice(s) [" << corto(rangos(a.indices)) << "], datos ";
        cout<<"[" << corto(rangos(a.datos)) << "]"<<endl;
    }
}

long leer(string msg, long minv, long maxv){
    long x;
    while (true){
        cout << msg;
        if (!(cin >> x)){
            if (cin.eof()) exit(1);
            cin.clear();
            cin.ignore(1000, '\n');
        } else if (x >= minv && x <= maxv){
            return x;
     }
        cout<< "  valor invalido, debe estar entre " <<minv << " y "<< maxv<<endl;
    }
}

int main(int argc, char *argv[]){
    if (argc > 1 && string(argv[1]) == "rapido") unidad = 1; // 1 ms por segundo simulado solo para pruebas
    srand(time(NULL));

    long mb = leer("Tamaño del disco (MB): ", 1, 4096);
    bloquekb = leer("Tamaño del bloque (KB): ", 1, mb * 1024);
    nbloques = mb * 1024 / bloquekb;
    bloquebytes = bloquekb * 1024;

    while (modo == 0){
        cout << "Mecanismo (contigua, enlazada, indexada): ";
        cin >> nombremodo;
        if (cin.eof()) return 1;
        if (nombremodo == "contigua") modo = 1;
        else if (nombremodo == "enlazada") modo = 2;
        else if (nombremodo == "indexada") modo = 3;
        else cout << "  mecanismo invalido" << endl;
    }

    tammin = leer("Tamaño minimo de archivo (KB): ", 1, mb*1024);
    tammax = leer("Tamaño maximo de archivo (KB): ", tammin, mb*1024);

    disco.assign(nbloques, 0);
    sig.assign(nbloques, -1);
    esidx.assign(nbloques, 0);
    cout<<endl << "Disco: "<< nbloques <<" bloques de " <<bloquekb <<" KB, mecanismo " <<nombremodo <<endl;

    inicio = chrono::steady_clock::now();
    thread t1(hilocrear);
    thread t2(hiloeventos);
    t1.join();
    t2.join();
    estadisticas();
    return 0;
}
