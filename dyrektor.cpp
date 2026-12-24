#include "wspolne.h"

#include <unistd.h>
#include <sys/wait.h>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>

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

pid_t uruchom_proces(const char* sciezka, const char* argument)
{
    pid_t pid = fork();
    switch (pid)
    {
        case -1:
            blad("fork");
        case 0:
            if (argument == NULL)
            {
                execl(sciezka, sciezka, NULL);
            }
            else
            {
                execl(sciezka, sciezka, argument, NULL);
            }
            blad("execl");
        default:
            return pid;
    }
    return -1;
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

    int ile_procesow = 0;

    pid_t pid_biletomat = uruchom_proces("./biletomat", NULL);
    //ile_procesow++;

    uruchom_proces("./kasa", NULL);
    ile_procesow++;

    const char* stanowiska[7] = {"M1", "M2", "M3", "N", "L", "O", "TCR"};
    for (int i = 0; i < 7; i++)
    {
        uruchom_proces("./urzednik", stanowiska[i]);
        ile_procesow++;
    }

    for (int i = 0; i < 10; i++)
    {
        uruchom_proces("./petent", NULL);
        ile_procesow++;
    }

    for (int i = 0; i < ile_procesow; i++)
    {
        while (wait(NULL) == -1)//powrot do wait w razie sygnalu
        {
            if(errno != EINTR)
            {
                blad("wait");
            }
        }
    }

    if (kill(pid_biletomat, SIGTERM) == -1 && errno != ESRCH)
    {
        blad("kill biletomat");
    }

    while (wait(NULL) == -1)
    {
        if (errno != EINTR)
        {
            blad("wait biletomat");
        }
    }

    loguj("DYREKTOR", "Zamykam urzad");
    posprzataj();
    return 0;
}