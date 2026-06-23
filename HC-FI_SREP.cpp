#include <iostream>
#include <fstream>   // para leer archivos
#include <sstream>   // para parsear líneas
#include <string>    // pa poder tener strings de texto :)
#include <vector>    // para tener una estructura
#include <random>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

// Para la Instancia

struct Nodo { 
    string id; 
    double x, y;
    int demanda;
    double e_i;
    double l_i;
    double s_i;
    bool es_deposito; 
    int idx;
};

struct Instancia {
    string nombre;
    int num_depositos; 
    int vehiculos_por_deposito;
    int capacidad; 
    vector<Nodo> depositos;
    vector<Nodo> clientes;
    vector<vector<double>> matriz_distancias;
};

// Exclusivos para la solución

struct Ruta {
    vector<int> Clientes;
    double distancia;
    double tiempo;  
    int carga; 
    vector<int> nodos_atrasados; 
};

struct Deposito {
    string id_deposito;
    int vehiculos_asignados;
    vector<Ruta> Rutas;
};

struct NodoPenalizado {
    string id_cliente;
    double tiempo_llegada;
    int e_i;
    int l_i;
    double tardanza;
    double espera;
    bool es_deposito;
};

struct Solucion {
    vector<Deposito> Depositos;
    double valor_objetivo;
    double distancia_total;
    double vehiculos_usados;
    double tardanza_total;
    double tiempo_gastado;
    vector<NodoPenalizado> penalizados;
};

// terminó siendo más complejo de lo inicialmente estimado lol

// se muere si la instancia que se lee NO es estandar como la de Solomon (necesariamente debe estar en español).

Instancia leerInstancia(const string& name) {

    Instancia instancia;

    ifstream archivo(name);
    string linea;

    getline(archivo,linea); // primera linea, con el nombre
    stringstream ss(linea);

    ss >> instancia.nombre;

    getline(archivo,linea); // segunda linea (vacía)
    getline(archivo,linea); // Tercera linea, características de los depósitos
    string _;
    stringstream ss_info(linea);

    ss_info >> _ >> instancia.num_depositos >> _ >> instancia.vehiculos_por_deposito >> _ >> instancia.capacidad;
    //     DEPOSITOS:        2      VEHICULOS_POR_DEPOSITO:        25               CAPACIDAD:     200

    instancia.depositos.resize(instancia.num_depositos);

    int idx_global = 0;

    while (getline(archivo, linea)){

        if (linea.find("DEPOSITOS") != string::npos){
            getline(archivo, linea); // descartar linea de encabezados
            for (int i = 0; i< instancia.num_depositos; i++){
                getline(archivo, linea);

                Nodo Deposito;

                stringstream ss(linea);
                ss >> Deposito.id >> Deposito.x >> Deposito.y >> Deposito.demanda >> Deposito.e_i >> Deposito.l_i >> Deposito.s_i;
                Deposito.es_deposito = true;
                Deposito.idx = idx_global++;
                instancia.depositos[i] = Deposito;
            }
        }
        if (linea.find("CLIENTES") != string::npos){
            getline(archivo,linea); // descartar linea de encabezados
            while (getline(archivo,linea)){
                Nodo Cliente;

                stringstream ss(linea);
                ss >> Cliente.id >> Cliente.x >> Cliente.y >> Cliente.demanda >> Cliente.e_i >> Cliente.l_i >> Cliente.s_i;
                Cliente.es_deposito = false;
                Cliente.idx = idx_global++;
                instancia.clientes.push_back(Cliente);
            }
        }
    }
    
    int total_nodos = instancia.num_depositos + instancia.clientes.size();
    
    instancia.matriz_distancias.assign(total_nodos, vector<double>(total_nodos, 0.0));
    
    vector<Nodo> todos_los_nodos;
    todos_los_nodos.insert(todos_los_nodos.end(), instancia.depositos.begin(), instancia.depositos.end());
    todos_los_nodos.insert(todos_los_nodos.end(), instancia.clientes.begin(), instancia.clientes.end());

    for (int i = 0; i < total_nodos; i++) {
        for (int j = 0; j < total_nodos; j++) {
            if (i == j) {
                instancia.matriz_distancias[i][j] = 0.0;
            } else {
                double dx = todos_los_nodos[i].x - todos_los_nodos[j].x;
                double dy = todos_los_nodos[i].y - todos_los_nodos[j].y;
                instancia.matriz_distancias[i][j] = sqrt(dx * dx + dy * dy);
            }
        }
    }


    return instancia;
}

