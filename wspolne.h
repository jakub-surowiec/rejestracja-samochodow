#pragma once

#include <string>

const int SEM_BUDYNEK = 0;
const int ILE_SEMAFOROW = 1;

void blad(const char* nazwa);
void loguj(std::string rola, std::string wiadomosc);

int utworz_semafory();
int pobierz_semafory();
void ustaw_semafor(int sem_id, int nr, int wartosc);
void semafor_p(int sem_id, int nr);
void semafor_v(int sem_id, int nr);
void usun_semafory(int sem_id);