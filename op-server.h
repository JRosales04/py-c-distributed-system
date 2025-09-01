#ifndef OP_SERVER_H
#define OP_SERVER_H

#include <fcntl.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

int crear_directorio(char *ruta);

int leer_peticion(int socket_cliente, char *peticion, int longitud_peticion);

int escribir_respuesta(int socket_cliente, char *respuesta, int longitud_respuesta);

int buscar(char *user_name, DIR *directorio);

int buscar_usuarios_conectados(DIR *directorio, int *numero_usuarios);

int buscar_ficheros_publicados(DIR* dir_userfiles, int* numero_archivos, char* otro_usuario);

int registrar_usuario(char *nombre_usuario);

int eliminar_usuario(char *nombre_usuario);

int conectar_usuario(char *nombre_usuario, char *IP_usuario, char *puerto_usuario);

int desconectar_usuario(char *nombre_usuario);

int publicar_archivo(char *nombre_usuario, char *nombre_fichero, char *descripcion);

int borrar_archivo(char *nombre_usuario, char *nombre_fichero);

int listar_usuarios(char *nombre_usuario, int *numero_usuarios);

int listar_archivos(char *nombre_usuario, char* otro_usuario, int *numero_usuarios);

#endif // OP_SERVER_H