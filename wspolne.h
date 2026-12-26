#pragma once

#include <string>
#include <sys/types.h>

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

struct KomunikatBilet
{
    long mtype;//adresat
    int pid;//pid petenta
    Kategoria kategoria;
    bool wydano_bilet;//decyzja biletomatu
};

const char* nazwa_kategorii(Kategoria kat);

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

//kolejki
int utworz_kolejke();
int pobierz_kolejke();
void usun_kolejke(int msg_id);

//procesy
pid_t uruchom_proces(const char* sciezka, const char* argument);
void czekaj_na_proces(pid_t pid);
void zamknij_proces(pid_t pid);
