#ifndef AUTENTICACAO_H
#define AUTENTICACAO_H

int comando_registrar(const char *args);
int comando_login(const char *args);
int comando_logout(const char *args);
int comando_quem_sou(const char *args);

int usuario_esta_logado(void);

#endif
