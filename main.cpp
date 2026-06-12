/*
 * Proyecto Final SI-310 – UPSA
 * Estructuras de Datos Avanzada
 * "El Tesoro del Pirata" + Diccionario Camba
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

// ─────────────────────────────────────────────────────────────
//  UTILIDADES
// ─────────────────────────────────────────────────────────────

// Convierte string a char[] de forma segura
static void copiarStr(char* dest, const char* src, int maxLen) {
    int i = 0;
    while (src[i] != '\0' && i < maxLen - 1) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

// Búsqueda de subcadena manual (reemplaza strstr / string::find)
static bool contiene(const char* texto, const char* sub) {
    if (!texto || !sub || sub[0] == '\0') return false;
    for (int i = 0; texto[i] != '\0'; i++) {
        int j = 0;
        while (sub[j] != '\0' && texto[i + j] != '\0' &&
               texto[i + j] == sub[j]) {
            j++;
        }
        if (sub[j] == '\0') return true;
    }
    return false;
}

// Comparación de cadenas manual (ignora mayúsculas/minúsculas)
static bool igualSinCase(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        char ca = (a[i] >= 'a' && a[i] <= 'z') ? a[i] - 32 : a[i];
        char cb = (b[i] >= 'a' && b[i] <= 'z') ? b[i] - 32 : b[i];
        if (ca != cb) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

// Comparación case-insensitive para BST ordenamiento
static int compararCI(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        char ca = (a[i] >= 'a' && a[i] <= 'z') ? a[i] - 32 : a[i];
        char cb = (b[i] >= 'a' && b[i] <= 'z') ? b[i] - 32 : b[i];
        if (ca < cb) return -1;
        if (ca > cb) return 1;
        i++;
    }
    if (a[i] == '\0' && b[i] == '\0') return 0;
    return (a[i] == '\0') ? -1 : 1;
}

// Leer línea completa desde cin (descarta buffer residual)
static void leerLinea(string& s) {
    if (cin.peek() == '\n') cin.ignore();
    getline(cin, s);
}

// Validar entero desde cin con reintento
static int leerEntero() {
    int v;
    while (!(cin >> v)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Entrada invalida. Ingrese un numero: ";
    }
    return v;
}

// ─────────────────────────────────────────────────────────────
//  MÓDULO 1 – GRAFO
// ─────────────────────────────────────────────────────────────

const int MAX_NODOS = 50;
const int INF = 999999;

struct Arista {
    int dest;
    int costo;
    Arista* sgte;
};

struct Nodo {
    int id;
    char nombre[50];
    char pista[200];
    bool visitado;
    Arista* ady;
};

class Grafo {
private:
    Nodo nodos[MAX_NODOS];
    int totalNodos;

    void liberarAristas(Arista* a) {
        while (a) {
            Arista* tmp = a;
            a = a->sgte;
            delete tmp;
        }
    }

public:
    Grafo() : totalNodos(0) {}

    ~Grafo() {
        for (int i = 0; i < totalNodos; i++)
            liberarAristas(nodos[i].ady);
    }

    int getTotalNodos() const { return totalNodos; }
    Nodo* getNodo(int i) { return &nodos[i]; }

    bool addNodo(int id, const char* nombre, const char* pista) {
        if (totalNodos >= MAX_NODOS) return false;
        nodos[totalNodos].id = id;
        nodos[totalNodos].visitado = false;
        nodos[totalNodos].ady = nullptr;
        copiarStr(nodos[totalNodos].nombre, nombre, 50);
        copiarStr(nodos[totalNodos].pista, pista, 200);
        totalNodos++;
        return true;
    }

    bool addArista(int origen, int dest, int costo) {
        Nodo* orig = buscarNodo(origen);
        if (!orig) return false;
        Arista* a = new Arista();
        a->dest  = dest;
        a->costo = costo;
        a->sgte  = orig->ady;
        orig->ady = a;
        return true;
    }

    Nodo* buscarNodo(int id) {
        for (int i = 0; i < totalNodos; i++)
            if (nodos[i].id == id) return &nodos[i];
        return nullptr;
    }

    void resetVisitados() {
        for (int i = 0; i < totalNodos; i++)
            nodos[i].visitado = false;
    }

    void mostrarGrafo() {
        cout << "\n  === MAPA DE NEVERLAND ===\n";
        for (int i = 0; i < totalNodos; i++) {
            cout << "  [" << nodos[i].id << "] " << nodos[i].nombre << "\n";
            cout << "      Pista: " << nodos[i].pista << "\n";
            cout << "      Conexiones: ";
            Arista* a = nodos[i].ady;
            if (!a) cout << "(ninguna)";
            while (a) {
                Nodo* dest = buscarNodo(a->dest);
                if (dest)
                    cout << dest->nombre << "(costo:" << a->costo << ") ";
                a = a->sgte;
            }
            cout << "\n";
        }
    }

    // Carga nodos y aristas desde mapa_isla.txt
    bool cargarDesdeArchivo(const char* archivo) {
        ifstream f(archivo);
        if (!f.is_open()) {
            cout << "  [!] No se pudo abrir " << archivo << "\n";
            return false;
        }
        string linea;
        bool seccionNodos = false, seccionAristas = false;
        while (getline(f, linea)) {
            if (linea.empty() || linea[0] == '#') continue;
            if (linea == "NODOS")   { seccionNodos = true;  seccionAristas = false; continue; }
            if (linea == "ARISTAS") { seccionAristas = true; seccionNodos = false; continue; }

            if (seccionNodos) {
                // Formato: id Nombre "pista"
                istringstream ss(linea);
                int id;
                string nombre;
                if (!(ss >> id >> nombre)) continue;
                string pista;
                getline(ss, pista);
                // Quitar comillas y espacios iniciales
                size_t ini = pista.find('"');
                size_t fin = pista.rfind('"');
                if (ini != string::npos && fin != string::npos && fin > ini)
                    pista = pista.substr(ini + 1, fin - ini - 1);
                else {
                    // sin comillas, trim
                    size_t s = pista.find_first_not_of(" \t");
                    pista = (s == string::npos) ? "" : pista.substr(s);
                }
                addNodo(id, nombre.c_str(), pista.c_str());

            } else if (seccionAristas) {
                // Formato: origen dest costo
                istringstream ss(linea);
                int orig, dest, costo;
                if (ss >> orig >> dest >> costo)
                    addArista(orig, dest, costo);
            }
        }
        f.close();
        cout << "  [OK] Grafo cargado: " << totalNodos << " nodos.\n";
        return true;
    }

    // Carga pistas desde pistas.txt sobrescribiendo las del grafo
    void cargarPistas(const char* archivo) {
        ifstream f(archivo);
        if (!f.is_open()) {
            cout << "  [!] No se pudo abrir " << archivo << "\n";
            return;
        }
        string linea;
        while (getline(f, linea)) {
            if (linea.empty() || linea[0] == '#') continue;
            size_t sep = linea.find('|');
            if (sep == string::npos) continue;
            string nombre = linea.substr(0, sep);
            string pista  = linea.substr(sep + 1);
            for (int i = 0; i < totalNodos; i++) {
                if (igualSinCase(nodos[i].nombre, nombre.c_str()))
                    copiarStr(nodos[i].pista, pista.c_str(), 200);
            }
        }
        f.close();
    }
};

// ─────────────────────────────────────────────────────────────
//  COLA MANUAL (para BFS)
// ─────────────────────────────────────────────────────────────

struct NodoCola {
    int dato;
    NodoCola* sgte;
};

class Cola {
    NodoCola* frente;
    NodoCola* fin;
public:
    Cola() : frente(nullptr), fin(nullptr) {}
    ~Cola() { vaciar(); }

    void enqueue(int v) {
        NodoCola* n = new NodoCola();
        n->dato = v; n->sgte = nullptr;
        if (!fin) frente = fin = n;
        else { fin->sgte = n; fin = n; }
    }
    int dequeue() {
        if (!frente) return -1;
        int v = frente->dato;
        NodoCola* tmp = frente;
        frente = frente->sgte;
        if (!frente) fin = nullptr;
        delete tmp;
        return v;
    }
    bool isEmpty() const { return frente == nullptr; }
    void vaciar() {
        while (!isEmpty()) dequeue();
    }
};

// ─────────────────────────────────────────────────────────────
//  PILA MANUAL (para DFS)
// ─────────────────────────────────────────────────────────────

struct NodoPila {
    int dato;
    NodoPila* sgte;
};

class Pila {
    NodoPila* tope;
public:
    Pila() : tope(nullptr) {}
    ~Pila() { vaciar(); }

    void push(int v) {
        NodoPila* n = new NodoPila();
        n->dato = v; n->sgte = tope; tope = n;
    }
    int pop() {
        if (!tope) return -1;
        int v = tope->dato;
        NodoPila* tmp = tope;
        tope = tope->sgte;
        delete tmp;
        return v;
    }
    bool isEmpty() const { return tope == nullptr; }
    void vaciar() { while (!isEmpty()) pop(); }
};

// ─────────────────────────────────────────────────────────────
//  ÁRBOL BINARIO DE DECISIONES
// ─────────────────────────────────────────────────────────────

struct NodoArbol {
    char palabraClave[50];
    char ubicacion[50];
    bool esHoja;
    NodoArbol* izq;
    NodoArbol* der;
};

class ArbolDecisiones {
    NodoArbol* raiz;

    NodoArbol* crearNodoDecision(const char* clave) {
        NodoArbol* n = new NodoArbol();
        copiarStr(n->palabraClave, clave, 50);
        n->ubicacion[0] = '\0';
        n->esHoja = false;
        n->izq = n->der = nullptr;
        return n;
    }
    NodoArbol* crearHoja(const char* lugar) {
        NodoArbol* n = new NodoArbol();
        n->palabraClave[0] = '\0';
        copiarStr(n->ubicacion, lugar, 50);
        n->esHoja = true;
        n->izq = n->der = nullptr;
        return n;
    }

    void liberarArbol(NodoArbol* n) {
        if (!n) return;
        liberarArbol(n->izq);
        liberarArbol(n->der);
        delete n;
    }

    string recorrer(NodoArbol* n, const char* pista) {
        if (!n) return "Ubicacion_Desconocida";
        if (n->esHoja) return string(n->ubicacion);
        if (contiene(pista, n->palabraClave))
            return recorrer(n->izq, pista);
        else
            return recorrer(n->der, pista);
    }

    void imprimirArbol(NodoArbol* n, int nivel) {
        if (!n) return;
        for (int i = 0; i < nivel; i++) cout << "    ";
        if (n->esHoja)
            cout << "[LUGAR] " << n->ubicacion << "\n";
        else
            cout << "[?] Contiene \"" << n->palabraClave << "\"?\n";
        imprimirArbol(n->izq, nivel + 1);
        imprimirArbol(n->der, nivel + 1);
    }

public:
    ArbolDecisiones() : raiz(nullptr) {}
    ~ArbolDecisiones() { liberarArbol(raiz); }

    /*
     * Árbol de decisiones con 8 preguntas en cadena (der = NO):
     *
     * ¿sirenas?  → SI: Mermaid_Lagoon
     *            → NO: ¿cocodrilo? → SI: Crocodile_Creek
     *                             → NO: ¿calavera? → SI: Skull_Rock
     *                                             → NO: ¿colgado? → SI: Hanging_Tree
     *                                                             → NO: ¿piratas? → SI: Jolly_Roger
     *                                                                            → NO: ¿indios? → SI: Indian_Camp
     *                                                                                          → NO: ¿pichis? → SI: Lost_Boys_Camp
     *                                                                                                        → NO: ¿cojo? → SI: Pegleg_Point
     *                                                                                                                     → NO: Cannibal_Cove
     */
    void construirArbol() {
        // Hoja finales
        NodoArbol* hMermaid  = crearHoja("Mermaid_Lagoon");
        NodoArbol* hCroco    = crearHoja("Crocodile_Creek");
        NodoArbol* hSkull    = crearHoja("Skull_Rock");
        NodoArbol* hHanging  = crearHoja("Hanging_Tree");
        NodoArbol* hJolly    = crearHoja("Jolly_Roger");
        NodoArbol* hIndian   = crearHoja("Indian_Camp");
        NodoArbol* hLostBoys = crearHoja("Lost_Boys_Camp");
        NodoArbol* hPegleg   = crearHoja("Pegleg_Point");
        NodoArbol* hCannibal = crearHoja("Cannibal_Cove");

        // Nodo 8: ¿cojo? → SI: Pegleg_Point | NO: Cannibal_Cove
        NodoArbol* n8 = crearNodoDecision("cojo");
        n8->izq = hPegleg;
        n8->der = hCannibal;

        // Nodo 7: ¿pichis? → SI: Lost_Boys_Camp | NO: n8
        NodoArbol* n7 = crearNodoDecision("pichis");
        n7->izq = hLostBoys;
        n7->der = n8;

        // Nodo 6: ¿indios? → SI: Indian_Camp | NO: n7
        NodoArbol* n6 = crearNodoDecision("indios");
        n6->izq = hIndian;
        n6->der = n7;

        // Nodo 5: ¿piratas? → SI: Jolly_Roger | NO: n6
        NodoArbol* n5 = crearNodoDecision("piratas");
        n5->izq = hJolly;
        n5->der = n6;

        // Nodo 4: ¿colgado? → SI: Hanging_Tree | NO: n5
        NodoArbol* n4 = crearNodoDecision("colgado");
        n4->izq = hHanging;
        n4->der = n5;

        // Nodo 3: ¿calavera? → SI: Skull_Rock | NO: n4
        NodoArbol* n3 = crearNodoDecision("calavera");
        n3->izq = hSkull;
        n3->der = n4;

        // Nodo 2: ¿cocodrilo? → SI: Crocodile_Creek | NO: n3
        NodoArbol* n2 = crearNodoDecision("cocodrilo");
        n2->izq = hCroco;
        n2->der = n3;

        // Raiz: ¿sirenas? → SI: Mermaid_Lagoon | NO: n2
        raiz = crearNodoDecision("sirenas");
        raiz->izq = hMermaid;
        raiz->der = n2;
    }

    string interpretarPista(const char* pista) {
        return recorrer(raiz, pista);
    }

    void mostrarArbol(NodoArbol* nodo, int nivel) {
        imprimirArbol(nodo ? nodo : raiz, nivel);
    }

    NodoArbol* getRaiz() { return raiz; }
};

