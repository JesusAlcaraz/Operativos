#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define BLOCK_SIZE 1024 * 64 // Cada bloque va a ser de 64 KB

unsigned char *g_datos = NULL;
int g_longitud = 0;

// Función de comparación necesaria para qsort (compara rotaciones cíclicas)
int comparar_rotaciones(const void *a, const void *b) {
    int indice_a = *(const int *)a;
    int indice_b = *(const int *)b;
    
    if (indice_a == indice_b) return 0;
    
    for (int i = 0; i < g_longitud; i++) {
        // Nota: Estamos comparando la misma cadena (almacenada en g_datos), pero tenemos que
        //       comparar las rotaciones, por lo que es necesario ciclar en esta cadena.
        unsigned char char_a = g_datos[(indice_a + i) % g_longitud];
        unsigned char char_b = g_datos[(indice_b + i) % g_longitud];
        if (char_a != char_b) {
            return char_a - char_b;
        }
    }
    return 0;
}

void bwt(int fd_out, unsigned char *buffer, int length) {
    g_datos = buffer;
    g_longitud = length;

    // Crear arreglo de índices (Técnica: Suffix Array. Cada indice representa una rotación)
    int* indices = (int *)malloc(length * sizeof(int));
    for (int i = 0; i < length; i++) {
        indices[i] = i;
    }

    // Ordenar índices (ahora indices va a representar las rotaciones ordenadas)
    qsort(indices, length, sizeof(int), comparar_rotaciones);

    // Buscar el índice original y extraer la última columna
    int indice_original = -1;
    unsigned char* ultima_col = (unsigned char*)malloc(length);

    for (int i = 0; i < length; i++) {
        // Cadena original en índice 0 (Nota: El índice 0 representa el contenido original)
        if (indices[i] == 0) {
            indice_original = i;
        }
        // Seleccionar última columna (Nota: La última columna es el resultado de BWT)
        ultima_col[i] = buffer[(indices[i] + length - 1) % length];
    }

    // Header: Guardamos el tamaño de bloque e índice de cadena original
    //         para poder utilizar estos datos cuando queramos descomprimir
    write(fd_out, &length, sizeof(int));
    write(fd_out, &indice_original, sizeof(int));
    
    // Bloque después de aplicar BWT
    write(fd_out, ultima_col, length);

    free(indices);
    free(ultima_col);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: bwt <archivo>");
        exit(EXIT_FAILURE);
    }

    // Archivo a comprimir
    int fd_in = open(argv[1], O_RDONLY);
    if (fd_in < 0) {
        perror("Error: No se pudo abrir el archivo de entrada.");
        exit(EXIT_FAILURE);
    }

    char archivo_salida[256];
    snprintf(archivo_salida, sizeof(archivo_salida), "%s.bwt", argv[1]);

    // Archivo de salida
    int fd_out = open(archivo_salida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        perror("Error: No se pudo crear el archivo de salida.");
        close(fd_in);
        exit(EXIT_FAILURE);
    }

    // Crear bloque en memoria para lectura
    unsigned char *buffer = (unsigned char *)malloc(BLOCK_SIZE);
    ssize_t bytes_leidos;

    // Leemos el archivo en bloques (64 KB cada uno) y aplicamos BWT
    while ((bytes_leidos = read(fd_in, buffer, BLOCK_SIZE)) > 0) {
        bwt(fd_out, buffer, (int)bytes_leidos);
    }

    free(buffer);
    close(fd_in);
    close(fd_out);

    if (bytes_leidos < 0) {
        perror("Error durante la lectura.");
        exit(EXIT_FAILURE);
    }

    exit(EXIT_SUCCESS);
}