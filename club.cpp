#include <iostream>
#include <cstdio>
#include <cstring>

using namespace std;

struct Socio {
    int idSocio;            // 1, 2, 3, ... sin huecos
    char nombre[50];
    int categoria;          // 1 Infantil, 2 Activo, 3 Vitalicio
    float cuotaMensual;
    bool activo;            // false = dado de baja
};

struct Pago {
    int idSocio;
    char mes[8];            // "MM-AAAA"
    float monto;
};

void crearArchivoSiNoExiste(const char* nombreArchivo);
void mostrarMenu();
const char* nombreCategoria(int categoria);
bool buscarSocioPUP(FILE* archivo, int idSocio, Socio& socio);
void altaSocio();
void modificarSocio();
void bajaSocio();
void listarPadron();
void registrarPago();
bool insertarPago(Pago nuevo);
void reporteCobranza();

int main() {
    // Si los archivos no existen los creo vacios: "ab" crea y no borra nada.
    crearArchivoSiNoExiste("socios.dat");
    crearArchivoSiNoExiste("pagos.dat");

    cout.setf(ios::fixed);                    // los montos siempre con 2 decimales
    cout.precision(2);
    cout.setf(ios::left, ios::adjustfield);   // las columnas de los listados alineadas a la izquierda

    int opcion = -1;

    while (opcion != 0 && cin) {
        mostrarMenu();
        cin >> opcion;
        cin.ignore(10000, '\n');              // saco el Enter, asi los getline de abajo no leen una linea vacia

        switch (opcion) {
            case 1: altaSocio(); break;
            case 2: modificarSocio(); break;
            case 3: bajaSocio(); break;
            case 4: listarPadron(); break;
            case 5: registrarPago(); break;
            case 6: reporteCobranza(); break;
            case 0: cout << "Hasta luego" << endl; break;
            default: cout << "Opcion invalida" << endl;
        }
    }

    return 0;
}

void crearArchivoSiNoExiste(const char* nombreArchivo) {
    FILE* archivo = fopen(nombreArchivo, "ab");

    if (archivo != NULL) fclose(archivo);
}

void mostrarMenu() {
    cout << "\n=== Club Social y Deportivo Villa Albert ===" << endl;
    cout << "1) Alta de socio" << endl;
    cout << "2) Modificar socio" << endl;
    cout << "3) Baja de socio" << endl;
    cout << "4) Listado del padron" << endl;
    cout << "5) Registrar pago" << endl;
    cout << "6) Reporte de cobranza" << endl;
    cout << "0) Salir" << endl;
    cout << "Opcion: ";
}

const char* nombreCategoria(int categoria) {
    if (categoria == 1) return "Infantil";
    if (categoria == 2) return "Activo";
    if (categoria == 3) return "Vitalicio";
    return "?";
}

// PUP (Posicion Unica Predecible): el socio numero N esta siempre en la posicion N-1,
// porque el alta va al final, no hay huecos y la baja nunca borra. Un solo acceso al disco.
bool buscarSocioPUP(FILE* archivo, int idSocio, Socio& socio) {
    if (idSocio < 1) return false;

    fseek(archivo, (long)(idSocio - 1) * (long)sizeof(Socio), SEEK_SET);
    // si el numero es mayor al ultimo socio, fread no devuelve 1
    return fread(&socio, sizeof(Socio), 1, archivo) == 1;
}

void altaSocio() {
    FILE* archivo = fopen("socios.dat", "rb");

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    // El numero nuevo es el que sigue al ultimo. Como nunca se borra nadie,
    // alcanza con contar los registros del archivo y sumar 1.
    fseek(archivo, 0, SEEK_END);
    long cantidad = ftell(archivo) / sizeof(Socio);
    fclose(archivo);

    Socio socio;
    memset(&socio, 0, sizeof(Socio));         // dejo todo en cero para no grabar basura
    socio.idSocio = cantidad + 1;

    cout << "Nombre: ";
    cin.getline(socio.nombre, 50);
    cout << "Categoria (1 Infantil, 2 Activo, 3 Vitalicio): ";
    cin >> socio.categoria;
    cout << "Cuota mensual: ";
    cin >> socio.cuotaMensual;
    socio.activo = true;

    archivo = fopen("socios.dat", "ab");      // el alta va siempre al final

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    int escribio = fwrite(&socio, sizeof(Socio), 1, archivo);
    fclose(archivo);

    if (escribio != 1) {
        cout << "No se pudo grabar el socio" << endl;
        return;
    }

    cout << "Socio dado de alta con el numero " << socio.idSocio << endl;
}

