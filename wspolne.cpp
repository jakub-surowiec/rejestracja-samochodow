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

void loguj(std::string rola, std::string wiadomosc)
{
    std::string linia = "[" + rola + " PID=" + std::to_string(getpid()) + "] " + wiadomosc + "\n";

    if (write(STDOUT_FILENO, linia.c_str(), linia.size()) == -1)//zapis na standardowe wyjscie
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

key_t klucz_kolejki()
{
    key_t klucz = ftok(".", 'C');
    if (klucz == -1)
    {
        blad("ftok kolejka");
    }
    return klucz;
}

int utworz_kolejke()
{
    int msg_id = msgget(klucz_kolejki(), 0600 | IPC_CREAT);
    if (msg_id == -1)
    {
        blad("msgget utworz");
    }
    return msg_id;
}

int pobierz_kolejke()
{
    int msg_id = msgget(klucz_kolejki(), 0600);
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