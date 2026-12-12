#include "wspolne.h"
#include <unistd.h>

int main()
{
    int sem_id = pobierz_semafory();

    loguj("PETENT","Czekam przed urzedem");
    semafor_p(sem_id,SEM_BUDYNEK);

    loguj("PETENT", "Wszedlem do urzedu");
    sleep(1);
    loguj("PETENT", "Wychodze z urzedu");

    semafor_v(sem_id,SEM_BUDYNEK);
    return 0;
}