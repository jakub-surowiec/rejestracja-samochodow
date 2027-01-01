#include "wspolne.h"

#include <unistd.h>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>

int sem_id = -1;
int shm_id = -1;

int msg_biletomaty = -1;
int msg_urzednicy[ILE_KATEGORII] = {-1, -1, -1, -1, -1};
int msg_kasa = -1;
DaneUrzedu* dane = NULL;

void posprzataj()
{
    if (dane != NULL)
    {
        odlacz_pamiec(dane);
        dane = NULL;
    }
    if (shm_id != -1)
    {
        usun_pamiec(shm_id);
        shm_id = -1;
    }
    if (sem_id != -1)
    {
        usun_semafory(sem_id);
        sem_id = -1;
    }

    //kolejki
    if (msg_biletomaty != -1)
    {
        usun_kolejke(msg_biletomaty);
        msg_biletomaty = -1;
    }
    for (int i = 0; i < ILE_KATEGORII; i++)
    {
        if (msg_urzednicy[i] != -1)
        {
            usun_kolejke(msg_urzednicy[i]);
            msg_urzednicy[i] = -1;
        }
    }
    if (msg_kasa != -1)
    {
        usun_kolejke(msg_kasa);
        msg_kasa = -1;
    }
}

void obsluga_sygnalu(int sig)
{
    posprzataj();
    exit(0);
}


void inicjalizacja(int pojemnosc_budynku)
{
    //semafory
    sem_id = utworz_semafory();
    ustaw_semafor(sem_id, SEM_BUDYNEK, pojemnosc_budynku);
    ustaw_semafor(sem_id, SEM_SHM, 1);

    ustaw_semafor(sem_id, SEM_BILETOMAT_2, 0);
    ustaw_semafor(sem_id, SEM_BILETOMAT_3, 0);

    ustaw_semafor(sem_id, SEM_LOG, 1);
    
    //pamiec dzielona
    shm_id = utworz_pamiec();
    dane = dolacz_pamiec(shm_id);

    memset(dane, 0, sizeof(DaneUrzedu));
    dane->pojemnosc_budynku = pojemnosc_budynku;
    dane->ilosc_wolnych_biletow[KAT_M] = 3 * 5;
    dane->ilosc_wolnych_biletow[KAT_N] = 5;
    dane->ilosc_wolnych_biletow[KAT_L] = 5;
    dane->ilosc_wolnych_biletow[KAT_O] = 5;
    dane->ilosc_wolnych_biletow[KAT_TCR] = 5;
    dane->liczba_czekajacych_na_bilet = 0;
    dane->liczba_aktywnych_biletomatow = 1;
    //dane->urzad_otwarty = true;
    //dane->ewakuacja = false;
    dane->stan = STAN_OTWARTY;

    //kolejki
    msg_biletomaty = utworz_kolejke_biletomat();
    for (int i = 0; i < ILE_KATEGORII; i++)
    {
        msg_urzednicy[i] = utworz_kolejke_urzednikow(static_cast<Kategoria>(i));
    }
    msg_kasa = utworz_kolejke_kasy();
    //sygnaly
    if (signal(SIGINT, obsluga_sygnalu) == SIG_ERR)
    {
        blad("signal SIGINT");
    }
    if (signal(SIGTERM, obsluga_sygnalu) == SIG_ERR)
    {
        blad("signal SIGTERM");
    }

    if (unlink("raport.txt") == -1 && errno != ENOENT)
    {
        blad("unlink raport.txt");
    }
    
}

int main()
{
    int pojemnosc_budynku = 9;
    inicjalizacja(pojemnosc_budynku);

    loguj("DYREKTOR", "Otwieram urzad");

    std::vector<pid_t> pidy_biletomatow;
    std::vector<pid_t> pidy_urzednikow;
    const char* biletomaty[3] = {"1","2","3"};
    for(int i = 0; i < 3; i++)
    {
        pidy_biletomatow.push_back(uruchom_proces("./biletomat", biletomaty[i]));
    }

    pid_t pid_kasy = uruchom_proces("./kasa", NULL);

    const char* stanowiska[7] = {"M1", "M2", "M3", "N", "L", "O", "TCR"};
    for (int i = 0; i < 7; i++)
    {
        pidy_urzednikow.push_back(uruchom_proces("./urzednik", stanowiska[i]));
    }

    pid_t pid_generator = uruchom_proces("./generator", NULL);

    czekaj_na_proces(pid_generator);

    zamknij_proces(pid_kasy);
    for (pid_t pid : pidy_urzednikow)
    {
        zamknij_proces(pid);
    }
    for (pid_t pid : pidy_biletomatow)
    {
        zamknij_proces(pid);
    }

    loguj("DYREKTOR", "Zamykam urzad");
    posprzataj();
    return 0;
}
