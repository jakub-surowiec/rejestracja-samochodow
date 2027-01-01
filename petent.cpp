#include "wspolne.h"
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <cerrno>
#include <sys/msg.h>

Kategoria losuj_kategorie()
{
    int los = rand() % 100;
    if (los < 60) return KAT_M;
    if (los < 70) return KAT_N;
    if (los < 80) return KAT_L;
    if (los < 90) return KAT_O;
    return KAT_TCR;
}

int main()
{
    srand(time(NULL) + getpid());
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    
    int msg_biletomaty = pobierz_kolejke_biletomat();
    //int msg_urzednicy = pobierz_kolejke_urzednikow();
    int msg_kasa = pobierz_kolejke_kasy();

    DaneUrzedu* dane = dolacz_pamiec(shm_id);

    loguj("PETENT", "Czekam przed urzedem");
    semafor_p(sem_id, SEM_BUDYNEK);

    semafor_p(sem_id, SEM_SHM);
    StanUrzedu stan_urzedu = dane->stan;
    semafor_v(sem_id, SEM_SHM);

    if (stan_urzedu != STAN_OTWARTY)
    {
        loguj("PETENT", "Urzad nie wpuszcza - odchodze");
        semafor_v(sem_id, SEM_BUDYNEK);
        odlacz_pamiec(dane);
        return 0;
    }

    loguj("PETENT", "Wszedlem do urzedu");
    Kategoria moja_kategoria = losuj_kategorie();
    bool czy_vip = (rand() % 10 == 0);
    bool bez_rejestracji = (rand() % 10 == 0);

    KomunikatBilet kom;
    kom.mtype = 1;
    kom.pid = getpid();
    kom.kategoria = moja_kategoria;
    kom.wydano_bilet = false;

    size_t rozmiar_danych = sizeof(KomunikatBilet) - sizeof(long);

    loguj("PETENT", "Prosze o bilet " + std::string(nazwa_kategorii(moja_kategoria)));

    semafor_p(sem_id, SEM_SHM);
    dane->liczba_czekajacych_na_bilet++;
    semafor_v(sem_id, SEM_SHM);

    while (msgsnd(msg_biletomaty, &kom, rozmiar_danych, 0) == -1)//wyslanie prosby o bilet
    {
        if (errno != EINTR)
        {
            blad("msgsnd petent");
        }
    }

    while (msgrcv(msg_biletomaty, &kom, rozmiar_danych, getpid(), 0) == -1)//czekanie na odpowiedz
    {
        if (errno != EINTR)
        {
            blad("msgrcv petent");
        }
    }

    if (kom.wydano_bilet)
    {
        loguj("PETENT", "Dostalem bilet " + std::string(nazwa_kategorii(moja_kategoria)));

        int msg_urzednik = pobierz_kolejke_urzednikow(moja_kategoria);

        KomunikatUrzad kom_urzad;
        kom_urzad.mtype = czy_vip ? PRIO_VIP : PRIO_ZWYKLY;
        kom_urzad.pid = getpid();
        kom_urzad.bez_rejestracji = bez_rejestracji;
        kom_urzad.kwota = 0;

        size_t rozmiar_urzad = sizeof(KomunikatUrzad) - sizeof(long);

        std::string dopisek = czy_vip ? " (VIP - bez kolejki)" : "";
        loguj("PETENT", "Ide do urzednika " + std::string(nazwa_kategorii(moja_kategoria)) + dopisek);

        while (msgsnd(msg_urzednik, &kom_urzad, rozmiar_urzad, 0) == -1)
        {
            if (errno != EINTR)
            {
                blad("msgsnd petent urzad");
            }
        }

        while (msgrcv(msg_urzednik, &kom_urzad, rozmiar_urzad, getpid(), 0) == -1)
        {
            if (errno != EINTR)
            {
                blad("msgrcv petent urzad");
            }
        }

        if (bez_rejestracji)
        {
            loguj("PETENT", "Pojazd nie podlega rejestracji - odchodze");
        }
        else if (kom_urzad.kwota > 0)
        {
            KomunikatKasa kom_kasa;
            kom_kasa.mtype = 1;
            kom_kasa.pid = getpid();
            kom_kasa.kwota = kom_urzad.kwota;
            kom_kasa.oplacono = false;

            size_t rozmiar_kasa = sizeof(KomunikatKasa) - sizeof(long);

            loguj("PETENT", "Ide do kasy zaplacic " + std::to_string(kom_kasa.kwota) + " zl");
            while (msgsnd(msg_kasa, &kom_kasa, rozmiar_kasa, 0) == -1)
            {
                if (errno != EINTR)
                {
                    blad("msgsnd petent kasa");
                }
            }

            while (msgrcv(msg_kasa, &kom_kasa, rozmiar_kasa, getpid(), 0) == -1)
            {
                if (errno != EINTR)
                {
                    blad("msgrcv petent kasa");
                }
            }

            loguj("PETENT", "Oplacilem w kasie - wracam do urzednika bez kolejki");

            kom_urzad.mtype = PRIO_POWROT_Z_KASY;
            kom_urzad.kwota = 0;

            while (msgsnd(msg_urzednik, &kom_urzad, rozmiar_urzad, 0) == -1)
            {
                if (errno != EINTR)
                {
                    blad("msgsnd petent powrot z kasy");
                }
            }

            while (msgrcv(msg_urzednik, &kom_urzad, rozmiar_urzad, getpid(), 0) == -1)
            {
                if (errno != EINTR)
                {
                    blad("msgrcv petent powrot z kasy");
                }
            }

            loguj("PETENT", "Zakonczylem rejestracje po oplacie");
        }
    }
    else
    {
        loguj("PETENT", "Brak biletow " + std::string(nazwa_kategorii(moja_kategoria)) + " - wychodze");
    }

    loguj("PETENT", "Wychodze z urzedu");
    semafor_v(sem_id, SEM_BUDYNEK);
    odlacz_pamiec(dane);
    return 0;
}