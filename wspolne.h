#pragma once

#include <string>
#include <sys/types.h>

//enumy
enum Semafor
{
    SEM_BUDYNEK,
    SEM_SHM,
    SEM_BILETOMAT_2,
    SEM_BILETOMAT_3,
    SEM_LOG,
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
enum StanUrzedu
{
    STAN_PRZED_OTWARCIEM,
    STAN_OTWARTY,
    STAN_BRAK_BILETOW,
    STAN_ZAMKNIETY,
    STAN_EWAKUACJA
};

struct DaneUrzedu
{
    int pojemnosc_budynku;
    int ilosc_wolnych_biletow[ILE_KATEGORII];
    int liczba_czekajacych_na_bilet;
    int liczba_aktywnych_biletomatow;
    //bool urzad_otwarty;
    //bool ewakuacja;
    StanUrzedu stan;
};

//komunikaty
struct KomunikatBilet
{
    long mtype;//adresat
    int pid;//pid petenta
    Kategoria kategoria;
    bool wydano_bilet;//decyzja biletomatu
};

enum PriorytetUrzad
{
    PRIO_POWROT_Z_KASY = 1,
    PRIO_VIP = 2,
    PRIO_ZWYKLY = 3
};

struct KomunikatUrzad
{
    long mtype;
    int pid;
    bool bez_rejestracji;
    int kwota;
    int skierowanie;
};

struct KomunikatKasa
{
    long mtype;
    int pid;
    int kwota;
    bool oplacono;
};

const char* nazwa_kategorii(Kategoria kat);

//logging
void blad(const char* nazwa);
void loguj(std::string rola, std::string wiadomosc);
void dopisz_do_raportu_dziennego(int pid_petenta, const std::string& cel, const std::string& wystawil);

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
DaneUrzedu* dolacz_pamiec(int shm_id);
void odlacz_pamiec(DaneUrzedu* dane);
void usun_pamiec(int shm_id);

//kolejki
int utworz_kolejke_biletomat();
int pobierz_kolejke_biletomat();
void usun_kolejke(int msg_id);

int utworz_kolejke_urzednikow(Kategoria kat);
int pobierz_kolejke_urzednikow(Kategoria kat);
int utworz_kolejke_kasy();
int pobierz_kolejke_kasy();

//procesy
pid_t uruchom_proces(const char* sciezka, const char* argument);
void czekaj_na_proces(pid_t pid);
void zamknij_proces(pid_t pid);
