#pragma once

#include <string>

//enumy
enum Semafor
{
    SEM_BUDYNEK,
    SEM_SHM,
    ILE_SEMAFOROW
};

enum Kategoria
{
    KAT_M,
    KAT_N,
    KAT_L,
    KAT_O,
    KAT_TCR,
    ILE_KATEGORII
};

//urzad
struct StanUrzedu
{
    int pojemnosc_budynku;
    int ilosc_wolnych_biletow[ILE_KATEGORII];
    int liczba_czekajacych_na_bilet;
    int liczba_aktywnych_biletomatow;
    bool urzad_otwarty;
    bool ewakuacja;
};

//logging
void blad(const char* nazwa);
void loguj(std::string rola, std::string wiadomosc);

//semafory
int utworz_semafory();
int pobierz_semafory();
void ustaw_semafor(int sem_id, int nr, int wartosc);
void semafor_p(int sem_id, int nr);
void semafor_v(int sem_id, int nr);
void usun_semafory(int sem_id);

//pamiec dzielona
int utworz_pamiec();
int pobierz_pamiec();
StanUrzedu* dolacz_pamiec(int shm_id);
void odlacz_pamiec(StanUrzedu* stan);
void usun_pamiec(int shm_id);