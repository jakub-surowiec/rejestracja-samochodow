#include "wspolne.h"

#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <string>
#include <sys/msg.h>
#include <unistd.h>

Kategoria kategoria_stanowiska(const std::string& nazwa)
{
    if (nazwa == "M1" || nazwa == "M2" || nazwa == "M3")
    {
        return KAT_M;
    }
    if (nazwa == "N")
    {
        return KAT_N;
    }
    if (nazwa == "L")
    {
        return KAT_L;
    }
    if (nazwa == "O")
    {
        return KAT_O;
    }
    return KAT_TCR;
}

int main(int argc, char* argv[])
{
    std::string nazwa = "BRAK";
    if (argc > 1)
    {
        nazwa = argv[1];
    }
    srand(time(NULL) + getpid());
    Kategoria moja_kategoria = kategoria_stanowiska(nazwa);
    long moj_typ = static_cast<long>(moja_kategoria) + 1;

    int msg_urzednicy = pobierz_kolejke_urzednikow();

    loguj("URZEDNIK " + nazwa, "Zaczynam zmiane");

    KomunikatUrzad kom;
    size_t rozmiar_danych = sizeof(KomunikatUrzad) - sizeof(long);

    while (1)
    {
        if (msgrcv(msg_urzednicy, &kom, rozmiar_danych, moj_typ, 0) == -1)//czekanie na komunikat
        {
            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EIDRM || errno == EINVAL)
            {
                break;
            }
            blad("msgrcv urzednik");
        }

        loguj("URZEDNIK " + nazwa, "Obsluguje petenta PID=" + std::to_string(kom.pid));
        usleep(1 + rand() % 2);

        kom.wymaga_oplaty = (rand() % 4 == 0);
        if(kom.wymaga_oplaty) kom.kwota = 10 + rand() % 91;
        else kom.kwota = 0;

        if (kom.wymaga_oplaty)
        {
            loguj("URZEDNIK " + nazwa, "Zakonczylem obsluge PID=" + std::to_string(kom.pid) + " ORAZ kieruje go do kasy");
        }
        else
        {
            loguj("URZEDNIK " + nazwa, "Zakonczylem obsluge PID=" + std::to_string(kom.pid));
        }

        kom.mtype = kom.pid;
        while (msgsnd(msg_urzednicy, &kom, rozmiar_danych, 0) == -1)
        {
            if (errno != EINTR)
            {
                blad("msgsnd urzednik");
            }
        }
    }

    loguj("URZEDNIK " + nazwa, "Koncze zmiane");
    return 0;
}