// ─────────────────────────────────────────────────────────────
//  ALGORITMOS BFS, DFS, DIJKSTRA
// ─────────────────────────────────────────────────────────────

void bfs(Grafo& g, int inicio) {
    g.resetVisitados();
    Cola cola;
    Nodo* n = g.buscarNodo(inicio);
    if (!n) { cout << "  Nodo no encontrado.\n"; return; }
    n->visitado = true;
    cola.enqueue(inicio);
    cout << "\n  === BFS desde [" << inicio << "] " << n->nombre << " ===\n";
    int orden = 1;
    while (!cola.isEmpty()) {
        int actual = cola.dequeue();
        Nodo* cur = g.buscarNodo(actual);
        if (!cur) continue;
        cout << "  " << orden++ << ". [" << cur->id << "] " << cur->nombre << "\n";
        Arista* a = cur->ady;
        while (a) {
            Nodo* vecino = g.buscarNodo(a->dest);
            if (vecino && !vecino->visitado) {
                vecino->visitado = true;
                cola.enqueue(a->dest);
            }
            a = a->sgte;
        }
    }
}

void dfs(Grafo& g, int inicio) {
    g.resetVisitados();
    Pila pila;
    Nodo* n = g.buscarNodo(inicio);
    if (!n) { cout << "  Nodo no encontrado.\n"; return; }
    pila.push(inicio);
    cout << "\n  === DFS desde [" << inicio << "] " << n->nombre << " ===\n";
    int orden = 1;
    while (!pila.isEmpty()) {
        int actual = pila.pop();
        Nodo* cur = g.buscarNodo(actual);
        if (!cur || cur->visitado) continue;
        cur->visitado = true;
        cout << "  " << orden++ << ". [" << cur->id << "] " << cur->nombre << "\n";
        Arista* a = cur->ady;
        while (a) {
            Nodo* vecino = g.buscarNodo(a->dest);
            if (vecino && !vecino->visitado)
                pila.push(a->dest);
            a = a->sgte;
        }
    }
}

