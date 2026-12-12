#include "wspolne.h"

#include <unistd.h>
#include <sys/wait.h>

void uruchom_proces(const char* sciezka, const char* argument)
{
    switch (fork())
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
            break;
    }
}

int main()
{
    int N = 3;//max liczba petentow w budynku
    int sem_id = utworz_semafory();
    ustaw_semafor(sem_id, SEM_BUDYNEK, N);

    unlink("raport.txt");

    loguj("DYREKTOR", "Otwieram urzad");

    int ile_procesow = 0;

    uruchom_proces("./biletomat", NULL);
    ile_procesow++;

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
        if (wait(NULL) == -1)
        {
            blad("wait");
        }
    }

    loguj("DYREKTOR", "Zamykam urzad");
    usun_semafory(sem_id);
    return 0;
}