void printearInstancia(const Instancia& instancia) {
    cout << "========================================" << "\n";
    cout << "DATOS DE LA INSTANCIA: " << instancia.nombre << "\n";
    cout << "========================================" << "\n";
    cout << "Cantidad de Depósitos: " << instancia.num_depositos << "\n";
    cout << "Vehículos por Depósito: " << instancia.vehiculos_por_deposito << "\n";
    cout << "Capacidad de Vehículos: " << instancia.capacidad << "\n";
    cout << "----------------------------------------" << "\n\n";

    // Printear sección de Depósitos
    cout << "--- DEPOSITOS ---" << "\n";
    cout << "ID\tX\tY\tDEMANDA\tE_I\tL_I\tS_I" << "\n";
    for (const auto& d : instancia.depositos) {
        cout << d.id << "\t" 
                  << d.x << "\t" 
                  << d.y << "\t" 
                  << d.demanda << "\t" 
                  << d.e_i << "\t" 
                  << d.l_i << "\t" 
                  << d.s_i << "\n";
    }
    cout << "----------------------------------------" << "\n\n";

    // Printear sección de Clientes
    cout << "--- CLIENTES ---" << "\n";
    cout << "ID\tX\tY\tDEMANDA\tE_I\tL_I\tS_I" << "\n";
    for (const auto& c : instancia.clientes) {
        std::cout << c.id << "\t" 
                  << c.x << "\t" 
                  << c.y << "\t" 
                  << c.demanda << "\t" 
                  << c.e_i << "\t" 
                  << c.l_i << "\t" 
                  << c.s_i << "\n";
    }
    cout << "========================================" << "\n";
}

Solucion generarSolucion(const Instancia& instancia, mt19937& rng){

    vector<Deposito> Depositos;

    for(int i = 0; i< instancia.num_depositos; i++){
        Deposito dep;
        dep.id_deposito = instancia.depositos[i].id;
        dep.vehiculos_asignados = 0;
        Depositos.push_back(dep);
    }

    Solucion sol;

    vector<int> clientes(instancia.clientes.size()); 
    iota(clientes.begin(), clientes.end(), 1);

    shuffle(clientes.begin(), clientes.end(), rng);

    for(int i=0; i< clientes.size(); i++){

        int demanda_actual = instancia.clientes[clientes[i] - 1].demanda;

        vector<int> depositos_disponibles;
        
        for(int j = 0; j<instancia.num_depositos; j++){
            if (Depositos[j].vehiculos_asignados < instancia.vehiculos_por_deposito || Depositos[j].Rutas.size() > 0){
                depositos_disponibles.push_back(j);
            }
        }
        uniform_int_distribution<int> dist(0, depositos_disponibles.size() - 1);
        int idx = depositos_disponibles[dist(rng)];

        vector<int> rutas_validas; 

        for (int k = 0; k < Depositos[idx].Rutas.size(); k++){
            if (Depositos[idx].Rutas[k].carga + demanda_actual <= instancia.capacidad){
                rutas_validas.push_back(k);
            }
        }

        bool puede_abrir_nueva = Depositos[idx].vehiculos_asignados < instancia.vehiculos_por_deposito;

        int total_opciones = (int)rutas_validas.size() + (puede_abrir_nueva ? 1 : 0);

        uniform_int_distribution<int> dist_op(0, total_opciones - 1);
        int eleccion = dist_op(rng);

        if (eleccion < (int)rutas_validas.size()){
            int k = rutas_validas[eleccion];
            Depositos[idx].Rutas[k].Clientes.push_back(clientes[i]);
            Depositos[idx].Rutas[k].carga += demanda_actual;
        } else {
            Ruta ruta_nueva;
            ruta_nueva.Clientes.push_back(clientes[i]);
            ruta_nueva.carga = demanda_actual;
            Depositos[idx].Rutas.push_back(ruta_nueva);
            Depositos[idx].vehiculos_asignados++;
        }
    }
    sol.Depositos = Depositos;

    return sol;
}