// Dijkstra devuelve dist[] y padre[]. Retorna true si hay camino.
// camino[] y longCamino se llenan con los nodos en orden origen→destino.
bool dijkstra(Grafo& g, int origen, int destino,
              int camino[], int& longCamino) {
    int n = g.getTotalNodos();
    if (n == 0) return false;

    int dist[MAX_NODOS];
    int padre[MAX_NODOS];
    bool vis[MAX_NODOS];

    for (int i = 0; i < n; i++) {
        dist[i]   = INF;
        padre[i]  = -1;
        vis[i]    = false;
    }

    // Encontrar índice del nodo origen
    int idxOrigen = -1, idxDestino = -1;
    for (int i = 0; i < n; i++) {
        if (g.getNodo(i)->id == origen)  idxOrigen  = i;
        if (g.getNodo(i)->id == destino) idxDestino = i;
    }
    if (idxOrigen == -1 || idxDestino == -1) return false;

    dist[idxOrigen] = 0;

    for (int iter = 0; iter < n; iter++) {
        // Seleccionar el nodo no visitado con menor distancia
        int u = -1;
        for (int i = 0; i < n; i++) {
            if (!vis[i] && (u == -1 || dist[i] < dist[u]))
                u = i;
        }
        if (u == -1 || dist[u] == INF) break;
        vis[u] = true;

        // Relajar aristas del nodo u
        Nodo* nodoU = g.getNodo(u);
        Arista* a = nodoU->ady;
        while (a) {
            // Encontrar índice del destino de la arista
            int v = -1;
            for (int i = 0; i < n; i++) {
                if (g.getNodo(i)->id == a->dest) { v = i; break; }
            }
            if (v != -1 && !vis[v]) {
                int nuevaDist = dist[u] + a->costo;
                if (nuevaDist < dist[v]) {
                    dist[v]  = nuevaDist;
                    padre[v] = u;
                }
            }
            a = a->sgte;
        }
    }

    if (dist[idxDestino] == INF) return false;

    // Reconstruir camino (de destino a origen y luego invertir)
    int temp[MAX_NODOS];
    int tLen = 0;
    int cur = idxDestino;
    while (cur != -1) {
        temp[tLen++] = g.getNodo(cur)->id;
        cur = padre[cur];
    }
    // Invertir
    longCamino = tLen;
    for (int i = 0; i < tLen; i++)
        camino[i] = temp[tLen - 1 - i];

    cout << "\n  === DIJKSTRA: Camino mas corto ===\n";
    int costAcum = 0;
    for (int i = 0; i < longCamino; i++) {
        Nodo* nd = g.buscarNodo(camino[i]);
        if (!nd) continue;
        if (i > 0) {
            // Hallar costo de arista anterior → actual
            Nodo* prev = g.buscarNodo(camino[i - 1]);
            if (prev) {
                Arista* ar = prev->ady;
                while (ar) {
                    if (ar->dest == camino[i]) { costAcum += ar->costo; break; }
                    ar = ar->sgte;
                }
            }
        }
        cout << "  " << (i + 1) << ". [" << nd->id << "] "
             << nd->nombre << "  (costo acumulado: " << costAcum << ")\n";
    }
    cout << "  Costo total del camino: " << dist[idxDestino] << "\n";
    return true;
}

