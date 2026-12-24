#include "wspolne.h"

#include <cerrno>
#include <sys/msg.h>
#include <unistd.h>
#include <ctime>

int main()
{
    srand(time(NULL) + getpid());
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    StanUrzedu* stan = dolacz_pamiec(shm_id);
    int msg_id = pobierz_kolejke();

    loguj("BILETOMAT", "Uruchomiony, czekam na petentow");

    KomunikatBilet kom;
    size_t rozmiar_danych = sizeof(KomunikatBilet) - sizeof(long);

    while (1)
    {
        if (msgrcv(msg_id, &kom, rozmiar_danych, 1, 0) == -1)//czekanie na komunikaty
        {
            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EIDRM || errno == EINVAL)
            {
                break;
            }
            blad("msgrcv biletomat");
        }

        semafor_p(sem_id, SEM_SHM);
        if (stan->ilosc_wolnych_biletow[kom.kategoria] > 0)
        {
            stan->ilosc_wolnych_biletow[kom.kategoria]--;
            kom.wydano_bilet = true;
        }
        else
        {
            kom.wydano_bilet = false;
        }
        semafor_v(sem_id, SEM_SHM);

        if (kom.wydano_bilet)
        {
            loguj("BILETOMAT", "Wydano bilet " + std::string(nazwa_kategorii(kom.kategoria)) + " dla PID=" + std::to_string(kom.pid));
        }
        else
        {
            loguj("BILETOMAT", "Brak biletow " + std::string(nazwa_kategorii(kom.kategoria)) + " dla PID=" + std::to_string(kom.pid));
        }

        kom.mtype = kom.pid;
        sleep(rand() % 3);
        while (msgsnd(msg_id, &kom, rozmiar_danych, 0) == -1)//odsylanie odpowiedzi
        {
            if (errno != EINTR)
            {
                blad("msgsnd biletomat");
            }
        }
    }

    odlacz_pamiec(stan);
    return 0;
}