double distancia(const Nodo& a, const Nodo& b, const Instancia& inst){
    return inst.matriz_distancias[a.idx][b.idx]; // consulta la matriz de distancias.
}

double distanciaRecorrida(Ruta& route, Nodo deposito, const Instancia& instance){
    double distancia_recorrida = 0;
    distancia_recorrida += distancia(instance.clientes[route.Clientes[0] - 1], deposito, instance);
    for(int i = 0; i < route.Clientes.size() - 1; i++){ // si clientes [1,2,3,4] recorrerá el 1, 2, 3.

        distancia_recorrida += distancia(instance.clientes[route.Clientes[i] - 1], instance.clientes[route.Clientes[i+1] - 1], instance);
    }


    distancia_recorrida += distancia(instance.clientes[route.Clientes.back() - 1], deposito, instance);
    route.distancia = distancia_recorrida;
    return distancia_recorrida;
}

double evaluarRutaSola(Ruta& route, const Nodo& deposito, const Instancia& instance, vector<NodoPenalizado>& penalizados){
    double tiempo_actual = 0;
    tiempo_actual += distancia(instance.clientes[route.Clientes[0] - 1], deposito, instance);

    // Helper definido una sola vez acá arriba
    auto agregarPenalizado = [&](const Nodo& n, double llegada, double tardanza, double espera) {
        penalizados.push_back({n.id, llegada, (int)n.e_i, (int)n.l_i, tardanza, espera, false});
    };
    
    for(int i = 0; i < route.Clientes.size(); i++){ 
        Nodo cliente_actual = instance.clientes[route.Clientes[i] - 1];

        if (tiempo_actual < cliente_actual.e_i){
            agregarPenalizado(cliente_actual, tiempo_actual, 0, cliente_actual.e_i - tiempo_actual);
            tiempo_actual = cliente_actual.e_i + cliente_actual.s_i;

        } else if (tiempo_actual <= cliente_actual.l_i){
            tiempo_actual += cliente_actual.s_i;

        } else {
            agregarPenalizado(cliente_actual, tiempo_actual, tiempo_actual - cliente_actual.l_i, 0);
            tiempo_actual += cliente_actual.s_i;
        }

        if (i < route.Clientes.size() - 1)
            tiempo_actual += distancia(instance.clientes[route.Clientes[i] - 1], 
                                       instance.clientes[route.Clientes[i+1] - 1], instance);
    }

    tiempo_actual += distancia(instance.clientes[route.Clientes.back() - 1], deposito, instance);

    if (tiempo_actual > deposito.l_i)
        agregarPenalizado(deposito, tiempo_actual, tiempo_actual - deposito.l_i, 0);

    route.tiempo = tiempo_actual;
    return tiempo_actual;
}


double evaluarRuta(Ruta& route, Nodo deposito, const Instancia& instance, Solucion& sol){
    return evaluarRutaSola(route, deposito, instance, sol.penalizados); // Wrapper post rework.
}

