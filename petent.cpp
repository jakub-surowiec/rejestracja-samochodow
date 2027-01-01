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

bool pobierz_bilet(int sem_id, int msg_biletomaty, DaneUrzedu* dane, Kategoria kat)
{
    KomunikatBilet kom;
    kom.mtype = 1;
    kom.pid = getpid();
    kom.kategoria = kat;
    kom.wydano_bilet = false;

    size_t rozmiar_danych = sizeof(KomunikatBilet) - sizeof(long);

    loguj("PETENT", "Prosze o bilet " + std::string(nazwa_kategorii(kat)));

    semafor_p(sem_id, SEM_SHM);
    dane->liczba_czekajacych_na_bilet++;
    semafor_v(sem_id, SEM_SHM);

    while (msgsnd(msg_biletomaty, &kom, rozmiar_danych, 0) == -1)//wyslanie prosby o bilet
    {
        if (errno != EINTR) blad("msgsnd petent");
    }

    while (msgrcv(msg_biletomaty, &kom, rozmiar_danych, getpid(), 0) == -1)//czekanie na odpowiedz
    {
        if (errno != EINTR) blad("msgrcv petent");
    }

    return kom.wydano_bilet;
}

void wyslij_i_odbierz_komunikat_urzad(int msg_urzednik, KomunikatUrzad& kom)
{
    size_t rozmiar = sizeof(KomunikatUrzad) - sizeof(long);

    while (msgsnd(msg_urzednik, &kom, rozmiar, 0) == -1)
    {
        if (errno != EINTR) blad("msgsnd petent urzad");
    }

    while (msgrcv(msg_urzednik, &kom, rozmiar, getpid(), 0) == -1)
    {
        if (errno != EINTR) blad("msgrcv petent urzad");
    }
}

void zaplac_w_kasie(int msg_kasa, int kwota)
{
    KomunikatKasa kom;
    kom.mtype = 1;
    kom.pid = getpid();
    kom.kwota = kwota;
    kom.oplacono = false;

    size_t rozmiar = sizeof(KomunikatKasa) - sizeof(long);

    loguj("PETENT", "Ide do kasy zaplacic " + std::to_string(kwota) + " zl");
    while (msgsnd(msg_kasa, &kom, rozmiar, 0) == -1)
    {
        if (errno != EINTR) blad("msgsnd petent kasa");
    }

    while (msgrcv(msg_kasa, &kom, rozmiar, getpid(), 0) == -1)
    {
        if (errno != EINTR) blad("msgrcv petent kasa");
    }

    loguj("PETENT", "Oplacilem w kasie - wracam do urzednika bez kolejki");
}

void zalatw_sprawe(Kategoria aktualna_kategoria, bool czy_vip, bool bez_rejestracji, int msg_kasa)
{
    while (true)
    {
        int msg_urzednik = pobierz_kolejke_urzednikow(aktualna_kategoria);

        KomunikatUrzad kom;
        kom.mtype = czy_vip ? PRIO_VIP : PRIO_ZWYKLY;
        kom.pid = getpid();
        kom.bez_rejestracji = bez_rejestracji;
        kom.kwota = 0;
        kom.skierowanie = -1;

        std::string dopisek = czy_vip ? " (VIP - bez kolejki)" : "";
        loguj("PETENT", "Ide do urzednika " + std::string(nazwa_kategorii(aktualna_kategoria)) + dopisek);
        wyslij_i_odbierz_komunikat_urzad(msg_urzednik, kom);

        if (bez_rejestracji)
        {
            loguj("PETENT", "Pojazd nie podlega rejestracji - odchodze");
            return;
        }

        if (kom.skierowanie != -1)
        {
            aktualna_kategoria = static_cast<Kategoria>(kom.skierowanie);
            loguj("PETENT", "Dostalem skierowanie z M do " + std::string(nazwa_kategorii(aktualna_kategoria)));
            continue;
        }

        if (kom.kwota > 0)
        {
            zaplac_w_kasie(msg_kasa, kom.kwota);

            kom.mtype = PRIO_POWROT_Z_KASY;
            kom.kwota = 0;
            kom.skierowanie = -1;
            wyslij_i_odbierz_komunikat_urzad(msg_urzednik, kom);

            loguj("PETENT", "Zakonczylem rejestracje po oplacie");
        }

        return;
    }
}

int main()
{
    srand(time(NULL) + getpid());
    int sem_id = pobierz_semafory();
    int shm_id = pobierz_pamiec();
    int msg_biletomaty = pobierz_kolejke_biletomat();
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

    if (pobierz_bilet(sem_id, msg_biletomaty, dane, moja_kategoria))
    {
        loguj("PETENT", "Dostalem bilet " + std::string(nazwa_kategorii(moja_kategoria)));
        zalatw_sprawe(moja_kategoria, czy_vip, bez_rejestracji, msg_kasa);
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