void modificarSocio() {
    FILE* archivo = fopen("socios.dat", "rb+");

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    int id;
    Socio socio;

    cout << "Numero de socio: ";
    cin >> id;

    if (!buscarSocioPUP(archivo, id, socio)) {
        cout << "El socio " << id << " no existe" << endl;
        fclose(archivo);
        return;
    }

    if (!socio.activo) {
        cout << socio.nombre << " esta dado de baja, no se puede modificar" << endl;
        fclose(archivo);
        return;
    }

    cout << "Socio: " << socio.nombre << " | categoria actual: "
         << nombreCategoria(socio.categoria) << " | cuota actual: $" << socio.cuotaMensual << endl;
    cout << "Nueva categoria (1 Infantil, 2 Activo, 3 Vitalicio): ";
    cin >> socio.categoria;
    cout << "Nueva cuota mensual: ";
    cin >> socio.cuotaMensual;

    // APUNTAR (hecho en buscarSocioPUP), LEER, MODIFICAR, APUNTAR de nuevo y GRABAR:
    // la lectura me corrio el puntero, por eso vuelvo a posicionarme en el mismo socio.
    fseek(archivo, (long)(id - 1) * (long)sizeof(Socio), SEEK_SET);
    fwrite(&socio, sizeof(Socio), 1, archivo);
    fclose(archivo);

    cout << "Socio modificado" << endl;
}

void bajaSocio() {
    FILE* archivo = fopen("socios.dat", "rb+");

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    int id;
    Socio socio;

    cout << "Numero de socio: ";
    cin >> id;

    if (!buscarSocioPUP(archivo, id, socio)) {
        cout << "El socio " << id << " no existe" << endl;
        fclose(archivo);
        return;
    }

    if (!socio.activo) {
        cout << socio.nombre << " ya estaba dado de baja" << endl;
        fclose(archivo);
        return;
    }

    char confirmacion;
    cout << "Confirma la baja de " << socio.nombre << "? (s/n): ";
    cin >> confirmacion;

    if (confirmacion != 's' && confirmacion != 'S') {
        cout << "Baja cancelada" << endl;
        fclose(archivo);
        return;
    }

    // No borro el registro: solo lo marco. Si lo borrara, se correrian los numeros
    // de los demas socios y el PUP dejaria de funcionar.
    socio.activo = false;
    fseek(archivo, (long)(id - 1) * (long)sizeof(Socio), SEEK_SET);
    fwrite(&socio, sizeof(Socio), 1, archivo);
    fclose(archivo);

    cout << socio.nombre << " quedo dado de baja" << endl;
}

void listarPadron() {
    FILE* archivo = fopen("socios.dat", "rb");

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    Socio socio;
    int activos = 0;

    cout << "\n";
    cout.width(8);  cout << "Socio";
    cout.width(22); cout << "Nombre";
    cout.width(12); cout << "Categoria";
    cout << "Cuota" << endl;

    while (fread(&socio, sizeof(Socio), 1, archivo) == 1) {
        if (socio.activo) {
            cout.width(8);  cout << socio.idSocio;
            cout.width(22); cout << socio.nombre;
            cout.width(12); cout << nombreCategoria(socio.categoria);
            cout << "$" << socio.cuotaMensual << endl;
            activos++;
        }
    }

    fclose(archivo);

    if (activos == 0) cout << "No hay socios activos" << endl;
    else cout << "Total de socios activos: " << activos << endl;
}

void registrarPago() {
    FILE* archivo = fopen("socios.dat", "rb");

    if (archivo == NULL) {
        cout << "No se pudo abrir socios.dat" << endl;
        return;
    }

    int id;
    Socio socio;

    cout << "Numero de socio: ";
    cin >> id;

    // Valido al socio por PUP: si no existe o esta dado de baja no se le puede cobrar.
    bool existe = buscarSocioPUP(archivo, id, socio);
    fclose(archivo);

    if (!existe) {
        cout << "El socio " << id << " no existe. No se puede cobrar" << endl;
        return;
    }

    if (!socio.activo) {
        cout << socio.nombre << " esta dado de baja. No se puede cobrar" << endl;
        return;
    }

    Pago pago;
    memset(&pago, 0, sizeof(Pago));
    pago.idSocio = id;

    cout << "Mes que paga (MM-AAAA): ";
    cin.ignore(10000, '\n');
    cin.getline(pago.mes, 8);
    cout << "Monto (0 = cuota justa de $" << socio.cuotaMensual << "): ";
    cin >> pago.monto;

    if (pago.monto == 0) pago.monto = socio.cuotaMensual;

    if (insertarPago(pago)) {
        cout << "Pago registrado: " << socio.nombre << " | " << pago.mes
             << " | $" << pago.monto << endl;
    }
}

