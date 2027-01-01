#include "wspolne.h"

#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/wait.h>
#include <csignal>
#include <cstdio>
#include <ctime>
#include <sys/time.h>

const char* nazwa_kategorii(Kategoria kat)
{
    switch (kat)
    {
        case KAT_M:   return "M";
        case KAT_N:   return "N";
        case KAT_L:   return "L";
        case KAT_O:   return "O";
        case KAT_TCR: return "TCR";
        default:      return "?";
    }
}

#pragma region logging


void blad(const char* nazwa)
{
    perror(nazwa);
    exit(1);
}

const char* KOLOR_RESET     = "\033[0m";
const char* KOLOR_FIOLET    = "\033[1;35m";
const char* KOLOR_CYJAN     = "\033[36m";
const char* KOLOR_ZIELONY   = "\033[32m";
const char* KOLOR_ZOLTY     = "\033[33m";
const char* KOLOR_NIEBIESKI = "\033[94m";

const char* kolor_roli(const std::string& rola)
{
    if (rola.find("DYREKTOR") == 0)  return KOLOR_FIOLET;
    if (rola.find("BILETOMAT") == 0) return KOLOR_CYJAN;
    if (rola.find("URZEDNIK") == 0)  return KOLOR_ZIELONY;
    if (rola.find("KASA") == 0)      return KOLOR_ZOLTY;
    if (rola.find("PETENT") == 0)    return KOLOR_NIEBIESKI;
    return KOLOR_RESET;
}

void semafor_log(int sem_id, short operacja)
{
    struct sembuf op;
    op.sem_num = SEM_LOG;
    op.sem_op = operacja;
    op.sem_flg = SEM_UNDO;

    while (semop(sem_id, &op, 1) == -1)
    {
        if (errno != EINTR)
        {
            return;
        }
    }
}