void printSolution(Solucion& sol, int seed, const Instancia& instance, const double tiempo_computo, int iteraciones){ 
    cout << instance.nombre <<  endl << endl;
    cout << "Semilla: " << seed << endl;
    cout << "Tiempo de computo: " << tiempo_computo << " seg" << endl;
    cout << "Valor Función Objetivo: " << sol.valor_objetivo << endl;
    cout << "Cantidad de iteraciones: " << iteraciones << endl;
    cout << "Distancia total recorrida: " << sol.distancia_total << endl;
    cout << "Tiempo total de viaje: " << sol.tiempo_gastado << endl;
    cout << "Vehiculos usados: " << sol.vehiculos_usados << endl;
    cout << "Tardanza total: " << sol.tardanza_total << endl;
    cout << "Solución:" << endl << endl;

    for (int i = 0; i<sol.Depositos.size(); i++){
        cout << "Depósito " << i << "(X=" << instance.depositos[i].x << ", Y=" << instance.depositos[i].y << ")" << endl;
        for (int k = 0; k < sol.Depositos[i].vehiculos_asignados; k++){
            cout << "    Vehículo "<< k+1 << ":" << endl;
            cout << "        Ruta:      " << sol.Depositos[i].id_deposito << " -> "; 
            for(int j = 0; j < sol.Depositos[i].Rutas[k].Clientes.size(); j++){
                cout << sol.Depositos[i].Rutas[k].Clientes[j] << " -> ";
            }
            cout << sol.Depositos[i].id_deposito << endl;
            cout << "        Carga:     " << sol.Depositos[i].Rutas[k].carga << "/" << instance.capacidad << endl;
            cout << "        Distancia: " << sol.Depositos[i].Rutas[k].distancia << endl;
            cout << "        Tiempo:    " << sol.Depositos[i].Rutas[k].tiempo << " seg" << endl;
        }
        cout << endl << endl;
    }

    if (sol.penalizados.size() > 0){
        cout << "=== Nodos Penalizados ===" << endl << endl;
        for(int i = 0; i < sol.penalizados.size(); i++){
            NodoPenalizado curr_nodo = sol.penalizados[i];

            cout << (curr_nodo.es_deposito ? "Depósito " : "Cliente ") << curr_nodo.id_cliente 
                 << ": llegada=" << curr_nodo.tiempo_llegada 
                 << ", ventana=[" << curr_nodo.e_i << ", " << curr_nodo.l_i 
                 << "], " 
                 << (curr_nodo.espera > curr_nodo.tardanza ? "espera=" : "tardanza=") 
                 << (curr_nodo.espera > curr_nodo.tardanza ? curr_nodo.espera : curr_nodo.tardanza) 
                 << endl << endl; 
        }
    }
}

void funcionEvaluacion(Solucion& sol, const Instancia& instance, const float alpha, const float omega_v, const float omega_d, double omega_geo){
    sol.distancia_total = 0;
    sol.vehiculos_usados = 0;
    sol.tardanza_total = 0;
    sol.tiempo_gastado = 0;
    sol.valor_objetivo = 0;
    sol.penalizados.clear();

    for(int i = 0; i < instance.num_depositos; i++){
        sol.vehiculos_usados += sol.Depositos[i].vehiculos_asignados;
        for(int j = 0; j < sol.Depositos[i].Rutas.size(); j++){
            sol.distancia_total += distanciaRecorrida(sol.Depositos[i].Rutas[j], instance.depositos[i], instance);
            double used = evaluarRuta(sol.Depositos[i].Rutas[j], instance.depositos[i], instance, sol);
            sol.tiempo_gastado += used;
            for (int c : sol.Depositos[i].Rutas[j].Clientes) {
                double dist_cliente_deposito = instance.matriz_distancias[instance.clientes[c-1].idx][instance.depositos[i].idx];
                sol.valor_objetivo += omega_geo * dist_cliente_deposito;
            }
        }
    }

    for(int i = 0; i < sol.penalizados.size(); i++){
        sol.tardanza_total += sol.penalizados[i].tardanza;

    }

    

    sol.valor_objetivo += omega_v * sol.vehiculos_usados 
                        + omega_d * sol.distancia_total 
                        + alpha * sol.tardanza_total;
}

// Entrega 2