// Guarda la última ruta en resultado_ruta.txt
void guardarRuta(Grafo& g, int camino[], int longCamino) {
    if (longCamino == 0) {
        cout << "  No hay ruta calculada todavia.\n";
        return;
    }
    ofstream f("resultado_ruta.txt");
    if (!f.is_open()) {
        cout << "  [!] No se pudo crear resultado_ruta.txt\n";
        return;
    }
    f << "=== RUTA AL TESORO – El Tesoro del Pirata ===\n\n";
    int costAcum = 0;
    for (int i = 0; i < longCamino; i++) {
        Nodo* nd = g.buscarNodo(camino[i]);
        if (!nd) continue;
        if (i > 0) {
            Nodo* prev = g.buscarNodo(camino[i - 1]);
            if (prev) {
                Arista* ar = prev->ady;
                while (ar) {
                    if (ar->dest == camino[i]) { costAcum += ar->costo; break; }
                    ar = ar->sgte;
                }
            }
        }
        f << "Paso " << (i + 1) << ": [" << nd->id << "] " << nd->nombre
          << "  (costo acumulado: " << costAcum << ")\n";
        f << "  Pista: " << nd->pista << "\n\n";
    }
    f << "Costo total: " << costAcum << "\n";
    f.close();
    cout << "  [OK] Ruta guardada en resultado_ruta.txt\n";
}

