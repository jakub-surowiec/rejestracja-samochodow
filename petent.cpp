#include "wspolne.h"
#include <unistd.h>

int main()
{
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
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
    sleep(1);
    loguj("PETENT", "Wychodze z urzedu");

    semafor_v(sem_id,SEM_BUDYNEK);
    odlacz_pamiec(stan);
    return 0;
}