double evaluarRutaIncremental(Ruta& route, const Nodo& deposito, const Instancia& inst, float alpha, float omega_d, double omega_geo, int idx_deposito, vector<NodoPenalizado>& penalizados_ruta){
    penalizados_ruta.clear();
    double distancia = distanciaRecorrida(route, deposito, inst);
    evaluarRutaSola(route, deposito, inst, penalizados_ruta);
    
    double tardanza = 0;
    for (auto& np : penalizados_ruta) tardanza += np.tardanza;
    
    double geo = 0;
    for (int c : route.Clientes)
        geo += omega_geo * inst.matriz_distancias[inst.clientes[c-1].idx][deposito.idx];
    
    return omega_d * distancia + alpha * tardanza + geo;
}

// Ahora toca implementar los dos movimientos definidos. El swap y el shift.

// Aplicar Swap, este será en la misma ruta, se evaluará en ORDEN cada combinación de swap. 
// Su funcionamiento será tomar por referencia la solución actual, aplicar movimiento, evaluar calidad y si es mejor, retornar True
// Si al evaluar, la calidad no es mejor, se deshace el cambio hecho y se intenta otra combinación. 
bool aplicarSwap(Solucion& actual, const Instancia& inst, double costo_actual, float alpha, float omega_v, float omega_d, float omega_geo) {
    // Debido a la naturaleza de la representación, y el movimiento, es inevitable evitar este cuadruple for.
    // 1. Recorrer todos los depósitos
    for (int d = 0; d < actual.Depositos.size(); d++) {
        // 2. Recorrer todas las rutas de ese depósito
        for (int r = 0; r < actual.Depositos[d].Rutas.size(); r++) {
            int num_clientes = actual.Depositos[d].Rutas[r].Clientes.size();
            
            // 3. Seleccionar todos los pares posibles (i, j)
            for (int i = 0; i < num_clientes - 1; i++) {
                for (int j = i + 1; j < num_clientes; j++) {
                    
                    vector<NodoPenalizado> pen_dummy;

                    // Costo de la ruta ANTES del swap
                    double costo_antes = evaluarRutaIncremental(
                        actual.Depositos[d].Rutas[r], inst.depositos[d], 
                        inst, alpha, omega_d, omega_geo, inst.depositos[d].idx, pen_dummy);
                    
                    // Aplicar swap en copia de solo la ruta
                    Ruta ruta_copia = actual.Depositos[d].Rutas[r];
                    swap(ruta_copia.Clientes[i], ruta_copia.Clientes[j]);
                    
                    // Costo de la ruta DESPUÉS del swap
                    double costo_despues = evaluarRutaIncremental(
                        ruta_copia, inst.depositos[d],
                        inst, alpha, omega_d, omega_geo, inst.depositos[d].idx, pen_dummy);
                    
                    // Delta sobre el valor objetivo total
                    double nuevo_objetivo = actual.valor_objetivo - costo_antes + costo_despues;
                    
                    if (nuevo_objetivo < actual.valor_objetivo){
                        actual.Depositos[d].Rutas[r] = ruta_copia;
                        actual.valor_objetivo = nuevo_objetivo;
                        return true;
                    }
                }
            }
        }
    }
    
    // Si terminó todos los ciclos y nada mejoró:
    return false;
}