// ─────────────────────────────────────────────────────────────
//  MÓDULO 2 – DICCIONARIO CAMBA (Tabla Hash + BST)
// ─────────────────────────────────────────────────────────────

const int TAM_TABLA = 28;

struct NodoBST {
    char palabra[100];
    char significado[500];
    NodoBST* izq;
    NodoBST* der;
};

class DiccionarioHash {
    NodoBST* tabla[TAM_TABLA];
    int totalPalabras;

    // ── BST internos ──

    NodoBST* insertarBST(NodoBST* raiz, const char* pal, const char* sig) {
        if (!raiz) {
            NodoBST* n = new NodoBST();
            copiarStr(n->palabra, pal, 100);
            copiarStr(n->significado, sig, 500);
            n->izq = n->der = nullptr;
            totalPalabras++;
            return n;
        }
        int cmp = compararCI(pal, raiz->palabra);
        if (cmp < 0)
            raiz->izq = insertarBST(raiz->izq, pal, sig);
        else if (cmp > 0)
            raiz->der = insertarBST(raiz->der, pal, sig);
        else
            copiarStr(raiz->significado, sig, 500); // actualizar
        return raiz;
    }

    bool buscarBST(NodoBST* raiz, const char* pal, char* resultado) {
        if (!raiz) return false;
        int cmp = compararCI(pal, raiz->palabra);
        if (cmp == 0) {
            copiarStr(resultado, raiz->significado, 500);
            return true;
        }
        if (cmp < 0) return buscarBST(raiz->izq, pal, resultado);
        return buscarBST(raiz->der, pal, resultado);
    }

    // Sucesor inorden (mínimo del subárbol derecho)
    NodoBST* minBST(NodoBST* n) {
        while (n->izq) n = n->izq;
        return n;
    }

