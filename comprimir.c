#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define BLOCK_SIZE 1024 * 64 // Cada bloque va a ser de 64 KB

unsigned char *g_datos = NULL;
int g_longitud = 0;

// Función de comparación necesaria para qsort (compara rotaciones cíclicas)
int comparar_rotaciones(const void *a, const void *b) {
    int indice_a = *(const int *)a;
    int indice_b = *(const int *)b;
    
    if (indice_a == indice_b) return 0;
    
    for (int i = 0; i < g_longitud; i++) {
        // Nota: Estamos comparando la misma cadena (almacenada en global_data), pero tenemos que
        //       comparar las rotaciones, por lo que es necesario ciclar en esta cadena.
        unsigned char char_a = g_datos[(indice_a + i) % g_longitud];
        unsigned char char_b = g_datos[(indice_b + i) % g_longitud];
        if (char_a != char_b) {
            return char_a - char_b;
        }
    }
    return 0;
}

int bwt(unsigned char *buffer_in, int longitud, unsigned char *buffer_out) {
    g_datos = buffer_in;
    g_longitud = longitud;

    // Crear arreglo de índices (Técnica: Suffix Array. Cada indice representa una rotación)
    int* indices = (int *)malloc(longitud * sizeof(int));
    for (int i = 0; i < longitud; i++) {
        indices[i] = i;
    }

    // Ordenar arreglo indices (ahora indices va a representar las rotaciones ordenadas)
    qsort(indices, longitud, sizeof(int), comparar_rotaciones);

    // Buscar el índice original y extraer la última columna
    int indice_original = -1;

    for (int i = 0; i < longitud; i++) {
        // Cadena original en índice 0 (Nota: El índice 0 representa el contenido original)
        if (indices[i] == 0) {
            indice_original = i;
        }
        // Seleccionar última columna (Nota: La última columna es el resultado de BWT)
        buffer_out[i] = buffer_in[(indices[i] + longitud - 1) % longitud];
    }

    free(indices);
    
    return indice_original; 
}

void rle(int fd_out, int longitud_original, int indice_original, unsigned char *buffer) {
    // Doble de memoria porque en el peor de los casos duplicaríamos los datos
    unsigned char *rle_buffer = (unsigned char *)malloc(longitud_original * 2);
    int rle_tam = 0;

    int i = 0;
    while (i < longitud_original) {
        unsigned char char_actual = buffer[i];
        int conteo = 1;

        // Contamos repeticiones del caracter actual
        // Límite de 255 extra DESPUÉS de los 3 primeros (total 258)
        while (i + conteo < longitud_original && buffer[i + conteo] == char_actual && conteo < 258) {
            conteo++;
        }

        // Solo agregamos un conteo si detectamos más de 2 repeticiones
        if (conteo > 2) {
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = (unsigned char)(conteo - 3); // Caracteres extra repetidos
        } else if (conteo == 2) {
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
        } else {
            rle_buffer[rle_tam++] = char_actual;
        }

        i += conteo; // Saltamos los caracteres repetidos
    }

    // Encabezado (12 bytes, 4 c/u)
    write(fd_out, &longitud_original, sizeof(int));
    write(fd_out, &indice_original, sizeof(int));
    write(fd_out, &rle_tam, sizeof(int));

    // Datos comprimidos
    write(fd_out, rle_buffer, rle_tam);

    free(rle_buffer);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: comprimir <archivo>");
        exit(EXIT_FAILURE);
    }

    char *archivo_entrada = argv[1];
    char archivo_rle[256];

    // Generamos el nombre del archivo de salida final (.rle)
    snprintf(archivo_rle, sizeof(archivo_rle), "%s.rle", archivo_entrada);

    // Archivo a comprimir
    int fd_in = open(archivo_entrada, O_RDONLY);
    if (fd_in < 0) {
        perror("Error: No se pudo abrir el archivo de entrada.");
        exit(EXIT_FAILURE);
    }

    // Archivo de salida (.rle)
    int fd_out = open(archivo_rle, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        perror("Error: No se pudo crear el archivo de salida final.");
        close(fd_in);
        exit(EXIT_FAILURE);
    }

    // Crear bloques en memoria para la lectura y para el puente BWT -> RLE
    unsigned char *buffer_lectura = (unsigned char *)malloc(BLOCK_SIZE);
    unsigned char *buffer_bwt = (unsigned char *)malloc(BLOCK_SIZE);
    ssize_t bytes_leidos;

    // Leemos el archivo en bloques (64 KB cada uno), aplicamos BWT y luego RLE
    while ((bytes_leidos = read(fd_in, buffer_lectura, BLOCK_SIZE)) > 0) {

        // Procesamos datos (buffer_lectura) y los almacenamos (buffer_bwt)
        int indice_original = bwt(buffer_lectura, (int)bytes_leidos, buffer_bwt);
        
        // Toma los datos transformados (buffer_bwt) y los escribe al disco (fd_out)
        rle(fd_out, (int)bytes_leidos, indice_original, buffer_bwt);
    }

    // Limpieza de memoria
    free(buffer_lectura);
    free(buffer_bwt);
    close(fd_in);
    close(fd_out);

    if (bytes_leidos < 0) {
        perror("Error durante la lectura del archivo.");
        exit(EXIT_FAILURE);
    }

    exit(EXIT_SUCCESS);
}