// gracias claude, esto es demasiado feo xd
bool aplicarShift(Solucion& actual, const Instancia& inst, double costo_actual, float alpha, float omega_v, float omega_d, float omega_geo, mt19937& rng) {
    // 1. Desordenar el recorrido de los depósitos de origen
    vector<int> orden_d_origen(actual.Depositos.size());
    iota(orden_d_origen.begin(), orden_d_origen.end(), 0);
    shuffle(orden_d_origen.begin(), orden_d_origen.end(), rng);

    for (int d_origen : orden_d_origen) {
        // 2. Desordenar el recorrido de las rutas de origen
        vector<int> orden_r_origen(actual.Depositos[d_origen].Rutas.size());
        iota(orden_r_origen.begin(), orden_r_origen.end(), 0);
        shuffle(orden_r_origen.begin(), orden_r_origen.end(), rng);

        for (int r_origen : orden_r_origen) {
            // 3. Desordenar los clientes a mover
            vector<int> orden_c_idx(actual.Depositos[d_origen].Rutas[r_origen].Clientes.size());
            iota(orden_c_idx.begin(), orden_c_idx.end(), 0);
            shuffle(orden_c_idx.begin(), orden_c_idx.end(), rng);

            for (int c_idx : orden_c_idx) {
                int id_cliente = actual.Depositos[d_origen].Rutas[r_origen].Clientes[c_idx];
                int demanda_cliente = inst.clientes[id_cliente - 1].demanda;

                // 4. Desordenar los depósitos de destino
                vector<int> orden_d_destino(actual.Depositos.size());
                iota(orden_d_destino.begin(), orden_d_destino.end(), 0);
                shuffle(orden_d_destino.begin(), orden_d_destino.end(), rng);

                for (int d_destino : orden_d_destino) {
                    // 5. Desordenar las rutas de destino
                    vector<int> orden_r_destino(actual.Depositos[d_destino].Rutas.size());
                    iota(orden_r_destino.begin(), orden_r_destino.end(), 0);
                    shuffle(orden_r_destino.begin(), orden_r_destino.end(), rng);

                    for (int r_destino : orden_r_destino) {
                        // Saltar si es la misma ruta
                        if (d_origen == d_destino && r_origen == r_destino) continue;
                        
                        // Filtro de capacidad
                        if (actual.Depositos[d_destino].Rutas[r_destino].carga + demanda_cliente > inst.capacidad) continue;

                        // 6. Desordenar las posiciones de inserción
                        vector<int> pos_insercion(actual.Depositos[d_destino].Rutas[r_destino].Clientes.size() + 1);
                        iota(pos_insercion.begin(), pos_insercion.end(), 0);
                        shuffle(pos_insercion.begin(), pos_insercion.end(), rng);

                        for (int pos : pos_insercion) {
                            vector<NodoPenalizado> pen_dummy;

                            // Costo ANTES: ruta origen + ruta destino
                            double costo_antes = evaluarRutaIncremental(
                                actual.Depositos[d_origen].Rutas[r_origen], inst.depositos[d_origen],
                                inst, alpha, omega_d, omega_geo, inst.depositos[d_origen].idx, pen_dummy);
                            costo_antes += evaluarRutaIncremental(
                                actual.Depositos[d_destino].Rutas[r_destino], inst.depositos[d_destino],
                                inst, alpha, omega_d, omega_geo, inst.depositos[d_destino].idx, pen_dummy);
                            
                            // Aplicar movimiento en copias de solo las rutas afectadas
                            Ruta ruta_origen_copia = actual.Depositos[d_origen].Rutas[r_origen];
                            Ruta ruta_destino_copia = actual.Depositos[d_destino].Rutas[r_destino];
                            
                            ruta_origen_copia.Clientes.erase(ruta_origen_copia.Clientes.begin() + c_idx);
                            ruta_origen_copia.carga -= demanda_cliente;
                            ruta_destino_copia.Clientes.insert(ruta_destino_copia.Clientes.begin() + pos, id_cliente);
                            ruta_destino_copia.carga += demanda_cliente;
                            
                            // Costo DESPUÉS
                            double costo_despues = 0;
                            bool origen_vacia = ruta_origen_copia.Clientes.empty();
                            
                            if (!origen_vacia){
                                costo_despues += evaluarRutaIncremental(
                                    ruta_origen_copia, inst.depositos[d_origen],
                                    inst, alpha, omega_d, omega_geo, inst.depositos[d_destino].idx, pen_dummy);
                            }
                            costo_despues += evaluarRutaIncremental(
                                ruta_destino_copia, inst.depositos[d_destino],
                                inst, alpha, omega_d, omega_geo, inst.depositos[d_destino].idx, pen_dummy);
                            
                            // Si la ruta origen queda vacía, también se elimina un vehículo (omega_v)
                            double delta_vehiculos = origen_vacia ? -omega_v : 0;
                            
                            double nuevo_objetivo = actual.valor_objetivo - costo_antes + costo_despues + delta_vehiculos;
                            
                            if (nuevo_objetivo < costo_actual){
                                actual.Depositos[d_origen].Rutas[r_origen] = ruta_origen_copia;
                                actual.Depositos[d_destino].Rutas[r_destino] = ruta_destino_copia;
                                actual.valor_objetivo = nuevo_objetivo;

                                if (origen_vacia){
                                    actual.Depositos[d_origen].Rutas.erase(
                                        actual.Depositos[d_origen].Rutas.begin() + r_origen);
                                    actual.Depositos[d_origen].vehiculos_asignados--;
                                }
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Luego una función de hillclimbing
Solucion hillClimbing(Solucion& actual, mt19937& rng, const Instancia& inst, int iteraciones, float alpha, float omega_v, float omega_d, float omega_geo) {
    // Flujo pensado:
    /*
    1. Se inicializa una variable de best solution
    2. Aplicar movimientos (con el OR)
    3. Si el resultado es false, entonces no se encontró nada que mejore calidad, es óptimo local, regenerar sol.
    4. Si el resultaod es true, se encontró mejora, guardar en best sol (no es necesario comparar acá).
    */

    Solucion best = actual; // Inicialmente, la mejor solucion que tenemos es la, bueno, inicial
    funcionEvaluacion(actual,inst, alpha, omega_v, omega_d, omega_geo);

    for (int i = 0; i < iteraciones; i++){
        uniform_real_distribution<float> prob(0.0,1.0);

        if (prob(rng) < 0.5){
                    if (aplicarShift(actual,inst,actual.valor_objetivo,alpha, omega_v, omega_d, omega_geo, rng) || aplicarSwap(actual,inst,actual.valor_objetivo,alpha, omega_v, omega_d, omega_geo)){
                // Si se llega acá, un movimiento logró encontrar una solución de mejor calidad
                // Se cambia best a actual
                if (actual.valor_objetivo < best.valor_objetivo){
                    best = actual;
                }
                // No es necesario actualizar el valor objetivo pq fue hecho dentro de los movimientos.
            } else {
                // Si se llega acá, ningún movimiento encontró una mejora. Se cambia actual a una nueva solución.
                actual = generarSolucion(inst, rng); // SHOULD be random and different than the initial one.
                cout << "Optimo local, generando nueva solución...\n";
                funcionEvaluacion(actual,inst, alpha, omega_v, omega_d, omega_geo);
            }
        } else {
                if (aplicarSwap(actual,inst,actual.valor_objetivo,alpha, omega_v, omega_d, omega_geo) || aplicarShift(actual,inst,actual.valor_objetivo,alpha, omega_v, omega_d, omega_geo, rng)){
                // Si se llega acá, un movimiento logró encontrar una solución de mejor calidad
                // Se cambia best a actual
                if (actual.valor_objetivo < best.valor_objetivo){
                    best = actual;
                }
                // No es necesario actualizar el valor objetivo pq fue hecho dentro de los movimientos.
            } else {
                // Si se llega acá, ningún movimiento encontró una mejora. Se cambia actual a una nueva solución.
                actual = generarSolucion(inst, rng); // SHOULD be random and different than the initial one.
                cout << "Optimo local, generando nueva solución...\n";
                funcionEvaluacion(actual,inst, alpha, omega_v, omega_d, omega_geo);
            }
        }


        if (i%250 == 0){ // cada 250 iteraciones
            cout << "Iteración " << i << endl;
        }
    }
    funcionEvaluacion(best, inst, alpha, omega_v, omega_d, omega_geo); // Recalcular antes de terminar
    // once done, return best solution found
    
    return best;
}

void exportarCSV(const Solucion& sol, const Instancia& instance, const string& nombre_archivo){
    ofstream out(nombre_archivo);
    
    // Cabecera
    out << "tipo,deposito_id,vehiculo,orden,nodo_id,x,y\n";
    int orden = 0;
    for(int i = 0; i < sol.Depositos.size(); i++){
        Nodo dep = instance.depositos[i];
        for(int k = 0; k < sol.Depositos[i].Rutas.size(); k++){
            const Ruta& r = sol.Depositos[i].Rutas[k];
            
            // Nodo de salida (depósito)
            out << "deposito," << dep.id << "," << k+1 << "," << orden++ 
                << "," << dep.id << "," << dep.x << "," << dep.y << "\n";
            
            // Clientes en orden
            for(int c : r.Clientes){
                Nodo cli = instance.clientes[c - 1];
                out << "cliente," << dep.id << "," << k+1 << "," << orden++ 
                    << "," << cli.id << "," << cli.x << "," << cli.y << "\n";
            }
            
            // Retorno al depósito
            out << "deposito," << dep.id << "," << k+1 << "," << orden++ 
                << "," << dep.id << "," << dep.x << "," << dep.y << "\n";
        }
    }
    
    out.close();
    cout << "Solución exportada a " << nombre_archivo << endl;
}


int main(int argc, char* argv[]){
    if (argc < 8){ 
        cerr << "Uso: programa <instancia> <semilla> <alpha> <omega_v> <omega_d> <omega_geo> <iteraciones>\n";
        return 1;
    }

    string instance_txt = argv[1];
    int seed = stoi(argv[2]);
    float alpha = stof(argv[3]);
    float omega_v = stof(argv[4]);
    float omega_d = stof(argv[5]);
    float omega_geo = stof(argv[6]);
    int iteraciones = stoi(argv[7]);

    // --- SISTEMA DE CARPETAS AUTOMÁTICO (Requiere <filesystem>) ---
    fs::path ruta_input(instance_txt);
    
    // Extrae "C101" y "instancias_25" de la ruta
    string nombre_instancia = ruta_input.stem().string(); 
    string carpeta_tamanio = ruta_input.parent_path().filename().string(); 

    // Crea Resultados/instancias_25/C101/
    fs::path dir_salida = fs::path("Resultados") / carpeta_tamanio / nombre_instancia;
    fs::create_directories(dir_salida); 

    // Genera el prefijo base para guardar adentro de esa carpeta
    string nombre_base = (dir_salida / nombre_instancia).string() 
                       + "_seed" + string(argv[2]) 
                       + "_a" + string(argv[3]);
    // --------------------------------------------------------------

    Instancia instance = leerInstancia(instance_txt);

    auto inicio = chrono::high_resolution_clock::now();

    mt19937 rng(seed);

    Solucion solution = generarSolucion(instance, rng);
    funcionEvaluacion(solution, instance, alpha, omega_v, omega_d, omega_geo);
    
    // --- BLOQUE: GUARDAR TXT Y CSV INICIAL ---
    ofstream archivo_salida_ini(nombre_base + "_initial.txt");
    streambuf* cout_original = cout.rdbuf(); 
    cout.rdbuf(archivo_salida_ini.rdbuf());  

    // 0.0 en tiempo y 0 iteraciones para marcar que es la inicial
    printSolution(solution, seed, instance, 0.0, 0); 

    cout.rdbuf(cout_original); 
    archivo_salida_ini.close();

    exportarCSV(solution, instance, nombre_base + "_initial.csv");
    // -----------------------------------------

    // Arranca el motor de optimización
    solution = hillClimbing(solution, rng, instance, iteraciones, alpha, omega_v, omega_d, omega_geo);

    auto fin = chrono::high_resolution_clock::now();
    double tiempo_computo = chrono::duration<double>(fin - inicio).count();

    // --- BLOQUE: GUARDAR TXT Y CSV BEST ---
    ofstream archivo_salida_best(nombre_base + "_best.txt");
    cout.rdbuf(archivo_salida_best.rdbuf());

    printSolution(solution, seed, instance, tiempo_computo, iteraciones);

    cout.rdbuf(cout_original); 
    archivo_salida_best.close();

    exportarCSV(solution, instance, nombre_base + "_best.csv");
    // -----------------------------------------

    cerr << "Listo. Resultados guardados en: " << dir_salida.string() << "\n";
    return 0;
}
// Para compilar: ./programa C101.txt 43 0.08 50 1 400 5000
// chcp 65001 para las tildes