    NodoBST* eliminarBST(NodoBST* raiz, const char* pal, bool& eliminado) {
        if (!raiz) return nullptr;
        int cmp = compararCI(pal, raiz->palabra);
        if (cmp < 0) {
            raiz->izq = eliminarBST(raiz->izq, pal, eliminado);
        } else if (cmp > 0) {
            raiz->der = eliminarBST(raiz->der, pal, eliminado);
        } else {
            eliminado = true;
            totalPalabras--;
            if (!raiz->izq && !raiz->der) {
                delete raiz; return nullptr;
            } else if (!raiz->izq) {
                NodoBST* tmp = raiz->der; delete raiz; return tmp;
            } else if (!raiz->der) {
                NodoBST* tmp = raiz->izq; delete raiz; return tmp;
            } else {
                // Dos hijos: reemplazar con sucesor inorden
                NodoBST* suc = minBST(raiz->der);
                copiarStr(raiz->palabra, suc->palabra, 100);
                copiarStr(raiz->significado, suc->significado, 500);
                bool dummy = false;
                raiz->der = eliminarBST(raiz->der, suc->palabra, dummy);
                totalPalabras++; // compensar el decremento extra
            }
        }
        return raiz;
    }

    void imprimirBST(NodoBST* n, int& contador) {
        if (!n) return;
        imprimirBST(n->izq, contador);
        contador++;
        cout << "  " << contador << ". " << n->palabra
             << ": " << n->significado << "\n";
        imprimirBST(n->der, contador);
    }

    int alturaBST(NodoBST* n) {
        if (!n) return 0;
        int izq = alturaBST(n->izq);
        int der = alturaBST(n->der);
        return 1 + (izq > der ? izq : der);
    }

    int contarNodosBST(NodoBST* n) {
        if (!n) return 0;
        return 1 + contarNodosBST(n->izq) + contarNodosBST(n->der);
    }

    void liberarBST(NodoBST* n) {
        if (!n) return;
        liberarBST(n->izq);
        liberarBST(n->der);
        delete n;
    }

public:
    DiccionarioHash() : totalPalabras(0) {
        for (int i = 0; i < TAM_TABLA; i++) tabla[i] = nullptr;
    }
    ~DiccionarioHash() {
        for (int i = 0; i < TAM_TABLA; i++) liberarBST(tabla[i]);
    }

    int funcionHash(const char* palabra) {
        int suma = 0;
        for (int i = 0; palabra[i] != '\0'; i++)
            suma += (unsigned char)palabra[i];
        return suma % TAM_TABLA;
    }

    void insertar(const char* palabra, const char* significado) {
        int h = funcionHash(palabra);
        tabla[h] = insertarBST(tabla[h], palabra, significado);
    }

    bool buscar(const char* palabra, char* resultado) {
        int h = funcionHash(palabra);
        return buscarBST(tabla[h], palabra, resultado);
    }

    bool eliminar(const char* palabra) {
        int h = funcionHash(palabra);
        bool eliminado = false;
        tabla[h] = eliminarBST(tabla[h], palabra, eliminado);
        return eliminado;
    }

    void mostrarTabla() {
        cout << "\n  === DICCIONARIO CAMBA COMPLETO ===\n";
        int total = 0;
        for (int i = 0; i < TAM_TABLA; i++) {
            if (tabla[i]) {
                cout << "\n  -- Posicion " << i << " de la tabla hash --\n";
                imprimirBST(tabla[i], total);
            }
        }
        if (total == 0) cout << "  El diccionario esta vacio.\n";
        else cout << "\n  Total: " << total << " palabras.\n";
    }

    void mostrarEstadisticas() {
        cout << "\n  === ESTADISTICAS DE LA TABLA HASH ===\n";
        cout << "  Tamano de la tabla : " << TAM_TABLA << " posiciones\n";
        cout << "  Total de palabras  : " << totalPalabras << "\n";
        int ocupadas = 0, maxAltura = 0, maxNodos = 0;
        for (int i = 0; i < TAM_TABLA; i++) {
            if (tabla[i]) {
                ocupadas++;
                int h = alturaBST(tabla[i]);
                int c = contarNodosBST(tabla[i]);
                if (h > maxAltura) maxAltura = h;
                if (c > maxNodos)  maxNodos  = c;
            }
        }
        cout << "  Posiciones ocupadas: " << ocupadas << "\n";
        cout << "  Posiciones libres  : " << (TAM_TABLA - ocupadas) << "\n";
        cout << "  Mayor altura de BST: " << maxAltura << "\n";
        cout << "  Mayor nodos en BST : " << maxNodos << "\n";
        cout << "  Factor de carga    : "
             << (double)totalPalabras / TAM_TABLA << "\n";

        cout << "\n  Detalle por posicion:\n";
        for (int i = 0; i < TAM_TABLA; i++) {
            int c = contarNodosBST(tabla[i]);
            int h = alturaBST(tabla[i]);
            cout << "  [" << i << "] nodos=" << c
                 << " altura=" << h << "\n";
        }
    }