// Inserta el pago en su lugar para que pagos.dat siga ordenado por idSocio.
// Copio todo a un archivo auxiliar en una sola pasada, y apenas aparece un pago de
// un socio MAYOR al nuevo, escribo el nuevo antes. Si no aparece ninguno, va al final.
// Con ">" (y no ">=") el pago nuevo queda despues de los que ya tenia ese socio.
bool insertarPago(Pago nuevo) {
    FILE* original = fopen("pagos.dat", "rb");
    FILE* auxiliar = fopen("pagos_aux.dat", "wb");

    if (original == NULL || auxiliar == NULL) {
        cout << "No se pudo abrir pagos.dat o el archivo auxiliar" << endl;
        if (original != NULL) fclose(original);
        if (auxiliar != NULL) fclose(auxiliar);
        return false;
    }

    Pago pago;
    bool insertado = false;
    int leido = fread(&pago, sizeof(Pago), 1, original);

    while (leido == 1) {
        if (!insertado && pago.idSocio > nuevo.idSocio) {
            fwrite(&nuevo, sizeof(Pago), 1, auxiliar);
            insertado = true;
        }
        fwrite(&pago, sizeof(Pago), 1, auxiliar);
        leido = fread(&pago, sizeof(Pago), 1, original);
    }

    if (!insertado) fwrite(&nuevo, sizeof(Pago), 1, auxiliar);

    fclose(original);
    fclose(auxiliar);

    // Recien ahora reemplazo el original: si algo fallaba antes, pagos.dat quedaba intacto.
    remove("pagos.dat");
    if (rename("pagos_aux.dat", "pagos.dat") != 0) {
        cout << "No se pudo reemplazar pagos.dat. Los datos quedaron en pagos_aux.dat" << endl;
        return false;
    }

    return true;
}

// Corte de control por idSocio en una sola pasada: como pagos.dat esta ordenado por
// socio, todos los pagos de un mismo socio vienen juntos. El nombre lo traigo por PUP.
void reporteCobranza() {
    FILE* pagos = fopen("pagos.dat", "rb");
    FILE* socios = fopen("socios.dat", "rb");

    if (pagos == NULL || socios == NULL) {
        cout << "No se pudo abrir pagos.dat o socios.dat" << endl;
        if (pagos != NULL) fclose(pagos);
        if (socios != NULL) fclose(socios);
        return;
    }

    Pago pago;
    int leido = fread(&pago, sizeof(Pago), 1, pagos);     // lectura anticipada

    if (leido != 1) {
        cout << "No hay pagos registrados" << endl;
        fclose(pagos);
        fclose(socios);
        return;
    }

    cout << "\n=== Reporte de cobranza ===" << endl;
    cout.width(8);  cout << "Socio";
    cout.width(36); cout << "Nombre";
    cout.width(16); cout << "Cuotas pagadas";
    cout << "Total" << endl;

    float totalClub = 0;
    int sociosQuePagaron = 0;

    while (leido == 1) {
        int idActual = pago.idSocio;      // clave de control del grupo
        int cuotas = 0;
        float total = 0;

        while (leido == 1 && pago.idSocio == idActual) {
            cuotas++;
            total += pago.monto;
            leido = fread(&pago, sizeof(Pago), 1, pagos);
        }

        // Cierre del grupo: como se imprime al salir del ciclo de adentro,
        // el ultimo socio tambien sale aunque no haya otro despues.
        Socio socio;
        char etiqueta[80];

        if (buscarSocioPUP(socios, idActual, socio)) {
            strcpy(etiqueta, socio.nombre);
            if (!socio.activo) strcat(etiqueta, " (dado de baja)");
        } else {
            strcpy(etiqueta, "(socio inexistente)");
        }

        cout.width(8);  cout << idActual;
        cout.width(36); cout << etiqueta;
        cout.width(16); cout << cuotas;
        cout << "$" << total << endl;

        totalClub += total;
        sociosQuePagaron++;
    }

    cout << "\nTotal recaudado: $" << totalClub << endl;
    cout << "Socios que pagaron: " << sociosQuePagaron << endl;

    fclose(pagos);
    fclose(socios);
}
