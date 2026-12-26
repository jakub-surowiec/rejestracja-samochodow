#include "wspolne.h"

#include <unistd.h>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <vector>

int sem_id = -1;
int shm_id = -1;
int msg_id = -1;
StanUrzedu* stan = NULL;

void posprzataj()
{
    if (stan != NULL)
    {
        odlacz_pamiec(stan);
        stan = NULL;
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
    if (msg_id != -1)
    {
        usun_kolejke(msg_id);
        msg_id = -1;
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

    //pamiec dzielona
    shm_id = utworz_pamiec();
    stan = dolacz_pamiec(shm_id);

    memset(stan, 0, sizeof(StanUrzedu));
    stan->pojemnosc_budynku = pojemnosc_budynku;
    stan->ilosc_wolnych_biletow[KAT_M] = 3 * 5;
    stan->ilosc_wolnych_biletow[KAT_N] = 5;
    stan->ilosc_wolnych_biletow[KAT_L] = 5;
    stan->ilosc_wolnych_biletow[KAT_O] = 5;
    stan->ilosc_wolnych_biletow[KAT_TCR] = 5;
    stan->liczba_czekajacych_na_bilet = 0;
    stan->liczba_aktywnych_biletomatow = 1;
    stan->urzad_otwarty = true;
    stan->ewakuacja = false;

    //kolejki
    msg_id = utworz_kolejke();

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
    int pojemnosc_budynku = 3;
    inicjalizacja(pojemnosc_budynku);

    loguj("DYREKTOR", "Otwieram urzad");

    std::vector<pid_t> pidy_biletomatow;
    std::vector<pid_t> pidy_urzednikow;

    pidy_biletomatow.push_back(uruchom_proces("./biletomat", NULL));

    pid_t pid_kasy = uruchom_proces("./kasa", NULL);

    const char* stanowiska[7] = {"M1", "M2", "M3", "N", "L", "O", "TCR"};
    for (int i = 0; i < 7; i++)
    {
        pidy_urzednikow.push_back(uruchom_proces("./urzednik", stanowiska[i]));
    }

    pid_t pid_generator = uruchom_proces("./generator", NULL);

    czekaj_na_proces(pid_generator);

    czekaj_na_proces(pid_kasy);
    for (pid_t pid : pidy_urzednikow)
    {
        czekaj_na_proces(pid);
    }

    for (pid_t pid : pidy_biletomatow)
    {
        zamknij_proces(pid);
    }

    loguj("DYREKTOR", "Zamykam urzad");
    posprzataj();
    return 0;
}
