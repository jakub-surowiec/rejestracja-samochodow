#include "wspolne.h"
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <cerrno>
#include <sys/msg.h>

int main()
{
    srand(time(NULL) + getpid());
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    int msg_id = pobierz_kolejke();
    StanUrzedu* stan = dolacz_pamiec(shm_id);

    loguj("PETENT","Czekam przed urzedem");
    semafor_p(sem_id,SEM_BUDYNEK);

    semafor_p(sem_id,SEM_SHM);
    bool mozna_wejsc = stan->urzad_otwarty && !stan->ewakuacja;
    semafor_v(sem_id,SEM_SHM);

    if(!mozna_wejsc)
    {
        loguj("PETENT", "Urzad zamkniety lub ewakuacja - odchodze");
        semafor_v(sem_id,SEM_BUDYNEK);
        odlacz_pamiec(stan);
        return 0;
    }

    loguj("PETENT", "Wszedlem do urzedu");
    Kategoria moja_kategoria = static_cast<Kategoria>(rand() % ILE_KATEGORII);

    KomunikatBilet kom;
    kom.mtype = 1;//adresatem jest biletomat
    kom.pid = getpid();
    kom.kategoria = moja_kategoria;
    kom.wydano_bilet = false;

    size_t rozmiar_danych = sizeof(KomunikatBilet) - sizeof(long);

    loguj("PETENT", "Prosze o bilet " + std::string(nazwa_kategorii(moja_kategoria)));

    while (msgsnd(msg_id, &kom, rozmiar_danych, 0) == -1)
    {
        if (errno != EINTR)
        {
            blad("msgsnd petent");
        }
    }

    while (msgrcv(msg_id, &kom, rozmiar_danych, getpid(), 0) == -1)
    {
        if (errno != EINTR)
        {
            blad("msgrcv petent");
        }
    }

    if (kom.wydano_bilet)
    {
        loguj("PETENT", "Dostalem bilet " + std::string(nazwa_kategorii(moja_kategoria)));
        sleep(1);
    }
    else
    {
        loguj("PETENT", "Brak biletow " + std::string(nazwa_kategorii(moja_kategoria)) + " - wychodze");
    }
    loguj("PETENT", "Wychodze z urzedu");

    semafor_v(sem_id,SEM_BUDYNEK);
    odlacz_pamiec(stan);
    return 0;
}