#include "wspolne.h"

#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <string>
#include <sys/msg.h>
#include <unistd.h>

Kategoria kategoria_stanowiska(const std::string& nazwa)
{
    if (nazwa == "M1" || nazwa == "M2" || nazwa == "M3") return KAT_M;
    if (nazwa == "N") return KAT_N;
    if (nazwa == "L") return KAT_L;
    if (nazwa == "O") return KAT_O;
    return KAT_TCR;
}

bool sprobuj_skierowac(const std::string& nazwa, int sem_id, DaneUrzedu* dane, KomunikatUrzad& kom)
{
    Kategoria cele[4] = {KAT_N, KAT_L, KAT_O, KAT_TCR};
    Kategoria cel = cele[rand() % 4];

    semafor_p(sem_id, SEM_SHM);

    if (dane->stan == STAN_ZAMKNIETY)
    {
        semafor_v(sem_id, SEM_SHM);
        return false;
    }

    bool wydano = false;
    if (dane->ilosc_wolnych_biletow[cel] > 0)
    {
        dane->ilosc_wolnych_biletow[cel]--;
        wydano = true;

        int suma = 0;
        for (int i = 0; i < ILE_KATEGORII; i++)
        {
            suma += dane->ilosc_wolnych_biletow[i];
        }
        if (suma == 0 && dane->stan == STAN_OTWARTY)
        {
            dane->stan = STAN_BRAK_BILETOW;
        }
    }

    semafor_v(sem_id, SEM_SHM);

    if (wydano)
    {
        kom.skierowanie = cel;
        loguj("URZEDNIK " + nazwa, "Kieruje PID=" + std::to_string(kom.pid) + " do " + std::string(nazwa_kategorii(cel)) + " (wreczylem bilet)");
    }
    else
    {
        loguj("URZEDNIK " + nazwa, "Brak terminow w " + std::string(nazwa_kategorii(cel)) + " dla PID=" + std::to_string(kom.pid) + " - wpisuje do raportu dziennego");
        dopisz_do_raportu_dziennego(kom.pid, nazwa_kategorii(cel), "URZEDNIK " + nazwa);
    }

    return true;
}

void obsluz_petenta(const std::string& nazwa, Kategoria moja_kategoria, int sem_id, DaneUrzedu* dane, KomunikatUrzad& kom)
{
    kom.skierowanie = -1;
    kom.kwota = 0;

    if (kom.mtype == PRIO_POWROT_Z_KASY)
    {
        loguj("URZEDNIK " + nazwa, "Koncze rejestracje po oplacie dla PID=" + std::to_string(kom.pid));
        usleep(1);
        return;
    }

    if (kom.bez_rejestracji)
    {
        loguj("URZEDNIK " + nazwa, "Pojazd nie podlega rejestracji - odsylam PID=" + std::to_string(kom.pid));
        return;
    }

    std::string tag = (kom.mtype == PRIO_VIP) ? "[VIP] " : "";
    loguj("URZEDNIK " + nazwa, "Obsluguje petenta " + tag + "PID=" + std::to_string(kom.pid));
    usleep(1 + rand() % 2);

    if (moja_kategoria == KAT_M && (rand() % 100 < 40))
    {
        if (sprobuj_skierowac(nazwa, sem_id, dane, kom))
        {
            return;
        }
    }

    if (rand() % 100 < 70)
    {
        kom.kwota = 10 + rand() % 91;
        loguj("URZEDNIK " + nazwa, "Kieruje PID=" + std::to_string(kom.pid) + " do kasy (" + std::to_string(kom.kwota) + " zl)");
    }
    else
    {
        loguj("URZEDNIK " + nazwa, "Zakonczylem obsluge PID=" + std::to_string(kom.pid));
    }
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
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    DaneUrzedu* dane = dolacz_pamiec(shm_id);

    loguj("URZEDNIK " + nazwa, "Otwieram stanowisko");

    KomunikatUrzad kom;
    size_t rozmiar_danych = sizeof(KomunikatUrzad) - sizeof(long);

    while (1)
    {
        if (msgrcv(msg_urzednik, &kom, rozmiar_danych, -PRIO_ZWYKLY, 0) == -1)
        {
            if (errno == EINTR) continue;
            if (errno == EIDRM || errno == EINVAL) break;
            blad("msgrcv urzednik");
        }

        obsluz_petenta(nazwa, moja_kategoria, sem_id, dane, kom);

        kom.mtype = kom.pid;
        while (msgsnd(msg_urzednik, &kom, rozmiar_danych, 0) == -1)
        {
            if (errno != EINTR) blad("msgsnd urzednik");
        }
    }

    odlacz_pamiec(dane);
    return 0;
}