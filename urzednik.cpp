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
    std::string nazwa = "M1";
    if (argc > 1)
    {
        nazwa = argv[1];
    }

    srand(time(NULL) + getpid());
    Kategoria moja_kategoria = kategoria_stanowiska(nazwa);
    int msg_urzednik = pobierz_kolejke_urzednikow(moja_kategoria);

    loguj("URZEDNIK " + nazwa, "Otwieram stanowisko");

    KomunikatUrzad kom;
    size_t rozmiar_danych = sizeof(KomunikatUrzad) - sizeof(long);

    while (1)
    {
        if (msgrcv(msg_urzednik, &kom, rozmiar_danych, -PRIO_ZWYKLY, 0) == -1)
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

        if (kom.mtype == PRIO_POWROT_Z_KASY)
        {
            loguj("URZEDNIK " + nazwa, "Koncze rejestracje po oplacie dla PID=" + std::to_string(kom.pid));
            usleep(1);
            kom.kwota = 0;
        }
        else if (kom.bez_rejestracji)
        {
            loguj("URZEDNIK " + nazwa, "Pojazd nie podlega rejestracji - odsylam PID=" + std::to_string(kom.pid));
            kom.kwota = 0;
        }
        else
        {
            std::string tag = (kom.mtype == PRIO_VIP) ? "[VIP] " : "";
            loguj("URZEDNIK " + nazwa, "Obsluguje petenta " + tag + "PID=" + std::to_string(kom.pid));
            usleep(1 + rand() % 2);

            if (rand() % 100 < 70)
            {
                kom.kwota = 10 + rand() % 91;
                loguj("URZEDNIK " + nazwa, "Kieruje PID=" + std::to_string(kom.pid) + " do kasy (" + std::to_string(kom.kwota) + " zl)");
            }
            else
            {
                kom.kwota = 0;
                loguj("URZEDNIK " + nazwa, "Zakonczylem obsluge PID=" + std::to_string(kom.pid));
            }
        }

        kom.mtype = kom.pid;
        while (msgsnd(msg_urzednik, &kom, rozmiar_danych, 0) == -1)
        {
            if (errno != EINTR)
            {
                blad("msgsnd urzednik");
            }
        }
    }

    return 0;
}