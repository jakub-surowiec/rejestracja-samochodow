#include "wspolne.h"

#include <cerrno>
#include <string>
#include <sys/msg.h>
#include <unistd.h>

int main()
{
    int msg_kasa = pobierz_kolejke_kasy();

    loguj("KASA", "Otwieram kase");

    KomunikatKasa kom;
    size_t rozmiar_danych = sizeof(KomunikatKasa) - sizeof(long);

    while (1)
    {
        if (msgrcv(msg_kasa, &kom, rozmiar_danych, 1, 0) == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EIDRM || errno == EINVAL)
            {
                break;
            }
            blad("msgrcv kasa");
        }

        loguj("KASA", "Przyjmuje oplate " + std::to_string(kom.kwota) + " zl od PID=" + std::to_string(kom.pid));
        usleep(1);

        kom.oplacono = true;
        kom.mtype = kom.pid;

        while (msgsnd(msg_kasa, &kom, rozmiar_danych, 0) == -1)
        {
            if (errno != EINTR)
            {
                blad("msgsnd kasa");
            }
        }
    }
    loguj("KASA", "Koncze prace");
    return 0;
}