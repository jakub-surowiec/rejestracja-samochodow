#include "wspolne.h"

#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <sys/msg.h>
#include <unistd.h>

void sprawdz_otwarcie(int sem_id, DaneUrzedu* dane)
{
    semafor_p(sem_id, SEM_SHM);
    int prog_2 = dane->pojemnosc_budynku / 3;
    int prog_3 = (2 * dane->pojemnosc_budynku) / 3;

    if (dane->liczba_czekajacych_na_bilet > prog_2 && dane->liczba_aktywnych_biletomatow == 1)
    {
        dane->liczba_aktywnych_biletomatow = 2;
        semafor_v(sem_id, SEM_BILETOMAT_2);
    }
    if (dane->liczba_czekajacych_na_bilet > prog_3 && dane->liczba_aktywnych_biletomatow == 2)
    {
        dane->liczba_aktywnych_biletomatow = 3;
        semafor_v(sem_id, SEM_BILETOMAT_3);
    }
    semafor_v(sem_id, SEM_SHM);
}

int main(int argc, char* argv[])
{
    int ile_wydanych_biletow = 0;
    std::string numer = "1";
    int nr = 1;
    if (argc > 1)
    {
        numer = argv[1];
        nr = atoi(argv[1]);
    }

    srand(time(NULL) + getpid());
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    DaneUrzedu* dane = dolacz_pamiec(shm_id);
    int msg_biletomaty = pobierz_kolejke_biletomat();

    if (nr == 2)
    {
        loguj("BILETOMAT 2", "Uruchomiony (uspiony)");
        semafor_p(sem_id, SEM_BILETOMAT_2);
        loguj("BILETOMAT 2", "Otwieram sie");
    }
    else if (nr == 3)
    {
        loguj("BILETOMAT 3", "Uruchomiony (uspiony)");
        semafor_p(sem_id, SEM_BILETOMAT_3);
        loguj("BILETOMAT 3", "Otwieram sie");
    }
    else
    {
        loguj("BILETOMAT 1", "Uruchomiony, czekam na petentow");
    }

    KomunikatBilet kom;
    size_t rozmiar_danych = sizeof(KomunikatBilet) - sizeof(long);

    while (1)
    {
        if (nr == 2 || nr == 3)
        {
            bool uspic = false;
            semafor_p(sem_id, SEM_SHM);
            int prog_2 = dane->pojemnosc_budynku / 3;
            int prog_3 = (2 * dane->pojemnosc_budynku) / 3;

            if (nr == 3 && dane->liczba_czekajacych_na_bilet < prog_3 && dane->liczba_aktywnych_biletomatow == 3)
            {
                dane->liczba_aktywnych_biletomatow = 2;
                uspic = true;
            }
            else if (nr == 2 && dane->liczba_czekajacych_na_bilet < prog_2 && dane->liczba_aktywnych_biletomatow == 2)
            {
                dane->liczba_aktywnych_biletomatow = 1;
                uspic = true;
            }
            semafor_v(sem_id, SEM_SHM);

            if (uspic)
            {
                loguj("BILETOMAT " + numer, "Zamykam sie");
                semafor_p(sem_id, nr == 2 ? SEM_BILETOMAT_2 : SEM_BILETOMAT_3);
                loguj("BILETOMAT " + numer, "Otwieram sie");
                continue;
            }
        }

        if (msgrcv(msg_biletomaty, &kom, rozmiar_danych, 1, 0) == -1)//czekanie na komunikaty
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

        bool wyczerpano_wszystkie = false;
        semafor_p(sem_id, SEM_SHM);
        dane->liczba_czekajacych_na_bilet--;
        if (dane->ilosc_wolnych_biletow[kom.kategoria] > 0)
        {
            dane->ilosc_wolnych_biletow[kom.kategoria]--;
            kom.wydano_bilet = true;

            int suma_biletow = 0;
            for (int i = 0; i < ILE_KATEGORII; i++)
            {
                suma_biletow += dane->ilosc_wolnych_biletow[i];
            }
            if (suma_biletow == 0 && dane->stan == STAN_OTWARTY)
            {
                dane->stan = STAN_BRAK_BILETOW;
                wyczerpano_wszystkie = true;
            }
        }
        else
        {
            kom.wydano_bilet = false;
        }
        semafor_v(sem_id, SEM_SHM);

        sprawdz_otwarcie(sem_id, dane);

        if (wyczerpano_wszystkie)
        {
            loguj("BILETOMAT " + numer, "Wyczerpano wszystkie bilety - blokuje wejscie do urzedu");
        }

        if (kom.wydano_bilet)
        {
            loguj("BILETOMAT " + numer, "Wydano bilet " + std::string(nazwa_kategorii(kom.kategoria)) + " dla PID=" + std::to_string(kom.pid));
            ile_wydanych_biletow++;
        }
        else
        {
            loguj("BILETOMAT " + numer, "Brak biletow " + std::string(nazwa_kategorii(kom.kategoria)) + " dla PID=" + std::to_string(kom.pid));
        }

        kom.mtype = kom.pid;
        usleep(1 + rand() % 2);
        while (msgsnd(msg_biletomaty, &kom, rozmiar_danych, 0) == -1)//odsylanie odpowiedzi
        {
            if (errno != EINTR)
            {
                blad("msgsnd biletomat");
            }
        }

        sprawdz_otwarcie(sem_id, dane);
    }

    odlacz_pamiec(dane);
    return 0;
}