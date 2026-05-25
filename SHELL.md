# Shell
Para crear el shell necesitamos de:

1. Bucle principal y lectura:
    - Prompt
    - Capturar entrada
    - Manejar EOF

2. Parser (Análisis Sintáctico)
    - Separar la cadena en tokens
    - Almacenar tokens
    
    **Nota**: El último elemento del arreglo de argumentos debe ser `NULL` (convención de familia `exec`).

3. Ejecución de comandos (Eval)
    - Built-in: No deben crear un proceso hijo ya que estos modifican el estado de la shell. (e.g. `cd`, `exit`)
    - De sistema y externos: De estos se encarga el sistema operativo, utilizamos `fork()`.

4. Redireccionamiento y pipes
    - Al parsear tokens buscamos si se trata de una redireccion.
    - Para los pipes, es necesario que los procesos hijos se comuniquen. Utilizamos `pipe(fd)`, `dup2()` y `execvp`.