    // Parsea una línea "PALABRA: significado"
    void cargarDesdeArchivo(const char* archivo) {
        ifstream f(archivo);
        if (!f.is_open()) {
            cout << "  [!] No se pudo abrir " << archivo << "\n";
            return;
        }
        string linea;
        int cargadas = 0;
        while (getline(f, linea)) {
            if (linea.empty()) continue;
            // Buscar el separador ": "
            size_t pos = linea.find(": ");
            if (pos == string::npos) continue;
            string pal = linea.substr(0, pos);
            string sig = linea.substr(pos + 2);
            if (pal.empty() || sig.empty()) continue;
            // Ignorar líneas de encabezado (no son palabras del diccionario)
            if (pal == "Diccionario del Habla Popular del Oriente Boliviano") continue;
            if (pal == "Formato") continue;
            insertar(pal.c_str(), sig.c_str());
            cargadas++;
        }
        f.close();
        cout << "  [OK] Diccionario cargado: " << cargadas << " palabras.\n";
    }
};

// ─────────────────────────────────────────────────────────────
//  MENÚS
// ─────────────────────────────────────────────────────────────

void mostrarMenuPrincipal() {
    cout << "\n";
    cout << "  +==========================================+\n";
    cout << "  |   PROYECTO FINAL - SI-310  UPSA        |\n";
    cout << "  |   Estructuras de Datos Avanzada        |\n";
    cout << "  +==========================================+\n";
    cout << "  |  1. El Tesoro del Pirata (Grafo/BFS/DFS)|\n";
    cout << "  |  2. Diccionario Camba (Tabla Hash)     |\n";
    cout << "  |  0. Salir                              |\n";
    cout << "  +==========================================+\n";
    cout << "  Opcion: ";
}

void mostrarMenuTesoro() {
    cout << "\n";
    cout << "  +==========================================+\n";
    cout << "  |  EL TESORO DEL PIRATA - NEVERLAND      |\n";
    cout << "  +==========================================+\n";
    cout << "  |  1. Ver mapa del grafo                 |\n";
    cout << "  |  2. Explorar isla (BFS)                |\n";
    cout << "  |  3. Explorar isla (DFS)                |\n";
    cout << "  |  4. Camino mas corto (Dijkstra)        |\n";
    cout << "  |  5. Interpretar pista con arbol        |\n";
    cout << "  |  6. Ver arbol de decisiones            |\n";
    cout << "  |  7. Guardar ruta al tesoro             |\n";
    cout << "  |  0. Volver al menu principal           |\n";
    cout << "  +==========================================+\n";
    cout << "  Opcion: ";
}

void mostrarMenuDiccionario() {
    cout << "\n";
    cout << "  +==========================================+\n";
    cout << "  |  DICCIONARIO CAMBA                     |\n";
    cout << "  |  Habla Popular del Oriente Boliviano   |\n";
    cout << "  +==========================================+\n";
    cout << "  |  1. Buscar una palabra                 |\n";
    cout << "  |  2. Agregar nueva palabra              |\n";
    cout << "  |  3. Borrar una palabra                 |\n";
    cout << "  |  4. Ver diccionario completo           |\n";
    cout << "  |  5. Ver estadisticas de la tabla hash  |\n";
    cout << "  |  0. Volver al menu principal           |\n";
    cout << "  +==========================================+\n";
    cout << "  Opcion: ";
}

// Muestra lista de nodos numerados y pide uno al usuario
int pedirNodo(Grafo& g, const char* rol) {
    cout << "\n  Nodos disponibles:\n";
    for (int i = 0; i < g.getTotalNodos(); i++) {
        Nodo* n = g.getNodo(i);
        cout << "    [" << n->id << "] " << n->nombre << "\n";
    }
    cout << "  Ingrese id del nodo " << rol << ": ";
    int id = leerEntero();
    while (!g.buscarNodo(id)) {
        cout << "  Nodo no existe. Ingrese otro id: ";
        id = leerEntero();
    }
    return id;
}

// ─────────────────────────────────────────────────────────────
//  SUBMENÚ MÓDULO 1
// ─────────────────────────────────────────────────────────────

