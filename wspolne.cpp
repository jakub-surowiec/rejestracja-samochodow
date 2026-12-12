#include "wspolne.h"

#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <sys/ipc.h>
#include <sys/sem.h>

static int sem_id = -1;

key_t klucz_semaforow()
{
    key_t klucz = ftok(".", 'A');
    if (klucz == -1)
    {
        blad("ftok");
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