void loguj(std::string rola, std::string wiadomosc)
{
    static int sem_log_id = -1;
    if (sem_log_id == -1)
    {
        sem_log_id = pobierz_semafory();
    }

    struct timeval tv;
    gettimeofday(&tv, NULL);

    struct tm czas_lokalny;
    localtime_r(&tv.tv_sec, &czas_lokalny);

    char naglowek[64];
    snprintf(
        naglowek,
        sizeof(naglowek),
        "[%02d:%02d:%02d.%03d] [%-12s | PID=%6d] ",
        czas_lokalny.tm_hour,
        czas_lokalny.tm_min,
        czas_lokalny.tm_sec,
        static_cast<int>(tv.tv_usec / 1000),
        rola.c_str(),
        getpid()
    );

    std::string linia = std::string(naglowek) + wiadomosc + "\n";
    std::string linia_term = linia;
    if (isatty(STDOUT_FILENO))
    {
        linia_term = std::string(kolor_roli(rola)) + linia + KOLOR_RESET;
    }

    semafor_log(sem_log_id, -1);

    if (write(STDOUT_FILENO, linia_term.c_str(), linia_term.size()) == -1)//zapis na standardowe wyjscie
    {
        blad("write stdout");
    }

    int plik = open("raport.txt", O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (plik == -1)
    {
        blad("open raport.txt");
    }

    if (write(plik, linia.c_str(), linia.size()) == -1)
    {
        blad("write raport.txt");
    }

    if (close(plik) == -1)
    {
        blad("close raport.txt");
    }

    semafor_log(sem_log_id, 1);
}

void dopisz_do_raportu_dziennego(int pid_petenta, const std::string& cel, const std::string& wystawil)
{
    static int sem_log_id = -1;
    if (sem_log_id == -1)
    {
        sem_log_id = pobierz_semafory();
    }

    std::string linia = std::to_string(pid_petenta)
        + " - skierowanie do " + cel
        + " - wystawil " + wystawil + "\n";

    semafor_log(sem_log_id, -1);

    int plik = open("raport_dzienny.txt", O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (plik == -1)
    {
        blad("open raport_dzienny.txt");
    }

    if (write(plik, linia.c_str(), linia.size()) == -1)
    {
        blad("write raport_dzienny.txt");
    }

    if (close(plik) == -1)
    {
        blad("close raport_dzienny.txt");
    }

    semafor_log(sem_log_id, 1);
}

#pragma endregion

#pragma region semafory

key_t klucz_semaforow()
{
    key_t klucz = ftok(".", 'A');
    if (klucz == -1)
    {
        blad("ftok semafory");
    }
    return klucz;
}

int utworz_semafory()
{
    int sem_id = semget(klucz_semaforow(), ILE_SEMAFOROW, 0600 | IPC_CREAT);
    if (sem_id == -1)
    {
        blad("semget utworz");
    }
    return sem_id;
}

int pobierz_semafory()
{
    int sem_id = semget(klucz_semaforow(), ILE_SEMAFOROW, 0600);
    if (sem_id == -1)
    {
        blad("semget pobierz");
    }
    return sem_id;
}

void ustaw_semafor(int sem_id, int nr, int wartosc)
{
    if (semctl(sem_id, nr, SETVAL, wartosc) == -1)
    {
        blad("semctl SETVAL");
    }
}

void semafor_p(int sem_id, int nr)
{
    struct sembuf op;
    op.sem_num = nr;
    op.sem_op = -1;
    op.sem_flg = 0;

    while (semop(sem_id, &op, 1) == -1)//w razie sygnalu wraca do czekania
    {
        if (errno != EINTR)
        {
            blad("semop P");
        }
    }
}

void semafor_v(int sem_id, int nr)
{
    struct sembuf op;
    op.sem_num = nr;
    op.sem_op = 1;
    op.sem_flg = 0;

    while (semop(sem_id, &op, 1) == -1)
    {
        if (errno != EINTR)
        {
            blad("semop V");
        }
    }
}

void usun_semafory(int sem_id)
{
    if (semctl(sem_id, 0, IPC_RMID) == -1)
    {
        blad("semctl IPC_RMID");
    }
}

#pragma endregion

#pragma region pamiec dzielona

key_t klucz_pamieci()
{
    key_t klucz = ftok(".", 'B');
    if (klucz == -1)
    {
        blad("ftok pamiec");
    }
    return klucz;
}


int utworz_pamiec()
{
    int shm_id = shmget(klucz_pamieci(), sizeof(DaneUrzedu), 0600 | IPC_CREAT);
    if (shm_id == -1)
    {
        blad("shmget utworz");
    }
    return shm_id;
}

int pobierz_pamiec()
{
    int shm_id = shmget(klucz_pamieci(), sizeof(DaneUrzedu), 0600);
    if (shm_id == -1)
    {
        blad("shmget pobierz");
    }
    return shm_id;
}

DaneUrzedu* dolacz_pamiec(int shm_id)
{
    void* adres = shmat(shm_id, NULL, 0);
    if (adres == (void*)(-1))
    {
        blad("shmat");
    }
    return static_cast<DaneUrzedu*>(adres);
}

void odlacz_pamiec(DaneUrzedu* dane)
{
    if (shmdt(dane) == -1)
    {
        blad("shmdt");
    }
}

void usun_pamiec(int shm_id)
{
    if (shmctl(shm_id, IPC_RMID, NULL) == -1)
    {
        blad("shmctl IPC_RMID");
    }
}

#pragma endregion

#pragma region kolejki komunikatow

static key_t klucz_kolejki_id(char znak)
{
    key_t klucz = ftok(".", znak);
    if (klucz == -1)
    {
        blad("ftok kolejka");
    }
    return klucz;
}

int utworz_kolejke_biletomat()
{
    int msg_id = msgget(klucz_kolejki_id('B'), 0600 | IPC_CREAT);
    if (msg_id == -1)
    {
        blad("msgget utworz");
    }
    return msg_id;
}

int pobierz_kolejke_biletomat()
{
    int msg_id = msgget(klucz_kolejki_id('B'), 0600);
    if (msg_id == -1)
    {
        blad("msgget pobierz");
    }
    return msg_id;
}

void usun_kolejke(int msg_id)
{
    if (msgctl(msg_id, IPC_RMID, NULL) == -1)
    {
        blad("msgctl IPC_RMID");
    }
}

int utworz_kolejke_urzednikow(Kategoria kat)
{
    char znak = '1' + static_cast<int>(kat);
    int id = msgget(klucz_kolejki_id(znak), 0600 | IPC_CREAT);
    if (id == -1)
    {
        blad("msgget utworz urzednicy");
    }
    return id;
}

int pobierz_kolejke_urzednikow(Kategoria kat)
{
    char znak = '1' + static_cast<int>(kat);
    int id = msgget(klucz_kolejki_id(znak), 0600);
    if (id == -1)
    {
        blad("msgget pobierz urzednicy");
    }
    return id;
}

int utworz_kolejke_kasy()
{
    int id = msgget(klucz_kolejki_id('K'), 0600 | IPC_CREAT);
    if (id == -1)
    {
        blad("msgget utworz kasa");
    }
    return id;
}

int pobierz_kolejke_kasy()
{
    int id = msgget(klucz_kolejki_id('K'), 0600);
    if (id == -1)
    {
        blad("msgget pobierz kasa");
    }
    return id;
}

#pragma endregion

#pragma region procesy

pid_t uruchom_proces(const char* sciezka, const char* argument)
{
    pid_t pid = fork();
    switch (pid)
    {
        case -1:
            blad("fork");
        case 0:
            if (argument == NULL)
            {
                execl(sciezka, sciezka, NULL);
            }
            else
            {
                execl(sciezka, sciezka, argument, NULL);
            }
            blad("execl");
        default:
            return pid;
    }
    return -1;
}

void czekaj_na_proces(pid_t pid)
{
    while (waitpid(pid, NULL, 0) == -1)
    {
        if (errno != EINTR)
        {
            blad("waitpid");
        }
    }
}

void zamknij_proces(pid_t pid)
{
    if (kill(pid, SIGTERM) == -1 && errno != ESRCH)
    {
        blad("kill");
    }
    czekaj_na_proces(pid);
}

#pragma endregion