void menuTesoroPirata(Grafo& g, ArbolDecisiones& arbol) {
    int ultimoCamino[MAX_NODOS];
    int longUltimoCamino = 0;

    int op;
    do {
        mostrarMenuTesoro();
        op = leerEntero();
        switch (op) {
            case 1:
                g.mostrarGrafo();
                break;

            case 2: {
                int inicio = pedirNodo(g, "de inicio para BFS");
                bfs(g, inicio);
                break;
            }

            case 3: {
                int inicio = pedirNodo(g, "de inicio para DFS");
                dfs(g, inicio);
                break;
            }

            case 4: {
                int origen  = pedirNodo(g, "origen");
                int destino = pedirNodo(g, "destino");
                bool ok = dijkstra(g, origen, destino, ultimoCamino, longUltimoCamino);
                if (!ok) {
                    cout << "  No existe camino entre esos nodos.\n";
                    longUltimoCamino = 0;
                }
                break;
            }

            case 5: {
                cout << "\n  Opciones:\n";
                cout << "    1. Escribir una pista manualmente\n";
                cout << "    2. Usar la pista de un nodo del mapa\n";
                cout << "  Elija: ";
                int sub = leerEntero();
                string pista;
                if (sub == 2) {
                    int id = pedirNodo(g, "cuya pista interpretar");
                    Nodo* nd = g.buscarNodo(id);
                    if (nd) pista = string(nd->pista);
                } else {
                    cout << "  Escriba la pista: ";
                    leerLinea(pista);
                }
                if (!pista.empty()) {
                    string resultado = arbol.interpretarPista(pista.c_str());
                    cout << "\n  Pista: \"" << pista << "\"\n";
                    cout << "  Ubicacion deducida por el arbol: " << resultado << "\n";
                }
                break;
            }

            case 6:
                cout << "\n  === ARBOL DE DECISIONES ===\n";
                cout << "  (izq = SI, der = NO)\n\n";
                arbol.mostrarArbol(arbol.getRaiz(), 0);
                break;

            case 7:
                guardarRuta(g, ultimoCamino, longUltimoCamino);
                break;

            case 0:
                break;

            default:
                cout << "  Opcion invalida.\n";
        }
    } while (op != 0);
}

// ─────────────────────────────────────────────────────────────
//  SUBMENÚ MÓDULO 2
// ─────────────────────────────────────────────────────────────

void menuDiccionario(DiccionarioHash& dic) {
    int op;
    do {
        mostrarMenuDiccionario();
        op = leerEntero();
        switch (op) {
            case 1: {
                cout << "  Ingrese la palabra a buscar: ";
                string pal;
                leerLinea(pal);
                char resultado[500];
                if (dic.buscar(pal.c_str(), resultado))
                    cout << "  \"" << pal << "\": " << resultado << "\n";
                else
                    cout << "  Palabra no encontrada en el diccionario.\n";
                break;
            }

            case 2: {
                cout << "  Ingrese la nueva palabra: ";
                string pal;
                leerLinea(pal);
                cout << "  Ingrese el significado: ";
                string sig;
                leerLinea(sig);
                dic.insertar(pal.c_str(), sig.c_str());
                cout << "  Palabra agregada correctamente.\n";
                break;
            }

            case 3: {
                cout << "  Ingrese la palabra a borrar: ";
                string pal;
                leerLinea(pal);
                if (dic.eliminar(pal.c_str()))
                    cout << "  Palabra eliminada correctamente.\n";
                else
                    cout << "  Palabra no encontrada.\n";
                break;
            }

            case 4:
                dic.mostrarTabla();
                break;

            case 5:
                dic.mostrarEstadisticas();
                break;

            case 0:
                break;

            default:
                cout << "  Opcion invalida.\n";
        }
    } while (op != 0);
}

// ─────────────────────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────────────────────

int main() {
    Grafo grafo;
    ArbolDecisiones arbol;
    DiccionarioHash diccionario;

    cout << "\n  Cargando archivos...\n";
    grafo.cargarDesdeArchivo("mapa_isla.txt");
    grafo.cargarPistas("pistas.txt");
    diccionario.cargarDesdeArchivo("diccionario_camba.txt");
    arbol.construirArbol();
    cout << "  Arbol de decisiones construido.\n";

    int opcion;
    do {
        mostrarMenuPrincipal();
        opcion = leerEntero();
        switch (opcion) {
            case 1:
                menuTesoroPirata(grafo, arbol);
                break;
            case 2:
                menuDiccionario(diccionario);
                break;
            case 0:
                cout << "\n  Hasta luego, pirata!\n\n";
                break;
            default:
                cout << "  Opcion invalida. Intente de nuevo.\n";
        }
    } while (opcion != 0);

    return 0;
}
