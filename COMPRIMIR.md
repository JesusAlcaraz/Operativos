# Arquitectura general
El compresor utiliza el siguiente pipeline:

    [Archivo Original] 
            │
            ▼
    1. Bloque de 64 KB ──► [ Transformación Burrows-Wheeler (BWT) ]  ◄── Agrupa caracteres similares
            │
            ▼
    3. Buffer en RAM   ──► [ Run-Length Encoding (RLE) Inteligente ] ◄── Compacta repeticiones sin inflar texto suelto
            │
            ▼
    [Archivo .rle final]

## BWT
Reordena el texto mediante permutaciones. Algunas técnicas utilizadas aquí son:

- **Suffix Array**: Utilizamos un arreglo de entreos (`indices`) donde cada uno representa una rotación del buffer original.
- **Ordenamiento** con qsort: Utilizando una función de comparación, simulamos cadenas circulares.
- **Metadatos**: Encontramos y guardamos el índice (`indice_original`) del contenido original para descompresión.

## RLE
Realiza la compresión para reducir efectivamente el tamaño del archivo.

- **Umbral para evitar inflación**: Se copian textualmente los caracteres que solo aparezcan menos de 3 veces consecutivas.
- **Segmentación en caso de desbordamiento**: Solo utilizamos un byte para almacenar los conteos de repeticiones, en caso de superar esta cantidad, cortamos el byte y continuamos con el conteo.

## Encabezado
1. `original_length` (4 bytes): Cantidad de memoria a reservar para bloques.
2. `indice_original` (4 bytes): Índices para reconstruir el texto. Se utiliza al invertir BWT.
3. `rle_tamano` (4 bytes): Cantidad de bytes de datos comprimidos a leer. Se utiliza al invertir RLE.